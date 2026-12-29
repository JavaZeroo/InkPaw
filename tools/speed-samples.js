// Additional distances and hold times to evaluate adaptive following.
const fs=require('fs'),path=require('path');
const root=process.argv[2]||'build/lab18/spectrum';
fs.mkdirSync(root,{recursive:true});
let x=630,id=0;
const rows=['id,ms,scene,x,y,buttons,wheel,ox,oy'];
function frame(v,s=-1){
 x=Math.round(v);
 rows.push([id,Math.round((id+1)*1000/60),s,x,435,0,0,124,275].join(','));id++;
}
function move(target,n,s=-1){
 const start=x;
 for(let i=1;i<=n;i++)frame(start+(target-start)*i/n,s);
}
move(x,110);move(270,52);
let s=0;
for(let [length,steps,pause] of [[160,1,24],[340,1,24],[480,1,24],[590,1,24],[760,1,24],
                                 [760,2,24],[760,3,24],[760,4,24],[760,5,24],[760,7,24],
                                 [340,1,89],[760,1,89],[760,4,89],[760,7,89]]){
 move(1060,48);move(x,pause);
 move(x,2,s);move(1060-length,steps,s);move(x,20,s);
 move(x,22);s++;
}
fs.writeFileSync(path.join(root,'mouse.csv'),rows.join('\n')+'\n');
console.log(s,'cases',id,'frames');
