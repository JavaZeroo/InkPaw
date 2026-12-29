// Deterministic pointer-only test of the public playground's empty central area.
// The native renderer consumes the exact same 60 Hz boundary timestamps.
const fs=require('fs'),path=require('path');
const base=process.argv[2]||'build/taps';
fs.mkdirSync(base,{recursive:true});
const all=[];
let x=615,y=431,scene=-1;
function frame(X=x,Y=y,b=0){
  const id=all.length;
  x=Math.round(X);y=Math.round(Y);
  all.push([id,Math.round((id+1)*1000/60),scene,x,y,b,0,350,198]);
}
function hold(n,b=0){for(let i=0;i<n;i++)frame(x,y,b);}
function line(X,Y,n,b=0){
  const a=x,c=y;
  for(let i=1;i<=n;i++){
    const r=i/n,t=r*r*(3-2*r);
    frame(a+(X-a)*t,c+(Y-c)*t,b);
  }
}
hold(140);
for(let i=0;i<11;i++){
  scene=-1;
  const theta=(i<8?i:i===8?1:i===9?6:2)*Math.PI/4;
  line(615-135*Math.sin(theta),431-135*Math.cos(theta),31);
  hold(20);line(615,431,28);
  hold(i===8?133:23);
  scene=i;hold(12);
  if(i===9){
    for(const delay of [11,8,6,13]){hold(3,1);hold(delay-3);}
  }else if(i===10){
    hold(5,1);line(740,421,31,1);hold(10,1);
  }else hold(5,1);
  hold(36);
}
// Slow, quantized input. Move through the camera axes, then ease to a
// complete stop. Static crops show any movement of the planted feet.
for(const [s,v,dx,dy,seconds] of [
  [11,12,1,0,6],[12,24,Math.SQRT1_2,-Math.SQRT1_2,5],
  [13,36,0,1,4],[14,57,-1,0,3.5]
]){
  scene=-1;
  const cx=610,cy=427;
  const X=cx-dx*v*seconds/2,Y=cy-dy*v*seconds/2;
  line(X-114*dx,Y-114*dy,41);
  hold(15);line(X-14*dx,Y-14*dy,39);
  for(let i=1;i<=Math.round(14*60/v);i++)
    frame(X+dx*(-14+v*i/60),Y+dy*(-14+v*i/60));
  scene=s;
  for(let i=1;i<=Math.round(seconds*60);i++)
    frame(X+dx*v*i/60,Y+dy*v*i/60);
  hold(37);
}
const header='id,ms,scene,x,y,buttons,wheel,ox,oy';
fs.writeFileSync(path.join(base,'mouse.csv'),[header,...all.map(a=>a.join(','))].join('\n')+'\n');
console.log(all.length,'samples');
