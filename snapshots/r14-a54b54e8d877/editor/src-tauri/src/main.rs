#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]
mod engine;
use serde_json::Value;
use std::sync::Arc;
#[tauri::command]
async fn dispatch(request:Value,state:tauri::State<'_,Arc<engine::Engine>>,app:tauri::AppHandle)->Result<Value,String>{let ready=request["action"]=="ready";let engine=state.inner().clone();let result=tauri::async_runtime::spawn_blocking(move||engine.dispatch(request)).await.map_err(|e|e.to_string())?;if ready&&std::env::var("VERYSH_SMOKE_EXIT").as_deref()==Ok("1"){app.exit(0);}result}
fn main(){let engine=Arc::new(engine::Engine::new());let args:Vec<String>=std::env::args().collect();if args.iter().any(|a|a=="--serve"){if let Err(e)=engine::serve(engine,&args){eprintln!("{e}");std::process::exit(1);}return;}
 let cleanup=engine.clone();let app=tauri::Builder::default().manage(engine).invoke_handler(tauri::generate_handler![dispatch]).build(tauri::generate_context!()).expect("VerySh Studio failed");app.run(move|_,event|{if matches!(event,tauri::RunEvent::ExitRequested{..}){cleanup.shutdown();}});}
