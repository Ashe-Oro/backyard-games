import {test} from 'node:test';
import assert from 'node:assert/strict';
import {Trackball} from '../trackball.mjs';
import {stageApp,verifySite} from '../release.mjs';
import {mkdtemp,rm,writeFile,readFile} from 'node:fs/promises';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import {pathToFileURL} from 'node:url';

test('Linux and desktop packagers stage the same 1.0.8 speed model and reject stale files',async t=>{
 for(const builder of ['build.mjs','build-linux.mjs']){
  const source=await readFile(new URL('../'+builder,import.meta.url),'utf8');
  assert.match(source,/await stageApp\(app\)/,builder+' must use the verified app');
 }
 const app=await mkdtemp(join(tmpdir(),'cornhole-release-'));
 t.after(()=>rm(app,{recursive:true,force:true}));
 await stageApp(app);
 assert.equal(JSON.parse(await readFile(join(app,'package.json'))).version,'1.0.8');
 const site=join(app,'dist/site'),file=join(site,'arcade/trackball.mjs');
 const staged=await import(pathToFileURL(file));
 for(const Model of [Trackball,staged.Trackball])for(const [interval,pct] of [[10,'66.1'],[20,'33.1'],[40,'16.5']]){
  const m=new Model();m.tick(500);
  let shot;
  for(let i=0;i<10;i++)shot=m.feed(0,-40,510+i*interval);
  assert.equal(shot.kind,'throw');
  assert.equal((shot.power*100).toFixed(1),pct);
 }
 await writeFile(file,'export const FULL_POWER_COUNTS=400;');
 await assert.rejects(verifySite(site),/release mismatch: .*trackball/);
});
