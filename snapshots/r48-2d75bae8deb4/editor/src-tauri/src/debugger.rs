use serde_json::{json,Value};
use std::{path::{Path,PathBuf},io::{BufRead,BufReader,Seek,SeekFrom},fs::{self,File}};

pub struct DebugSession {pub directory:PathBuf,root:PathBuf,next:u64,offset:u64}
impl DebugSession {
 pub fn new(root:PathBuf)->Result<Self,String>{
  let stamp=std::time::SystemTime::now().duration_since(std::time::UNIX_EPOCH).map_err(|e|e.to_string())?.as_nanos();
  let directory=std::env::temp_dir().join(format!("verysh-debug-{}-{stamp}",std::process::id()));
  fs::create_dir(&directory).map_err(|e|e.to_string())?;
  Ok(Self{directory,root,next:1,offset:0})
 }
 pub fn send(&mut self,mut message:Value)->Result<(),String>{
  let op=message["op"].as_str().unwrap_or("");
  if !["step","continue","pause","stop","inspect","breakpoints"].contains(&op){return Err("Unknown debug command".into());}
  if op=="breakpoints" {let points=message["points"].as_array_mut().ok_or("Missing breakpoints")?;if points.len()>2000{return Err("Too many breakpoints".into());}for point in points{
   let name=point["file"].as_str().ok_or("Missing breakpoint file")?;let path=Path::new(name);let path=if path.is_absolute(){path.to_path_buf()}else{self.root.join(path)};
   point["file"]=json!(path.to_string_lossy().trim_start_matches(r"\\?\").replace('\\',"/"));
  }}
  let temporary=self.directory.join(format!("{}.pending",self.next));let destination=self.directory.join(format!("{}.json",self.next));
  fs::write(&temporary,message.to_string()).map_err(|e|e.to_string())?;fs::rename(temporary,destination).map_err(|e|e.to_string())?;self.next+=1;Ok(())
 }
 pub fn poll(&mut self)->Result<Vec<Value>,String>{
  let path=self.directory.join("events.jsonl");let mut file=match File::open(path){Ok(f)=>f,Err(e)if e.kind()==std::io::ErrorKind::NotFound=>return Ok(vec![]),Err(e)=>return Err(e.to_string())};
  file.seek(SeekFrom::Start(self.offset)).map_err(|e|e.to_string())?;let mut input=BufReader::new(file);let mut events=vec![];
  for _ in 0..100{let mut line=Vec::new();let size=input.read_until(b'\n',&mut line).map_err(|e|e.to_string())?;if size==0||line.last()!=Some(&b'\n'){break;}let event=serde_json::from_slice(&line).map_err(|e|format!("Invalid debug event: {e}"))?;events.push(event);self.offset+=size as u64;}
  Ok(events)
 }
}
impl Drop for DebugSession {fn drop(&mut self){let _=fs::remove_dir_all(&self.directory);}}
