// Human pull distance and normalized power share a linear scale.
export const FULL_POWER_PULL=400;
const clamp=value=>Math.max(0,Math.min(1,value));
export function throwPower(pull){return clamp(pull);}
export function pullPower(power){return clamp(power);}
export const CANCEL_PX=12;
// Reserve the last tenth of the available gesture for the screen edge.
// Start the linear scale at the cancel boundary so soft tosses stay possible.
export function powerFromPull(distance,room=Infinity){
 const usable=Math.max(1,Math.floor(room*.9)-CANCEL_PX);
 return throwPower((distance-CANCEL_PX)/Math.min(FULL_POWER_PULL,usable));
}

export function windTier(circuit){
 const [minimum,steps]=[[4,3],[6,4],[9,4],[12,4]][circuit]??[6,5];
 return [minimum,minimum+steps-1];
}
// A round has one shared, readable crosswind; later rounds switch sides.
export function roundWind({practice=false,circuit=null,previousX=0}={},random=Math.random){
 if(practice)return {mph:0,angle:0,x:0,z:0};
 const [minimum,maximum]=windTier(circuit);
 const side=previousX? -Math.sign(previousX):(random()<.5?-1:1);
 const angle=side*Math.PI/2+(random()-.5)*Math.PI/3,mph=minimum+Math.floor(random()*(maximum-minimum+1));
 return {mph,angle,x:Math.sin(angle)*mph*.025,z:-Math.cos(angle)*mph*.025};
}
