const {chromium}=require('playwright-core'),assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const base=process.env.BASE_URL||'http://127.0.0.1:8025',out=process.env.SHOT_DIR||'/Users/ashe/Documents/Codex/2026-11-03/pleas/outputs/arcade-backlog';fs.mkdirSync(out,{recursive:true});
(async()=>{const b=await chromium.launch({executablePath:process.env.CHROME_PATH});try{
 const p=await b.newPage({viewport:{width:1920,height:1080}}),errors=[];p.on('pageerror',e=>errors.push(e.message));
 await p.addInitScript(()=>{window.cabinetInput={subscribe(f){window.eventCabinet=f;f({kind:'status',mice:['QA Trackball'],pads:['QA Encoder']});}};localStorage.setItem('backyard-arcade-board-view','off');});
 const fixture=`window.__qa={finish(win){clearBags();M.scores=win===0?[20,0]:[0,20];M.k=8;const b=newBody(win);b.state='in';b.mesh=makeBagMesh(win,'slick');bags.push(b);scoreInning();},probe(side,arc,power,aim=.018){const b=newBody(0,side);launch(b,0,power,aim,0,arc,0);let landing=null;for(let i=0;i<2400;i++){step(b,1/240);if(b.touched&&!landing)landing=b.lp.toArray();if(['board','grass','in','removed'].includes(b.state))break;}return {landing,final:b.lp.toArray(),state:b.state};}};\n`;
 const html=fs.readFileSync(path.join(__dirname,'../dist/site/cornhole/index.html'),'utf8');await p.route(base+'/cornhole/',r=>r.fulfill({contentType:'text/html',body:html.replace('window.__arcadeHost={',fixture+'window.__arcadeHost={')}));await p.goto(base+'/cornhole/');await p.waitForFunction(()=>window.__arcade);
 assert.equal(await p.locator('#arcade-view-toggle').count(),0);
 await p.locator('#arcade-practice').click();await p.waitForFunction(()=>__game.state.phase==='aim');await p.waitForTimeout(600);assert(await p.locator('#arcade-board-view').isVisible());
 // Slow sideways movements with sensor noise must neither throw nor start a forward stroke.
 const now=await p.evaluate(()=>performance.now());await p.evaluate(now=>{for(let i=0;i<30;i++)__arcade.feed(3,1,now+i*8);},now);await p.waitForTimeout(150);assert.equal(await p.evaluate(()=>__arcade.machine.phase),'ready');assert.equal(await p.evaluate(()=>__game.state.position[0]),0);
 await p.keyboard.press('KeyR');await p.waitForTimeout(500);assert.equal(await p.evaluate(()=>__game.state.position[0]),0);assert.equal(await p.evaluate(()=>__game.state.k),0);assert.equal(await p.evaluate(()=>__game.state.bags.length),0);
 // Sample preview and release synchronously to avoid racing the 160 ms idle timer.
 const arrow=await p.evaluate(()=>{
  const t=performance.now(),length=()=>document.querySelector('#swipe-line').getTotalLength();
  __arcade.feed(0,-60,t);__arcade.feed(0,-60,t+20);
  const live=length();
  for(let i=2;i<7;i++)__arcade.feed(0,-60,t+i*20);
  return {live,released:length(),power:__game.state.lastPower,bags:__game.state.bags.length};
 });
 assert.equal(arrow.bags,1);assert.equal(arrow.power,3000/6048);
 for(const length of [arrow.live,arrow.released])assert(Math.abs(length-110*arrow.power)<.01);
 await p.screenshot({path:out+'/power.png'});
 await p.waitForFunction(()=>__game.state.phase==='aim');await p.evaluate(()=>{__game._place(0,.15,-.3);__arcadeHost.position(.2);});const before=await p.evaluate(()=>__game.state.bags.length);await p.keyboard.press('KeyR');assert.equal(await p.evaluate(()=>__game.state.bags.length),before);assert.equal(await p.evaluate(()=>__game.state.position[0]),0);
 await p.evaluate(()=>__arcade.showMenu());await p.locator('#arcade-tournament').click();await p.waitForFunction(()=>!!document.getElementById('career-go'));await p.keyboard.press('Enter');await p.waitForFunction(()=>!!document.getElementById('fight'),null,{timeout:3000}).catch(async e=>{console.log(await p.evaluate(()=>({phase:__game.state.phase,focus:document.activeElement.id,menu:document.getElementById('arcade-menu').hidden,panel:document.getElementById('panel').outerHTML})));throw e;});await p.keyboard.press('Enter');await p.waitForFunction(()=>__game.state.phase==='aim');assert.equal(await p.evaluate(()=>__game.career.active),true);await p.keyboard.press('Escape');await p.locator('#arcade-resume').click();await p.waitForFunction(()=>!__game.state.paused);assert.equal(await p.evaluate(()=>__game.career.active),true);
 await p.evaluate(()=>__qa.finish(1));assert.equal(await p.evaluate(()=>__game.career.fight),0);await p.locator('#next-fight').click();await p.locator('#fight').click();await p.waitForFunction(()=>__game.state.phase==='aim');
 for(let i=0;i<8;i++){
  await p.evaluate(()=>__qa.finish(0));assert.equal(await p.evaluate(()=>__game.career.fight),i+1);if(i===7)assert.doesNotMatch(await p.locator('#panel').innerText(),/unlocked/i);await p.locator('#next-fight').click();
  if(i<7){await p.locator('#fight').click();await p.waitForFunction(()=>__game.state.phase==='aim');}
 }
 await p.waitForFunction(()=>__game.state.phase==='champion');await p.screenshot({path:out+'/tournament-crown.png'});await p.locator('#restart').click();await p.locator('#back').click();
 assert.equal(await p.evaluate(()=>__game.career.fight),8);
 await p.locator('#restart').click();await p.locator('#confirm-reset').click();assert.equal(await p.evaluate(()=>__game.career.fight),0);await p.locator('#back').click();assert(await p.locator('#arcade-menu').isVisible());
 await p.evaluate(()=>__arcade.start('practice',false));await p.waitForFunction(()=>__game.state.phase==='aim');await p.waitForTimeout(1800);
 const scene=await p.evaluate(()=>{const h=__arcadeHost.party;h.update((50-h.time%65+65)%65);return {keg:h.keg.position.toArray(),head:h.guest.g.localToWorld(new h.guest.g.position.constructor(0,.97,.121)).toArray(),tap:h.keg.localToWorld(h.tap.position.clone()).toArray(),pose:h.guest.g.rotation.x};});assert(scene.keg[0]>3.3);assert(Math.abs(scene.pose-Math.PI)<.01);assert(Math.hypot(...scene.head.map((x,i)=>x-scene.tap[i]))<.04);await p.screenshot({path:out+'/keg-stand.png'});
 await p.evaluate(()=>{const h=__arcadeHost.party;h.update((26-h.time%36+36)%36);});await p.screenshot({path:out+'/burger-toss.png'});
 await p.evaluate(()=>{const h=__arcadeHost.party;h.update((6-h.time%20+20)%20);});await p.screenshot({path:out+'/gameplay.png'});
 const physics=await p.evaluate(()=>[0,1,2].flatMap(arc=>['slick','sticky'].map(side=>{let hits=0,contacts=0;for(let power=.1;power<=.95;power+=.0025){const r=__qa.probe(side,arc,power);if(r.landing)contacts++;if(['board','in'].includes(r.state))hits++;}return {side,arc,hits,contacts};})));fs.writeFileSync(out+'/physics.json',JSON.stringify(physics,null,2));assert(physics.every(x=>x.hits>0));
 assert.deepEqual(errors,[]);console.log(JSON.stringify({passed:'placement noise, reset without consuming bags, live/release arrow power, tournament loss/retry/eight wins/crown/restart, always-on board view, mouth/tap alignment, screenshots',physics}));
 }finally{await b.close();}})().catch(e=>{console.error(e);process.exitCode=1});
