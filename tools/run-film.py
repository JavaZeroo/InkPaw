"""Silent comparison of InkPaw desktop builds with a shared synthetic mouse trace."""
import csv
import math
import subprocess
import sys
from functools import lru_cache
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

root = Path("build/lab19")
versions = (18,19)
width, height = 1920,1080
ink, muted = "#172420","#54635E"
green, bronze, gold = "#09684C","#885534","#F8BC39"
paper, rule = "#F8F7F2","#D5DCD5"
accents = {18:bronze,19:green}
labels = {18:"1.8  自动",19:"1.9  自然"}
backgrounds = {18:"#F3EDE3",19:"#E8F0E9"}
fps = 120

def read_tape(v):
    with (root / f"demo{v}.csv").open() as f:
        rows = [dict(idx=i,**{k:float(t) for k,t in row.items()}) for i,row in enumerate(csv.DictReader(f))]
    return [[r for r in rows if r["scene"]==s] for s in range(9)]

tapes = {v:read_tape(v) for v in versions}
for s in range(9):
    assert len(tapes[18][s])==len(tapes[19][s])>0
    for a,b in zip(tapes[18][s], tapes[19][s]):
        assert all(a[k]==b[k] for k in ("frame","time","mouseX","mouseY"))

def flat(r,leg):
    return abs(r[f"foot{leg}Z"]-3.42)<.0005 and r["flight"]<.0005

def shift(r,q,prefix=""):
    x,y = (prefix+"X",prefix+"Y") if prefix else ("x","y")
    return math.hypot(q[x]-r[x],q[y]-r[y])

def samples(rows):
    slip=total=0
    count=0
    for a,b in zip(rows,rows[1:]):
        for n in range(4):
            if flat(a,n) and flat(b,n):
                slip+=shift(a,b,f"foot{n}")
                total+=shift(a,b)
                count+=1
    return count,slip,total,100*slip/total

def trace_contact(v):
    # First near forepaw landing after half a second, for each version.
    rows=tapes[v][0]
    i=next(j for j in range(60,len(rows)) if flat(rows[j],1) and not flat(rows[j-1],1))
    end=next(j for j in range(i+1,len(rows)) if not flat(rows[j],1))-1
    assert end>i
    path=[0.]
    for j in range(i,end):
        path.append(path[-1]+shift(rows[j],rows[j+1],"foot1"))
    return i,end,path

contacts={v:trace_contact(v) for v in versions}
with (root/"support.csv").open("w",newline="") as f:
    report=csv.writer(f)
    report.writerow(["version","scene","contactPairs","slipPx","bodyPxPerPairSum","slipPct","peakSpeed"])
    for v in versions:
        for s,rows in enumerate(tapes[v]):
            count,slip,dist,pct=samples(rows)
            speed=max(math.hypot(r["vx"],r["vy"]) for r in rows)
            report.writerow([v,s,count,round(slip,5),round(dist,5),round(pct,5),round(speed,2)])
        rows=tapes[v][0]
        at=next(r["time"] for r in rows if shift(r,rows[-1])<1)
        i,j,path=contacts[v]
        print(f"{v}: contact {i}-{j}, slide {path[-1]:.4f}, whole run {samples(rows)[3]:.4f}%, arrival {at-.25:.3f}s")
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

chapters=[
    ("横划 720 像素","原速","金色圆点是鼠标。两版同时起跑，观察身体向前的速度和四脚的节奏。",0,150),
    ("前爪落地后，还在滑吗？","慢放 32 倍","两侧均为固定机位。虚线标出这一步的落点，圆点跟随前爪。",0,16*16),
    ("突然折返","原速","鼠标往回走时，小猫先收步转身，再向新目标加速。",1,213),
    ("慢走、加速、收步","原速","四只爪子轮流支撑身体。接近鼠标时，步幅缩小，尾巴逐渐抬起。",2,255),
    ("鼠标瞬间移远 788 像素","半速","大小设为 84 时，自然模式横向最快约 529 像素/秒。鼠标操作照常生效。",7,264),
    ("沿椭圆转一圈","原速","金色圆点沿虚线绕一圈。小猫在弯道里缩短脚掌着地的时间，转过去再迈开。",8,195),
]

def header(part):
    im=Image.new("RGB",(width,height),paper)
    d=ImageDraw.Draw(im)
    for x in (78,116):
        dot(d,x,70,19,ink)
        dot(d,x,70,9,ink,gold,4)
    label(d,157,68,"墨爪   /   InkPaw",29,ink,True)
    label(d,435,69,"跑步与落脚",26,muted)
    label(d,1856,69,"同轨迹回放     /     黑猫     ·     大小 84     ·     平衡",25,muted,False,"rm")
    d.line((60,113,1860,113),rule,2)
    title,rate,desc,_,_=chapters[part]
    label(d,61,180,f"0{part+1}",42,green,True,"lm",True)
    label(d,150,174,title,53,ink,True)
    d.rounded_rectangle((1624,143,1860,211),34,ink)
    label(d,1742,175,rate,28,"white",True,"mm")
    label(d,62,964,desc,29,ink)
    label(d,1857,965,"120 Hz   /   60 fps",25,muted,True,"rm",True)
    return im

def lanes(part):
    im=header(part)
    d=ImageDraw.Draw(im)
    for i,v in enumerate(versions):
        y=245+337*i
        floor=y+234
        d.rounded_rectangle((60,y,1860,y+317),30,backgrounds[v])
        label(d,100,y+83,labels[v],32,accents[v],True)
        label(d,100,y+226,"像素 / 秒",23,muted)
        d.line((277,y+48,277,y+270),"#CAD3CB",2)
        d.line((319,floor,1819,floor),"#B3BEB6",2)
        for x in range(330,1820,31):
            n=(x-330)//31
            d.line((x,floor+3,x,floor+(17 if n%5==0 else 8)),"#AEBBB1",2)
        for x in range(330,1820,155):
            d.line((x,y+39,x,floor-12),"#DBE3DC" if i else "#E9E2D9",1)
    return im

def racing(bg,s,k):
    im=bg.copy()
    d=ImageDraw.Draw(im)
    sc=1.55
    for i,v in enumerate(versions):
        r=tapes[v][s][k]
        y=245+337*i
        floor=y+234
        def pos(x):return round(330+(x-62)*sc)
        cat(im,r,v,pos(r["x"]),floor+sc*(r["y"]-540),sc)
        mx,my=pos(r["mouseX"]),floor+round(sc*(r["mouseY"]-540))
        dot(d,mx,my,14,"white")
        dot(d,mx,my,11,gold,ink,3)
        speed=round(math.hypot(r["vx"],r["vy"]))
        label(d,100,y+164,f"{speed}",63,ink,True,"lm",True)
    return im

def slow(bg,k):
    im=bg.copy()
    for i,v in enumerate(versions):
        rows=tapes[v][0]
        first,last,path=contacts[v]
        r=rows[k]
        sc=2.90
        accent=accents[v]
        board=Image.new("RGB",(884,651),backgrounds[v])
        d=ImageDraw.Draw(board)
        ground=466
        # Both crops and the ruler stay fixed through this chapter.
        focus=475 if v==18 else 273
        def pos(x):return round(442+sc*(x-focus))
        foot=pos(rows[first]["foot1X"])
        footEnd=pos(rows[min(last,max(k,first))]["foot1X"])
        d.line((0,ground,884,ground),"#B1BDB4",2)
        for t in range(-12,13):
            x=round(foot+sc*10*t)
            d.line((x,ground+3,x,ground+(18 if t%5==0 else 10)),"#A4B2A7",2)
        for y in range(109,ground,16):
            d.line((foot,y,foot,y+7),accent,3)
        cat(board,r,v,pos(r["x"]),ground+sc*(r["y"]-540),sc)
        toeX=pos(r["foot1X"])
        toeY=ground+round((r["foot1Y"]-540)*sc)
        if k>=first:
            if abs(foot-footEnd)>1:
                d.line((foot,ground+37,footEnd,ground+37),accent,7)
            for x in (foot,footEnd):
                d.line((x,ground+28,x,ground+46),accent,5)
                dot(d,x,ground+37,6,accent)
            for y in range(ground-20,ground+27,10):
                d.line((foot,y,foot,y+5),accent,3)
        dot(d,toeX,toeY,11,accent if first<=k<=last else "white",ink,2)
        dot(d,toeX,toeY,7,"white" if first<=k<=last else accent)
        phase="准备落地" if k<first else "正在支撑" if k<=last else "已经抬起"
        label(d,36,51,labels[v],33,accent,True)
        label(d,844,49,phase,26,muted,False,"rm")
        label(d,38,580,"本次触地滑动",29,muted)
        value=path[max(0,min(last,k)-first)]
        label(d,740,584,f"{value:.1f}" if k>=first else "—",67,accent,True,"rm",True)
        label(d,840,582,"像素",30,ink,False,"rm")
        box=Image.new("L",board.size,0)
        ImageDraw.Draw(box).rounded_rectangle((0,0,883,650),30,255)
        im.paste(board,(60+i*916,245),box)
    return im

def orbit(bg,j):
    im=bg.copy()
    d=ImageDraw.Draw(im)
    zoom=1.24
    for index,v in enumerate(versions):
        x=60+index*916
        cx=x+442
        cy=645
        tint=accents[v]
        d.rounded_rectangle((x,245,x+884,896),30,backgrounds[v])
        label(d,x+36,295,labels[v],33,tint,True)
        row=tapes[v][8][j]
        velocity=round(math.hypot(row["vx"],row["vy"]))
        label(d,x+844,295,f"{velocity}  像素 / 秒",26,muted,False,"rm")
        for n in range(88):
            w=2*math.pi*n/88
            dot(d,round(cx+zoom*215*math.sin(w)),round(cy-zoom*123*math.cos(w)),3,"#ABB8AC")
        def place(x,y):return round(cx+(x-210)*zoom),round(cy+(y-663)*zoom)
        cat(im,row,v,*place(row["x"],row["y"]),zoom)
        px,py=place(row["mouseX"],row["mouseY"])
        dot(d,px,py,14,"white")
        dot(d,px,py,11,gold,ink,3)
    return im

def scene(part,j):
    bg=backgroundsByPart[part]
    if part==5:
        return orbit(bg,j*2)
    if part==1:
        return slow(bg,58+j//16)
    return racing(bg,chapters[part][3],j if part==4 else 2*j)

backgroundsByPart=[header(i) if i in (1,5) else lanes(i) for i in range(len(chapters))]
frames=sum(c[4] for c in chapters)

def progress(im,n):
    d=ImageDraw.Draw(im)
    for x,length in ((0,1800),(1,round(1800*(n+1)/frames))):
        d.rounded_rectangle((60,1026,60+length,1034),4,green if x else rule)
    return im

def draft():
    for part,times in enumerate(([0,42,94],[0,112,176,208,240],[89],[172,239],[76],[0,44,81,118,153,190])):
        for j in times:
            frame=scene(part,j)
            n=sum(c[4] for c in chapters[:part])+j
            if part==1 and j==176:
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
                if part!=1 or j%16==0:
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
