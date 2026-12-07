//! Per-user registration only. Windows itself owns the final default choice.
use serde_json::{json,Value};
use std::path::Path;
const PROGID:&str="VeryShStudio.Source";
const APP:&str="VerySh Studio";
fn entries(executable:&Path)->Result<Vec<(String,String,String)>,String>{
 let exe=executable.to_str().ok_or("程序路径不是有效 Unicode")?.trim_start_matches(r"\\?\");
 if exe.contains(['"','\0']){return Err("无效程序路径".into());}
 let class=format!(r"Software\Classes\{PROGID}");
 let capabilities=r"Software\VerySh\Studio\Capabilities";
 Ok(vec![
  (class.clone(),"".into(),"VerySh 源代码".into()),
  (format!(r"{class}\DefaultIcon"),"".into(),format!("\"{exe}\",0")),
  (format!(r"{class}\shell\open\command"),"".into(),format!("\"{exe}\" --open \"%1\"")),
  (r"Software\Classes\.verysh\OpenWithProgids".into(),PROGID.into(),"".into()),
  (capabilities.into(),"ApplicationName".into(),APP.into()),
  (capabilities.into(),"ApplicationDescription".into(),"VerySh 文本与积木 IDE".into()),
  (format!(r"{capabilities}\FileAssociations"),".verysh".into(),PROGID.into()),
  (r"Software\RegisteredApplications".into(),APP.into(),capabilities.into()),
 ])
}
#[cfg(windows)]
mod windows {
 use super::*;
 use std::ffi::c_void;
 type Key=*mut c_void;
 #[link(name="advapi32")]
 extern "system" {
  fn RegCreateKeyExW(key:Key,name:*const u16,reserved:u32,class:*mut u16,options:u32,access:u32,security:*const c_void,result:*mut Key,disposition:*mut u32)->i32;
  fn RegSetValueExW(key:Key,name:*const u16,reserved:u32,kind:u32,data:*const u8,length:u32)->i32;
  fn RegCloseKey(key:Key)->i32;
 }
 #[link(name="shell32")]
 extern "system" {
  fn ShellExecuteW(window:*mut c_void,verb:*const u16,file:*const u16,args:*const u16,directory:*const u16,show:i32)->isize;
  fn SHChangeNotify(event:i32,flags:u32,first:*const c_void,second:*const c_void);
 }
 #[link(name="shlwapi")]
 extern "system" {fn AssocQueryStringW(flags:u32,kind:u32,association:*const u16,extra:*const u16,output:*mut u16,length:*mut u32)->i32;}
 fn wide(text:&str)->Vec<u16>{text.encode_utf16().chain(Some(0)).collect()}
 fn write(key:&str,name:&str,value:&str)->Result<(),String>{unsafe{
  let mut handle=std::ptr::null_mut();let result=RegCreateKeyExW((-2147483647isize)as Key,wide(key).as_ptr(),0,std::ptr::null_mut(),0,2,std::ptr::null(),&mut handle,std::ptr::null_mut());
  if result!=0{return Err(format!("无法注册文件关联（Windows 错误 {result}）"));}
  let data=wide(value);let result=RegSetValueExW(handle,wide(name).as_ptr(),0,1,data.as_ptr().cast(),(data.len()*2)as u32);RegCloseKey(handle);
  if result!=0{return Err(format!("无法写入文件关联（Windows 错误 {result}）"));}Ok(())
 }}
 pub fn status()->Result<Value,String>{
  let current=std::env::current_exe().map_err(|e|e.to_string())?;let executable=current.to_string_lossy().trim_start_matches(r"\\?\").to_string();
  let associated=unsafe{let mut length=0;AssocQueryStringW(0,2,wide(".verysh").as_ptr(),wide("open").as_ptr(),std::ptr::null_mut(),&mut length);if length>0&&length<32768{let mut buffer=vec![0u16;length as usize];let result=AssocQueryStringW(0,2,wide(".verysh").as_ptr(),wide("open").as_ptr(),buffer.as_mut_ptr(),&mut length);if result==0{Some(String::from_utf16_lossy(&buffer[..buffer.iter().position(|c|*c==0).unwrap_or(buffer.len())]))}else{None}}else{None}};
  let normalize=|s:&str|s.trim_start_matches(r"\\?\").replace('/',"\\").to_lowercase();
  Ok(json!({"executable":executable,"current":associated,"isDefault":associated.as_ref().map(|s|normalize(s)==normalize(&executable)).unwrap_or(false)}))
 }
 pub fn activate(owner:isize)->Result<Value,String>{
  let executable=std::env::current_exe().map_err(|e|e.to_string())?;
  for (key,name,value) in entries(&executable)?{write(&key,&name,&value)?;}
  unsafe{SHChangeNotify(0x08000000,0,std::ptr::null(),std::ptr::null());
   let uri=wide("ms-settings:defaultapps?registeredAppUser=VerySh%20Studio");
   if ShellExecuteW(owner as *mut c_void,wide("open").as_ptr(),uri.as_ptr(),std::ptr::null(),std::ptr::null(),1)<=32{return Err("已注册 VerySh Studio，但无法打开系统设置。请手动打开 Windows 设置 → 应用 → 默认应用，搜索 .verysh。".into());}
  }
  status()
 }
}
pub fn dispatch(action:&str,owner:isize)->Result<Value,String>{
 #[cfg(windows)]{match action{"fileAssociationStatus"=>windows::status(),"fileAssociationSet"=>windows::activate(owner),_=>Err("未知文件关联操作".into())}}
 #[cfg(not(windows))]{let _=(action,owner);Err("文件关联设置仅支持 Windows 桌面版".into())}
}
#[cfg(test)]mod tests{
 use super::*;
 #[test]fn unicode_path_is_quoted_and_user_choice_is_untouched(){let rows=entries(Path::new(r"D:\中文 工作区\verysh-studio.exe")).unwrap();assert!(rows.iter().any(|(k,_,v)|k.ends_with(r"shell\open\command")&&v==r#""D:\中文 工作区\verysh-studio.exe" --open "%1""#));assert!(rows.iter().all(|(k,_,_)|k.starts_with(r"Software\")&&!k.contains("UserChoice")));assert!(!rows.iter().any(|(k,name,_)|k==r"Software\Classes\.verysh"&&name.is_empty()));}
}
