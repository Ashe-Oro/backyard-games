// Mono, one buffer per cue. A local noise generator never consumes gameplay RNG.
const cues={
 // seconds, noise level, low-pass mix, resonant pitch, tone level
 throw:[.18,.35,.13,0,0],
 grass:[.11,.45,.32,75,.08],
 board:[.23,.24,.55,137,.35],
 hit:  [.09,.35,.82,285,.23],
 hole: [.27,.28,.22,196,.19],
 score:[.36,0,0,523,.19]
};
function synth(context,name){
 const [seconds,noise,mix,hz,tone]=cues[name];
 const buffer=context.createBuffer(1,Math.ceil(context.sampleRate*seconds),context.sampleRate);
 const data=buffer.getChannelData(0);
 let seed=42,filtered=0;
 for(let i=0;i<data.length;i++){
  const t=i/context.sampleRate,u=t/seconds;
  seed=(Math.imul(1664525,seed)+1013904223)>>>0;
  filtered+=(seed/2147483648-1-filtered)*mix;
  const envelope=Math.min(1,t*500)*Math.exp(-6*u);
  const swish=Math.sin(Math.PI*u)**2;
  const pitch=name==='hole'?hz*(1-.38*u):hz;
  data[i]=noise*filtered*(name==='throw'||name==='hole'?swish:envelope)
         +tone*envelope*Math.sin(2*Math.PI*pitch*t);
  if(name==='score'&&t>.12)data[i]+=.15*Math.sin(2*Math.PI*784*(t-.12))*Math.exp(-20*(t-.12));
 }
 return buffer;
}

export function createEffects(){
 const key='backyard-cornhole-effects-volume',buffers=new Map(),last=new Map();
 let context,bus,volume=.6;
 try{
  const saved=localStorage.getItem(key);
  if(saved!=null&&+saved>=0&&+saved<=1)volume=+saved;
 }catch{}
 function unlock(){
  if(!volume||!globalThis.AudioContext)return;
  try{
   if(!bus){
    context??=new AudioContext();
    bus=context.createGain();bus.gain.value=volume;bus.connect(context.destination);
   }
   if(context.state==='suspended')context.resume().catch(()=>{});
  }catch{} // Optional on hosts with unavailable or restricted audio.
 }
 return {
  unlock,
  get volume(){return volume;},
  setVolume(value){
   if(!Number.isFinite(value))return;
   volume=Math.max(0,Math.min(1,value));
   if(bus)bus.gain.value=volume;
   try{localStorage.setItem(key,String(volume));}catch{}
  },
  play(name){
   if(!volume||!bus||context.state!=='running'||globalThis.document?.hidden||!Object.hasOwn(cues,name))return;
   // Coalesce contact chatter across the 240 Hz physics steps.
   const now=context.currentTime;
   if(now-last.get(name)<.08)return;
   try{
    if(!buffers.has(name))buffers.set(name,synth(context,name));
    const voice=context.createBufferSource();
    voice.buffer=buffers.get(name);voice.connect(bus);voice.start();
    last.set(name,now);
   }catch{} // An interrupted audio device must never interrupt a throw.
  }
 };
}
