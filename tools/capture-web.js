// A disposable, unmodified Chrome test page. Use browser clock and mouse APIs
// to capture visible frames. No sprites, site code or page internals are used.
const {chromium}=require("playwright");
const fs=require('fs'),path=require('path');
const base=process.argv[2]||'build/lab14',folder=path.join(base,'web');
const wide=process.argv.includes("--wide");
const input=fs.readFileSync(path.join(base,'mouse.csv'),'utf-8').trim().split(/\r?\n/).slice(1);
fs.mkdirSync(folder,{recursive:true});
(async()=>{
const browser=await chromium.launch({channel:'chrome',headless:true});
try{
 const page=await browser.newPage({viewport:{width:1360,height:840},deviceScaleFactor:1.5});
 const initial=new Date();
 await page.clock.install({time:initial});
 await page.goto('https://cat-cursor-xi.vercel.app/',{waitUntil:'networkidle',timeout:28000});
 await page.clock.pauseAt(new Date(+initial+45000));
 await page.clock.runFor(640);
 let x0=-1,y0=-1,b0=0,t=0,chapter=-1;
 const down=['left','right','middle'];
 const log=fs.createWriteStream(path.join(base,'record.log'));
 for (const row of input){
  const [id,ms,s,x,y,b,w,ox,oy]=row.split(',').map(Number);
  if (x!==x0||y!==y0)await page.mouse.move(x,y);
  for(let i=0;i<3;i++){
   const bit=1<<i;
   if((b^b0)&bit)await page.mouse[b&bit?'down':'up']({button:down[i]});
  }
  if (w)await page.mouse.wheel(0,-w);
  await page.clock.runFor(ms-t);t=ms;x0=x;y0=y;b0=b;
  if(s<0)continue;
  if(chapter!==s){
   console.log('chapter',s,'start',id,new Date().toISOString());
   chapter=s;
   await page.screenshot({path:path.join(base,'context-'+s+'.png'),timeout:9000});
  }
  const name=String(id).padStart(4,'0')+'.png';
  const bytes=await page.screenshot({path:path.join(folder,name),clip:{x:ox,y:oy,width:wide?1112:520,height:wide?300:412},timeout:9000});
  log.write(row+','+bytes.length+'\n');
 }
 log.end();
}finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
