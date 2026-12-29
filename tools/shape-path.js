// Only synthetic input is sent to the empty central portion of the playground.
// Sparse sampling keeps the original 60 Hz time base during long rests.
const fs=require('fs'),path=require('path');
const folder=process.argv[2]||'build/lab16';
fs.mkdirSync(folder,{recursive:true});
let x=600,y=406;const rows=[];
function point(X=x,Y=y,s=-1,b=0){
 const id=rows.length;x=Math.round(X);y=Math.round(Y);
 rows.push([id,Math.round((id+1)*1000/60),s,x,y,b,0,356,197]);
}
function hold(n,s=-1,b=0,every=1){
 for(let i=0;i<n;i++)point(x,y,i%every===0?s:-1,b);
}
function move(X,Y,n,s=-1,soft=false){
 const l=x,t=y;
 for(let i=1;i<=n;i++){
    const u=i/n,k=soft?u*u*(3-2*u):u;
    point(l+(X-l)*k,t+(Y-t)*k,s);
 }
}
if(process.argv.includes('--rest')){
 // Short second take. Enter from the right so the idle poses can be
 // compared in a common direction without mirroring any footage.
 hold(95);
 move(817,401,45,-1,true);hold(39);
 move(620,427,83);
 hold(75);hold(110,0,0,2);
 hold(600,-1);hold(190,1,0,5);
}else{
hold(145);
for(let i=0;i<5;i++){
 const t=[0,1,2,4,6][i]*Math.PI/4;
 move(626-159*Math.sin(t),424-159*Math.cos(t),32,-1,true);
 hold(32);move(626,424,60);
 hold(23);hold(28,i);
 if(i===4){hold(129,-1);hold(53,5);}
}
move(477,436,43,-1,true);hold(57);
move(742,436,171,6);hold(39,6);
move(845,435,33);hold(58);
move(470,435,32,7);hold(37,7);
move(620,428,51);hold(28);hold(12,8);hold(5,8,1);hold(31,8);
hold(150,9,0,5);hold(242,9,0,20);hold(355,9,0,14);hold(130,9,0,3);hold(270,9,0,30);
}
const out=['id,ms,scene,x,y,buttons,wheel,ox,oy',...rows.map(r=>r.join(','))];
fs.writeFileSync(path.join(folder,'mouse.csv'),out.join('\n')+'\n');
console.log('trace',rows.length,'kept',rows.filter(r=>r[2]>=0).length);
