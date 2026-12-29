"""Create the silent comparison video and stills from measured 60 Hz replays."""
from functools import lru_cache
import subprocess, sys, math
from pathlib import Path
import csv, struct
from PIL import Image,ImageDraw,ImageFont
root=Path('build/lab17')
with (root/'mouse.csv').open() as file:
    paths=[{k:int(v) for k,v in e.items()} for e in csv.DictReader(file)]
events=[e for e in paths if e['scene']>=0]
index={e['id']:i for i,e in enumerate(events)}
C=(780,618)
def web(n):
    return Image.open(root/'web'/('%04d.png'%n)).convert("RGB")
class Source:
    def __init__(self,name):
        self.f=(root/(name+'.bgra')).open('rb')
        self.record=0
    def take(self,n):
        f=self.f
        if not self.record:
            i,x,y,w,h=struct.unpack('<iiiii',f.read(20))
            self.record=20+4*w*h
        f.seek(self.record*index[n]);i,x,y,w,h=struct.unpack('<iiiii',f.read(20))
        assert i==n
        raw=f.read(w*h*4)
        im=Image.frombytes('RGBa',(w,h),raw,'raw','BGRa').convert('RGBA')
        tile=Image.new('RGB',C,(234,234,234))
        tile.paste(im,(x,y),im)
        return tile

def telemetry(name):
    with (root/(name+'.csv')).open() as f:
        data=[{k:float(v) for k,v in e.items()} for e in csv.DictReader(f)]
    assert len(data)==len(events)
    assert all(r['id']==e['id'] and r['ms']==e['ms'] for r,e in zip(data,events))
    return {int(r['id']):r for r in data}

scenes=[[e['id'] for e in events if e['scene']==s] for s in range(9)]
streams=[web,Source('v16').take,Source('v17').take]
tables=[{},telemetry('v16'),telemetry('v17')]
for i in index:
    for key in ('bodyYaw','centerX','centerY'):
        assert tables[1][i][key]==tables[2][i][key],(i,key)

W,H=1920,1080
paper='#F8F7F2'
ink='#172420'
muted='#56645F'
field='#EAEAEA'
rule='#D4DAD4'
green='#09684C'
yellow='#F8C040'
labels=('网页实录','墨爪 1.6','墨爪 1.7')
tones=('#3F5D7B','#865D3C',green)
sides=('侧身','斜背向你','背向你')
sections=[
 ('坐下时，回头看你','同一段鼠标轨迹，分别在网页和两个桌面版本中回放。','原速',1,[(0,0),(1,0),(2,0)]),
 ('身体不转，只转头','侧坐时留一点侧脸，趴下时再低头。背向你时，小猫从肩膀一侧回望。','半速',2,[(2,2),(2,3),(2,4)]),
 ('轻轻移动鼠标，叫醒小猫','沿原来的方向轻推鼠标。小猫睁眼、抬头，再顺着身体的方向伸懒腰。','原速',1,[(2,6),(2,7),(2,8)])]
# Fixed 232 x 232 viewports. The web and desktop share a common crop.
# Keep the same crop when waking to preserve the real head trajectory.
centres={0:(474,265),2:(326,268),3:(357,285),4:(398,292)}
def crop(ver,s,k):
    n=scenes[s][k]
    x,y=centres[s-4 if s>4 else s]
    return streams[ver](n).crop((x-116,y-116,x+116,y+116))
def angle(a,b):
    return abs(math.degrees(math.remainder(a-b,math.tau)))
@lru_cache(None)
def font(size,bold=False,number=False):
    face='consolab.ttf' if number else 'msyhbd.ttc' if bold else 'msyh.ttc'
    return ImageFont.truetype('C:/Windows/Fonts/'+face,size)
def text(d,x,y,msg,size,color=ink,bold=False,anchor='lm',number=False):
    d.text((x,y),msg,font=font(size,bold,number),fill=color,anchor=anchor)
def logo(d,x,y):
    for dx in (0,34):
        d.ellipse((x+dx,y-14,x+dx+28,y+14),fill=ink,outline=yellow,width=5)
    text(d,x+80,y-1,'墨爪 1.7',31,ink,True)
def left(j):
    return 60+608*j
def base(sec):
    title,note,tempo,repeat,sources=sections[sec]
    board=Image.new('RGB',(W,H),paper)
    d=ImageDraw.Draw(board)
    logo(d,61,58)
    text(d,1858,58,f'{tempo}    /    60 fps',29,muted,False,'rm')
    text(d,60,146,title,59,ink,True)
    text(d,1858,152,f'0{sec+1} / 03',36,green,True,'rm',True)
    d.line((60,198,1860,198),fill=rule,width=2)
    for j,(ver,s) in enumerate(sources):
        x=left(j)
        text(d,x+292,244,(sides if sec else labels)[j],36,tones[ver],True,'mm')
        d.rounded_rectangle((x,293,x+583,876),radius=22,fill=field)
        if ver==0:
            text(d,x+292,919,'cat-cursor-xi.vercel.app',30,muted,False,'mm')
        else:
            text(d,x+40,919,'身体转向',26,muted)
            text(d,x+304,919,'头部转角',26,muted)
    d.line((60,960,1860,960),fill=rule,width=2)
    text(d,60,1013,note,30,ink)
    return board

@lru_cache(None)
def matte(size):
    alpha=Image.new('L',(size,size),0)
    ImageDraw.Draw(alpha).rounded_rectangle((0,0,size-1,size-1),radius=22,fill=255)
    return alpha
def render(sec,k,board):
    im=board.copy()
    d=ImageDraw.Draw(im)
    sources=sections[sec][-1]
    for j,(ver,s) in enumerate(sources):
        x=left(j)
        frame=crop(ver,s,k).resize((584,584),Image.Resampling.LANCZOS)
        im.paste(frame,(x,293),matte(584))
        if ver:
            initial=tables[ver][scenes[s-4 if s>4 else s][0]]
            row=tables[ver][scenes[s][k]]
            body=angle(initial['bodyYaw'],row['bodyYaw'])
            head=angle(row['bodyYaw'],row['faceYaw'])
            text(d,x+263,921,f'{body:.1f}°',35,ink,True,'rm',True)
            text(d,x+548,921,f'{head:.1f}°',35,tones[ver],True,'rm',True)
    passed=(k+1)/len(scenes[s])
    text(d,1858,1014,f'{(k+1)/60:.2f} s',29,muted,True,'rm',True)
    d.rectangle((60,1060,1859,1064),fill=rule)
    d.rectangle((60,1060,60+round(1799*passed),1064),fill=green)
    return im
def chart():
    im=Image.new('RGB',(W,1240),paper)
    d=ImageDraw.Draw(im)
    logo(d,61,60)
    text(d,320,58,'回头与入睡',44,ink,True)
    text(d,1858,62,'相同鼠标轨迹    /    同步取帧',27,muted,False,'rm')
    d.line((60,116,1860,116),fill=rule,width=2)
    for row,label in enumerate(labels):
        cy=358+326*row
        text(d,60,cy-17,label,33,tones[row],True)
        text(d,60,cy+28,('Cat Cursor','调整前','调整后')[row],25,muted)
    for j,(k,label) in enumerate([(26,'停下'),(66,'回头'),(103,'坐稳'),(155,'趴下'),(232,'睡着')]):
        x=244+326*j
        text(d,x+155,160,label,30,ink,True,'mm')
        for row in range(3):
            tile=crop(row,0,k).resize((310,310),Image.Resampling.LANCZOS)
            im.paste(tile,(x,203+326*row),matte(310))
    text(d,60,1202,'桌面版在回放中使用 2 秒入睡，保持原有身体朝向。',25,muted)
    text(d,1858,1202,'网页画面来自 cat-cursor-xi.vercel.app',25,muted,False,'rm')
    im.save(root/'lookback.png')

def main():
    chart()
    if '--draft' in sys.argv:
        for sec,k in enumerate((93,173,89)):
            preview=render(sec,k,base(sec))
            preview.resize((1120,630),Image.Resampling.LANCZOS).save(root/f'look{sec}.png')
        return
    ff=next(Path('build/video-runtime/imageio_ffmpeg/binaries').glob('ffmpeg-*.exe'),'ffmpeg')
    proc=subprocess.Popen([str(ff),'-hide_banner','-loglevel','error','-y','-f','rawvideo','-framerate','60',
          '-pix_fmt','rgb24','-s',f'{W}x{H}','-i','pipe:0','-an','-c:v','libx264','-threads','6','-preset','veryfast',
          '-crf','15','-pix_fmt','yuv420p','-movflags','+faststart','-metadata','title=墨爪 1.7 | 回头与入睡',
          '-metadata','comment=Browser capture and InkPaw 1.6 / 1.7 replay. Fixed viewport and identical motion input.',
          str(root/'comparison.mp4')],stdin=subprocess.PIPE)
    total=0
    try:
        for sec,(_,_,_,repeat,sources) in enumerate(sections):
            print('section',sec+1,'at',round(total/60,3),flush=True)
            back=base(sec)
            frames=len(scenes[sources[0][1]])
            for k in range(frames):
                frame=render(sec,k,back).tobytes()
                for _ in range(repeat):
                    proc.stdin.write(frame)
                    total+=1
    finally:
        proc.stdin.close()
        assert proc.wait()==0
    print(total,'frames,',round(total/60,4),'seconds')

if __name__=='__main__':
    main()
