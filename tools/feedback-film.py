"""Make a silent side-by-side film using actual renderer output and a browser replay."""
import subprocess, sys, csv, struct
from functools import lru_cache
from pathlib import Path
from PIL import Image, ImageFont, ImageDraw

root=Path("build/lab18")
speed=root/"speed"
W,H=1920,1080
paper='#F8F7F2'
ink='#172420'
muted='#56645F'
field='#EAEAEA'
rule='#D4DAD4'
green='#09684C'
yellow='#F8C040'
tones=('#3F5D7B','#865D3C',green)
labels=('网页版','墨爪 1.7','墨爪 1.8')
actions=[('C','复制','捧起两张纸'),('V','粘贴','伸爪把纸贴好'),('X','剪切','咔嚓，剪开纸片'),('S','保存','收进小文件夹'),
         ('Z','撤销','向后拨一下'),('Y','重做','向前拨一下'),('A','全选','框住整只猫'),('F','查找','举起放大镜')]
chapters=[
 ('鼠标瞬移 788 像素','四分之一速','三组画面使用相同的鼠标输入。墨爪 1.8 先加速，接近鼠标时再收步。',66,4),
 ('鼠标快速划过，再折返','三分之一速','自动档会跟上连续快划，鼠标折返时，小猫也随之转身。',78,3),
 ('三档固定速度','半速','同样的 788 像素跳转。三只小猫从同一位置起跑，圆点始终标出真实鼠标位置。',78,2),
 ('左右轻晃，然后向左走','原速','前 4 秒左右轻晃各 13 像素，随后向左移动 142 像素。两版使用相同的输入。',360,1),
 ('复制、粘贴、剪切与保存','原速 / 慢放','长按只播放一次。连续按不同的组合键，小猫会接着做下一个动作。',324,1),
 ('撤销、重做、全选与查找','原速 / 慢放','重做也支持 Ctrl + Shift + Z。可以在「快捷键」页逐个预览或关闭动画。',324,1)]
def records(path):
    with path.open() as file:
        return [{k:float(v) for k,v in row.items()} for row in csv.DictReader(file)]

events=[r for r in records(speed/'mouse.csv') if r['scene']>=0]
index={int(e['id']):j for j,e in enumerate(events)}
scenes=[[e for e in events if e['scene']==s] for s in (1,2)]
def alpha(f,w,h):
    return Image.frombytes('RGBa',(w,h),f.read(4*w*h),'raw','BGRa').convert('RGBA')

class Tape:
    def __init__(self,name):
        self.f=(speed/(name+'.bgra')).open('rb')
        _,_,_,w,h=struct.unpack('<5i',self.f.read(20))
        self.record=20+4*w*h
        data=records(speed/(name+'.csv'))
        assert len(data)==len(events)
        assert all(e['id']==r['id'] and e['ms']==r['ms'] and e['x']==r['x'] and e['y']==r['y'] for e,r in zip(events,data))
    def take(self,n):
        f=self.f;f.seek(self.record*index[n])
        i,x,y,w,h=struct.unpack('<5i',f.read(20))
        assert i==n
        layer=alpha(f,w,h)
        canvas=Image.new('RGB',(1668,450),field)
        canvas.paste(layer,(x,y),layer)
        return canvas

def website(n):
    with Image.open(speed/'web'/f'{n:04d}.png') as image:
        assert image.size==(1668,450)
        return image.convert('RGB')
films=[website,Tape('v17').take,Tape('v18').take]
bands=[Tape(n).take for n in ('slow','middle','fixed')]
motion=[records(root/f'turn{v}.csv') for v in (17,18)]
turn=[(root/f'turn{v}.bgra').open('rb') for v in (17,18)]
assert all((a['time'],a['x'],a['y'])==(b['time'],b['x'],b['y']) for a,b in zip(*motion))
keys=(root/'keys.bgra').open('rb')

@lru_cache(None)
def font(size,bold=False,number=False):
    face='consolab.ttf' if number else 'msyhbd.ttc' if bold else 'msyh.ttc'
    return ImageFont.truetype('C:/Windows/Fonts/'+face,size)
def text(d,x,y,msg,size,color=ink,bold=False,anchor='lm',number=False):
    d.text((x,y),msg,font=font(size,bold,number),fill=color,anchor=anchor)
def logo(d,x,y):
    for dx in (0,34):
        d.ellipse((x+dx,y-14,x+dx+28,y+14),fill=ink,outline=yellow,width=5)
    text(d,x+80,y-1,'墨爪 1.8',31,ink,True)

@lru_cache(None)
def matte(w,h,r):
    m=Image.new('L',(w,h))
    ImageDraw.Draw(m).rounded_rectangle((0,0,w-1,h-1),r,255)
    return m

def dot(d,x,y,r):
    d.ellipse((x-r-2,y-r-2,x+r+2,y+r+2),fill=ink)
    d.ellipse((x-r,y-r,x+r,y+r),fill=yellow,outline='white',width=2)

def base(sec):
    title,tempo,info,*_=chapters[sec]
    panel=Image.new('RGB',(W,H),paper)
    d=ImageDraw.Draw(panel)
    logo(d,61,66)
    text(d,339,64,title,47,ink,True)
    text(d,1857,68,tempo+'    /    60 fps',27,muted,False,'rm')
    d.line((60,126,1860,126),fill=rule,width=2)
    text(d,60,180,info,30,muted)
    text(d,1859,180,f'0{sec+1} / 06',31,green,True,'rm',True)
    if sec<3:
        for j,name in enumerate(('1200','1800','2400') if sec==2 else labels):
            y=220+j*251
            text(d,60,y+96,name,30,tones[j],True)
            text(d,60,y+148,'像素 / 秒' if sec==2 else ('Cat Cursor','旧版','自动档')[j],22,muted)
        text(d,1860,1011,'偏好设置  /  最高速度' if sec==2 else '网页画面来自 cat-cursor-xi.vercel.app',24,muted,False,'rm')
        dot(d,70,1010,8)
        text(d,100,1011,'鼠标位置',24,muted)
    elif sec==3:
        for j in (0,1):
            x=60+j*914
            text(d,x+443,270,labels[j+1],37,tones[j+1],True,'mm')
        dot(d,70,1005,8)
        text(d,100,1005,'鼠标位置     /     统计前 4 秒的左右转向与身体中心横移范围',25,muted)
    else:
        for j in range(4):
            key,name,note=actions[4*(sec-4)+j]
            x=60+456*j
            d.rounded_rectangle((x,250,x+432,917),26,'#FFFDF7',rule,2)
            text(d,x+216,346,name,44,ink,True,'mm')
            text(d,x+216,414,note,28,muted,False,'mm')
        text(d,1859,1005,'仅播放动画，不读取剪贴板',25,muted,False,'rm')
    return panel

@lru_cache(None)
def card(action,k):
    keys.seek((action*60+k)*280*280*4)
    layer=alpha(keys,280,280)
    return layer.resize((332,332),Image.Resampling.LANCZOS)
def render(sec,k,panel):
    im=panel.copy()
    d=ImageDraw.Draw(im)
    if sec<3:
        s=1 if sec==1 else 0
        e=scenes[s][k]
        for j,source in enumerate(bands if sec==2 else films):
            tile=source(int(e['id']))
            x=round((e['x']-e['ox'])*1.5);y=round((e['y']-e['oy'])*1.5)
            dot(ImageDraw.Draw(tile),x,y,9)
            tile=tile.crop((0,34,1668,270))
            im.paste(tile,(192,220+251*j),matte(*tile.size,19))
        t0=scenes[s][8+s]['ms']
        t=round(e['ms']-t0)
        text(d,960,1011,'开始移动前' if t<0 else f'经过 {t} 毫秒',25,ink,True,'mm')
    elif sec==3:
        for j in (0,1):
            p=motion[j][2*k]
            readout=motion[j][min(2*k+1,479)]
            f=turn[j];f.seek(k*4*270*270)
            cat=alpha(f,270,270)
            canvas=Image.new('RGB',(480,296),field)
            ox,oy=286,218
            pos=round(ox+p['centerX']*1.5-135),round(oy+p['centerY']*1.5-151.2)
            canvas.paste(cat,pos,cat)
            dot(ImageDraw.Draw(canvas),round(ox+p['x']*1.5),round(oy+p['y']*1.5),6)
            tile=canvas.resize((886,546),Image.Resampling.LANCZOS)
            left=60+j*914
            im.paste(tile,(left,320),matte(*tile.size,23))
            count=round(readout['turns'])
            label=f"转向 {count} 次     /     横移范围 {readout['spanPx']:.1f} 像素"
            text(d,left+443,924,label,33,tones[j+1],True,'mm')
        text(d,1857,1005,'左右轻晃' if k<240 else '向左移动',27,green,True,'rm')
    else:
        slow=k>=204
        for j in range(4):
            action=4*(sec-4)+j
            t=(k-204)//2 if slow else k-49*j-4
            x=60+456*j
            pose=card(action,t if 0<=t<60 else 0)
            im.paste(pose,(x+50,448),pose)
            key=actions[action][0]
            active=0<=t<44
            d.rounded_rectangle((x+85,793,x+347,870),16,green if active else '#E8EFE8')
            text(d,x+216,831,'Ctrl  +  '+key,34,'white' if active else green,True,'mm')
        text(d,60,1005,'四个动作同时慢放   /   0.5×' if slow else '依次播放   /   1×',27,green,True)
    d.rectangle((60,1052,1859,1057),rule)
    d.rectangle((60,1052,60+round(1800*(k+1)/chapters[sec][3]),1057),green)
    return im

def main():
    if '--draft' in sys.argv:
        for sec,i in enumerate((15,23,24,110,240,240)):
            im=render(sec,i,base(sec))
            im.resize((1120,630),Image.Resampling.LANCZOS).save(root/f'film{sec}.png')
        return
    ff=next(Path('build/video-runtime/imageio_ffmpeg/binaries').glob('ffmpeg-*.exe'),'ffmpeg')
    proc=subprocess.Popen([str(ff),'-hide_banner','-loglevel','error','-y','-f','rawvideo','-framerate','60',
          '-pix_fmt','rgb24','-s',f'{W}x{H}','-i','pipe:0','-an','-c:v','libx264','-threads','6','-preset','veryfast',
          '-crf','15','-pix_fmt','yuv420p','-movflags','+faststart','-metadata','title=墨爪 1.8 | 追赶、转身与快捷键',
          '-metadata','comment=Identical timestamped input replayed in the browser and InkPaw. Silent shortcut previews.',
          str(root/'demo.mp4')],stdin=subprocess.PIPE)
    total=0
    try:
        for sec,(_,_,_,length,repeat) in enumerate(chapters):
            print('section',sec+1,'at',round(total/60,3),flush=True)
            panel=base(sec)
            for k in range(length):
                frame=render(sec,k,panel).tobytes()
                for _ in range(repeat):
                    proc.stdin.write(frame)
                    total+=1
    finally:
        proc.stdin.close()
        assert proc.wait()==0
    print(total,'frames,',round(total/60,4),'seconds')

if __name__=='__main__':main()
