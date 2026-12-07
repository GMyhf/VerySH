import {invoke} from '@tauri-apps/api/core';
export const desktop='__TAURI_INTERNALS__' in window;
export async function request<T=any>(action:string,args:Record<string,unknown>={}):Promise<T>{
 if(desktop)return invoke<T>('dispatch',{request:{action,...args}});
 if(document.querySelector('meta[name="verysh-static"]'))throw Error('网页编辑版不执行本地命令；请下载本地 IDE，或在评测站提交 VerySH 程序。');
 if(location.protocol==='file:')throw Error('此页面只提供编辑功能；运行请打开本地服务地址。');
 const r=await fetch('/api',{method:'POST',headers:{'Content-Type':'application/json','X-VerySh-Request':'studio'},body:JSON.stringify({action,...args})});
 if(!r.ok)throw Error('运行需要本地服务：启动 verysh-studio --serve，并在它提供的同源地址打开项目。');
 const reply=await r.json();if(!reply.ok)throw Error(reply.error);return reply.value as T;
}
