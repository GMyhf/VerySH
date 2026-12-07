#[cfg(windows)]
pub fn pick(title:String,initial:String,owner:isize)->Result<Option<String>,String>{
 std::thread::spawn(move||unsafe{
  use windows::{core::HSTRING,Win32::{Foundation::HWND,System::Com::{CoInitializeEx,CoUninitialize,CoCreateInstance,CoTaskMemFree,COINIT_APARTMENTTHREADED,CLSCTX_INPROC_SERVER},UI::Shell::{IFileOpenDialog,IShellItem,FileOpenDialog,FOS_PICKFOLDERS,FOS_FORCEFILESYSTEM,FOS_PATHMUSTEXIST,SIGDN_FILESYSPATH,SHCreateItemFromParsingName}}};
  CoInitializeEx(None,COINIT_APARTMENTTHREADED).ok().map_err(|e|e.to_string())?;
  struct Apartment;impl Drop for Apartment{fn drop(&mut self){unsafe{CoUninitialize();}}}let _apartment=Apartment;
  let result=(||->windows::core::Result<Option<String>>{
   let dialog:IFileOpenDialog=CoCreateInstance(&FileOpenDialog,None,CLSCTX_INPROC_SERVER)?;
   dialog.SetOptions(FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST)?;
   dialog.SetTitle(&HSTRING::from(title))?;
   if !initial.is_empty(){if let Ok(folder)=SHCreateItemFromParsingName::<_,_,IShellItem>(&HSTRING::from(initial),None){dialog.SetFolder(&folder)?;}}
   if let Err(e)=dialog.Show(Some(HWND(owner as *mut core::ffi::c_void))){if e.code().0 as u32==0x800704c7{return Ok(None);}return Err(e);}
   let item=dialog.GetResult()?;let path=item.GetDisplayName(SIGDN_FILESYSPATH)?;let result=path.to_string();CoTaskMemFree(Some(path.0.cast()));Ok(Some(result?))
  })();result.map_err(|e|e.to_string())
 }).join().map_err(|_|"目录选择器线程失败".to_string())?
}
#[cfg(target_os="macos")]
pub fn pick(title:String,initial:String,_:isize)->Result<Option<String>,String>{
 let script="on run argv\ntry\nset caption to item 1 of argv\nif item 2 of argv is not \"\" then\nset chosen to choose folder with prompt caption default location (POSIX file (item 2 of argv))\nelse\nset chosen to choose folder with prompt caption\nend if\nreturn POSIX path of chosen\non error number -128\nreturn \"\"\nend try\nend run";
 let output=std::process::Command::new("osascript").args(["-e",script,"--",&title,&initial]).output().map_err(|e|e.to_string())?;
 if !output.status.success(){return Err(String::from_utf8_lossy(&output.stderr).into_owned());}
 let path=String::from_utf8_lossy(&output.stdout).trim_end_matches(['\r','\n']).to_string();Ok(if path.is_empty(){None}else{Some(path)})
}
#[cfg(all(not(windows),not(target_os="macos")))]
pub fn pick(title:String,initial:String,_:isize)->Result<Option<String>,String>{
 let mut first=std::process::Command::new("zenity");first.args(["--file-selection","--directory","--title",&title]);if !initial.is_empty(){first.arg(format!("--filename={initial}/"));}
 let result=first.output();let output=match result{Ok(output)=>output,Err(e) if e.kind()==std::io::ErrorKind::NotFound=>std::process::Command::new("kdialog").args(["--getexistingdirectory",if initial.is_empty(){"."}else{&initial},"--title",&title]).output().map_err(|_|"目录选择需要安装 zenity 或 kdialog".to_string())?,Err(e)=>return Err(e.to_string())};
 if output.status.code()==Some(1){return Ok(None);}if !output.status.success(){return Err(String::from_utf8_lossy(&output.stderr).into_owned());}
 let path=String::from_utf8_lossy(&output.stdout).trim_end_matches(['\r','\n']).to_string();Ok(if path.is_empty(){None}else{Some(path)})
}
