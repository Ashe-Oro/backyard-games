const {chromium}=require('playwright-core');
const assert=require('node:assert/strict');
const fs=require('node:fs');
const path=require('node:path');
(async()=>{
 const browser=await chromium.launch({headless:true});
 try{
  const page=await browser.newPage({viewport:{width:1280,height:800}}),errors=[];
  page.on('pageerror',e=>errors.push(e.message));
  const url=(process.env.BASE_URL||'http://127.0.0.1:8012')+'/cornhole/';
  const source=fs.readFileSync(path.join(__dirname,'../cornhole/index.html'),'utf8').replace('window.__game = {','window.__setPower=setMeter; window.__game = {');
  await page.route(url,r=>r.fulfill({body:source,contentType:'text/html'}));
  await page.goto(url);await page.waitForFunction(()=>!!window.__game);
  assert.equal(await page.locator('#help-dialog').isVisible(),false,'Help must be optional on a fresh visit');
  const viewport=await page.locator('meta[name=viewport]').getAttribute('content');
  assert(!/maximum-scale|user-scalable/i.test(viewport));
  assert.equal(await page.locator('#game>canvas').evaluate(el=>getComputedStyle(el).touchAction),'pinch-zoom');
  const activate=async(id,key)=>{await page.locator(id).focus();await page.keyboard.press(key);};
  await activate('#career','Enter');
  await activate('#career-go','Space');
  assert.match(await page.locator('#panel').innerText(),/NORMAL · SLICK · 4–6 MPH WIND/);
  await activate('#back','Enter');await activate('#back','Space');
  await activate('#menu-help','Space');
  assert(await page.locator('#help-dialog').isVisible());
  for(const [width,height] of [[390,844],[844,390]]){
   await page.setViewportSize({width,height});
   const box=await page.locator('#help-done').boundingBox();
   assert(box.y>=0 && box.y+box.height<height,'First-time instructions must fit mobile screens');
   if(process.env.SHOTS)await page.screenshot({path:path.join(process.env.SHOTS,`first-visit-help-${width}.png`)});
  }
  await page.setViewportSize({width:1280,height:800});
  if(process.env.SHOTS)await page.screenshot({path:path.join(process.env.SHOTS,'first-visit-help.png')});
  await activate('#help-done','Enter');await page.reload();await page.waitForFunction(()=>!!window.__game);
  assert.equal(await page.locator('#help-dialog').isVisible(),false,'Instructions must not repeat on reload');
  await activate('#practice','Enter');
  await page.waitForFunction(()=>__game.state.phase==='aim');
  for(const [width,height] of [[1280,800],[390,844],[844,390]]){
   await page.setViewportSize({width,height});
   await page.evaluate(()=>__setPower(__game.state.sweet.mid));
   assert.equal(await page.locator('[role=meter]').count(),0);
   const layout=await page.evaluate(()=>{
    const b=document.querySelector('#pause-button').getBoundingClientRect(),t=document.querySelector('#t0').getBoundingClientRect();
    return {pause:[b.x,b.y,b.right,b.bottom],scoreY:t.y+54};
   });
   assert(layout.pause[0]>=0 && layout.pause[1]>=0 && layout.pause[3]<layout.scoreY+2,'Pause must fit above score');
   if(width<600 && await page.locator('#bag-handle').getAttribute('aria-expanded')==='true')await page.locator('#bag-handle').click();
   if(process.env.SHOTS){await page.waitForTimeout(800);await page.screenshot({path:path.join(process.env.SHOTS,`meter-ui-${width}.png`)});}
  }
  await page.setViewportSize({width:1280,height:800});
  await page.evaluate(()=>__game.setAim(0));
  await page.locator('#pause-button').hover();
  assert.equal(await page.evaluate(()=>__game.state.aim),0,'Hovering pause must not change aiming');
  await page.evaluate(()=>__game.throwWith(__game.state.sweet.mid));
  await activate('#pause-button','Space');
  assert.equal(await page.evaluate(()=>__game.state.paused),true);
  const frozen=await page.evaluate(()=>__game.state);
  await page.waitForTimeout(500);
  assert.deepEqual(await page.evaluate(()=>__game.state.bags),frozen.bags,'Paused bag physics must freeze');
  assert.equal(await page.evaluate(()=>__game.throwWith(.5)),false,'Paused game must reject throws');
  if(process.env.SHOTS)await page.screenshot({path:path.join(process.env.SHOTS,'pause-menu.png')});
  await page.keyboard.press('Escape');
  assert.equal(await page.evaluate(()=>__game.state.paused),false,'Escape must resume');
  await page.waitForFunction(()=>__game.state.phase==='aim');
  // Pause the queued start of the CPU's turn, then ensure its timer resumes.
  await page.evaluate(()=>__game.startMatch({vs:'cpu',practice:false,first:1}));
  await page.locator('#pause-button').click();
  const phase=await page.evaluate(()=>__game.state.phase);
  await page.waitForTimeout(1300);
  assert.equal(await page.evaluate(()=>__game.state.phase),phase,'Turn delay must not run while paused');
  assert.equal(await page.evaluate(()=>__game.state.bags.length),0);
  await page.locator('#resume-game').click();
  await page.waitForFunction(()=>__game.state.phase==='cpu');
  await page.locator('#pause-button').click();
  const cpuFrozen=await page.evaluate(()=>__game.state);
  await page.waitForTimeout(1400);
  assert.deepEqual(await page.evaluate(()=>__game.state.bags),cpuFrozen.bags,'CPU must freeze during pause');
  await page.locator('#pause-menu').click();
  await page.waitForTimeout(1500);
  assert.equal(await page.evaluate(()=>__game.state.phase),'menu');
  assert.equal(await page.evaluate(()=>__game.state.bags.length),0,'Leaving to menu cancels queued game events');
  assert.equal(await page.locator('#help-dialog').isVisible(),false);
  // Complete a physical two-player round and verify cancellation scoring.
  await page.evaluate(()=>__game.startMatch({vs:'2p',practice:false,first:0}));
  const directions=['away','away and right','right','toward you and right','toward you','toward you and left','left','away and left'];
  for(let i=-8;i<8;i++){
   await page.evaluate(i=>__game._setWind(8,i*Math.PI/4),i);
   assert.equal(await page.locator('#wind').getAttribute('aria-label'),'Wind blowing '+directions[(i+8)%8]+' at 8 miles per hour');
  }
  await page.evaluate(()=>__game._setWind(0,0));
  for(let i=0;i<8;i++){
   await page.waitForFunction(()=>__game.state.phase==='aim');
   await page.evaluate(()=>__game.throwWith(__game.state.thrower===0?__game.state.sweet.mid:0));
   await page.waitForFunction(()=>__game.state.phase!=='flying');
  }
  await page.waitForFunction(()=>__game.state.phase==='summary');
  const round=await page.evaluate(()=>({state:__game.state,lie:__game.lie()}));
  assert.equal(round.state.bags.length,8);const [red,blue]=round.lie.pts;
  assert.deepEqual(round.state.scores,[Math.max(0,red-blue),Math.max(0,blue-red)]);
  assert.equal(await page.locator('#round-points').innerText(),`RED ${red} · BLUE ${blue}`);
  await activate('#go','Space');
  assert.equal(await page.evaluate(()=>__game.state.inning),2);
  assert.deepEqual(errors,[]);
  console.log('Optional help, controls, pause physics/CPU/timers, resume, and menu passed.');
 }finally{await browser.close();}
})().catch(e=>{console.error(e);process.exitCode=1;});
