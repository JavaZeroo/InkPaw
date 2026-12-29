// Integer mouse stream used unchanged by the page and the Windows renderers.
// viewport 1360*840. 1 CSS px is one Windows logical px.
const fs=require('fs'),path=require('path');
const base=process.argv[2]||'build/lab14';
fs.mkdirSync(base,{recursive:true});
const hz=60,all=[];
let x=590,y=448,buttons=0,scene=-1,id=0,wheel=0,ox=350,oy=198;
function frame(X=x,Y=y,b=buttons,w=0){
 x=Math.round(X);y=Math.round(Y);buttons=b;
 all.push({id:id,ms:Math.round((id+1)*1000/hz),scene,x,y,buttons,wheel:w,ox,oy});id++;
}
function hold(n){for(let i=0;i<n;++i)frame()}
function line(n,X,Y,soft=false,noise=false){
 const x0=x,y0=y;
 for(let i=1;i<=n;i++){
  const t=i/n,u=soft?t*t*(3-2*t):t;
  frame(x0+(X-x0)*u,y0+(Y-y0)*u+(noise&&i<n?Math.sin(i*.71)*.96:0));
 }
}
function wave(n,amp=1){
 const p=x,q=y;
 for(let i=1;i<=n;i++){
   const a=Math.PI*2*i/hz;
   frame(p+amp*(.68*Math.sin(4*a)+.5*Math.sin(1*a)),q+amp*(.63*Math.sin(3*a)+.43*Math.cos(7*a)));
 }
 frame(p,q);
}
// Settle the site's large launch illustration before the recorded interval.
hold(136);line(23,542,448,true);hold(54);
scene=0;hold(18);wave(90,1);wave(75,2);hold(35);
scene=1;line(146,668,448,false,true);hold(32);line(64,705,423,true,true);hold(31);
scene=2;line(25,466,442,true);hold(64);line(19,751,442,true);hold(72);wave(48,1);hold(22);
scene=3;line(17,485,440);line(21,750,440);line(24,491,440);hold(53);line(25,617,463,true);hold(50);
scene=4;line(31,615,348,true,true);hold(35);line(41,615,509,true,true);hold(44);line(37,616,442,true,true);hold(51);
scene=5;line(28,492,434,true);
for(let i=1;i<=185;i++){
 const a=Math.PI*2*i/185;
 frame(615-123*Math.cos(a),434-65*Math.sin(2*a));
}
hold(46);
scene=6;line(27,637,444,true);hold(26);
for(const bit of [1,2,4]){frame(x,y,bit);hold(4);frame(x,y,0);hold(48)}
hold(17);
scene=7;
for(let i=0;i<84;++i)frame(x,y,0,i%9===0?120:0);
hold(70);for(let i=0;i<43;i++)frame(x,y,0,i%7===0?-120:0);
hold(82);
scene=-2;line(47,1006,529,true);hold(50);
scene=8;ox=624;oy=272;
hold(15);frame(x,y,1);hold(6);line(91,766,486,true,true);hold(24);line(67,968,535,true);hold(14);frame(x,y,0);hold(48);
fs.writeFileSync(path.join(base,'mouse.csv'),Object.keys(all[0]).join(',')+'\n'+all.map(e=>Object.values(e).join(',')).join('\n')+'\n');
console.log('timestamps',all.length,'visible',all.filter(e=>e.scene>=0).length);
