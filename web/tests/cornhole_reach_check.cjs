const {chromium}=require('playwright-core');
const assert=require('node:assert/strict');
const {sizes,verifyReach}=require('./support/cornhole-reach.cjs');
const BASE=process.env.BASE_URL||'http://127.0.0.1:8012';
(async()=>{
 const browser=await chromium.launch();
 try{
  const context=await browser.newContext({hasTouch:true,reducedMotion:'reduce'});
  const page=await context.newPage(),cdp=await context.newCDPSession(page),errors=[];
  page.on('pageerror',e=>errors.push(e.message));
  // Only fast-forward the normal rules clock after release. Capture the bag before
  // Practice retires its mesh. No synthetic launch, bag placement or power injection.
  await page.route('**/cornhole/',async route=>{
   const response=await route.fetch(),source=await response.text();
   await route.fulfill({response,body:source.replace('window.__game = {',`
    window.lastDrag=[];
    window.touchEnds=0;
    for(const type of ['pointerdown','pointermove','pointercancel','pointerup','lostpointercapture']){
     wrap.addEventListener(type,e=>{
      if(type==='pointerdown')lastDrag.length=0;
      lastDrag.push({type,id:e.pointerId,target:e.target.id||e.target.tagName,x:e.clientX,y:e.clientY,
       captured:wrap.hasPointerCapture(e.pointerId),mode:drag?.mode,power:M.power});
      if(e.pointerType==='touch'&&(type==='pointerup'||type==='pointercancel'))window.touchEnds++;
     });
    }
    window.finishShot=()=>{
     const b=M.active,power=M.lastPower;
     if(!b)throw Error('No launch '+JSON.stringify({phase:M.phase,lastDrag}));
     for(let i=0;i<180&&M.phase!=='aim';i++)stepMatch(.05);
     if(M.phase!=='aim')throw Error('Throw did not settle');
     return {power,arc:b.arc,side:b.side,state:b.state,x:b.p.x,z:b.p.z};
    };
    window.pending=()=>[M.k,M.aim,M.power,!!drag,$('swipe-feedback').classList.contains('shown')];
    window.__game = {`)});
  });
  await page.goto(BASE+'/cornhole/');
  await page.waitForFunction(()=>!!window.__game);
  const origin=()=>page.evaluate(()=>{const {x,y}=__game._bagScreen();return {x:Math.floor(x),y:Math.floor(y),stance:__game.state.position[0]};});
  const waitForInput=async(predicate,arg)=>{
   try{await page.waitForFunction(predicate,arg,{timeout:3000});}
   catch(error){
    console.error('Last pointer events',await page.evaluate(()=>window.lastDrag));
    throw error;
   }
  };
  // Chrome can acknowledge CDP input before the game handles the pointer event.
  let touchEnds=0;
  const touch=async(type,...touchPoints)=>{
   await cdp.send('Input.dispatchTouchEvent',{type,touchPoints});
   if(type!=='touchEnd'&&type!=='touchCancel')return;
   const expected=type==='touchEnd'?'pointerup':'pointercancel';
   await waitForInput(({count,expected})=>{
    if(window.touchEnds<count)return false;
    if(!lastDrag.some(e=>e.type===expected))throw Error('Expected '+expected);
    return true;
   },{count:++touchEnds,expected});
  };
  // An ignored touch must not pass the cancellation checks.
  const waitForPull=()=>waitForInput(()=>{
   const [, ,power,dragging,shown]=pending();
   return dragging&&power>0&&shown;
  });
  const select=(arc,side,keep)=>page.evaluate(({arc,side,keep})=>{
   if(!keep)document.getElementById('reset-bags').click();
   document.querySelector('[data-height="'+arc+'"]').click();
   document.querySelector('[data-side="'+side+'"]').click();
  },{arc,side,keep});
  for(const [width,height] of sizes){
   await page.setViewportSize({width,height});
   for(const input of ['mouse','touch']){
    await page.evaluate(()=>__game.startMatch({practice:true,vs:'2p',first:0}));
    await page.waitForFunction(()=>__game.state.phase==='aim');
    const handle=page.locator('#bag-handle');
    if(await handle.getAttribute('aria-expanded')==='false')await handle.click();
    const drag=async (x,y,dx,dy,back)=>{
     assert(x+dx>=0&&x+dx<width&&y+dy<height);
     if(input==='mouse'){
      await page.mouse.move(x,y);await page.mouse.down();
      await page.mouse.move(x+dx,y+dy);
      if(back!=null)await page.mouse.move(x,y+back);
      await page.mouse.up();
     }else{
      await touch('touchStart',{x,y});
      await touch('touchMove',{x:x+dx,y:y+dy});
      if(back!=null){
       await waitForPull();
       await touch('touchMove',{x,y:y+back});
      }
      await touch('touchEnd');
     }
    };
    const {x,y}=await origin();
    const target=await page.evaluate(({x,y})=>{
     const el=document.elementFromPoint(x,y);
     return el?.id||el?.tagName;
    },{x,y});
    assert.equal(target,'CANVAS',`${width}x${height} ${input} bag at (${x}, ${y}) hit ${target}`);
    for(const dy of [0,1,4,8,12]){
     await drag(x,y,5,48,dy);
     assert.deepEqual(await page.evaluate(()=>pending()),[0,0,0,false,false]);
    }
    if(input==='touch'){
     await touch('touchStart',{x,y});await touch('touchMove',{x:x+4,y:y+46});
     await waitForPull();
     await touch('touchCancel');
     assert.deepEqual(await page.evaluate(()=>pending()),[0,0,0,false,false]);
    }
    await drag(x,y,0,13);
    const finish=()=>page.evaluate(()=>finishShot());
    const soft=await finish();assert(soft.power>0&&soft.power<.03);
    await verifyReach(`${width}x${height} ${input}`,height,{origin,select,drag,finish});
   }
  }
  assert.deepEqual(errors,[]);
 }finally{await browser.close();}
})().catch(error=>{console.error(error);process.exitCode=1;});
