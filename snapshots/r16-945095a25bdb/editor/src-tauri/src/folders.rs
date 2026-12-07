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
#[cfg(not(windows))]
pub fn pick(_:String,_:String,_:isize)->Result<Option<String>,String>{Err("当前平台尚未接入原生目录选择器".into())}
