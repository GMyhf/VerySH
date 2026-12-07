use crate::{Token,Failure,hash};
use std::collections::{BTreeMap,BTreeSet};
#[derive(Clone)]
struct Template {params:Vec<String>,body:Vec<Token>,kind:String}
pub struct Lowered {pub tokens:Vec<Token>,pub definitions:Vec<String>}
fn identifier(name:&str)->bool{let mut chars=name.chars();match chars.next(){Some(c)if c=='_'||c.is_ascii_alphabetic()||!c.is_ascii()=>{},_=>return false}chars.all(|c|c=='_'||c.is_ascii_alphanumeric()||!c.is_ascii())}
fn fail(t:&Token,message:impl Into<String>)->Failure {Failure::from(message.into()).token(t)}
fn token(t:&Token,text:String)->Token {let mut n=t.clone();n.text=text.clone();n.raw=text;n.quoted=false;n.trivia=false;n}
fn close(ts:&[Token],at:usize)->Result<usize,Failure>{
    let open=ts.get(at).ok_or("Expected list")?;
    if open.text!="("{return Err(fail(open,"Expected list"));}
    let mut depth=0;
    for i in at..ts.len(){if ts[i].quoted{continue;}match ts[i].text.as_str(){"("=>depth+=1,")"=>{depth-=1;if depth==0{return Ok(i);}},_=>{}}}
    Err(fail(open,"Unclosed generic list"))
}
fn selector_end(ts:&[Token],i:usize)->Result<usize,Failure>{
    let t=ts.get(i).ok_or("Missing type name")?;
    if t.text=="From"{let end=selector_end(ts,i+1)?;if end>=ts.len(){return Err(fail(t,"Missing selected type"));}Ok(end+1)}else{Ok(i+1)}
}
fn type_end(ts:&[Token],i:usize)->Result<usize,Failure>{
    let t=ts.get(i).ok_or("Missing type")?;
    if t.text=="Type"{let end=selector_end(ts,i+1)?;Ok(close(ts,end)?+1)}else{selector_end(ts,i)}
}
struct Expander {
    forms:BTreeMap<usize,String>,templates:BTreeMap<String,Template>,instances:BTreeMap<String,String>,
    existing:BTreeSet<String>,generated:Vec<Vec<Token>>,depth:usize,
}
impl Expander {
    fn term(&mut self,ts:&[Token],i:&mut usize,env:&BTreeMap<String,Vec<Token>>,callable:bool)->Result<Vec<Token>,Failure>{
        let t=ts.get(*i).ok_or("Missing generic type argument")?.clone();*i+=1;
        if t.text!="Type"{
            if let Some(value)=env.get(&t.text){return Ok(value.iter().map(|n|token(&t,n.text.clone())).collect());}
            if t.text=="From"{let end=selector_end(ts,*i-1)?;let mut out=vec![t];out.extend_from_slice(&ts[*i..end]);*i=end;return Ok(out);}
            if t.quoted||!identifier(&t.text){return Err(fail(&t,"Expected a type argument"));}
            return Ok(vec![t]);
        }
        let base=ts.get(*i).ok_or("Type requires a constructor name")?.clone();*i+=1;
        if base.text=="From"{return Err(fail(&base,"Generic templates are file-local in this version; export concrete wrapper functions instead"));}
        if ts.get(*i).map(|t|t.text.as_str())!=Some("("){return Err(fail(&t,"Type requires a type argument list"));}
        *i+=1;let mut args=Vec::new();
        while ts.get(*i).map(|t|t.text.as_str())!=Some(")"){
            if args.len()>=16{return Err(fail(&t,"Too many generic type arguments"));}
            args.push(self.term(ts,i,env,false)?);
        }*i+=1;
        let template=self.templates.get(&base.text).cloned();
        let arity=if base.text=="List"{1}else if base.text=="Map"{2}else if let Some(ref g)=template{g.params.len()}else{return Err(fail(&base,format!("Unknown generic definition: {}",base.text)));};
        if args.len()!=arity{return Err(fail(&t,format!("Type {} requires {} type arguments, got {}",base.text,arity,args.len())));}
        if base.text=="Map" && (args[0].len()!=1||args[0][0].text!="String"){return Err(fail(&t,"Type Map requires String keys in this version"));}
        if template.as_ref().map(|g|g.kind.as_str())==Some("Def")&&!callable{return Err(fail(&t,"Generic function used as a type"));}
        let key=format!("{}({})",base.text,args.iter().map(|a|a.iter().map(|t|t.text.as_str()).collect::<Vec<_>>().join(" ")).collect::<Vec<_>>().join(";"));
        if let Some(name)=self.instances.get(&key){return Ok(vec![token(&t,name.clone())]);}
        if self.instances.len()>=96||self.depth>=32{return Err(fail(&t,"Generic instantiation limit exceeded (96 instances / 32 levels)"));}
        let name=format!("__vshg_{}_{}",base.text,hash(&key));
        self.instances.insert(key,name.clone());
        if self.existing.contains(&name){return Ok(vec![token(&t,name)]);}
        self.depth+=1;
        let expanded=if base.text=="List"||base.text=="Map"{
            let mut body=vec![token(&t,"Struct".into()),token(&t,name.clone()),token(&t,"(".into())];
            for (j,arg)in args.iter().enumerate(){body.push(token(&t,"Field".into()));body.extend(arg.clone());body.push(token(&t,if base.text=="List"{"__element".into()}else if j==0{"__key".into()}else{"__value".into()}));}
            body.push(token(&t,")".into()));body
        }else{
            let g=template.unwrap();let mut bindings=BTreeMap::new();
            for (p,a)in g.params.iter().zip(args.iter()){bindings.insert(p.clone(),a.clone());}
            let mut body=self.substitute(&g.body,&bindings)?;
            let name_at=if g.kind=="Def"{type_end(&body,1)?}else{1};
            body[name_at]=token(&body[name_at],name.clone());
            self.rewrite(&body,&bindings)?
        };
        self.depth-=1;if expanded.len()+self.generated.iter().map(Vec::len).sum::<usize>()>100000{return Err(fail(&t,"Generic expansion exceeds 100000 tokens"));}self.generated.push(expanded);Ok(vec![token(&t,name)])
    }
    fn substitute(&mut self,ts:&[Token],env:&BTreeMap<String,Vec<Token>>)->Result<Vec<Token>,Failure>{
        let mut starts=BTreeSet::new();let mut params=Vec::new();
        for (i,t)in ts.iter().enumerate(){
            if t.quoted{continue;}let form=self.forms.get(&t.start).map(String::as_str).unwrap_or("");
            if matches!(form,"Var"|"Field"|"New"|"IsA"|"Def"|"Lambda"){starts.insert(i+1);}
            if form=="Def"{let end=type_end(ts,i+1)?;params.push(end+1);}
            if form=="Init"{params.push(i+1);}
            if form=="Lambda"{params.push(type_end(ts,i+1)?);}
        }
        for start in params{
            let end=close(ts,start)?;let mut i=start+1;
            while i<end{
                starts.insert(i);i=type_end(ts,i)?;
                if i>=end{return Err(fail(&ts[start],"Generic definitions require explicit typed parameter/name pairs"));}
                if env.contains_key(&ts[i].text){return Err(fail(&ts[i],"A value parameter cannot shadow a generic type parameter"));}
                i+=1;
            }
        }
        let mut out=Vec::new();let mut i=0;
        while i<ts.len(){
            if starts.contains(&i){out.extend(self.term(ts,&mut i,env,false)?);}
            else{out.push(ts[i].clone());i+=1;}
        }
        Ok(out)
    }
    fn rewrite(&mut self,ts:&[Token],env:&BTreeMap<String,Vec<Token>>)->Result<Vec<Token>,Failure>{
        let mut out=Vec::new();let mut i=0;
        while i<ts.len(){
            let t=&ts[i];
            if !t.quoted&&t.text=="Code"&&ts.get(i+1).map(|t|t.text.as_str())==Some("("){
                let end=close(ts,i+1)?;out.extend_from_slice(&ts[i..=end]);i=end+1;continue;
            }
            if !t.quoted&&t.text=="Type"&&self.forms.get(&t.start).map(String::as_str)==Some("Type"){
                let callable=out.last().map(|n:&Token|matches!(n.text.as_str(),"Call"|"Function")).unwrap_or(false);
                out.extend(self.term(ts,&mut i,env,callable)?);
            }else{out.push(t.clone());i+=1;}
        }Ok(out)
    }
}
pub fn lower(tokens:&[Token],source:&str,nodes:&[crate::Node])->Result<Lowered,Failure>{
    let ts:Vec<Token>=tokens.iter().filter(|t|!t.trivia).cloned().collect();
    let mut forms=BTreeMap::new();fn visit(nodes:&[crate::Node],forms:&mut BTreeMap<usize,String>){for n in nodes{forms.insert(n.start,n.kind.clone());visit(&n.children,forms);}}visit(nodes,&mut forms);
    let mut e=Expander{forms,templates:BTreeMap::new(),instances:BTreeMap::new(),existing:BTreeSet::new(),generated:Vec::new(),depth:0};
    let mut regular=Vec::new();let mut definitions=Vec::new();let mut i=0;let mut nesting=0;
    while i<ts.len(){
        let t=&ts[i];
        if !t.quoted&&t.text=="Code"&&ts.get(i+1).map(|t|t.text.as_str())==Some("("){let last=close(&ts,i+1)?;regular.extend_from_slice(&ts[i..=last]);i=last+1;continue;}
        if !t.quoted&&t.text=="Generic"&&e.forms.get(&t.start).map(String::as_str)==Some("Generic"){
            if nesting!=0{return Err(fail(t,"Generic definitions must be file-level"));}
            let end=close(&ts,i+1)?;let mut params=Vec::new();let mut unique=BTreeSet::new();
            for p in &ts[i+2..end]{
                if p.quoted||!identifier(&p.text)||matches!(p.text.as_str(),"Type"|"Generic"|"From"|"Int"|"Long"|"Bool"|"Char"|"Double"|"String"|"Any"|"List"|"Map")||!unique.insert(p.text.clone()){return Err(fail(p,"Invalid or duplicate generic type parameter"));}
                params.push(p.text.clone());
            }
            if params.is_empty()||params.len()>16{return Err(fail(t,"Generic requires 1 to 16 type parameters"));}
            let last=close(&ts,end+1)?;let body=ts[end+2..last].to_vec();
            let first=body.first().ok_or_else(||fail(t,"Generic body is empty"))?;
            if !matches!(first.text.as_str(),"Struct"|"Class"|"Def"){return Err(fail(first,"Generic body must contain one Struct, Class or explicitly typed Def"));}
            let at=if first.text=="Def"{type_end(&body,1)?}else{1};
            let name=body.get(at).ok_or_else(||fail(first,"Missing generic definition name"))?;
            if !identifier(&name.text)||matches!(name.text.as_str(),"List"|"Map"|"Bool"|"Char"|"Int"|"Long"|"Double"|"String"|"Any"|"Error"|"Func"|"Code"|"Artifact"|"Module"|"PythonObject"|"NativeObject"){return Err(fail(name,"Invalid generic definition name"));}
            // The shared prefix parser has already grouped declarations; one top-level body only.
            let declaration_list=if first.text=="Def"{at+1}else if body.get(2).map(|t|t.text.as_str())==Some("Extends"){type_end(&body,3)?}else{2};
            let final_list=if first.text=="Def"{let p=close(&body,declaration_list)?;close(&body,p+1)?}else{close(&body,declaration_list)?};
            if final_list+1!=body.len(){return Err(fail(first,"Generic body must contain exactly one definition"));}
            if e.templates.insert(name.text.clone(),Template{params,body:body.clone(),kind:first.text.clone()}).is_some(){return Err(fail(name,"Duplicate Generic definition"));}
            definitions.push(source[t.start..ts[last].end].to_owned());i=last+1;continue;
        }
        if !t.quoted{if t.text=="("{nesting+=1;}else if t.text==")"{nesting-=1;}}
        regular.push(t.clone());i+=1;
    }
    for pair in regular.windows(2){if matches!(pair[0].text.as_str(),"Struct"|"Class"){e.existing.insert(pair[1].text.clone());}}
    // Instantiated functions saved in Code/Compile dependency sources are reusable.
    for i in 0..regular.len(){if e.forms.get(&regular[i].start).map(String::as_str)==Some("Def"){if let Ok(j)=type_end(&regular,i+1){if let Some(n)=regular.get(j){e.existing.insert(n.text.clone());}}}}
    let mut result=e.rewrite(&regular,&BTreeMap::new())?;
    for body in e.generated{result.extend(body);}
    Ok(Lowered{tokens:result,definitions})
}

#[cfg(test)]
mod tests {
 fn parsed(s:&str)->serde_json::Value{serde_json::from_str(&crate::parse(s)).unwrap()}
 #[test]fn specialize_functions_and_nested_types(){
  let v=parsed("Prefix Generic ( T ) ( Struct Box ( Field T Item ) ) Generic ( T ) ( Def T Identity ( T X ) ( Return X ) ) Var Type Box ( Type List ( Int ) ) B New Type Box ( Type List ( Int ) ) ( List ( 1 2 ) ) Do Call Type Identity ( String ) ( & \"ok\" )");
  assert_eq!(v["ok"],true);assert!(v.get("generic_error").is_none(),"{v}");
  assert!(v["lowered_tokens"].as_array().unwrap().iter().any(|t|t["text"].as_str().unwrap().starts_with("__vshg_Identity_")));
  assert_eq!(v["generic_definitions"].as_array().unwrap().len(),2);
  assert_eq!(v["nodes"][3]["children"][0]["kind"],"Type");
  assert_eq!(v["nodes"][3]["children"][0]["children"][1]["children"][0]["kind"],"Type");
 }
 #[test]fn type_arguments_and_parameter_nodes_are_not_casts(){
  let v=parsed("Prefix Def Int Size ( Type List ( Int ) Values ) ( Return ListSize Values )");
  assert_eq!(v["ok"],true);assert!(v.get("generic_error").is_none(),"{v}");
  assert_eq!(v["nodes"][1]["children"][2]["children"][0]["kind"],"Type");
  assert_eq!(v["nodes"][1]["children"][2]["children"].as_array().unwrap().len(),2);
 }
 #[test]fn bad_arity_is_located_without_destroying_editable_tree(){
  let v=parsed("Prefix\nVar Type List ( Int String ) Values List ()");
  assert_eq!(v["ok"],true);assert!(v["generic_error"].as_str().unwrap().contains("requires 1 type arguments"));
  assert_eq!(v["generic_diagnostics"][0]["line"],2);
 }
 #[test]fn code_is_quoted_until_compilation(){
  let v=parsed("Prefix Var Code C Code ( Generic ( T ) ( Struct Box ( Field T Value ) ) Var Type Box ( Int ) B New Type Box ( Int ) ( 3 ) )");
  assert_eq!(v["ok"],true);assert!(v.get("generic_error").is_none(),"{v}");
 }
 #[test]fn repeated_instances_are_interned(){
  let v=parsed("Prefix Var Type List ( Int ) A List () Var Type List ( Int ) B List ()");
  let count=v["lowered_tokens"].as_array().unwrap().iter().filter(|t|t["text"]=="Struct").count();assert_eq!(count,1);
 }
 #[test]fn selected_concrete_types_are_one_argument(){
  let v=parsed("Prefix Import M & \"mod\" Generic ( T ) ( Struct Box ( Field T Value ) ) Var Type Box ( From M Point ) B New Type Box ( From M Point ) ( Null )");
  assert_eq!(v["ok"],true);assert!(v.get("generic_error").is_none(),"{v}");
 }
 #[test]fn raw_identifier_slots_do_not_trigger_lowering(){
  let v=parsed("Prefix Document Generic & \"generic docs\" Document Type & \"type docs\" Var Int Generic 3");
  assert_eq!(v["ok"],true);assert!(v.get("generic_error").is_none(),"{v}");
  assert_eq!(v["lowered_tokens"].as_array().unwrap().iter().filter(|t|t["text"]=="Generic").count(),2);
 }
 #[test]fn explicit_limitations_are_errors(){
  for source in ["Prefix Var Type Map ( Int String ) M Map ()","Prefix Generic () ( Struct Box () )","Prefix Generic ( T T ) ( Struct Box () )","Prefix Generic ( T ) ( Struct Int () )","Prefix Var Type List ( 3 ) L List ()"]{
   let v=parsed(source);assert!(v.get("generic_error").is_some(),"{v}");
  }
 }
}
