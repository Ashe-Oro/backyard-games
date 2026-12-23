// Cornhole HUD, coaching, scorecard and startup recovery in a real browser.
const {chromium}=require('playwright-core'),assert=require('node:assert/strict');
const BASE=process.env.BASE_URL||'http://127.0.0.1:8021';
const sizes=[[320,568],[390,844],[844,390],[1280,720]];
(async()=>{const browser=await chromium.launch();try{
 async function open(width,height){
  const context=await browser.newContext({viewport:{width,height},hasTouch:width<1000}),p=await context.newPage(),errors=[];
  p.setDefaultTimeout(60000);p.on('pageerror',e=>errors.push(e.message));
  await p.goto(BASE+'/cornhole/');await p.waitForFunction(()=>!!window.__game);
  return {p,errors,context};
 }
 const aim=p=>p.waitForFunction(()=>__game.state.phase==='aim');
 // Every listed element that is visible must be on screen and clear of the others.
 async function clear(p,label,ids){
  const bad=await p.evaluate(ids=>{
   const seen=ids.map(id=>[id,document.querySelector(id)]).filter(([,e])=>e&&!e.hidden&&getComputedStyle(e).visibility!=='hidden'&&getComputedStyle(e).opacity!=='0')
    .map(([id,e])=>[id,e.getBoundingClientRect()]).filter(([,r])=>r.width),out=[];
   for(const [id,r] of seen)if(r.left<0||r.top<0||r.right>innerWidth||r.bottom>innerHeight)out.push(id+' off screen');
   for(let i=0;i<seen.length;i++)for(let j=i+1;j<seen.length;j++){
    const [a,b]=[seen[i][1],seen[j][1]];
    if(a.left<b.right&&b.left<a.right&&a.top<b.bottom&&b.top<a.bottom)out.push(seen[i][0]+' overlaps '+seen[j][0]);
   }
   return out;
  },ids);
  assert.deepEqual(bad,[],label);
 }
 const hud=['#pause-button','#game #sb .mid','#t0','#t1','#turn','#wind','#coach','#msg.on small','#bag-handle'];
 const runs=await Promise.allSettled(sizes.map(async([width,height])=>{
  const {p,errors,context}=await open(width,height),at=width+'x'+height+' ';
  await p.locator('#menu-help').click();
  assert(await p.locator('#help-dialog').evaluate(e=>e.scrollHeight<=e.clientHeight),at+'help fits without scrolling');
  assert(await p.getByText('PUSH / NORMAL / KOBE sets throw height.').isVisible(),at+'help explains throw height on every device');
  if(await p.locator('.help-diagram').isVisible()){
   const [bag,arrow]=await Promise.all(['.help-bag','.help-arrow'].map(c=>p.locator(c).boundingBox()));
   assert(arrow.y>=bag.y+bag.height,at+'help arrow points the pull down, below the bag');
  }
  await p.locator('#help-done').click();
  // Practice: no bag allowance or score. The card appears, then follows the player's pull.
  await p.locator('#practice').click();await aim(p);
  assert.equal(await p.locator('#t0').isVisible(),false);
  await p.waitForSelector('#coach:not([hidden])');assert.match(await p.locator('#coach').innerText(),/PULL THE BAG DOWN/);
  await clear(p,at+'practice coaching',hud);
  let o=await p.evaluate(()=>__game._bagScreen());
  await p.mouse.move(o.x,o.y);await p.mouse.down();await p.mouse.move(o.x,o.y+40,{steps:4});
  await p.waitForFunction(()=>document.querySelector('#coach').innerText.includes('RELEASE TO TOSS'));
  await p.mouse.up();assert.equal(await p.evaluate(()=>__game.state.bags.length),1);
  assert.equal(await p.evaluate(()=>localStorage.getItem('backyard-cornhole-throw-learned')),'1');
  // Longest rival name, on its turn and while a callout is up.
  await p.evaluate(()=>{localStorage.setItem('backyard-cornhole-career-v1','{"fight":2,"wins":2}');});
  await p.reload();await p.waitForFunction(()=>!!window.__game);
  await p.evaluate(()=>__game.startMatch({career:true,vs:'cpu',first:1}));
  await p.waitForFunction(()=>__game.state.phase==='cpu');
  assert.match(await p.locator('#msg').innerText(),/KOWALSKI THROWS FIRST/);
  assert.equal(await p.locator('#turn').innerText(),'KOWALSKI’S THROW');
  await clear(p,at+'rival turn',hud);
  await aim(p);await p.evaluate(()=>__game.throwWith(.01));
  await p.waitForFunction(()=>document.querySelector('#msg').innerText.includes('SHORT · PULL FARTHER'));
  await p.waitForTimeout(350);await clear(p,at+'miss callout',hud);
  // Three presses that throw nothing bring the card back, even for a returning player.
  await p.evaluate(()=>__game.startMatch({vs:'2p',career:false,first:0}));await aim(p);
  await p.waitForFunction(()=>!document.querySelector('#msg').classList.contains('on'));
  o=await p.evaluate(()=>__game._bagScreen());assert.equal(await p.locator('#coach').isVisible(),false);
  for(let i=0;i<3;i++){await p.mouse.move(o.x,o.y);await p.mouse.down();await p.mouse.up();}
  await p.waitForSelector('#coach:not([hidden])');await clear(p,at+'match coaching',hud);
  // Finish a match: the scorecard fits, and Rematch really starts another one.
  await p.evaluate(()=>__game._setScores(20,20));
  await p.evaluate(()=>__game._setWind(0,0));
  for(let i=0;i<8;i++){await aim(p);await p.evaluate(()=>__game.throwWith(__game.state.thrower?.01:__game.state.sweet.mid));await p.waitForFunction(()=>__game.state.phase!=='flying');}
  await p.waitForFunction(()=>__game.state.phase==='over');
  assert.match(await p.locator('#panel').innerText(),/RED WINS!/);
  assert(await p.locator('#panel').evaluate(e=>e.scrollWidth<=e.clientWidth&&e.scrollHeight<=e.clientHeight),at+'scorecard fits');
  await p.locator('#go').click();
  const s=await p.evaluate(()=>__game.state);assert.deepEqual([s.phase,s.vs,s.scores,s.inning],['wait','2p',[0,0],1]);
  assert.deepEqual(errors,[]);await context.close();console.log(at+'HUD clear, coaching, names, callout, scorecard and rematch passed.');
 }));
 const failures=runs.filter(r=>r.status==='rejected').map(r=>r.reason);
 if(failures.length)throw new AggregateError(failures,'HUD checks failed');
 // A blocked engine download must say so and recover from its own button.
 const p=await browser.newPage();let blocked=true;
 await p.route('**/three.module.min.js',r=>blocked?r.abort():r.continue());
 await p.goto(BASE+'/cornhole/');await p.locator('#boot-retry').waitFor();
 assert.match(await p.locator('#boot-status').innerText(),/couldn’t load/);
 blocked=false;await p.locator('#boot-retry').click();await p.waitForFunction(()=>!!window.__game);
 assert.equal(await p.locator('#boot').isVisible(),false);console.log('Failed download message and retry passed.');
}finally{await browser.close();}})().catch(e=>{console.error(e);process.exitCode=1;});
