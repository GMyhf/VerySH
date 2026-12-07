mod generics;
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
// 语法错误保留触发节点，供 CLI、文本编辑器和积木共用同一定位。
#[derive(Debug)]
struct Failure { message:String, at:Option<(usize,usize,String,String)> }
impl From<String> for Failure { fn from(message:String)->Self { Self{message,at:None} } }
impl From<&str> for Failure { fn from(message:&str)->Self { message.to_string().into() } }
impl Failure {
    fn at(mut self,node:&Node)->Self { if self.at.is_none(){self.at=Some((node.start,node.end,node.id.clone(),node.kind.clone()));}self }
    fn token(self,t:&Token)->Self { self.at(&Node{id:hash(&format!("symbol:{}",t.raw)),kind:"symbol".into(),text:t.raw.clone(),start:t.start,end:t.end,children:vec![]}) }
}
#[derive(Clone,Copy,PartialEq)]
enum Context { Normal, Options, Pairs, Captures, Types }
fn tree(ts:&[Token],cursor:&mut usize,close:Option<&str>,source:&str,depth:usize)->Result<Vec<Node>,Failure>{
    if depth>256{return Err("Syntax nesting exceeds 256".into());}let mut out=Vec::new();while *cursor<ts.len(){let t=&ts[*cursor];*cursor+=1;if !t.quoted&&!t.trivia&&Some(t.text.as_str())==close{return Ok(out);}if !t.quoted&&!t.trivia&&(t.text==")"||t.text=="]"){return Err(Failure::from("Unexpected closing delimiter").token(t));}
        let mut children=Vec::new();let mut end=t.end;let kind=if t.trivia{"comment"}else if t.quoted{"string"}else if t.text=="("||t.text=="["{let closing=if t.text=="("{")"}else{"]"};children=tree(ts,cursor,Some(closing),source,depth+1).map_err(|e|e.token(t))?;end=ts[*cursor-1].end;if t.text=="("{"list"}else{"indices"}}else if t.text.parse::<f64>().is_ok(){"number"}else{"symbol"};
        out.push(Node{id:hash(&format!("{}:{}",kind,&source[t.start..end])),kind:kind.into(),text:source[t.start..end].into(),start:t.start,end,children});
    }if close.is_some(){Err("Unexpected end of list".into())}else{Ok(out)}
}
fn grouped(nodes:Vec<Node>,source:&str,depth:usize)->Result<Vec<Node>,Failure>{ grouped_context(nodes,source,depth,Context::Normal) }
fn grouped_context(nodes:Vec<Node>,source:&str,depth:usize,context:Context)->Result<Vec<Node>,Failure>{
    fn take(it:&mut std::iter::Peekable<std::vec::IntoIter<Node>>)->Result<Node,Failure>{it.next().ok_or_else(||Failure::from("Unexpected end of prefix expression"))}
    fn operand(it:&mut std::iter::Peekable<std::vec::IntoIter<Node>>,source:&str,depth:usize,context:Context)->Result<Node,Failure>{
        let origin=it.peek().map(|node|(node.start,node.end,node.id.clone(),node.kind.clone()));
        operand_inner(it,source,depth,context).map_err(|mut error|{if error.at.is_none(){error.at=origin;}error})
    }
    fn operand_inner(it:&mut std::iter::Peekable<std::vec::IntoIter<Node>>,source:&str,depth:usize,context:Context)->Result<Node,Failure>{if depth>256{return Err("Prefix nesting exceeds 256".into());}let mut n=take(it)?;
        if n.kind=="list"||n.kind=="indices" {n.children=grouped(n.children,source,depth+1)?;return Ok(n);}if n.kind!="symbol"{return Ok(n);}
        let head=n.text.clone();if context==Context::Types&&!matches!(head.as_str(),"Type"|"From"){return Ok(n);}let mut children=Vec::new();
        macro_rules! raw {()=>{children.push(take(it)?);}}
        macro_rules! arg {()=>{{let v=operand(it,source,depth+1,Context::Normal)?;if v.kind=="list"{return Err("A bare list cannot be used as a value; use List ( ... )".into());}children.push(v);}}}
        macro_rules! list {()=>{{let mut l=take(it)?;if l.kind!="list"{return Err(format!("Expected list after {}",head).into());}l.children=grouped(l.children,source,depth+1)?;children.push(l);}}}
        macro_rules! contextual_list {($ctx:expr)=>{{let mut l=take(it)?;if l.kind!="list"{return Err(format!("Expected list after {}",head).into());}l.children=grouped_context(l.children,source,depth+1,$ctx)?;children.push(l);}}}
        macro_rules! names {()=>{{let mut l=take(it)?;if l.kind!="list"{return Err(format!("Expected parameter/capture list after {}",head).into());}l.kind="parameters".into();children.push(l);}}}
        macro_rules! ty {()=>{{if it.peek().map(|x|x.text.as_str()).map(|x|matches!(x,"From"|"Type")).unwrap_or(false){arg!();}else{raw!();}}}}
        macro_rules! params {()=>{{let mut l=take(it)?;if l.kind!="list"{return Err("Expected typed parameter list".into());}l.kind="parameters".into();l.children=grouped_context(l.children,source,depth+1,Context::Types)?;children.push(l);}}}
        match head.as_str(){
            "Generic"=>{names!();list!();},"Type"=>{raw!();contextual_list!(Context::Types);},
            "Def"=>{ty!();if it.peek().map(|x|x.kind.as_str())!=Some("list"){raw!();}params!();list!();},
            "Init"=>{params!();list!();},"Lambda"=>{ty!();params!();names!();list!();},
            "Class"|"Struct"=>{raw!();if it.peek().map(|x|x.text.as_str())==Some("Extends"){raw!();ty!();}list!();},
            "Public"|"Private"|"Protected"|"Override"=>{arg!();},"Field"=>{ty!();raw!();},
            "Var"=>{ty!();if it.peek().map(|x|x.text.as_str())==Some("@"){raw!();raw!();arg!();}else{raw!();arg!();}},
            "For"=>{raw!();raw!();raw!();arg!();raw!();arg!();if it.peek().map(|x|x.text.as_str())==Some("Step"){raw!();arg!();}list!();},
            "Try"=>{list!();raw!();raw!();raw!();list!();},"ForEach"=>{names!();arg!();list!();},
            "If"=>{arg!();list!();list!();},"While"=>{arg!();list!();},"Scope"|"Code"=>{list!();},
            "Import"=>{raw!();arg!();},"Export"=>{names!();},"Library"=>{arg!();},"Document"=>{raw!();arg!();},
            "Assign"=>{arg!();arg!();},"Do"|"Return"|"Throw"=>{arg!();},
            "Call"=>{if it.peek().map(|x|x.text.as_str())==Some("Value"){raw!();arg!();}else if it.peek().map(|x|x.text.as_str()).map(|x|matches!(x,"From"|"Member"|"Type")).unwrap_or(false){arg!();}else{raw!();}list!();},
            "From"=>{if it.peek().map(|x|x.text.as_str())==Some("From"){arg!();}else{raw!();}raw!();},"Member"=>{raw!();arg!();},
            "New"=>{ty!();list!();},"IsA"=>{ty!();arg!();},"Function"=>{if it.peek().map(|x|x.text.as_str()).map(|x|matches!(x,"From"|"Type")).unwrap_or(false){arg!();}else{raw!();}},
            "Native"=>{raw!();list!();},"Compile"=>{if it.peek().map(|x|x.text.as_str()).map(|x|matches!(x,"True"|"False")).unwrap_or(false){raw!();}else{raw!();arg!();contextual_list!(Context::Options);}},
            "Output" if context==Context::Options=>{arg!();},
            "Target"|"Entry" if context==Context::Options=>{raw!();},
            "Capture" if context==Context::Options=>{contextual_list!(Context::Captures);},
            "List"=>{list!();},"Map"=>{contextual_list!(Context::Pairs);},
            "Pair" if context==Context::Pairs=>{arg!();arg!();},
            "Pair" if context==Context::Captures=>{raw!();arg!();},"ParseCode"=>{arg!();arg!();},
            "&"=>{if it.peek().map(|x|x.kind.as_str())==Some("string"){raw!();}else{arg!();arg!();}},
            "+"|"-"|"*"|"/"|"%"|"|"|"^"|">"|">="|"<"|"<="|"=="|"!="|"&&"|"||"|"ListGet"|"ListPush"|"MapGet"|"MapHas"|"MapRemove"=>{arg!();arg!();},
            "ListSet"|"MapSet"=>{arg!();arg!();arg!();},
            "@"|"$"|"!"|"IsNull"|"Int"|"Long"|"Bool"|"Char"|"Double"|"String"|"Any"|"Error"|"ListPop"|"ListSize"|"MapSize"|"LoadArtifact"=>{arg!();},
            _=>{if context==Context::Options{return Err(format!("Unknown Compile option: {}. Expected Output, Target, Entry or Capture",head).into());}if context==Context::Pairs||context==Context::Captures{return Err(format!("Expected Pair, got {}",head).into());}}
        }
        if children.is_empty(){if it.peek().map(|x|x.kind.as_str())==Some("indices"){let index=operand(it,source,depth+1,Context::Normal)?;let start=n.start;let end=index.end;return Ok(Node{id:hash(&source[start..end]),kind:"Index".into(),text:source[start..end].into(),start,end,children:vec![n,index]});}return Ok(n);}
        n.end=children.last().unwrap().end;n.kind=head;n.text=source[n.start..n.end].into();n.id=hash(&format!("{}:{}",n.kind,n.text));n.children=children;Ok(n)
    }
    let mut it=nodes.into_iter().filter(|n|n.kind!="comment").collect::<Vec<_>>().into_iter().peekable();let mut result=Vec::new();while it.peek().is_some(){result.push(operand(&mut it,source,depth+1,context)?);}Ok(result)
}
fn failed(source:&str,error:Failure,ts:Option<&[Token]>)->String {
    let (start,end,node_id,kind)=error.at.unwrap_or_else(||{
        let line=error.message.split(':').next().and_then(|x|x.parse::<usize>().ok()).unwrap_or(1);
        let start=source.split_inclusive('\n').take(line.saturating_sub(1)).map(str::len).sum::<usize>().min(source.len());
        (start,start,hash(&format!("error:{}",start)),"source".into())
    });
    let line=source[..start].bytes().filter(|b|*b==b'\n').count()+1;
    let column=source[..start].rsplit('\n').next().unwrap_or("").chars().count()+1;
    let message=error.message;
    let display=format!("{}:{}: {} [node {} {} bytes={}..{}]",line,column,message,kind,node_id,start,end);
    let mut result=serde_json::json!({"ok":false,"error":display,"source":source,"diagnostics":[{"message":message,"line":line,"column":column,"start":start,"end":end,"node_id":node_id,"kind":kind}]});
    if let Some(tokens)=ts {result["tokens"]=serde_json::to_value(tokens).unwrap();}
    result.to_string()
}
pub fn parse(source:&str)->String {
    let ts=match tokens(source){Ok(tokens)=>tokens,Err(error)=>return failed(source,error.into(),None)};
    let mut cursor=0;
    match tree(&ts,&mut cursor,None,source,0).and_then(|nodes|grouped(nodes,source,0)) {
        Ok(mut nodes)=>{
            fn ids(nodes:&mut [Node],seen:&mut std::collections::HashMap<String,usize>){for node in nodes{let count=seen.entry(node.id.clone()).or_default();if *count>0{node.id=format!("{}-{}",node.id,*count);}*count+=1;ids(&mut node.children,seen);}}
            ids(&mut nodes,&mut std::collections::HashMap::new());
            let mut result=serde_json::json!({"ok":true,"source":source,"nodes":nodes,"tokens":ts,"diagnostics":[]});
            if ts.iter().any(|t|!t.quoted&&!t.trivia&&matches!(t.text.as_str(),"Generic"|"Type")){
                match generics::lower(&ts,source,&nodes){
                    Ok(lower)=>{result["lowered_tokens"]=serde_json::to_value(lower.tokens).unwrap();result["generic_definitions"]=serde_json::to_value(lower.definitions).unwrap();},
                    Err(error)=>{let failure:serde_json::Value=serde_json::from_str(&failed(source,error,None)).unwrap();result["generic_error"]=failure["error"].clone();result["generic_diagnostics"]=failure["diagnostics"].clone();}
                }
            }result.to_string()
        },
        Err(error)=>failed(source,error,Some(&ts))
    }
}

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

#[cfg(test)]
mod context_tests {
    use super::*;
    fn parsed(source:&str)->serde_json::Value {
        let value:serde_json::Value=serde_json::from_str(&parse(source)).unwrap();
        assert_eq!(value["ok"],true,"{}",value);value
    }
    #[test]
    fn compile_words_are_plain_values_outside_options() {
        for name in ["Target","Output","Entry","Capture","Pair"] {
            let source=format!("Prefix\nVar Int {0} 3\nIf == 3 {0} ( Nop ) ()\nDo Call F ( {0} )\n",name);
            let value=parsed(&source);
            assert_eq!(value["nodes"][2]["children"][0]["children"][1]["kind"],"symbol");
            assert_eq!(value["nodes"][2]["children"][0]["children"][1]["text"],name);
        }
    }
    #[test]
    fn compile_options_and_capture_pairs_keep_their_structure() {
        let value=parsed("Prefix\nDo Compile DLL Code ( Def Int Main () ( Return 1 ) Export ( Main ) ) ( Output & \"out.dll\" Target X64 Entry Main Capture ( Pair Target Target Pair Output Output ) )");
        let options=&value["nodes"][1]["children"][0]["children"][2]["children"];
        assert_eq!(options.as_array().unwrap().len(),4);
        assert_eq!(options[0]["kind"],"Output");assert_eq!(options[1]["kind"],"Target");
        assert_eq!(options[2]["kind"],"Entry");assert_eq!(options[3]["kind"],"Capture");
        let pair=&options[3]["children"][0]["children"][0];
        assert_eq!(pair["kind"],"Pair");assert_eq!(pair["children"][0]["text"],"Target");
        assert_eq!(pair["children"][1]["kind"],"symbol");
    }
    #[test]
    fn map_pairs_and_nested_values_are_contextual() {
        let value=parsed("Prefix\nVar Map Data Map ( Pair Target Entry Pair & \"nested\" Map ( Pair Capture Output ) )\nDo Call Pair ( Target Entry )");
        let pairs=&value["nodes"][1]["children"][2]["children"][0]["children"];
        assert_eq!(pairs.as_array().unwrap().len(),2);assert_eq!(pairs[0]["kind"],"Pair");
        assert_eq!(pairs[0]["children"][0]["kind"],"symbol");
        assert_eq!(pairs[1]["children"][1]["kind"],"Map");
    }
    #[test]
    fn incomplete_expression_points_to_the_operator_node() {
        let source="Prefix\nDo + 1";let value:serde_json::Value=serde_json::from_str(&parse(source)).unwrap();
        assert_eq!(value["ok"],false);let d=&value["diagnostics"][0];
        assert_eq!(d["line"],2);assert_eq!(d["column"],4);
        assert_eq!(d["start"],10);assert_eq!(d["end"],11);
        assert!(!d["node_id"].as_str().unwrap().is_empty());
        assert!(value["error"].as_str().unwrap().starts_with("2:4:"));
    }
    #[test]
    fn invalid_options_and_missing_values_have_exact_positions() {
        for (source,line,column) in [
            ("Prefix\nDo Compile DLL Code () (\n  Output\n)",3,3),
            ("Prefix\nDo Compile DLL Code () (\n  Unknown 1\n)",3,3),
            ("Prefix\nDo Map (\n  Target 1\n)",3,3),
            ("Prefix\nDo List (\n  1\n",2,9),
        ] {
            let value:serde_json::Value=serde_json::from_str(&parse(source)).unwrap();
            assert_eq!(value["ok"],false,"{}",value);
            assert_eq!(value["diagnostics"][0]["line"],line,"{}",value);
            assert_eq!(value["diagnostics"][0]["column"],column,"{}",value);
        }
    }
    #[test]
    fn unicode_columns_are_characters_and_ranges_are_utf8_bytes() {
        let source="Prefix\nVar Int 中文 1 Do + 1";
        let value:serde_json::Value=serde_json::from_str(&parse(source)).unwrap();
        let d=&value["diagnostics"][0];assert_eq!(d["column"],17);
        let start=d["start"].as_u64().unwrap() as usize;let end=d["end"].as_u64().unwrap() as usize;
        assert_eq!(&source[start..end],"+");
    }
}
