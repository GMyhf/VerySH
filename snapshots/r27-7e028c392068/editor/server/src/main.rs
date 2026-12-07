// Reuse Studio's backend; this binary does not need a desktop WebView.
#[path="../../src-tauri/src/engine.rs"] mod engine;
#[path="../../src-tauri/src/folders.rs"] mod folders;
fn main(){let args=std::env::args().collect::<Vec<_>>();if let Err(error)=engine::serve(std::sync::Arc::new(engine::Engine::new()),&args){eprintln!("{error}");std::process::exit(1);}}
