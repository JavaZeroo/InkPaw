// Motion replay only. No real keyboard, desktop or pointer data is recorded.
const fs=require('fs'), path=require('path');
const folder=process.argv[2]||'build/lab17';
fs.mkdirSync(folder,{recursive:true});
let x=600,y=406;
const output=['id,ms,scene,x,y,buttons,wheel,ox,oy'];
function frame(X=x,Y=y,s=-1){
  const n=output.length-1;
  x=Math.round(X);y=Math.round(Y);
  output.push([n,Math.round((n+1)*1000/60),s,x,y,0,0,356,197].join(','));
}
function hold(count,s=-1){
  for(let i=0;i<count;++i)frame(x,y,s);
}
function move(X,Y,count,soft=false){
  const a=x,b=y;
  for(let i=1;i<=count;i++){
    let u=i/count;
    if(soft)u=u*u*(3-2*u);
    frame(a+(X-a)*u,b+(Y-b)*u);
  }
}
// Same approach as the 1.6 sitting and sleeping stills, sampled at 60 Hz.
hold(95);move(817,401,45,true);hold(39);move(620,427,83);
hold(23);hold(269,0);
if(!process.argv.includes('--web')){
  // Head-on, profile, diagonally away and directly away.
  for(let i=0;i<4;++i){
    const yaw=[0,Math.PI/2,3*Math.PI/4,Math.PI][i];
    move(620-175*Math.sin(yaw),427-175*Math.cos(yaw),53,true);
    hold(51);move(620,427,73);
    hold(19);hold(247,1+i);
    // A small nudge along the original path. Keep the entire stretch
    // and the first standing frames before the next approach.
    frame(x+6*Math.sin(yaw),y+6*Math.cos(yaw),5+i);hold(181,5+i);
  }
}
fs.writeFileSync(path.join(folder,'mouse.csv'),output.join('\n')+'\n');
console.log(output.length-1,'steps');
