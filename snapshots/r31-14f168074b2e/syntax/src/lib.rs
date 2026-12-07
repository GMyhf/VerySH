use serde::Serialize;
use std::ffi::{CStr,CString};
use std::os::raw::c_char;
#[derive(Serialize,Clone)]
pub struct Token {pub text:String,pub raw:String,pub start:usize,pub end:usize,pub line:usize,pub quoted:bool,pub trivia:bool}
#[derive(Serialize)]
pub struct Node {pub id:String,pub kind:String,pub text:String,pub start:usize,pub end:usize,pub children:Vec<Node>}
pub fn tokens(source:&str)->Result<Vec<Token>,String>{
    let chars:Vec<(usize,char)>=source.char_indices().collect();let mut i=0;let mut line=1;let mut result=Vec::new();let mut block=false;
    while i<chars.len(){let(start,c)=chars[i];if c.is_whitespace()||(start==0&&c=='\u{feff}'){if c=='\n'{line+=1;}i+=1;continue;}
        let first_line=line;let quoted=c=='"';let mut trivia=false;let mut text=String::new();
        if source[start..].starts_with("##"){block=!block;trivia=true;text.push_str("##");i+=2;}
        else if block||c=='#'{trivia=true;while i<chars.len()&&chars[i].1!='\n'&&!source[chars[i].0..].starts_with("##"){text.push(chars[i].1);i+=1;}}
        else if quoted {i+=1;let mut closed=false;while i<chars.len(){let c=chars[i].1;i+=1;if c=='"'{closed=true;break;}if c=='\n'{return Err(format!("{}: String cannot cross lines",first_line));}if c=='$'{if i==chars.len(){break;}let escaped=chars[i].1;i+=1;text.push(match escaped{'n'=>'\n','t'=>'\t','a'=>'\x07','b'=>'\x08',x=>x});}else{text.push(c);}}if !closed{return Err(format!("{}: Unclosed quoted string",first_line));}}
        else if "(),[]".contains(c){text.push(c);i+=1;}
        else {while i<chars.len()&&!chars[i].1.is_whitespace()&&!"(),[]\"#".contains(chars[i].1){text.push(chars[i].1);i+=1;}}
        let end=if i<chars.len(){chars[i].0}else{source.len()};result.push(Token{text,raw:source[start..end].into(),start,end,line:first_line,quoted,trivia});
    }
    if block{return Err("Unclosed ## comment".into());}Ok(result)
}
fn hash(s:&str)->String {let mut n=14695981039346656037u64;for b in s.bytes(){n^=b as u64;n=n.wrapping_mul(1099511628211);}format!("{n:016x}")}
fn tree(ts:&[Token],cursor:&mut usize,close:Option<&str>,source:&str,depth:usize)->Result<Vec<Node>,String>{
    if depth>256{return Err("Syntax nesting exceeds 256".into());}let mut out=Vec::new();while *cursor<ts.len(){let t=&ts[*cursor];*cursor+=1;if !t.quoted&&!t.trivia&&Some(t.text.as_str())==close{return Ok(out);}if !t.quoted&&!t.trivia&&(t.text==")"||t.text=="]"){return Err(format!("{}: Unexpected closing delimiter",t.line));}
        let mut children=Vec::new();let mut end=t.end;let kind=if t.trivia{"comment"}else if t.quoted{"string"}else if t.text=="("||t.text=="["{let closing=if t.text=="("{")"}else{"]"};children=tree(ts,cursor,Some(closing),source,depth+1)?;end=ts[*cursor-1].end;if t.text=="("{"list"}else{"indices"}}else if t.text.parse::<f64>().is_ok(){"number"}else{"symbol"};
        out.push(Node{id:hash(&format!("{}:{}",kind,&source[t.start..end])),kind:kind.into(),text:source[t.start..end].into(),start:t.start,end,children});
    }if close.is_some(){Err("Unexpected end of list".into())}else{Ok(out)}
}
fn grouped(nodes:Vec<Node>,source:&str,depth:usize)->Result<Vec<Node>,String>{
    fn take(it:&mut std::iter::Peekable<std::vec::IntoIter<Node>>)->Result<Node,String>{it.next().ok_or_else(||"Unexpected end of prefix expression".into())}
    fn operand(it:&mut std::iter::Peekable<std::vec::IntoIter<Node>>,source:&str,depth:usize)->Result<Node,String>{if depth>256{return Err("Prefix nesting exceeds 256".into());}let mut n=take(it)?;
        if n.kind=="list"||n.kind=="indices" {n.children=grouped(n.children,source,depth+1)?;return Ok(n);}if n.kind!="symbol"{return Ok(n);}
        let head=n.text.clone();let mut children=Vec::new();
        macro_rules! raw {()=>{children.push(take(it)?);}}
        macro_rules! arg {()=>{{let v=operand(it,source,depth+1)?;if v.kind=="list"{return Err("A bare list cannot be used as a value; use List ( ... )".into());}children.push(v);}}}
        macro_rules! list {()=>{{let mut l=take(it)?;if l.kind!="list"{return Err(format!("Expected list after {}",head));}l.children=grouped(l.children,source,depth+1)?;children.push(l);}}}
        macro_rules! names {()=>{{let mut l=take(it)?;if l.kind!="list"{return Err(format!("Expected parameter/capture list after {}",head));}l.kind="parameters".into();children.push(l);}}}
        macro_rules! ty {()=>{{if it.peek().map(|x|x.text.as_str())==Some("From"){arg!();}else{raw!();}}}}
        match head.as_str(){
            "Def"=>{ty!();if it.peek().map(|x|x.kind.as_str())!=Some("list"){raw!();}names!();list!();},
            "Init"=>{names!();list!();},"Lambda"=>{ty!();names!();names!();list!();},
            "Class"|"Struct"=>{raw!();if it.peek().map(|x|x.text.as_str())==Some("Extends"){raw!();ty!();}list!();},
            "Public"|"Private"|"Protected"|"Override"=>{arg!();},"Field"=>{ty!();raw!();},
            "Var"=>{ty!();if it.peek().map(|x|x.text.as_str())==Some("@"){raw!();raw!();arg!();}else{raw!();arg!();}},
            "For"=>{raw!();raw!();raw!();arg!();raw!();arg!();if it.peek().map(|x|x.text.as_str())==Some("Step"){raw!();arg!();}list!();},
            "Try"=>{list!();raw!();raw!();raw!();list!();},"ForEach"=>{names!();arg!();list!();},
            "If"=>{arg!();list!();list!();},"While"=>{arg!();list!();},"Scope"|"Code"=>{list!();},
            "Import"=>{raw!();arg!();},"Export"=>{names!();},"Library"=>{arg!();},"Document"=>{raw!();arg!();},
            "Assign"=>{arg!();arg!();},"Do"|"Return"|"Throw"=>{arg!();},
            "Call"=>{if it.peek().map(|x|x.text.as_str())==Some("Value"){raw!();arg!();}else if it.peek().map(|x|x.text.as_str()).map(|x|matches!(x,"From"|"Member")).unwrap_or(false){arg!();}else{raw!();}list!();},
            "From"=>{if it.peek().map(|x|x.text.as_str())==Some("From"){arg!();}else{raw!();}raw!();},"Member"=>{raw!();arg!();},
            "New"=>{ty!();list!();},"IsA"=>{ty!();arg!();},"Function"=>{if it.peek().map(|x|x.text.as_str())==Some("From"){arg!();}else{raw!();}},
            "Native"=>{raw!();list!();},"Compile"=>{if it.peek().map(|x|x.text.as_str()).map(|x|matches!(x,"True"|"False")).unwrap_or(false){raw!();}else{raw!();arg!();list!();}},
            "Output"=>{arg!();},"Target"|"Entry"=>{raw!();},"Capture"=>{list!();},
            "List"|"Map"=>{list!();},"Pair"=>{arg!();arg!();},"ParseCode"=>{arg!();arg!();},
            "&"=>{if it.peek().map(|x|x.kind.as_str())==Some("string"){raw!();}else{arg!();arg!();}},
            "+"|"-"|"*"|"/"|"%"|"|"|"^"|">"|">="|"<"|"<="|"=="|"!="|"&&"|"||"|"ListGet"|"ListPush"|"MapGet"|"MapHas"|"MapRemove"=>{arg!();arg!();},
            "ListSet"|"MapSet"=>{arg!();arg!();arg!();},
            "@"|"$"|"!"|"IsNull"|"Int"|"Long"|"Bool"|"Char"|"Double"|"String"|"Any"|"Error"|"ListPop"|"ListSize"|"MapSize"|"LoadArtifact"=>{arg!();},
            _=>{}
        }
        if children.is_empty(){if it.peek().map(|x|x.kind.as_str())==Some("indices"){let index=operand(it,source,depth+1)?;let start=n.start;let end=index.end;return Ok(Node{id:hash(&source[start..end]),kind:"Index".into(),text:source[start..end].into(),start,end,children:vec![n,index]});}return Ok(n);}
        n.end=children.last().unwrap().end;n.kind=head;n.text=source[n.start..n.end].into();n.id=hash(&format!("{}:{}",n.kind,n.text));n.children=children;Ok(n)
    }
    let mut it=nodes.into_iter().filter(|n|n.kind!="comment").collect::<Vec<_>>().into_iter().peekable();let mut result=Vec::new();while it.peek().is_some(){result.push(operand(&mut it,source,depth+1)?);}Ok(result)
}
pub fn parse(source:&str)->String{match tokens(source){Err(e)=>serde_json::json!({"ok":false,"error":e,"source":source}).to_string(),Ok(ts)=>{let mut cursor=0;match tree(&ts,&mut cursor,None,source,0).and_then(|nodes|grouped(nodes,source,0)){Ok(mut nodes)=>{fn ids(nodes:&mut [Node],seen:&mut std::collections::HashMap<String,usize>){for node in nodes{let count=seen.entry(node.id.clone()).or_default();if *count>0{node.id=format!("{}-{}",node.id,*count);}*count+=1;ids(&mut node.children,seen);}}ids(&mut nodes,&mut std::collections::HashMap::new());serde_json::json!({"ok":true,"source":source,"nodes":nodes,"tokens":ts}).to_string()},Err(e)=>serde_json::json!({"ok":false,"error":e,"source":source,"tokens":ts}).to_string()}}}}
#[no_mangle]
pub unsafe extern "C" fn vsh_syntax_parse(source:*const c_char)->*mut c_char {if source.is_null(){return std::ptr::null_mut();}let result=match CStr::from_ptr(source).to_str(){Ok(text)=>parse(text),Err(_)=>serde_json::json!({"ok":false,"error":"Source must be UTF-8"}).to_string()};CString::new(result).unwrap().into_raw()}
#[no_mangle]
pub unsafe extern "C" fn vsh_syntax_free(data:*mut c_char){if !data.is_null(){drop(CString::from_raw(data));}}
pub fn parse_source(source:&str)->String{parse(source)}

#[cfg(target_arch="wasm32")]
static mut RESULT_LENGTH:usize=0;
#[cfg(target_arch="wasm32")]
#[no_mangle]
pub extern "C" fn vsh_alloc(size:usize)->*mut u8{Box::into_raw(vec![0u8;size].into_boxed_slice()) as *mut u8}
#[cfg(target_arch="wasm32")]
#[no_mangle]
pub unsafe extern "C" fn vsh_free(p:*mut u8,size:usize){drop(Box::from_raw(std::ptr::slice_from_raw_parts_mut(p,size)));}
#[cfg(target_arch="wasm32")]
#[no_mangle]
pub unsafe extern "C" fn vsh_parse(p:*const u8,size:usize)->*mut u8{let result=parse(&String::from_utf8_lossy(std::slice::from_raw_parts(p,size)));let bytes=result.into_bytes().into_boxed_slice();RESULT_LENGTH=bytes.len();Box::into_raw(bytes) as *mut u8}
#[cfg(target_arch="wasm32")]
#[no_mangle]
pub unsafe extern "C" fn vsh_result_length()->usize{RESULT_LENGTH}

pub const NODE_DEFINITIONS:&str=include_str!("../nodes.json");

pub const BINARY_OPERATORS:&str=include_str!("../operators.json");
