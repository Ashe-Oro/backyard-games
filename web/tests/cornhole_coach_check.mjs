// First-throw coaching rules, driven by recorded gesture and time traces.
import assert from 'node:assert/strict';
import {test} from 'node:test';
import {COACH,createCoach} from '../cornhole/coach.mjs';
const ready={ready:true},pulling={ready:true,pulling:true};
const run=(c,seconds,state=ready)=>{let v;for(let i=0;i<seconds*20;i++)v=c.tick(.05,state);return v;};

test('waits for calm, follows the pull, and is learned by one throw',()=>{
 let saved=0;const c=createCoach({onLearned:()=>saved++});
 assert.equal(run(c,.5),null);assert.equal(run(c,1),'pull');
 assert.equal(c.tick(.05,pulling),'release');
 assert.equal(c.tick(.05,ready),'pull','A cancelled pull returns to the first step');
 c.threw();c.threw();assert.equal(saved,1);assert.equal(run(c,60),null);
});
test('time spent waiting, paused or behind a message does not count as calm',()=>{
 const c=createCoach();
 for(let i=0;i<10;i++){assert.equal(run(c,.9),null);c.tick(.05,{ready:false});}
 assert.equal(run(c,1.1),'pull');assert.equal(c.tick(.05,{ready:false}),null);
});
test('an ignored card steps aside, comes back and is capped',()=>{
 const c=createCoach();let shows=0,last=null;
 for(let i=0;i<20*300;i++){const v=c.tick(.05,ready);if(v&&!last)shows++;last=v;}
 assert.equal(shows,COACH.maxShows);assert.equal(last,null);
});
test('a player who learned earlier gets help only after repeated failed presses',()=>{
 const c=createCoach({learned:true});
 c.failed();c.failed();assert.equal(run(c,5),null);
 c.failed();assert.equal(c.tick(.05,ready),'pull');
 c.threw();assert.equal(run(c,5),null);
 c.failed();c.failed();c.threw();c.failed();assert.equal(run(c,5),null,'A throw clears earlier failures');
});
test('throwing while the card is queued cancels it',()=>{
 const c=createCoach();run(c,.8);c.threw();assert.equal(run(c,30),null);
});
