use std::path::PathBuf;
#[derive(Default)]
pub struct StartupFile{pub project:Option<PathBuf>,pub file:Option<String>,pub error:Option<String>}
pub fn resolve(args:&[String])->StartupFile{
 let explicit=args.iter().position(|s|s=="--open");
 let requested=explicit.and_then(|i|args.get(i+1)).or_else(||if args.len()==2&&!args[1].starts_with('-'){args.get(1)}else{None});
 if explicit.is_some()&&requested.is_none(){return StartupFile{error:Some("--open 后需要一个 .verysh 文件路径".into()),..Default::default()};}
 let Some(requested)=requested else{return StartupFile::default()};
 let result=(||{let path=PathBuf::from(requested).canonicalize().map_err(|e|format!("无法打开指定文件：{requested}（{e}）"))?;
  if !path.is_file()||!path.extension().and_then(|s|s.to_str()).map(|s|s.eq_ignore_ascii_case("verysh")).unwrap_or(false){return Err("请选择一个 .verysh 源文件".into());}
  let file=path.file_name().and_then(|s|s.to_str()).ok_or("文件名不是有效 Unicode")?.to_string();let parent=path.parent().ok_or("文件没有父目录")?.to_path_buf();Ok((parent,file))})();
 match result{Ok((project,file))=>StartupFile{project:Some(project),file:Some(file),error:None},Err(error)=>StartupFile{error:Some(error),..Default::default()}}
}
#[cfg(test)]mod tests{
 use super::*;
 #[test]fn explicit_file_beats_session_and_preserves_unicode(){let root=std::env::temp_dir().join(format!("verysh-open-test-{}",std::process::id()));std::fs::create_dir_all(&root).unwrap();let path=root.join("中文 空格.VERYSH");std::fs::write(&path,"Prefix\n").unwrap();let args=vec!["studio".into(),"--open".into(),path.to_string_lossy().into_owned()];let result=resolve(&args);assert_eq!(result.file.as_deref(),Some("中文 空格.VERYSH"));assert!(result.error.is_none());assert!(resolve(&["studio".into(),"--open".into()]).error.is_some());assert!(resolve(&["studio".into(),"--project".into(),root.to_string_lossy().into_owned()]).file.is_none());std::fs::remove_file(path).unwrap();std::fs::remove_dir(root).unwrap();}
}
