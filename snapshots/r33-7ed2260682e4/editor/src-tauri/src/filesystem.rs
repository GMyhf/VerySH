use serde_json::{Value,json};
use std::{path::{Path,PathBuf,Component},fs,io::Write};

pub fn input_path(name:&str)->PathBuf{#[cfg(windows)]{return PathBuf::from(name.replace('/',"\\"));}#[cfg(not(windows))]{PathBuf::from(name)}}
pub fn user_path(path:&Path)->String{let text=path.to_string_lossy().into_owned();#[cfg(windows)]{if let Some(unc)=text.strip_prefix("\\\\?\\UNC\\"){return format!("\\\\{unc}");}if let Some(local)=text.strip_prefix("\\\\?\\"){return local.into();}}text}

pub fn relative(name:&str)->Result<&Path,String>{let path=Path::new(name);if path.is_absolute()||path.components().any(|c|matches!(c,Component::ParentDir|Component::Prefix(_)|Component::RootDir)){return Err("请输入文件夹内的相对路径".into());}Ok(path)}
pub fn inside(root:&Path,name:&str)->Result<PathBuf,String>{let path=root.join(relative(name)?);let mut existing=path.clone();while !existing.exists(){if !existing.pop(){return Err("无效的文件路径".into());}}if !existing.canonicalize().map_err(|e|e.to_string())?.starts_with(root){return Err("文件路径超出了当前文件夹".into());}Ok(path)}
pub fn list(root:&Path,name:&str)->Result<Value,String>{
 let dir=inside(root,name)?;let mut entries=Vec::new();
 for item in fs::read_dir(&dir).map_err(|e|format!("无法读取目录 {}：{e}",dir.display()))?{
  let item=item.map_err(|e|e.to_string())?;let path=item.path();let ty=item.file_type().map_err(|e|e.to_string())?;
  let linked=ty.is_symlink();let allowed=!linked||path.canonicalize().map(|p|p.starts_with(root)).unwrap_or(false);
  let directory=if linked&&allowed{path.is_dir()}else{ty.is_dir()};let size=item.metadata().map(|m|m.len()).unwrap_or(0);
  entries.push(json!({"name":item.file_name().to_string_lossy(),"path":path.strip_prefix(root).unwrap().to_string_lossy().replace('\\',"/"),"kind":if directory{"directory"}else{"file"},"size":size,"linked":linked,"accessible":allowed}));
 }
 entries.sort_by(|a,b|{let ad=a["kind"]=="directory";let bd=b["kind"]=="directory";bd.cmp(&ad).then_with(||a["name"].as_str().unwrap_or("").to_lowercase().cmp(&b["name"].as_str().unwrap_or("").to_lowercase()))});
 Ok(json!(entries))
}
pub fn read(root:&Path,name:&str)->Result<Value,String>{
 let path=inside(root,name)?;let meta=fs::metadata(&path).map_err(|e|format!("无法打开 {name}：{e}"))?;if !meta.is_file(){return Err("请选择文件".into());}
 let size=meta.len();let version=format!("{}:{}",size,meta.modified().ok().and_then(|t|t.duration_since(std::time::UNIX_EPOCH).ok()).map(|d|d.as_nanos()).unwrap_or(0));
 if size>8*1024*1024{return Ok(json!({"kind":"binary","size":size,"version":version,"reason":"文件超过 8 MiB，未加载内容"}));}
 let bytes=fs::read(&path).map_err(|e|e.to_string())?;let ext=path.extension().and_then(|s|s.to_str()).unwrap_or("").to_lowercase();
 let image=match ext.as_str(){"png"=>Some("image/png"),"jpg"|"jpeg"=>Some("image/jpeg"),"gif"=>Some("image/gif"),"webp"=>Some("image/webp"),"bmp"=>Some("image/bmp"),_=>None};
 if let Some(mime)=image{return Ok(json!({"kind":"image","mime":mime,"bytes":bytes,"size":size,"version":version}));}
 let mut encoding="UTF-8";let mut text=None;
 if bytes.starts_with(&[0xff,0xfe])||bytes.starts_with(&[0xfe,0xff]){
  let little=bytes[0]==0xff;encoding=if little{"UTF-16LE"}else{"UTF-16BE"};if bytes.len()%2==0{let units:Vec<u16>=bytes[2..].chunks_exact(2).map(|b|if little{u16::from_le_bytes([b[0],b[1]])}else{u16::from_be_bytes([b[0],b[1]])}).collect();text=String::from_utf16(&units).ok();}
 }else{
  let data=bytes.strip_prefix(&[0xef,0xbb,0xbf]).unwrap_or(&bytes);if data.len()!=bytes.len(){encoding="UTF-8 BOM";}
  if !data.contains(&0)&&!data.iter().take(8192).any(|b|*b<9||(*b>13&&*b<32)){text=std::str::from_utf8(data).ok().map(str::to_owned);}
  if text.is_none()&&!data.contains(&0)&&!data.iter().take(8192).any(|b|*b<9||(*b>13&&*b<32)){
   // WebView's standard TextDecoder handles legacy GB18030. Directory scans
   // never decode content, and an undecodable file cannot abort the project.
   return Ok(json!({"kind":"text","encoding":"GB18030","bytes":bytes,"size":size,"version":version}));
  }
 }
 if let Some(source)=text{Ok(json!({"kind":"text","source":source,"encoding":encoding,"size":size,"version":version}))}else{Ok(json!({"kind":"binary","size":size,"version":version,"reason":"二进制文件，不作为文本编辑"}))}
}
pub fn create_file(root:&Path,name:&str,source:&str)->Result<Value,String>{
 if name.trim().is_empty(){return Err("请输入文件名".into());}let path=inside(root,name)?;
 if path.exists(){return Err(format!("同名文件或文件夹已存在：{name}。请修改名称，或在资源管理器中打开它。"));}
 if let Some(parent)=path.parent(){fs::create_dir_all(parent).map_err(|e|e.to_string())?;}
 let mut file=fs::OpenOptions::new().write(true).create_new(true).open(&path).map_err(|e|format!("无法新建 {name}：{e}"))?;file.write_all(source.as_bytes()).map_err(|e|e.to_string())?;Ok(json!(true))
}
pub fn entry_path(root:&Path,name:&str)->Result<PathBuf,String>{
 let rel=relative(name)?;if name.trim().is_empty()||rel.components().any(|c|!matches!(c,Component::Normal(_))){return Err("请选择项目内的文件或子文件夹，不能操作项目根目录".into());}
 let path=root.join(rel);let parent=path.parent().ok_or("无效的文件路径")?.canonicalize().map_err(|e|e.to_string())?;
 if !parent.starts_with(root){return Err("文件路径超出了当前文件夹".into());}fs::symlink_metadata(&path).map_err(|e|format!("文件已不存在或无法访问：{name}：{e}"))?;Ok(path)
}
pub fn version(path:&Path)->Result<String,String>{let meta=fs::metadata(path).map_err(|e|e.to_string())?;Ok(format!("{}:{}",meta.len(),meta.modified().ok().and_then(|t|t.duration_since(std::time::UNIX_EPOCH).ok()).map(|d|d.as_nanos()).unwrap_or(0)))}
pub fn sources(root:&Path)->Result<Value,String>{
 fn walk(root:&Path,dir:&Path,out:&mut Vec<Value>)->Result<(),String>{for entry in fs::read_dir(dir).map_err(|e|e.to_string())?{let entry=entry.map_err(|e|e.to_string())?;let ty=entry.file_type().map_err(|e|e.to_string())?;if ty.is_symlink(){continue;}let path=entry.path();if ty.is_dir(){if entry.file_name()==".git"{continue;}walk(root,&path,out)?;}else if path.extension().and_then(|s|s.to_str()).map(|s|s.eq_ignore_ascii_case("verysh")).unwrap_or(false){let name=path.strip_prefix(root).unwrap().to_string_lossy().replace('\\',"/");out.push(json!({"path":name,"document":read(root,&name)?}));}}Ok(())}
 let mut result=Vec::new();walk(root,root,&mut result)?;Ok(json!(result))
}
fn within(path:&str,base:&str)->bool{path==base||path.starts_with(&(base.to_owned()+"/"))}
fn next_path(path:&str,from:&str,to:&str)->String{if within(path,from){format!("{to}{}",&path[from.len()..])}else{path.to_owned()}}
pub fn transfer(root:&Path,from:&str,to:&str,copy:bool,edits:&[Value])->Result<Value,String>{
 let source=entry_path(root,from)?;let target=inside(root,to)?;if to.is_empty()||relative(to)?.components().any(|c|!matches!(c,Component::Normal(_))){return Err("请输入有效的目标相对路径".into());}
 if from==to{return if copy{Err("复制目标与源相同".into())}else{Ok(json!({"path":to,"edits":[]}))};}
 if within(to,from){return Err("不能将文件夹放入自身或子文件夹".into());}let same_entry=cfg!(windows)&&!copy&&matches!((source.canonicalize(),target.canonicalize()),(Ok(a),Ok(b)) if a==b)&&!fs::symlink_metadata(&source).map(|m|m.file_type().is_symlink()).unwrap_or(true);if fs::symlink_metadata(&target).is_ok()&&!same_entry{return Err("目标已存在，请修改名称；不会覆盖现有资源".into());}if !target.parent().map(Path::is_dir).unwrap_or(false){return Err("目标文件夹不存在".into());}
 if source.is_dir()&&target.parent().unwrap().canonicalize().map_err(|e|e.to_string())?.starts_with(source.canonicalize().map_err(|e|e.to_string())?){return Err("目标目录通过链接指向源文件夹，不能复制或移动到自身内部".into());}
 // Validate every source version before changing the tree. Backups live only in
 // memory for this transaction; no historical copies are retained on disk.
 let mut patches=Vec::new();for edit in edits{let name=edit["path"].as_str().ok_or("无效的引用更新")?;if copy&&!within(name,from){return Err("复制只能更新新副本".into());}let old=entry_path(root,name)?;if version(&old)?!=edit["version"].as_str().unwrap_or(""){return Err(format!("文件已被其他程序修改，请刷新后重试：{name}"));}let next=next_path(name,from,to);if edit["nextPath"].as_str()!=Some(next.as_str()){return Err("引用更新路径不匹配".into());}let dest=inside(root,&next)?;let text=edit["source"].as_str().ok_or("引用更新必须为文本")?;patches.push((dest,fs::read(old).map_err(|e|e.to_string())?,text.as_bytes().to_vec()));}
 fn check_copy(path:&Path)->Result<(),String>{let meta=fs::symlink_metadata(path).map_err(|e|e.to_string())?;if meta.file_type().is_symlink(){return Err(format!("请单独处理符号链接，未复制任何资源：{}",path.display()));}if meta.is_dir(){for entry in fs::read_dir(path).map_err(|e|e.to_string())?{check_copy(&entry.map_err(|e|e.to_string())?.path())?;}}Ok(())}
 fn duplicate(from:&Path,to:&Path,created:&mut bool)->Result<(),String>{let meta=fs::metadata(from).map_err(|e|e.to_string())?;if meta.is_dir(){fs::create_dir(to).map_err(|e|e.to_string())?;*created=true;for entry in fs::read_dir(from).map_err(|e|e.to_string())?{let entry=entry.map_err(|e|e.to_string())?;duplicate(&entry.path(),&to.join(entry.file_name()),created)?;}}else{let mut source=fs::File::open(from).map_err(|e|e.to_string())?;let mut dest=fs::OpenOptions::new().write(true).create_new(true).open(to).map_err(|e|e.to_string())?;*created=true;std::io::copy(&mut source,&mut dest).map_err(|e|e.to_string())?;#[cfg(unix)]fs::set_permissions(to,meta.permissions()).map_err(|e|e.to_string())?;}Ok(())}
 if copy{check_copy(&source)?;}let mut created=false;let moved=if copy{duplicate(&source,&target,&mut created)}else{fs::rename(&source,&target).map_err(|e|e.to_string())};if let Err(error)=moved{if copy&&created&&target.exists(){let _=if target.is_dir(){fs::remove_dir_all(&target)}else{fs::remove_file(&target)};}return Err(error);}
 let written=(||->Result<(),String>{for (path,_,bytes) in &patches{fs::write(path,bytes).map_err(|e|format!("无法更新引用 {}：{e}",path.display()))?;}Ok(())})();
 if let Err(error)=written{let mut recovery=Vec::new();if copy{if let Err(e)=if target.is_dir(){fs::remove_dir_all(&target)}else{fs::remove_file(&target)}{recovery.push(e.to_string());}}else{for (path,bytes,_)in &patches{if let Err(e)=fs::write(path,bytes){recovery.push(e.to_string());}}if source.exists(){recovery.push("源路径已被占用，未覆盖；移动后的数据仍在目标位置".into());}else if let Err(e)=fs::rename(&target,&source){recovery.push(e.to_string());}}return Err(format!("{error}{}",if recovery.is_empty(){"；操作已回滚".into()}else{format!("；回滚需要处理：{}",recovery.join("；"))}));}
 Ok(json!({"path":to,"edits":edits.iter().map(|e|json!({"path":e["nextPath"],"source":e["source"]})).collect::<Vec<_>>()}))
}
pub fn rename_entry(root:&Path,name:&str,new_name:&str)->Result<Value,String>{
 let part=relative(new_name)?;if new_name.trim().is_empty()||part.components().count()!=1||!matches!(part.components().next(),Some(Component::Normal(_)))||new_name.contains(['/', '\\'])||new_name.chars().any(|c|c<' '||"<>:\"|?*".contains(c))||new_name.ends_with(['.',' ']){return Err("请输入有效的新名称（不包含目录）".into());}
 let source=entry_path(root,name)?;let target=source.parent().unwrap().join(new_name);
 if source==target{return Ok(json!({"path":name}));}
 let case_only=cfg!(windows)&&source.to_string_lossy().eq_ignore_ascii_case(&target.to_string_lossy());
 if fs::symlink_metadata(&target).is_ok()&&!case_only{return Err("同名文件或文件夹已存在，请修改名称".into());}
 fs::rename(&source,&target).map_err(|e|format!("无法重命名 {name}：{e}"))?;
 Ok(json!({"path":target.strip_prefix(root).unwrap().to_string_lossy().replace('\\',"/")}))
}
pub fn trash_entry(root:&Path,name:&str)->Result<Value,String>{
 let path=entry_path(root,name)?;
 // Use the native recycle bin. A failed trash operation never falls back to
 // permanently removing the source directory or following its child links.
 trash::delete(&path).map_err(|e|format!("无法移到回收站：{e}"))?;
 Ok(json!({"path":name,"trashed":true}))
}
pub fn next_project(parent:&Path,base:&str)->String{let mut name=base.to_owned();let mut n=2;while parent.join(&name).exists(){name=format!("{base}{n}");n+=1;}name}
pub fn save_project(root:&Path,files:&serde_json::Map<String,Value>,overwrite:bool,fresh:bool)->Result<Value,String>{
 if !root.is_absolute(){return Err("请选择项目保存位置".into());}if files.is_empty(){return Err("项目中没有可保存的文件".into());}
 if root.exists()&&!root.is_dir(){return Err("保存位置是一个文件，请选择文件夹".into());}
 if fresh&&root.exists(){return Err(format!("项目文件夹已存在：{}。请修改项目名称，或打开已有文件夹。",root.display()));}
 let mut conflicts=Vec::new();
 for (name,source) in files{relative(name)?;if name.is_empty()||!source.is_string(){return Err("无效的项目文件".into());}let path=root.join(name);if path.exists(){if !path.is_file(){return Err(format!("同名文件夹阻止了保存：{name}"));}if fs::read(&path).map_err(|e|e.to_string())?!=source.as_str().unwrap().as_bytes(){conflicts.push(name.clone());}}}
 if !overwrite&&!conflicts.is_empty(){return Ok(json!({"status":"conflict","paths":conflicts}));}
 if fresh{fs::create_dir(root).map_err(|e|format!("无法创建项目文件夹：{e}"))?;}else{fs::create_dir_all(root).map_err(|e|e.to_string())?;}
 let canonical=root.canonicalize().map_err(|e|e.to_string())?;
 // Preflight all destinations before writing any file, including symlink bounds.
 for name in files.keys(){inside(&canonical,name)?;}
 for (name,source) in files{let path=inside(&canonical,name)?;if let Some(parent)=path.parent(){fs::create_dir_all(parent).map_err(|e|e.to_string())?;}let bytes=source.as_str().unwrap().as_bytes();if fs::read(&path).ok().as_deref()==Some(bytes){continue;}let mut file=fs::OpenOptions::new().write(true).create(true).truncate(true).open(&path).map_err(|e|format!("无法保存 {name}：{e}"))?;file.write_all(bytes).map_err(|e|e.to_string())?;}
 Ok(json!({"status":"saved","root":user_path(&canonical)}))
}

#[cfg(test)] mod tests{
 use super::*;
 struct Fixture(PathBuf);impl Fixture{fn new()->Self{let root=std::env::temp_dir().join(format!("verysh-files-{}-{}",std::process::id(),std::time::SystemTime::now().duration_since(std::time::UNIX_EPOCH).unwrap().as_nanos()));fs::create_dir(&root).unwrap();Self(root.canonicalize().unwrap())}}impl Drop for Fixture{fn drop(&mut self){let _=fs::remove_dir_all(&self.0);}}
 #[test] fn transfer_preserves_binary_empty_directories_and_updates_checked_sources(){let f=Fixture::new();create_file(&f.0,"pkg/module.verysh","Prefix\n").unwrap();fs::create_dir(f.0.join("pkg/empty")).unwrap();fs::write(f.0.join("pkg/data.bin"),[0,255,128]).unwrap();create_file(&f.0,"main.verysh","Prefix\nImport P & \"pkg\"\n").unwrap();fs::create_dir(f.0.join("src")).unwrap();let edits=vec![json!({"path":"main.verysh","nextPath":"main.verysh","version":version(&f.0.join("main.verysh")).unwrap(),"source":"Prefix\nImport P & \"src/pkg\"\n"})];assert!(transfer(&f.0,"pkg","pkg/inside",false,&[]).is_err());assert!(transfer(&f.0,"pkg","src/pkg",false,&edits).is_ok());assert!(!f.0.join("pkg").exists());assert!(fs::read_to_string(f.0.join("main.verysh")).unwrap().contains("src/pkg"));assert!(transfer(&f.0,"src/pkg","copy",true,&[]).is_ok());assert_eq!(fs::read(f.0.join("copy/data.bin")).unwrap(),[0,255,128]);assert!(f.0.join("copy/empty").is_dir());assert!(transfer(&f.0,"copy","src/pkg",false,&[]).is_err());assert!(transfer(&f.0,"copy","elsewhere",false,&[json!({"path":"main.verysh","nextPath":"main.verysh","version":"outdated","source":"bad"})]).is_err());assert!(f.0.join("copy").is_dir());assert!(!f.0.join("elsewhere").exists());}
 #[test] fn rename_preserves_content_and_rejects_collisions_and_root_operations(){let f=Fixture::new();create_file(&f.0,"文件夹/main.verysh","Prefix\n# 中文😀").unwrap();create_file(&f.0,"existing.txt","keep").unwrap();assert!(rename_entry(&f.0,"文件夹/main.verysh","../../outside").is_err());assert_eq!(rename_entry(&f.0,"文件夹","新名称").unwrap()["path"],"新名称");assert_eq!(fs::read_to_string(f.0.join("新名称/main.verysh")).unwrap(),"Prefix\n# 中文😀");assert!(rename_entry(&f.0,"新名称","existing.txt").is_err());assert_eq!(fs::read_to_string(f.0.join("existing.txt")).unwrap(),"keep");assert!(rename_entry(&f.0,".","other").is_err());assert!(trash_entry(&f.0,"").is_err());assert!(trash_entry(&f.0,".").is_err());assert!(trash_entry(&f.0,"../outside").is_err());assert!(f.0.join("新名称/main.verysh").is_file());}
 #[test] fn directory_is_real_and_does_not_decode_files(){let f=Fixture::new();fs::create_dir(f.0.join("空文件夹")).unwrap();fs::write(f.0.join("legacy.verysh"),b"Prefix\n# \xd6\xd0\xce\xc4").unwrap();fs::write(f.0.join("data.json"),b"{}").unwrap();fs::write(f.0.join("image.png"),[137,80,78,71,0,255]).unwrap();fs::write(f.0.join("binary.dll"),[0,255,0,128]).unwrap();let entries=list(&f.0,"").unwrap();assert_eq!(entries.as_array().unwrap().len(),5);assert_eq!(entries[0]["name"],"空文件夹");assert_eq!(read(&f.0,"legacy.verysh").unwrap()["encoding"],"GB18030");assert_eq!(read(&f.0,"binary.dll").unwrap()["kind"],"binary");assert_eq!(read(&f.0,"image.png").unwrap()["kind"],"image");let mut utf16=vec![255,254];for unit in "中文😀".encode_utf16(){utf16.extend_from_slice(&unit.to_le_bytes());}fs::write(f.0.join("utf16.txt"),utf16).unwrap();assert_eq!(read(&f.0,"utf16.txt").unwrap()["source"],"中文😀");assert!(inside(&f.0,"../outside").is_err());}
 #[test] fn project_creation_and_save_have_distinct_conflict_rules(){let f=Fixture::new();let path=f.0.join("MyVerySh");let files=json!({"main.verysh":"Prefix\n","settings.json":"{}"});assert_eq!(save_project(&path,files.as_object().unwrap(),false,true).unwrap()["status"],"saved");assert_eq!(next_project(&f.0,"MyVerySh"),"MyVerySh2");assert!(save_project(&path,files.as_object().unwrap(),false,true).is_err());assert_eq!(save_project(&path,files.as_object().unwrap(),false,false).unwrap()["status"],"saved");fs::write(path.join("asset.bin"),[0,255]).unwrap();let changed=json!({"main.verysh":"Prefix\nVar Int X 1\n"});assert_eq!(save_project(&path,changed.as_object().unwrap(),false,false).unwrap()["status"],"conflict");assert_eq!(fs::read_to_string(path.join("main.verysh")).unwrap(),"Prefix\n");assert_eq!(save_project(&path,changed.as_object().unwrap(),true,false).unwrap()["status"],"saved");assert_eq!(fs::read(path.join("asset.bin")).unwrap(),[0,255]);assert!(create_file(&path,"main.verysh","erase").is_err());assert!(create_file(&path,"子目录/note.txt","说明").is_ok());}
}
