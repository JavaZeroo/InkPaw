// Boot from the middle, face right, then compare a fast sweep, an
// instantaneous reversal and a quick out-and-back on the same line.
const fs=require('fs'),path=require('path');
const dir=process.argv[2]||'build/lab18/speed';
fs.mkdirSync(dir,{recursive:true});
let x=620,id=0;
const rows=['id,ms,scene,x,y,buttons,wheel,ox,oy'];
function hold(n,s=-1){for(let i=0;i<n;i++)frame(x,s);}
function frame(v,s=-1){
 x=Math.round(v);
 rows.push([id,Math.round((id+1)*1000/60),s,x,435,0,0,124,275].join(','));id++;
}
function move(target,n,s=-1){
 const initial=x;for(let i=1;i<=n;i++)frame(initial+(target-initial)*i/n,s);
}
hold(113);move(228,57);hold(33);move(340,28);hold(24);
hold(8,0);move(1100,8,0);hold(62,0);
hold(8,1);move(312,1,1);hold(69,1);
hold(9,2);move(1088,7,2);hold(3,2);move(336,8,2);hold(61,2);
fs.writeFileSync(path.join(dir,'mouse.csv'),rows.join('\n')+'\n');
console.log(id,'steps');
