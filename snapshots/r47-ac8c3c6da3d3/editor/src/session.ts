export interface StudioSession {
 version:1;
 root:string;
 files:[string,string][];
 saved:[string,string][];
 active:string;
 openFiles:string[];
}
export const sessionKey='verysh-workspace-session';
const entries=(value:unknown):value is [string,string][]=>Array.isArray(value)&&value.every(p=>Array.isArray(p)&&p.length===2&&p.every(x=>typeof x==='string'));
export function readSession(storage:Pick<Storage,'getItem'>):StudioSession|undefined {
 try{const value=JSON.parse(storage.getItem(sessionKey)??'null');if(value?.version===1&&typeof value.root==='string'&&typeof value.active==='string'&&entries(value.files)&&entries(value.saved)&&Array.isArray(value.openFiles)&&value.openFiles.every((x:unknown)=>typeof x==='string'))return value;}catch{}
}
// Reapply only unsaved edits. A concurrent disk edit becomes a detached draft
// so Save/Run cannot overwrite the external change without a destination choice.
export function restoreSession(session:StudioSession,disk:[string,string][]) {
 const files=new Map(disk),baseline=new Map(session.saved);const conflicts:string[]=[];
 for(const [name,source]of session.files){if(source===baseline.get(name))continue;
  if(files.get(name)!==baseline.get(name)&&files.get(name)!==source)conflicts.push(name);
  files.set(name,source);
 }
 return {files:[...files] as [string,string][],saved:disk,root:conflicts.length?'':session.root,conflicts};
}
