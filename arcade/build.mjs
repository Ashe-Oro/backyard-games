import fs from 'node:fs/promises';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import {createWriteStream} from 'node:fs';
import {stageSite,stageApp} from './release.mjs';
const here=path.dirname(fileURLToPath(import.meta.url)),dist=path.join(here,'dist'),site=path.join(dist,'site');
const pkg=JSON.parse(await fs.readFile(path.join(here,'package.json')));
await stageSite(site);
console.log('Offline site: '+site);
if(!process.argv.includes('--windows')&&!process.argv.includes('--mac'))process.exit(0);
const {downloadArtifact}=await import('@electron/get');
const {default:extract}=await import('extract-zip');
const {default:yazl}=await import('yazl');
const platform=process.argv.includes('--mac')?'darwin':'win32',arch=platform==='darwin'?process.arch:'x64';
const zip=await downloadArtifact({version:pkg.devDependencies.electron,artifactName:'electron',platform,arch,cacheRoot:path.join(here,'.cache')});
const target=path.join(dist,platform==='win32'?'BackyardCornhole.pc':'mac-smoke');await fs.rm(target,{recursive:true,force:true});await fs.mkdir(target,{recursive:true});await extract(zip,{dir:target});
const app=path.join(target,platform==='darwin'?'Electron.app/Contents/Resources/app':'resources/app');
await stageApp(app);
if(platform==='win32'){
 await fs.rename(path.join(target,'electron.exe'),path.join(target,'BackyardCornhole.exe'));
 try{await fs.rename(path.join(target,'electron_wer.dll'),path.join(target,'BackyardCornhole_wer.dll'));}catch(error){if(error.code!=='ENOENT')throw error;}
 await fs.writeFile(path.join(target,'autorun.cmd'),'CMD=BackyardCornhole.exe\n');
 await fs.writeFile(path.join(target,'Software renderer.bat'),'@echo off\r\ncd /d "%~dp0"\r\nBackyardCornhole.exe --software\r\n');
 await fs.writeFile(path.join(target,'autorun-software.example.cmd'),'CMD=BackyardCornhole.exe --software\n');
 await fs.copyFile(path.join(here,'README.md'),path.join(target,'READ-ME.txt'));await fs.copyFile(path.join(here,'AUDIO.md'),path.join(target,'AUDIO.md'));
 const output=path.join(dist,'BackyardCornhole-Trackball-v'+pkg.version+'-Windows-x64.zip'),archive=new yazl.ZipFile();
 async function add(directory){for(const entry of await fs.readdir(directory,{withFileTypes:true})){const file=path.join(directory,entry.name);if(entry.isDirectory())await add(file);else archive.addFile(file,path.posix.join('BackyardCornhole.pc',path.relative(target,file).split(path.sep).join('/')));}}
 await add(target);const stream=createWriteStream(output);archive.outputStream.pipe(stream);archive.end();await new Promise((resolve,reject)=>{stream.on('close',resolve);stream.on('error',reject);archive.outputStream.on('error',reject);});console.log('Windows ZIP: '+output);
}else console.log('Mac smoke executable: '+path.join(target,'Electron.app/Contents/MacOS/Electron'));
