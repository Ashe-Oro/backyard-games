// The cabinet release is a complete offline app. Never splice in a second
// controller or rebuild its physics from the independently deployed web game.
import fs from 'node:fs/promises';
import path from 'node:path';
import {fileURLToPath,pathToFileURL} from 'node:url';
const root=path.dirname(fileURLToPath(import.meta.url));
const pkg=JSON.parse(await fs.readFile(path.join(root,'package.json')));
const source=path.join(root,'cabinet-snapshots',pkg.version,'resources-app');
const site=path.join(source,'dist/site');
const effects=path.join(root,'../web/cornhole/sfx.mjs');
const metadata=JSON.parse(await fs.readFile(path.join(source,'package.json')));
if(metadata.version!==pkg.version||metadata.name!==pkg.name||metadata.main!==pkg.main)
 throw Error('Cabinet package metadata does not match the selected release');

export async function verifySite(output){
 for(const file of await fs.readdir(site,{recursive:true,withFileTypes:true})){
  if(!file.isFile())continue;
  const original=path.join(file.parentPath,file.name),relative=path.relative(site,original);
  if(!(await fs.readFile(original)).equals(await fs.readFile(path.join(output,relative))))
   throw Error('Cabinet release mismatch: '+relative);
 }
 if(!(await fs.readFile(effects)).equals(await fs.readFile(path.join(output,'cornhole/sfx.mjs'))))
  throw Error('Cabinet gameplay effects mismatch');
 // Independently guard against a stale *source*, including a renamed distance model.
 const {Trackball}=await import(pathToFileURL(path.join(output,'arcade/trackball.mjs')));
 for(const interval of [10,20,40]){
  const m=new Trackball();m.tick(500);
  let shot;
  for(let i=0;i<10;i++)shot=m.feed(0,-40,510+i*interval);
  if(shot?.kind!=='throw'||shot.power!==40000/interval/6048)
   throw Error('Cabinet speed calibration mismatch at '+interval+' ms');
 }
}

export async function stageSite(output){
 await fs.rm(output,{recursive:true,force:true});
 await fs.cp(site,output,{recursive:true});
 await fs.copyFile(effects,path.join(output,'cornhole/sfx.mjs'));
 await verifySite(output);
}

export async function stageApp(app){
 // Use the matching Electron bridge as well as the verified gameplay assets.
 await fs.cp(source,app,{recursive:true,filter:file=>file!==path.join(source,'dist')});
 await stageSite(path.join(app,'dist/site'));
}
