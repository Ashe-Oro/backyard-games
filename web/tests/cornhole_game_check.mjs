// Offline integration check. Run the actual page module and Three.js r170 with
// only DOM, audio and drawing boundaries stubbed. Browser delivery is tested in
// cornhole_reach_check.cjs with the same shot sequence.
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {test} from 'node:test';
import * as controls from '../cornhole/controls.mjs';
import {createCoach} from '../cornhole/coach.mjs';
import reach from './support/cornhole-reach.cjs';

const read=path=>readFileSync(new URL(path,import.meta.url),'utf8');
const source=read('../cornhole/index.html').split('<script type="module">')[1].split('</script>')[0].replace(/^import .*$/gm,'');
const vendor=read('../../arcade/cabinet-snapshots/1.0.3/resources-app/dist/site/vendor/three.module.min.js');
const three=await import('data:text/javascript;base64,'+Buffer.from(vendor).toString('base64'));
let width=320,height=568;
const noop=()=>{};
class Element extends EventTarget {
 constructor(){super();this.style={setProperty:noop};this.classList={add:noop,remove:noop,toggle:noop};}
 get clientWidth(){return width;}
 get clientHeight(){return height;}
 getBoundingClientRect(){return {left:0,top:0,width,height,bottom:height};}
 getContext(){return {fillRect:noop};}
 hasPointerCapture(){return false;}
 setAttribute(k,v){this[k]=v;}
 closest(){return null;}
 prepend(){} focus(){}
}
const nodes={},el=id=>nodes[id]??=new Element();
const document=Object.assign(new Element(),{getElementById:el,documentElement:new Element(),createElement:()=>new Element(),querySelectorAll:()=>[]});
const window=new EventTarget(),sounds=[],saved=new Map();
const host={...controls,createCoach,document,window,location:{search:''},localStorage:{getItem:k=>saved.get(k),setItem:(k,v)=>saved.set(k,v)},
 THREE:{...three,WebGLRenderer:class {shadowMap={};setPixelRatio(){} setSize(){} }},
 createEffects:()=>({play:name=>sounds.push(name),volume:.6,unlock:noop}),createBackyard:noop,createWindStreaks:()=>({}),
 matchMedia:()=>new EventTarget(),requestAnimationFrame:noop,addEventListener:window.addEventListener.bind(window),
 powerArrowLength:p=>p*145,paintPowerArrow:noop,setTimeout:noop,clearTimeout:noop};
const api=Function(...Object.keys(host),source+';return {M,bags,camera,scene,stepMatch,afterThrow,scoreInning,renderHud,career,careerResult,clearBags};')(...Object.values(host));
const {M,bags,camera,scene,stepMatch}=api,game=window.__game;
function ready(){
 for(let i=0;i<180&&M.phase!=='aim';i++)stepMatch(.05);
 assert.equal(M.phase,'aim');
}
function start(opts={}){
 game.startMatch({vs:'2p',practice:true,first:0,...opts});ready();
}
function origin(){
 const p=game._bagScreen();return {x:Math.floor(p.x),y:Math.floor(p.y),stance:M.position[0]};
}
function pointer(type,x,y,pointerId=1){
 el('game').dispatchEvent(Object.assign(new Event('pointer'+type),{button:0,pointerId,clientX:x,clientY:y}));
}
function drag(x,y,dx,dy){
 pointer('down',x,y);pointer('move',x+dx,y+dy);pointer('up',x+dx,y+dy);
}
function select(arc,side,keep){
 if(!keep)el('reset-bags').onclick();
 M.arc=M.heights[0]=arc;M.side[0]=side;
}
function finish(){
 const b=M.active,power=M.lastPower;
 assert(b);ready();
 return {power,arc:b.arc,side:b.side,state:b.state,x:b.p.x,z:b.p.z};
}
for(const size of reach.sizes)test(size.join('x')+' on-screen pointer reach',async()=>{
 [width,height]=size;window.dispatchEvent(new Event('resize'));camera.updateMatrixWorld();start();
 const pose=camera.matrixWorld.toArray();
 await reach.verifyReach(size.join('x'),height,{origin,drag,select,finish});
 assert.deepEqual(camera.matrixWorld.toArray(),pose);
});
test('return zone, lost focus, rotation and pointer interruption spend no bag',()=>{
 start({practice:false});
 const {x,y}=origin();
 for(const event of [0,1,4,8,12,'blur','resize','cancel','lostpointercapture']){
  pointer('down',x,y);pointer('move',x-4,y+50);
  assert(M.aim>0&&M.power>0);
  if(typeof event==='number')pointer('move',x,y+event);
  else if(event==='cancel')pointer('cancel',x,y+50);
  else if(event==='lostpointercapture')el('game').dispatchEvent(Object.assign(new Event(event),{pointerId:1}));
  else window.dispatchEvent(new Event(event));
  pointer('up',x,y+(typeof event==='number'?event:50));
  assert.deepEqual([M.phase,M.k,bags.length,M.power,M.aim],['aim',0,0,0,0]);
 }
 drag(x,y,0,13);
 assert(M.power>0&&M.power<.03);assert.equal(bags.length,1);
});
test('a quick pull after cancellation can first cross the threshold on release',()=>{
 [width,height]=[320,568];window.dispatchEvent(new Event('resize'));start();
 const {x,y}=origin();
 for(const [dx,dy] of [[0,0],[0,12],[0,-30],[40,13]]){
  pointer('down',x,y);pointer('up',x+dx,y+dy);
  assert.equal(M.active,null);assert.equal(M.power,0);
 }
 pointer('down',x,y,2);pointer('move',x+4,y+46,2);assert(M.power>0);
 pointer('cancel',x+4,y+46,2);
 assert.equal(M.active,null);assert.equal(M.power,0);
 for(const [id,earlyMove] of [[3,0],[4,4]]){
  pointer('down',x,y,id);
  if(earlyMove)pointer('move',x,y+earlyMove,id);
  pointer('up',x,y+13,id);
  assert.equal(M.phase,'flying');
  assert.equal(M.power,controls.powerFromPull(13,height-1-y));
  ready();
 }
 assert.equal(M.practiceStats.throws,2);
});
test('round changes include both teams and mixed contacts, then cancel once',()=>{
 for(const [team,moves,title,delta,points,match] of [
  [1,['in','board'],'KNOCKED IN!','RED +2 · BLUE +1',[3,2],[1,0]],
  [0,['in','board'],'KNOCKED IN!','RED +3 · BLUE 0',[4,1],[3,0]],
  [0,['in','grass'],'KNOCKED IN + OFF!','RED +3 · BLUE -1',[4,0],[4,0]],
  [1,['grass','board'],'KNOCKED OFF!','RED -1 · BLUE +1',[0,2],[0,2]]
 ]){
  start({practice:false,first:team});
  game._place(0,.15,-.4);game._place(1,-.15,-.4);
  assert.equal(el('round-points').textContent,'RED 1 · BLUE 1');
  game.throwWith(.5);
  bags[0].state=moves[0];bags[1].state=moves[1];M.active.state='board';
  api.afterThrow();for(let i=0;i<19;i++)stepMatch(.05);
  assert(el('msg').innerHTML.includes(title));assert(el('msg').innerHTML.includes(delta));
  assert.equal(el('round-points').textContent,`RED ${points[0]} · BLUE ${points[1]}`);
  api.scoreInning();assert.deepEqual(M.scores,match);
 }
 start({practice:false,first:1});
 game._place(0,.2,-.4);game._place(1,-.2,-.4);api.scoreInning();
 assert.deepEqual(M.scores,[0,0]);assert.equal(M.first,1);
});
test('long Practice frees invisible meshes, banks made points and keeps stats across clear',()=>{
 start();const base=scene.children.length;game._place(0,.22,-.4);M.side[0]='slick';
 for(let i=1;i<=1500;i++){
  game.throwWith(i%2?.01:.6);ready();
  if([48,200,1500].includes(i)){
   assert.equal(bags.length,1);assert.equal(scene.children.length,base+1);assert.equal(M.before,null);
   assert.equal(game.lie().pts[0],1+3*i/2);
  }
 }
 el('reset-bags').onclick();assert.equal(scene.children.length,base);assert.equal(game.lie().pts[0],0);
 assert.deepEqual(M.practiceStats,{throws:1500,in:750,on:0});
});
test('circuit scouting, loss suggestion, championship, cancel and confirm reset',()=>{
 const tips=new Set();
 for(let i=0;i<8;i++){
  api.career.fight=i;game.careerIntro();
  const html=el('panel').innerHTML;
  assert(html.includes(controls.windTier(i>>1).join('–')+' MPH WIND'));
  if(!i)assert(html.includes('NORMAL · SLICK'));
  tips.add(html.match(/MPH WIND<br>(.*?)<\/div>/)[1]);
 }
 assert.equal(tips.size,8);
 start({career:true,vs:'cpu',practice:false});game.throwWith(.01);
 for(let i=0;i<100&&M.active;i++)stepMatch(.05);
 api.careerResult(1);assert.match(el('panel').innerHTML,/Pull a little farther/);
 api.careerResult(0);assert.doesNotMatch(el('panel').innerHTML,/unlocked/);
 const key='backyard-cornhole-career-v1';
 el('next-fight').onclick();el('restart').onclick();el('back').onclick();
 assert.equal(JSON.parse(saved.get(key)).fight,8);assert.equal(game.career.fight,8);
 el('restart').onclick();el('confirm-reset').onclick();assert.equal(JSON.parse(saved.get(key)).fight,0);
});
test('a physical knock-in changes Red by two, Blue by one and awards Red two after cancellation',()=>{
 start({practice:false});game._setWind(0,0);
 M.heights=[1,0];M.side=['sticky','slick'];sounds.length=0;
 game.throwWith(.56);ready();
 assert.equal(el('round-points').textContent,'RED 1 · BLUE 0');
 game.throwWith(.39);ready();
 assert.match(el('msg').innerHTML,/KNOCKED IN!.*RED \+2 · BLUE \+1/);
 assert.equal(el('round-points').textContent,'RED 3 · BLUE 1');
 for(let i=2;i<8;i++){
  assert(game.throwWith(.01));
  for(let j=0;j<160&&!['summary','aim'].includes(M.phase);j++)stepMatch(.05);
 }
 assert.deepEqual(M.scores,[2,0]);assert.equal(M.phase,'summary');
 assert.deepEqual(new Set(sounds),new Set(['throw','hit','board','grass','hole','score']));
 const count=sounds.length;game._probe(.5,1,0);assert.equal(sounds.length,count);
});

test('native button activation, held shortcuts, modifier keys and all wind labels',()=>{
 start({practice:false});
 const key=(key,opts={})=>window.dispatchEvent(Object.assign(new Event('keydown',{cancelable:true}),{key,...opts}));
 window.closest=()=>true;
 for(const name of ['Enter',' '])assert(key(name));
 window.closest=()=>false;
 assert(key('h',{ctrlKey:true}));assert(key('h',{metaKey:true}));assert.equal(M.arc,1);
 key('h');key('h',{repeat:true});assert.equal(M.arc,2);
 const names=['away','away and right','right','toward you and right','toward you','toward you and left','left','away and left'];
 for(let i=-8;i<8;i++){
  game._setWind(6,i*Math.PI/4);
  assert.equal(el('wind')['aria-label'],'Wind blowing '+names[(i+8)%8]+' at 6 miles per hour');
 }
});
test('a tap spends no bag and an uninterrupted drag launches exactly once at the same power after a hold',()=>{
 start();const {x,y}=origin();
 pointer('down',x,y);pointer('up',x,y);
 assert.equal(M.k,0);assert.equal(M.active,null);
 drag(x,y,2,48);const fast=[M.lastPower,M.aim];ready();
 pointer('down',x,y);pointer('move',x+2,y+48);
 for(let i=0;i<12;i++)stepMatch(.05);
 pointer('up',x+2,y+48);pointer('up',x+2,y+48);
 assert.deepEqual([M.lastPower,M.aim],fast);ready();assert.equal(M.k,2);
});
