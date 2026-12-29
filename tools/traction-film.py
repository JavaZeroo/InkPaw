"""Silent comparison of InkPaw desktop builds with a shared synthetic mouse trace."""
import csv
import math
import subprocess
import sys
from functools import lru_cache
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

root = Path("build/lab20")
versions = (19,191,20,201)
width, height = 1920,1080
ink, muted = "#172420","#54635E"
green, bronze, gold = "#09684C","#885534","#F8BC39"
paper, rule = "#F8F7F2","#D5DCD5"
accents = {19:"#566565",191:bronze,20:"#2456A0",201:green}
labels = {19:"1.9  自然",191:"1.9  紧跟",20:"1.10  自然",201:"1.10  紧跟"}
backgrounds = {19:"#E9EEED",191:"#F5ECDF",20:"#E9EFF8",201:"#E3F0E9"}
fps = 120

def read_tape(v):
    with (root / f"demo{v}.csv").open() as f:
        rows = [dict(idx=i,**{k:float(t) for k,t in row.items()}) for i,row in enumerate(csv.DictReader(f))]
    return [[r for r in rows if r["scene"]==s] for s in range(11)]

tapes = {v:read_tape(v) for v in versions}
for s in range(11):
    for v in versions:
        assert len(tapes[v][s])==len(tapes[20][s])>0
        for a,b in zip(tapes[20][s],tapes[v][s]):
            assert all(a[k]==b[k] for k in ("frame","time","mouseX","mouseY"))

def flat(r,leg):
    return abs(r[f"foot{leg}Z"]-3.42)<.0005 and r["flight"]<.0005

def shift(r,q,prefix=""):
    x,y = (prefix+"X",prefix+"Y") if prefix else ("x","y")
    return math.hypot(q[x]-r[x],q[y]-r[y])

def samples(rows):
    slip=total=peak=0
    count=0
    for a,b in zip(rows,rows[1:]):
        for n in range(4):
            if flat(a,n) and flat(b,n):
                d=shift(a,b,f"foot{n}")
                peak=max(peak,d)
                slip+=d
                total+=shift(a,b)
                count+=1
    return count,slip,total,100*slip/max(.00001,total),peak

with (root/"support.csv").open("w",newline="") as f:
    report=csv.writer(f)
    report.writerow(["version","preset","scene","contactPairs","slipPx","bodyPxPerPairSum","slipPct","peakSpeed","maxSlipPx"])
    for v in versions:
        for s,rows in enumerate(tapes[v]):
            count,slip,dist,pct,peak=samples(rows)
            speed=max(math.hypot(r["vx"],r["vy"]) for r in rows)
            report.writerow(["1.10" if v in (20,201) else "1.9","quick" if v>100 else "natural",s,count,round(slip,5),round(dist,5),round(pct,5),round(speed,2),round(peak,6)])
        rows=tapes[v][0]
        at=next(r["time"] for r in rows if shift(r,rows[-1])<1)
        peak=max(samples(a)[4] for a in tapes[v])
        print(f"{v}: maximum {peak:.6f} px, horizontal slip {samples(rows)[3]:.5f}%, arrived {at-.25:.3f}s")
        if v in (20,201):
            assert peak < .0025
if "--stats" in sys.argv:
    sys.exit(0)

streams={v:(root/f"demo{v}.bgra").open("rb") for v in versions}
for v,f in streams.items():
    assert f.seek(0,2)==336*368*4*sum(map(len,tapes[v]))

@lru_cache(maxsize=20)
def sprite(v,j,scale):
    f=streams[v]
    f.seek(j*336*368*4)
    rgba=Image.frombytes("RGBa",(336,368),f.read(336*368*4),"raw","BGRa")
    return rgba.resize((round(168*scale),round(184*scale)),Image.Resampling.LANCZOS).convert("RGBA")

@lru_cache(None)
def font(n,bold=False,numeric=False):
    face=("consolab.ttf" if bold else "consola.ttf") if numeric else ("msyhbd.ttc" if bold else "msyh.ttc")
    return ImageFont.truetype("C:/Windows/Fonts/"+face,n)

def label(d,x,y,t,n=26,color=ink,bold=False,align="lm",num=False):
    d.text((x,y),t,font=font(n,bold,num),anchor=align,fill=color)

def dot(d,x,y,r,fill,border=None,w=1):
    d.ellipse((x-r,y-r,x+r,y+r),fill,outline=border,width=w)

def cat(im,r,v,x,y,scale):
    obj=sprite(v,r["idx"],scale)
    im.paste(obj,(round(x-84*scale),round(y-102*scale)),obj)


# Each scene is driven by one time index, including the two 120 Hz closeups.
# The camera is stationary while a foot is on the floor.
chapters=[
    ("快速横移 720 像素","原速","金色圆点是鼠标。三只小猫同时出发，数字显示身体的实时速度。",0,150),
    ("起跑时，前爪踩在哪里？","慢放 60 倍","两边同时放大第 30 到 36 帧。虚线是前爪起点，圆环跟着脚掌。",0,240),
    ("突然折返","原速","观察鼠标回头的那一刻。新版先收步转身，再朝新的方向加速。",1,213),
    ("转身的 33 毫秒","慢放 72 倍","两边都是第 160 到 164 帧。支撑脚保持原位，等身体转过来再抬起。",1,216),
    ("按住拖动，再反向拉回","半速","鼠标在前方停下后，小猫减速伸爪，抓住目标再用后腿蹬地。",9,378),
    ("追赶中点击","半速","金色圆点外的波纹表示点击。注意拍爪时支撑脚的位置，以及收爪后的第一步。",10,240),
    ("绕弯和变向","原速","三条虚线是同一段鼠标轨迹。侧跑、纵跑和斜跑都按实际位移换脚。",8,195),
    ("自然档提速了多少？","半速","同样跳转 788 像素，上方是旧版自然。新版的悠闲档保留了这个速度。",7,264),
]
frames=sum(c[-1] for c in chapters)
def group(part):
    return (19 if part==7 else 191,20,201)

@lru_cache(None)
def canvas(part):
    title,rate,caption,s,_=chapters[part]
    im=Image.new("RGB",(width,height),paper)
    d=ImageDraw.Draw(im)
    label(d,65,55,f"INKPAW     {part+1:02d} / {len(chapters):02d}",24,green,True,num=True)
    label(d,65,119,title,56,ink,True)
    label(d,66,186,caption,29,muted)
    label(d,1855,57,"大小 84    /    120 Hz 采样    /    同步回放",23,muted,False,"rm")
    rl=font(25,True).getlength(rate)+54
    d.rounded_rectangle((1858-rl,109,1858,165),28,ink)
    label(d,1858-rl*.5,136,rate,25,paper,True,"mm")
    if part in (1,3,6):return im
    for lane,v in enumerate(group(part)):
        top=229+lane*255
        d.rounded_rectangle((60,top,1860,top+239),24,backgrounds[v])
        label(d,100,top+53,labels[v],33,accents[v],True)
        label(d,103,top+188,"像素 / 秒",22,muted)
        d.line((327,top+40,327,top+199),"#C6D0CC",2)
        if s!=10:
            y=top+187
            d.line((373,y,1815,y),"#C8D2CE",2)
            for x in range(384,1815,44):
                d.line((x,y,x,y+9),"#AAB9B3",2)
    return im

def marker(d,x,y,click=False):
    dot(d,x,y,12,ink)
    dot(d,x,y,9,gold)
    if click:
        for r in (21,31):
            d.ellipse((x-r,y-r,x+r,y+r),outline="#D89511",width=3)

def race(part,j):
    im=canvas(part).copy()
    d=ImageDraw.Draw(im)
    s=chapters[part][3]
    for lane,v in enumerate(group(part)):
        top=229+lane*255
        r=tapes[v][s][j]
        k=1.52 if s!=10 else .84
        offset=475 if s!=10 else 759
        y=top+134 if s!=10 else top+120
        at=lambda x,y0: (offset+k*(x-162),y+k*(y0-500))
        if s==10:
            track=[at(q['mouseX'],q['mouseY']) for q in tapes[v][s]]
            d.line(track,"#B8C6BE",2)
        x,cy=at(r["x"],r["y"])
        cat(im,r,v,x,cy,k)
        mx,my=at(r["mouseX"],r["mouseY"])
        marker(d,mx,my,s==10 and 74<=j<=101)
        speed=math.hypot(r["vx"],r["vy"])
        label(d,100,top+121,f"{round(speed):>4}".lstrip(),58,ink,True,num=True)
    return im

def closeup(part,j):
    im=canvas(part).copy()
    d=ImageDraw.Draw(im)
    start,count,period=(30,6,30) if part==1 else (160,4,36)
    step=min(j//period,count)
    s=chapters[part][3]
    for lane,v in enumerate((191,201)):
        x0=60+lane*913
        d.rounded_rectangle((x0,230,x0+887,985),26,backgrounds[v])
        label(d,x0+46,292,labels[v],38,accents[v],True)
        label(d,x0+835,292,f"+{1000*step/120:.1f} ms",30,muted,True,"rm",True)
        track=tapes[v][s]
        first,r=track[start],track[start+step]
        assert all(flat(row,1) for row in track[start:start+count+1])
        k=4.25 if part==1 else 4.5
        # Camera centered once at the beginning of this interval.
        ox=x0+(366 if part==1 else 528)
        oy=598
        def pos(row,x="x",y="y"):
            return ox+k*(row[x]-first["x"]),oy+k*(row[y]-first["y"])
        x,cy=pos(r)
        ax,ay=pos(first,"foot1X","foot1Y")
        fx,fy=pos(r,"foot1X","foot1Y")
        d.line((x0+42,ay,x0+845,ay),"#B5C6C0",2)
        cat(im,r,v,x,cy,k)
        for z in range(round(ay)-66,round(ay)+91,16):
            d.line((ax,z,ax,z+8),accents[v] if z>ay else "#FDBD39",4)
        if step and abs(ax-fx)>2:
            d.line((ax,ay,fx,fy),gold,5)
        dot(d,ax,ay,6,"#FFF7D7",ink,2)
        dot(d,fx,fy,18,None,gold,6)
        dot(d,fx,fy,10,None,ink,2)
        d.line((x0+44,850,x0+843,850),"#BCCAC4",2)
        label(d,x0+49,912,"前爪位移",30,muted,True)
        label(d,x0+739,909,f"{shift(r,first,'foot1'):.2f}",56,accents[v],True,"rm",True)
        label(d,x0+835,911,"像素",29,muted,False,"rm")
    return im

def orbit(j):
    im=canvas(6).copy()
    d=ImageDraw.Draw(im)
    for i,v in enumerate(group(6)):
        s=8
        x0=60+606*i
        d.rounded_rectangle((x0,230,x0+587,985),24,backgrounds[v])
        label(d,x0+38,293,labels[v],35,accents[v],True)
        pos=lambda x,y: (x0+293+1.02*(x-210),626+1.02*(y-663))
        r=tapes[v][s][j]
        for q in tapes[v][s][30:285:4]:
            dot(d,*pos(q['mouseX'],q['mouseY']),3,"#A0B3A9")
        cat(im,r,v,*pos(r["x"],r["y"]),1.02)
        marker(d,*pos(r["mouseX"],r["mouseY"]))
        label(d,x0+42,905,"实时速度",24,muted)
        label(d,x0+430,903,str(round(math.hypot(r["vx"],r["vy"]))),42,ink,True,"rm",True)
        label(d,x0+545,905,"像素 / 秒",23,muted,False,"rm")
    return im

def scene(part,j):
    if part in (1,3):return closeup(part,j)
    if part==6:return orbit(j*2)
    return race(part,j*(2 if part in (0,2) else 1))

def progress(im,n):
    d=ImageDraw.Draw(im)
    total=0
    for i,entry in enumerate(chapters):
        a,b=total,total+entry[-1]
        total=b
        lo,hi=60+1800*a/frames,60+1800*b/frames-6
        d.rounded_rectangle((lo,1024,hi,1033),4,rule)
        if n>=a:
            d.rounded_rectangle((lo,1024,lo+(hi-lo)*min(1,(n+1-a)/(b-a)),1033),4,green)
    return im

def draft():
    for part,times in enumerate(([0,54,108],[0,184],[84],[156],[75,113,240],[71,93,121],[55,103,164],[118,216])):
        for j in times:
            frame=scene(part,j)
            n=sum(c[4] for c in chapters[:part])+j
            if part==1 and j==184:
                frame.save(root/"paw.png")
            progress(frame,n).resize((1152,648),Image.Resampling.LANCZOS).save(root/f"draft-{part}-{j}.png")

def encode():
    ff=next(Path("build/video-runtime/imageio_ffmpeg/binaries").glob("ffmpeg-*.exe"),"ffmpeg")
    args=[str(ff),"-v","error","-y","-f","rawvideo","-pix_fmt","rgb24","-s","1920x1080",
          "-r","60","-i","-","-an","-c:v","libx264","-threads","6","-preset","veryfast",
          "-crf","15","-pix_fmt","yuv420p","-movflags","+faststart",str(root/"demo.mp4")]
    n=0
    with subprocess.Popen(args,stdin=subprocess.PIPE) as proc:
        for part,entry in enumerate(chapters):
            base=None
            for j in range(entry[-1]):
                if part not in (1,3) or j%(30 if part==1 else 36)==0:
                    base=scene(part,j)
                proc.stdin.write(progress(base.copy(),n).tobytes())
                n+=1
            print(f"Chapter {part+1} done at {n/60:.2f}s",flush=True)
        proc.stdin.close()
        if proc.wait()!=0:raise RuntimeError("FFmpeg failed")
    assert n==frames
    print(f"Wrote {n} frames, {n/60:.2f} seconds")

try:
    if "--draft" in sys.argv:
        draft()
    else:
        encode()
finally:
    for stream in streams.values():
        stream.close()
