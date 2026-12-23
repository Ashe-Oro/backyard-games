// First-throw coaching. Pure state: the page supplies calm time and gesture events,
// and draws whatever `view` returns. Learned state belongs to the device, not a match.
export const COACH={calm:1,patience:20,rest:10,maxShows:3,stuckAfter:3};
export function createCoach({learned=false,onLearned=()=>{}}={}){
 let calm=0,shown=0,resting=0,shows=0,failures=0,view=null;
 const hide=()=>{view=null;calm=0;shown=0;};
 return {
  get view(){return view;},
  get learned(){return learned;},
  // `ready` means a human can throw now and nothing else needs the space.
  tick(dt,{ready=false,pulling=false}={}){
   if(!ready){hide();return view;}
   const stuck=failures>=COACH.stuckAfter;
   if(learned&&!stuck)return view=null;
   if(pulling)return view='release';
   if(resting>0&&!stuck){resting-=dt;return view=null;}
   if(view==='release')view='pull';
   if(!view){
    calm+=dt;
    if(!stuck&&(shows>=COACH.maxShows||calm<COACH.calm))return null;
    shows++;shown=0;view='pull';
   }
   shown+=dt;
   if(shown>=COACH.patience){hide();failures=0;resting=COACH.rest;}
   return view;
  },
  // A tap, an upward flick or a press beside the bag: the player tried and nothing happened.
  failed(){failures++;},
  threw(){
   failures=0;hide();
   if(!learned){learned=true;onLearned();}
  },
 };
}
