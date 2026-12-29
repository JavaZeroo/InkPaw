"""Make the silent pet demo from a native, offscreen render. Run from the project root."""
import struct
import subprocess
from functools import lru_cache
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

root = Path("build/lab22")
ffmpeg = next(Path("build/video-runtime/imageio_ffmpeg/binaries").glob("ffmpeg-*.exe"), "ffmpeg")
size = (1280,720)
rate = 60
end = 14*rate
ink, muted, accent = "#1c251f", "#606962", "#65a34c"
chapters = [(0,"慢走"),(147,"左键拍爪"),(192,"奔跑折返"),(318,"长按拖动"),
            (468,"复制粘贴"),(568,"回头入睡"),(720,"唤醒")]

@lru_cache(None)
def font(n, bold):
    return ImageFont.truetype("C:/Windows/Fonts/"+("msyhbd.ttc" if bold else "msyh.ttc"),n)

def label(d,xy,s,n,bold=False,color=ink,anchor="lm"):
    d.text(xy,s,font=font(n,bold),fill=color,anchor=anchor)

def base_frame():
    im=Image.new("RGB",size,"#FDFDFB")
    d=ImageDraw.Draw(im)
    d.rounded_rectangle((48,117,1231,582),37,fill="#EAF1E7")
    for x in range(84,1203,32):
        for y in range(154,558,32):
            d.ellipse((x-1,y-1,x+1,y+1),fill="#D2DECC")
    for x,y,r in [(79,62,24),(99,43,9),(62,83,6)]:
        d.polygon([(x,y-r),(x+.24*r,y-.24*r),(x+r,y),(x+.24*r,y+.24*r),
                   (x,y+r),(x-.24*r,y+.24*r),(x-r,y),(x-.24*r,y-.24*r)],fill=accent)
    label(d,(122,61),"罗小黑",43,True)
    label(d,(287,64),"桌宠预览",24,False,muted)
    label(d,(1211,63),"墨爪  InkPaw  1.11",25,True,ink,"rm")
    return im

def chapter(base,active):
    im=base.copy()
    d=ImageDraw.Draw(im)
    for j,(_,name) in enumerate(chapters):
        x=58+j*168
        d.rounded_rectangle((x,618,x+154,623),3,fill=accent if j<active else "#DFE5DD")
        label(d,(x+77,661),name,24,j==active,ink if j==active else muted,"mm")
    return im

@lru_cache(None)
def marker(held,pulse):
    im=Image.new("RGBA",(240,240))
    d=ImageDraw.Draw(im)
    if pulse:
        r=49+3*pulse
        d.ellipse((120-r,120-r,120+r,120+r),outline=(220,91,24,210-9*pulse),width=8)
    r=23 if held else 27
    d.ellipse((120-r-11,120-r-11,120+r+11,120+r+11),fill="#FFFFFF")
    d.ellipse((120-r,120-r,120+r,120+r),fill="#DC452C" if held else "#FA8F18",outline="#AC500E",width=3)
    return im.resize((60,60),Image.Resampling.LANCZOS)

def main():
    base=base_frame()
    cards=[chapter(base,j) for j in range(len(chapters))]
    command=[ffmpeg,"-v","error","-y","-f","rawvideo","-pix_fmt","rgb24","-s","1280x720","-r",str(rate),
             "-i","-","-an","-c:v","libx264","-threads","6","-preset","veryfast","-crf","15",
             "-pix_fmt","yuv420p","-movflags","+faststart",root/"preview.mp4"]
    with subprocess.Popen([root/"xiaohei-demo.exe"],stdout=subprocess.PIPE) as source, \
            subprocess.Popen(command,stdin=subprocess.PIPE) as video:
        # A short orthographic turn sheet with the character's own
        # idle motion. All poses originate in the same renderer as the EXE.
        intro=base.copy()
        draw=ImageDraw.Draw(intro)
        draw.rounded_rectangle((48,117,1231,582),37,fill="#EFF1EE")
        for y in (180,203,240,333,363,416,478):
            for x in range(72,1212,17):
                draw.line((x,y,x+9,y),fill="#CDD2CB",width=1)
        for x,s in zip((254,637,1016),("正面","侧面","背面")):
            label(draw,(x,532),s,24,True,ink,"mm")
        label(draw,(640,646),"绿耳朵   ·   白眼黑瞳   ·   长尾巴",24,False,muted,"mm")
        for i in range(144):
            frame=intro.copy()
            for x in (254,629,1016):
                raw=source.stdout.read(420*456*4)
                pet=Image.frombytes("RGBa",(420,456),raw,"raw","BGRa").convert("RGBA")
                a,b,c,d=pet.getbbox()
                assert a>0 and b>0 and c<420 and d<456
                frame.paste(pet,(x-210,113),pet)
            video.stdin.write(frame.tobytes())
            if not i:frame.save(root/"opening.png")
        prev=False
        pulse=0
        highest=[0.]*8
        for n in range(end):
            x,y,mx,my,down,*state=struct.unpack("<13f",source.stdout.read(52))
            highest=[max(u,v) for u,v in zip(highest,state)]
            raw=source.stdout.read(420*456*4)
            pet=Image.frombytes("RGBa",(420,456),raw,"raw","BGRa").convert("RGBA")
            a,b,c,d=pet.getbbox()
            assert a>0 and b>0 and c<420 and d<456
            assert x+a>48 and x+c<1231 and y+b>117 and y+d<582
            j=max(k for k,(start,_) in enumerate(chapters) if n>=start)
            active=cards[j].copy()
            active.paste(pet,(int(x),int(y)),pet)
            pulse=1 if down and not prev else pulse+1 if 0<pulse<19 else 0
            prev=bool(down)
            dot=marker(prev,pulse)
            active.paste(dot,(round(mx)-30,round(my)-30),dot)
            dr=ImageDraw.Draw(active)
            start=chapters[j][0]
            stop=chapters[j+1][0] if j+1<len(chapters) else end
            left=58+168*j
            progress=round(154*(n+1-start)/(stop-start))
            dr.rounded_rectangle((left,618,left+max(6,progress),623),3,fill=accent)
            if 473<=n<568:
                dr.rounded_rectangle((925,169,1087,222),14,fill="#FCFFFA",outline="#97BB83",width=2)
                label(dr,(1006,194),"Ctrl + C" if n<525 else "Ctrl + V",23,True,ink,"mm")
            video.stdin.write(active.tobytes())
            if n in (0,84,165,210,270,425,490,542,592,685,738,811):
                active.save(root/f"frame{n}.png")
        video.stdin.close()
        assert source.stdout.read(1)==b""
        assert source.wait()==0 and video.wait()==0
        assert min(highest)>.75,highest
        print("Verified 984 frames, complete motion states, visible bounds and 60 fps export.")

if __name__=="__main__":
    main()
