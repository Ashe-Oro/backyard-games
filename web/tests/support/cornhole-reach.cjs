// Same shooting sequence for browser input and the offline game-logic regression.
const assert=require('node:assert/strict');
const sizes=[[320,568],[390,700],[390,844],[844,390],[1280,720],[1920,1080],[2560,1440]];
async function verifyReach(label,height,{origin,select,drag,finish}){
 const center=await origin(),room=height-1-center.y;
 const distance=fraction=>12+Math.round(fraction*(Math.floor(.9*room)-12));
 for(const move of [0,-24,48]){
  if(move){
   const start=await origin();
   await drag(start.x,start.y,move,0);
  }
  const {x,y,stance}=await origin(),shots=[];
  assert.equal(Math.sign(stance),Math.sign(move));
  assert(Math.abs(x-center.x-Math.sign(move)*24)<=1);
  async function shot(arc,side,dy,expected,keep=false){
   await select(arc,side,keep);
   // Aim back toward the hole from the side. For all other shots pull straight.
   const dx=expected==='in'?Math.round(stance/8.7*Math.max(120,dy)/.65):0;
   await drag(x,y,dx,dy);
   const actual=await finish();
   const context=JSON.stringify({label,arc,side,stance,dx,dy,expected,actual});
   assert.equal(actual.state,expected,context);
   assert.equal(actual.arc,arc,context);assert.equal(actual.side,side,context);
   if(!dx&&expected!=='in')assert.equal(actual.x,stance,context);
   if(expected==='removed'){
    assert(actual.z < -9.45,context); // beyond the back edge, not a short grounder
    assert.equal(actual.power,1,context);
   }
   return (actual.power*100).toFixed(2);
  }
  for(const arc of [0,1,2])for(const side of ['slick','sticky']){
   // A Slick Push slides through the hole or off an empty deck. Put a blocker
   // on the board by hand first so the pushing bag can settle for one point.
   const push=arc===0&&side==='slick';
   if(push)await shot(1,'sticky',distance(.56),'board');
   const board=await shot(arc,side,distance([.39,.49,.65][arc]),'board',push);
   const hole=await shot(arc,side,distance((side==='slick'?[.47,.6,.78]:[.5,.645,.785])[arc]),'in');
   const over=await shot(arc,side,room,'removed');
   shots.push(`${['Push','Normal','Kobe'][arc]}/${side} ${board}/${hole}/${over}`);
  }
  console.log(`${label} · ${room}px available · stance ${stance.toFixed(3)} m · board/hole/overshoot % · ${shots.join(' · ')}`);
 }
}
module.exports={sizes,verifyReach};
