import {test} from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {runInNewContext} from 'node:vm';
import {roundWind,windTier} from '../resources-app/dist/site/cornhole/controls.mjs';

const page=readFileSync(new URL('../resources-app/dist/site/cornhole/index.html',import.meta.url),'utf8');
const part=(from,to)=>page.slice(page.indexOf(from),page.indexOf(to,page.indexOf(from)));
function game(){
 const messages=[],pending=[],attached=new Set(),elements={};
 const M={active:null,practice:false,practiceStats:{throws:0,in:0,on:0},scores:[0,0],inning:1},bags=[];
 const context={M,bags,roundWind,windTier,TEAM:['RED','BLUE'],scene:{remove:m=>attached.delete(m)},
  renderHud(){},gameAfter:(fn,ms)=>pending.push({fn,ms}),dogParty:{celebrate(){}},say:(...args)=>messages.push(args),
  HOLE_WORLD:{clone:()=>({setY(){}})},HOLE_R:.08,BAG_R:.08,BOARD_Z:-8,L:1.2,holeDist:()=>1,burst(){},
  $:id=>elements[id]??={focus(){}},ui:{title:{classList:{add(){}}},panel:{}},localStorage:{getItem(){},setItem(){}},
  effects:{play(){}},showMenu(){},startMatch(){}};
 runInNewContext([
  part('const wind =','const arcs ='),part('const onDeck =','function step('),part('function lie()', '// Draw the wind'),
  part('function clearBags()', '// Calibrated against independent'),part('function beginInning(', 'function nextTurn()'),
  part('function afterThrow()', 'function scoreInning()'), 'function nextTurn(){}',
  'globalThis.api={beginInning,applyPracticeWind,lie,clearBags,afterThrow,career,careerIntro,careerResult,activeWind:wind,'+page.match(/ wind\(enabled\)\{[^\n]*/)[0]+'};'
 ].join('\n'),context);
 const add=(team,state)=>{
  const mesh={};attached.add(mesh);
  const b={team,state,mesh,p:{z:-7}};
  bags.push(b);return b;
 };
 function settle(team,state,moves=[]){
  M.beforePoints=context.api.lie().pts;
  M.before=bags.map(o=>({o,s:o.state}));
  moves.forEach(([i,st])=>bags[i].state=st);
  M.active=add(team,state);
  context.api.afterThrow();
  for(const {fn,ms} of pending.splice(0))if(ms===900)fn();
 }
 return {...context.api,M,bags,add,settle,messages,attached,ui:context.ui,elements};
}

test('casual wind is fixed for the whole round, including pause during a flight',()=>{
 const g=game();
 g.wind(true);g.beginInning();
 const initial={...g.activeWind};assert(initial.mph>=6);
 for(const k of [0,1,7]){
  Object.assign(g.M,{phase:'flying',paused:true,k,active:{}});
  g.wind(false);assert.deepEqual({...g.activeWind},initial);
  Object.assign(g.M,{phase:'wait',active:null});
  g.wind(true);g.wind(false);assert.deepEqual({...g.activeWind},initial);
 }
 g.M.inning++;g.beginInning();assert.equal(g.activeWind.mph,0);
 g.wind(true);assert.equal(g.activeWind.mph,0);
 g.M.inning++;g.beginInning();assert(g.activeWind.mph>0);
});
test('Practice settings take effect between throws only',()=>{
 const g=game();g.M.practice=true;g.beginInning();
 g.wind(true);const initial={...g.activeWind};assert(initial.mph>0);
 g.M.active={};g.wind(false);assert.deepEqual({...g.activeWind},initial);
 g.M.active=null;g.applyPracticeWind();assert.equal(g.activeWind.mph,0);
});
test('all rival cards describe their circuit wind and teach a distinct tactic',()=>{
 const g=game();g.M.career=true;
 const tips=new Set();
 for(let i=0;i<8;i++){
  g.career.fight=i;g.careerIntro();
  const range=windTier(i>>1);
  const html=g.ui.panel.innerHTML;
  assert(html.includes(range.join('–')+' MPH WIND'));
  if(!i)assert.match(html,/NORMAL · SLICK/);
  tips.add(html.match(/MPH WIND<br>(.*?)<\/div>/)[1]);
  for(let n=0;n<3;n++){
   g.beginInning();const wind={...g.activeWind};
   assert(wind.mph>=range[0]&&wind.mph<=range[1]);
   g.wind(false);g.wind(true);assert.deepEqual({...g.activeWind},wind);
  }
 }
 assert.equal(tips.size,8);
});
test('loss teaches from the last miss, championship requires explicit overwrite',()=>{
 const g=game();g.M.career=true;g.career.fight=7;
 g.settle(0,'removed');g.careerResult(1);
 assert.match(g.ui.panel.innerHTML,/Roll a little faster/);
 g.careerResult(0);assert.doesNotMatch(g.ui.panel.innerHTML,/unlocked/);
 g.elements['next-fight'].onclick();g.elements.restart.onclick();
 g.elements.back.onclick();assert.equal(g.career.fight,8);
 g.elements.restart.onclick();g.elements['confirm-reset'].onclick();
 assert.match(g.ui.panel.innerHTML,/0\/8 CLEARED/);
});
test('knock announcements reconcile the whole throw, even for mixed contacts',()=>{
 for(const [team,moves,title,delta] of [
  [1,[[0,'in']],'KNOCKED IN!','RED +2 · BLUE +1'],
  [0,[[0,'in']],'KNOCKED IN!','RED +3 · BLUE 0'],
  [0,[[0,'in'],[1,'grass']],'KNOCKED IN + OFF!','RED +3 · BLUE -1'],
  [1,[[0,'grass']],'KNOCKED OFF!','RED -1 · BLUE +1']
 ]){
  const g=game();g.add(0,'board');g.add(1,'board');
  g.settle(team,'board',moves);assert.deepEqual(g.messages.at(-1),[title,'ROUND · '+delta]);
 }
});
test('1500 invisible practice bags leave one visible mesh and preserve points and stats',()=>{
 const g=game();g.M.practice=true;g.beginInning();
 g.settle(0,'board');
 for(let i=0;i<1500;i++)g.settle(0,i%2?'in':'removed');
 assert.equal(g.attached.size,1);assert.equal(g.bags.length,1);
 assert.equal(g.M.before,null);assert.equal(g.lie().pts[0],2251);
 g.settle(0,'removed',[[0,'in']]);assert.equal(g.lie().pts[0],2253);
 assert.equal(g.attached.size,0);assert.equal(g.bags.length,0);
 g.clearBags();assert.equal(g.lie().pts[0],0);
 assert.deepEqual(g.M.practiceStats,{throws:1502,on:1,in:750});
});
