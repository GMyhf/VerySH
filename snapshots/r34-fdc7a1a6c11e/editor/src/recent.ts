export interface RecentProject{path:string;name:string;openedAt:number}
const key='verysh-recent-projects';
const identity=(p:string)=>{p=p.replaceAll('\\','/').replace(/\/$/,'');return /^[a-z]:/i.test(p)?p.toLowerCase():p;};
export function recentProjects(storage:Pick<Storage,'getItem'>):RecentProject[]{try{const list=JSON.parse(storage.getItem(key)??'[]');return Array.isArray(list)?list.filter(v=>typeof v.path==='string'&&typeof v.name==='string'&&typeof v.openedAt==='number').slice(0,12):[];}catch{return [];}}
export function rememberProject(storage:Pick<Storage,'getItem'|'setItem'>,path:string){const item={path,name:path.replaceAll('\\','/').split('/').filter(Boolean).at(-1)??path,openedAt:Date.now()};storage.setItem(key,JSON.stringify([item,...recentProjects(storage).filter(p=>identity(p.path)!==identity(path))].slice(0,12)));}
export function forgetProject(storage:Pick<Storage,'getItem'|'setItem'>,path?:string){storage.setItem(key,JSON.stringify(path?recentProjects(storage).filter(p=>identity(p.path)!==identity(path)):[]));}
