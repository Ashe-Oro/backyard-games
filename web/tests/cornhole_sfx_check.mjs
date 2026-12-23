import assert from 'node:assert/strict';
import {createEffects} from '../cornhole/sfx.mjs';

const effects=createEffects(),voices=[],gain={};
effects.unlock();effects.play('throw'); // no AudioContext
let context;
globalThis.AudioContext=class {
 constructor(){context=this;}
 state='suspended'; currentTime=0; sampleRate=48000;
 async resume(){this.state='running';}
 createGain(){return {gain,connect(){}};}
 createBuffer(channels,length){
  assert.equal(channels,1);
  const samples=new Float32Array(length);
  return {samples,getChannelData:()=>samples};
 }
 createBufferSource(){return {connect(){},start(){voices.push(this.buffer.samples);}};}
};
effects.unlock();
assert.equal(gain.value,.6);
for(const name of ['throw','grass','board','hit','hole','score']){
 const count=voices.length;
 effects.play(name);effects.play(name);
 assert.equal(voices.length,count+1,name);
 const data=voices.at(-1),peak=Math.max(...data.map(Math.abs));
 assert(peak>.04&&peak<1,name);
 console.log(name,data.length,'samples, peak',peak.toFixed(3));
}
assert.equal(new Set(voices.map(v=>v.length)).size,6);
context.currentTime=.1;effects.play('hit');
assert.equal(voices.at(-1),voices[3]);
effects.setVolume(0);assert.equal(gain.value,0);
context.currentTime=.4;effects.play('score');assert.equal(voices.length,7);
effects.setVolume(2);assert.equal(gain.value,1);
context.createBufferSource=()=>{throw Error('device removed');};
effects.play('score');
