#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]
mod association;
mod engine;
mod folders;
use tauri::Manager;
use serde_json::Value;
use std::sync::Arc;
#[tauri::command]
async fn dispatch(request:Value,state:tauri::State<'_,Arc<engine::Engine>>,app:tauri::AppHandle)->Result<Value,String>{if request["action"]=="pickFolder"{let title=request["title"].as_str().unwrap_or("选择项目目录").to_string();let initial=request["initial"].as_str().unwrap_or("").to_string();let owner={#[cfg(windows)]{app.get_webview_window("main").and_then(|w|w.hwnd().ok()).map(|h|h.0 as isize).unwrap_or(0)}#[cfg(not(windows))]{0}};return tauri::async_runtime::spawn_blocking(move||folders::pick(title,initial,owner).map(|path|serde_json::json!(path))).await.map_err(|e|e.to_string())?;}if matches!(request["action"].as_str(),Some("fileAssociationStatus"|"fileAssociationSet")){let action=request["action"].as_str().unwrap().to_string();let owner={#[cfg(windows)]{app.get_webview_window("main").and_then(|w|w.hwnd().ok()).map(|h|h.0 as isize).unwrap_or(0)}#[cfg(not(windows))]{0}};return tauri::async_runtime::spawn_blocking(move||association::dispatch(&action,owner)).await.map_err(|e|e.to_string())?;}let ready=request["action"]=="ready";let engine=state.inner().clone();let result=tauri::async_runtime::spawn_blocking(move||engine.dispatch(request)).await.map_err(|e|e.to_string())?;if ready&&std::env::var("VERYSH_SMOKE_EXIT").as_deref()==Ok("1"){app.exit(0);}result}
fn main(){let engine=Arc::new(engine::Engine::new());let args:Vec<String>=std::env::args().collect();if args.iter().any(|a|a=="--serve"){if let Err(e)=engine::serve(engine,&args){eprintln!("{e}");std::process::exit(1);}return;}
 let cleanup=engine.clone();let app=tauri::Builder::default().manage(engine).invoke_handler(tauri::generate_handler![dispatch]).build(tauri::generate_context!()).expect("VerySh Studio failed");app.run(move|_,event|{if matches!(event,tauri::RunEvent::ExitRequested{..}){cleanup.shutdown();}});}
