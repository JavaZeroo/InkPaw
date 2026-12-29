"""Body and steering diagnostics. Run in the project root after both replays."""
from pathlib import Path
from functools import lru_cache
import csv, struct, subprocess, sys
from PIL import Image, ImageDraw, ImageFont

root=Path('build/lab16')
W,H=1920,1080
paper='#f8f7f2'
ink='#1e2624'
muted='#626a67'
field='#eaeaea'
rule='#d8dcd7'
olive='#12654b'
labels=('网页实录','调整前','调整后')
versions=('Cat Cursor','墨爪 1.5','墨爪 1.6')
tints=('#e2eafa','#f1e8de','#d7f0e2')
tones=('#335b88','#855630',olive)

def table(path):
    with path.open(encoding='utf-8-sig') as file:
        return list(csv.DictReader(file))

class Replay:
    def __init__(self,folder,name,records):
        self.f=(folder/(name+'.bgra')).open('rb')
        self.index={int(e['id']):i for i,e in enumerate(records)}
        i,x,y,w,h=struct.unpack('<iiiii',self.f.read(20))
        self.stride=20+w*h*4

    def take(self,n):
        self.f.seek(self.stride*self.index[n])
        k,x,y,w,h=struct.unpack('<iiiii',self.f.read(20))
        assert k==n
        pixels=self.f.read(w*h*4)
        patch=Image.frombytes('RGBa',(w,h),pixels,'raw','BGRa').convert('RGBA')
        tile=Image.new('RGB',(780,618),field)
        tile.paste(patch,(x,y),patch)
        return tile

class PathSet:
    def __init__(self,folder,actions=False):
        self.folder=folder
        self.actions=actions
        if actions:
            self.tracks=[table(folder/f'actions{v}.csv') for v in (15,16)]
            self.events=self.tracks[0]
            assert len(self.events)==len(self.tracks[1])
            for a,b in zip(*self.tracks):
                assert all(a[k]==b[k] for k in ('id','scene','frame','x','y','button'))
            names=('actions15','actions16')
        else:
            self.events=[e for e in table(folder/'mouse.csv') if int(e['scene'])>=0]
            names=('v15','v16')
        self.readers=[Replay(folder,v,self.events) for v in names]
        self.scenes={}
        for e in self.events:
            self.scenes.setdefault(int(e['scene']),[]).append(e)

    def frames(self,s,k):
        n=int(self.scenes[s][k]['id'])
        items=[r.take(n) for r in self.readers]
        if not self.actions:
            with Image.open(self.folder/'web'/('%04d.png'%n)) as f:
                items.insert(0,f.convert('RGB'))
        return items

    def pointer(self,s,k):
        e=self.scenes[s][k]
        if self.actions:return (float(e['x']),float(e['y']),int(e['button']))
        return ((int(e['x'])-int(e['ox']))*1.5,(int(e['y'])-int(e['oy']))*1.5,int(e['buttons']))

sets=[PathSet(root),PathSet(root/'rest'),PathSet(root,True)]
columns=[('正面',0,0,10),('斜侧面',0,1,10),('侧面',0,2,10),
         ('背面',0,3,10),('坐下',1,0,22),('睡觉',1,1,26)]
def bounds(im,threshold=75):
    mask=im.convert('L').point([255 if i<threshold else 0 for i in range(256)])
    return mask.getbbox()

def measure():
    for group,index in ((0,(0,1,2,3,4,6,7,8)),(2,range(4))):
        path=sets[group]
        for s in index:
            boxes=[]
            for k in range(len(path.scenes[s])):
                x,y,_=path.pointer(s,k)
                boxes.append((x-4,y-4,x+4,y+4))
                for frame in path.frames(s,k):
                    boxes.append(bounds(frame,156))
            print(group,s,tuple(func(b[j] for b in boxes) for j,func in enumerate((min,min,max,max))))
    for i in range(4):
        print('max turn',i,[max(abs(float(e['turn'])) for e in t if int(e['scene'])==i) for t in sets[2].tracks])

@lru_cache(None)
def font(size,bold=False,num=False):
    name='consolab.ttf' if num else 'msyhbd.ttc' if bold else 'msyh.ttc'
    return ImageFont.truetype('C:/Windows/Fonts/'+name,size)
def text(d,xy,word,size,col=ink,bold=False,anchor='lm',num=False):
    d.text(xy,word,font=font(size,bold,num),fill=col,anchor=anchor)
def box(d,coords,color,r=17,outline=None):
    d.rounded_rectangle(coords,radius=r,fill=color,outline=outline)
def dot(d,x,y,rad,color):
    d.ellipse((x-rad,y-rad,x+rad,y+rad),fill=color)
def tag(d,x,y,txt,fill,color,width=164):
    box(d,(x,y-25,x+width,y+25),fill,25)
    text(d,(x+width//2,y-1),txt,24,color,True,'mm')
def heading(d,title,sub,corner):
    text(d,(62,63),title,53,ink,True)
    text(d,(63,132),sub,29,muted)
    width=282 if '/' in corner else 222
    tag(d,1856-width,67,corner,'#e1eee3',olive,width)
    d.line((63,179,W-63,179),fill=rule,width=2)

def chart():
    im=Image.new('RGB',(W,H),paper)
    d=ImageDraw.Draw(im)
    heading(d,'小猫的头身比例','同一条鼠标轨迹，三组画面按相同的倍率展示。','墨爪  1.6')
    x0=270
    left=63
    cw=264
    top=243
    rowh=254
    scale=1.23
    rows=[]
    for j,(name,*_) in enumerate(columns):
        text(d,(x0+cw*j+cw//2,210),name,26,muted,True,'mm')
    for i in range(3):
        y=top+i*rowh
        box(d,(left,y,1856,y+rowh-10),field,18)
        box(d,(left,y,x0-9,y+rowh-10),tints[i],18)
        text(d,((left+x0-9)//2,y+98),labels[i],31,tones[i],True,'mm')
        text(d,((left+x0-9)//2,y+147),versions[i],25,tones[i],False,'mm')
    for j,(name,g,s,k) in enumerate(columns):
        frames=sets[g].frames(s,k)
        for i,frame in enumerate(frames):
            l,t,r,b=bounds(frame)
            n=sets[g].scenes[s][k]['id']
            rows.append((name,versions[i],g,s,k,n,r-l,b-t))
            y=top+i*rowh
            # Only a translation per still. All cells use a common scale.
            a=round((l+r)*.5-104)
            p=frame.crop((a,b-181,a+208,b+16))
            x=x0+cw*j
            thumb=p.resize((round(208*scale),round(197*scale)),Image.Resampling.LANCZOS)
            im.paste(thumb,(x+(cw-thumb.width)//2,y+1))
            if j:d.line((x,y+24,x,y+rowh-34),fill='#d6d8d6',width=2)
    text(d,(64,1034),'每列取自同一时刻，按轮廓下缘对齐。尾巴、耳朵和脚掌保留各自的动作。',23,muted)
    text(d,(1856,1034),'cat-cursor-xi.vercel.app',23,muted,False,'rm',True)
    with (root/'proportions.csv').open('w',newline='',encoding='utf-8-sig') as f:
        writer=csv.writer(f)
        writer.writerow(('姿态','版本','输入组','场景','场内序号','输入帧号','深色范围宽度','深色范围高度'))
        writer.writerows(rows)
    im.save(root/'proportions.png')
    return im

# Each camera is locked for the entire take, including slow motion.
# No per-frame centering or independent scaling of the compared figures.
parts=[
 (2,0,2,441,264,377,'侧身喵叫','小猫朝右停住后触发叫声。留意它张嘴时肩膀的方向。','触发叫声'),
 (2,1,2,417,294,368,'连续滚动两次','小猫可以在画面中翻滚。下方只测身体在地面上的转向。','滚轮'),
 (2,2,1,419,282,356,'鼠标变成忙碌指针','光标位置保持不变。观察加载标记出现时，小猫是否会绕鼠标转身。','加载中'),
 (2,3,1,360,290,471,'拖动后松开','按住左键向右拖动，松开后保持静止。观察最后一秒坐下时的朝向。','按住左键'),
 (0,6,1,351,283,522,'横向行走','三栏同步向右移动。留意头部大小、背部的长度和前后脚之间的空间。',''),
 (0,7,2,461,278,666,'加速跑开','从右向左快速移动。比较腾空时伸展的脊背、后腿和尾巴。',''),
 (0,8,3,340,276,306,'原地拍爪','向右移动后按下左键。观察爪子抬起、落下和收回的过程。','')
]
def marker(d,x,y,down):
    dot(d,x,y,13 if down else 11,'#fffefa')
    dot(d,x,y,10 if down else 8,ink)
    dot(d,x,y,7 if down else 5,'#ff9140' if down else '#ffc45b')
def plate(i):
    g,s,factor,x,y,span,name,desc,active=parts[i]
    im=Image.new('RGB',(W,H),paper)
    d=ImageDraw.Draw(im)
    title='动作朝向' if g==2 else '体型与步态'
    heading(d,name,desc,f'{title}   {i+1:02} / 07')
    tracks=(1,2) if g==2 else (0,1,2)
    xs=(63,983) if g==2 else (63,669,1275)
    w,h=(873,556) if g==2 else (580,548)
    for col,v in zip(xs,tracks):
        tag(d,col,230,labels[v],tints[v],tones[v],144)
        text(d,(col+167,228),versions[v],30,ink,True)
        if g==2:
            text(d,(col,892),'当前额外转角',27,muted)
            d.line((col+231,892,col+w-180,892),fill='#dee2df',width=7)
        else:
            caption=('浏览器实录','调整前的身形','调整后的身形')[v]
            text(d,(col+w//2,885),caption,26,tones[v],False,'mm')
    d.line((63,953,1856,953),fill=rule,width=2)
    marker(d,81,1018,False)
    text(d,(108,1016),'鼠标位置',25,muted)
    speed='原速' if factor==1 else f'1/{factor} 倍速'
    text(d,(1856,1016),'60 FPS   /   '+speed,25,muted,True,'rm')
    if g==2:
        note='只计身体朝向的变化，翻滚本身不计入转角。' if s==1 else '额外转角是身体朝向与初始朝向的夹角。'
        text(d,(603,1016),note,24,muted)
    else:
        text(d,(301,1016),'同一组输入，三栏共用固定视野。',24,muted)
        text(d,(1465,1016),'cat-cursor-xi.vercel.app',23,muted,False,'rm',True)
    return im
@lru_cache(None)
def corners(w,h):
    p=Image.new('L',(w,h))
    ImageDraw.Draw(p).rounded_rectangle((0,0,w-1,h-1),radius=21,fill=255)
    return p
def shot(i,k,base,verify=False):
    g,s,factor,x,y,span,name,desc,active=parts[i]
    path=sets[g]
    data=path.scenes[s]
    im=base.copy()
    d=ImageDraw.Draw(im)
    ox,oy,down=path.pointer(s,k)
    xs=(63,983) if g==2 else (63,669,1275)
    w,h=(873,556) if g==2 else (580,548)
    spanY=round(h*span/w)
    l,t=x-span//2,y-spanY//2
    screens=path.frames(s,k)
    assert len(screens)==len(xs)
    for j,(xx,source) in enumerate(zip(xs,screens)):
        if verify:
            a,b,c,e=bounds(source,156)
            assert min(a-l,b-t,l+span-c,t+spanY-e)>=7,(i,k,j,a,b,c,e)
        if l<0 or t<0 or l+span>source.width or t+spanY>source.height:
            crop=Image.new('RGB',(span,spanY),field)
            crop.paste(source,(-l,-t))
        else:
            crop=source.crop((l,t,l+span,t+spanY))
        tile=crop.resize((w,h),Image.Resampling.LANCZOS)
        im.paste(tile,(xx,284),corners(w,h))
        mx,my=round(xx+(ox-l)*w/span),round(284+(oy-t)*h/spanY)
        assert min(mx-xx,my-284,xx+w-mx,284+h-my)>=14
        marker(d,mx,my,down)
        if g==2:
            degree=abs(float(path.tracks[j][int(data[k]['id'])]['turn']))
            color=tones[j+1]
            text(d,(xx+w,890),f'{degree:.1f}°',44,color,True,'rm',True)
            if degree>.03:
                d.line((xx+231,892,xx+231+round((w-411)*degree/60),892),fill=color,width=7)
    if g==2:
        on=(s==0 and 13<=k<79) or (s==1 and (13<=k<23 or 35<=k<45)) or (s==2 and 13<=k<90) or (s==3 and down)
        if on:tag(d,314,1017,active,'#ffe4b4','#81500e',196)
        if s==3 and k>=64:tag(d,314,1017,'已松开','#e7eae6',muted,196)
    end=63+round(1793*(k+1)/len(data))
    d.line((63,953,end,953),fill=olive,width=5)
    return im

def run():
    still=chart()
    if '--measure' in sys.argv:measure()
    cuts=(58,28,70,176,76,16,19)
    if '--draft' in sys.argv:
        for i,k in enumerate(cuts):
            preview=shot(i,k,plate(i),True)
            preview.resize((1152,648),Image.Resampling.LANCZOS).save(root/f'shot{i}.png')
        return
    ff=next(Path('build/video-runtime/imageio_ffmpeg/binaries').glob('ffmpeg-*.exe'),'ffmpeg')
    proc=subprocess.Popen([str(ff),'-hide_banner','-loglevel','error','-y','-f','rawvideo','-framerate','60',
          '-pix_fmt','rgb24','-s','1920x1080','-i','pipe:0','-an','-c:v','libx264','-threads','6','-preset','veryfast',
          '-crf','15','-pix_fmt','yuv420p','-movflags','+faststart','-metadata','title=墨爪 1.6 | 动作朝向与体型',
          '-metadata','comment=InkPaw 1.5 and 1.6 motion replay, with browser comparison for walk, run, tap and stills.',
          str(root/'comparison.mp4')],stdin=subprocess.PIPE)
    total=0
    try:
        for i,(g,s,factor,*_) in enumerate(parts):
            print('part',i+1,'at',round(total/60.,3),flush=True)
            base=plate(i)
            for k in range(len(sets[g].scenes[s])):
                data=shot(i,k,base,True).tobytes()
                for _ in range(factor):proc.stdin.write(data)
                total+=factor
        print('chart at',round(total/60.,3),flush=True)
        data=still.tobytes()
        for _ in range(226):
            proc.stdin.write(data)
            total+=1
    finally:
        proc.stdin.close()
        assert proc.wait()==0
    print(total,'frames,',round(total/60.,4),'seconds')
if __name__=='__main__':run()
