from pathlib import Path
import csv, struct
from PIL import Image,ImageDraw,ImageFont
import numpy as np
root=Path('build/lab15')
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

from functools import lru_cache
import math,subprocess,sys,json
sources=[Source('v14'),Source('v15')]
def pictures(n):
    return [web(n),*(s.take(n) for s in sources)]
def readTable(name):
    with (root/(name+'.csv')).open() as f:
        records={int(row['id']):{k:float(v) for k,v in row.items()} for row in csv.DictReader(f)}
    for e in events:
        d=records[e['id']]
        assert all(d[k]==e[k] for k in ('ms','scene','x','y'))
    return records
tables=[readTable('v14'),readTable('v15')]
takes={i:[e['id'] for e in events if e['scene']==i] for i in range(15)}
def stats(ids,table,scene):
    def col(k):return np.array([table[n][k] for n in ids])
    if scene<9:
        angles=np.rad2deg(np.unwrap(col('bodyYaw')))
        return float(np.max(np.abs(angles[11:38]-angles[11])))
    if scene==9:
        hits=col('hit')>.60
        return int(np.sum(hits[1:] & ~hits[:-1]))
    if scene==10:return 0
    def dist(key):
        return np.hypot(np.diff(col(key+'X')),np.diff(col(key+'Y')))
    distance,drift=0,0
    for leg in ['frontL','frontR','hindL','hindR']:
        contact=np.abs(col(leg+'Z')-3.42)<.0005
        valid=contact[1:] & contact[:-1]
        valid[-37:]=False # Exclude the pause at the end.
        distance+=dist('center')[valid].sum()
        drift+=dist(leg)[valid].sum()
    return float(100*drift/distance)
results=[[stats(ids,t,s) for t in tables] for s,ids in takes.items()]
def measure():
    rows=(root/'record.log').read_text().splitlines()
    assert len(rows)==len(events)
    bounds={s:[1000,1000,-1,-1] for s in takes}
    for row,e in zip(rows,events):
        values=list(map(int,row.split(',')))
        assert values[:-1]==list(e.values())
        n=e['id']
        assert (root/'web'/('%04d.png'%n)).stat().st_size==values[-1]
        box=bounds[e['scene']]
        for tile in pictures(n):
            assert tile.size==C
            rect=tile.convert('L').point([255 if i<125 else 0 for i in range(256)]).getbbox()
            assert rect
            box[0]=min(box[0],rect[0]);box[1]=min(box[1],rect[1])
            box[2]=max(box[2],rect[2]);box[3]=max(box[3],rect[3])
    print(bounds)
    print(results)
    (root/'bounds.json').write_text(json.dumps(bounds))
    (root/'result.json').write_text(json.dumps(results))
W,H=1920,1080
PW,PH=584,504
xs=(56,668,1280)
Y=266
chapters=[
    ([2,0,4],1,53,'朝三个方向点按','鼠标停住后按下左键。观察出爪前，眼睛和身体有没有先转向。'),
    ([2],4,45,'侧身拍爪','留意抬爪时的肩膀，以及拍下时前爪和黄点的位置。'),
    ([0],4,45,'正面拍爪','观察小猫能否保持正面朝向，沿着弧线抬爪、落爪，再收回。'),
    ([9],2,86,'连续点按四次','连续点击时，观察每一拍能否从上一拍的位置接上。'),
    ([11],1,397,'水平慢走','每秒移动 12 像素。对照下方的固定刻度，观察脚掌着地后是否还在滑。'),
    ([12],1,337,'斜向慢走','每秒移动 24 像素。观察斜向换脚时，哪只脚在支撑身体。'),
    ([13],1,277,'迎面走来','每秒移动 36 像素。观察前爪一前一后交替着地的节奏。'),
    ([14],1,247,'稍快走几步，停下','每秒移动 57 像素。最后半秒鼠标停住，观察身体如何收步。'),
]
ink='#202321';faded='#636965';gray='#eaeaea';paper='#f7f6f1';rule='#d8dcd5'
tints=['#dfe9f9','#ede7df','#c9efdd']
accent=['#2d5985','#83552b','#096a4b']
def rect(s):
    cx,cy,w={
        0:(386,278,342),2:(344,282,337),4:(414,298,337),9:(451,285,344),
        11:(321,276,358),12:(350,296,427),13:(398,251,544),14:(465,280,528)
    }[s]
    h=round(PH*w/PW)
    x=round(cx-w*.5);y=round(cy-h*.5)
    return (x,y,x+w,y+h)
@lru_cache(None)
def font(size,strong=False,numeric=False):
    face='consolab.ttf' if numeric else 'msyhbd.ttc' if strong else 'msyh.ttc'
    return ImageFont.truetype('C:/Windows/Fonts/'+face,size)
def label(d,xy,txt,size,col=ink,bold=False,anchor='lm',num=False):
    d.text(xy,txt,font=font(size,bold,num),fill=col,anchor=anchor)
def roundbox(d,box,fill,r=14,edge=None):
    d.rounded_rectangle(box,r,fill=fill,outline=edge,width=2)
def dot(d,x,y,pressed):
    for r,c in ((10,'#fff'),(8,'#272526'),(5,'#f47b25' if pressed else '#ffbb20')):
        d.ellipse((x-r,y-r,x+r,y+r),fill=c)
def fraction(x):
    return '< 0.1%' if x<.1 else f'{x:.1f}%'
def plate(ch,s):
    sc,slow,frames,title,hint=chapters[ch]
    img=Image.new('RGB',(W,H),paper)
    d=ImageDraw.Draw(img)
    # A small mark made from the same original desktop icon.
    icon=Image.open('assets/inkpaw.ico').convert('RGBA').resize((51,51),Image.Resampling.LANCZOS)
    img.paste(icon,(53,25),icon)
    label(d,(119,52),'墨爪 1.5',30,ink,True)
    d.line((278,38,278,68),fill='#c9cbc7',width=2)
    label(d,(304,53),'同轨迹回放',25,faded)
    label(d,(1864,53),f'0{ch+1}  /  08',28,ink,True,'rm',True)
    label(d,(1647,53),'60 FPS',25,faded,True,'rm',True)
    label(d,(55,132),title,54,ink,True)
    label(d,(650,136),hint,28,'#414643')
    for i,x in enumerate(xs):
        roundbox(d,(x-1,200,x+PW,862),'#ffffff',22,rule)
        if i==2:roundbox(d,(x-1,200,x+PW,862),'#ffffff',22,'#75bba0')
        label(d,(x+24,233),['Cat Cursor','墨爪 1.4','墨爪 1.5'][i],31,ink,True)
        roundbox(d,(x+PW-148,214,x+PW-19,252),tints[i],14)
        label(d,(x+PW-83,233),['网页实录','优化前','优化后'][i],22,accent[i],True,'mm')
        if i==0:
            key='同一组输入'
            value={0:'面朝下',2:'面朝右',4:'背朝上',9:'左键 × 4',11:'12 px/s',12:'24 px/s',13:'36 px/s',14:'57 px/s'}[s]
        else:
            metric=results[s][i-1]
            key='最大身体转角' if s<9 else '完整拍击' if s==9 else '着地滑动比例'
            value=f'{metric:.1f}°' if s<9 else f'{metric} 次' if s==9 else fraction(metric)
        label(d,(x+23,816),key,25,faded)
        label(d,(x+PW-27,814),value,37,accent[i],True,'rm')
    speed='原速' if slow==1 else '慢放至 1/'+str(slow)
    roundbox(d,(56,903,254,961),ink,18)
    label(d,(155,931),speed,26,'white',True,'mm')
    notes='转角取本次按下后 0.43 秒内相对初始朝向的最大变化。' if s<9 else (
        '按落爪特效达到可见峰值的次数统计。' if s==9 else
        '滑动比例为脚掌着地期间的移动距离除以同期身体位移，越低越稳。')
    label(d,(56,1020),notes,23,faded)
    label(d,(1864,1020),'黄点为鼠标位置    ·    桌面数据由骨架坐标计算',23,faded,False,'rm')
    return img
def frame(base,ch,s,k,n):
    img=base.copy()
    d=ImageDraw.Draw(img)
    e=paths[n];down=e['buttons']&1
    l,t,r,b=rect(s)
    x=(1.5*(e['x']-e['ox'])-l)*PW/(r-l)
    y=(1.5*(e['y']-e['oy'])-t)*PH/(b-t)
    for left,tile in zip(xs,pictures(n)):
        img.paste(tile.crop((l,t,r,b)).resize((PW,PH),Image.Resampling.LANCZOS),(left,Y))
        if s in [11,14]:
            interval=10*1.5*PW/(r-l)
            for z in range(-20,21):
                X=round(left+PW/2+z*interval)
                if left+9<X<left+PW-9:
                    d.line((X,Y+PH-10,X,Y+PH-(30 if z%5==0 else 20)),fill='#a6ada8',width=2)
        dot(d,round(left+x),round(Y+y),down)
    sec=(e['ms']-paths[takes[s][11]]['ms']) if s<11 else (e['ms']-paths[takes[s][0]]['ms'])
    if s<11:
        state='按下左键' if down else '准备点击' if k<12 else '松开左键'
        code=f'{sec:+d} ms'
    else:
        state='停止移动' if k>=len(takes[s])-37 else '移动鼠标'
        code=f'{sec*.001:.2f} s'
    dot(d,302,932,down)
    label(d,(327,933),state,26,ink,True)
    label(d,(705,933),code,30,ink,True,'rm',True)
    end=chapters[ch][2]
    x0=751;length=1113
    roundbox(d,(x0,927,x0+length,938),'#d7ddd7',5)
    if s<11:
        for j in range(end):
            if paths[takes[s][j]]['buttons']&1:
                px=x0+round(length*j/end)
                d.rectangle((px,915,x0+round(length*(j+1)/end),920),fill='#df8f2a')
    pos=x0+max(10,round(length*(k+1)/end))
    roundbox(d,(x0,927,pos,938),'#198263',5)
    d.ellipse((pos-10,922,pos+10,942),fill='#17674f')
    return img
def run():
    if '--measure' in sys.argv or not (root/'bounds.json').exists():measure()
    bounds=json.loads((root/'bounds.json').read_text())
    for scenes,*rest in chapters:
        for s in scenes:
            a,b,c,d=bounds[str(s)];l,t,r,h=rect(s)
            assert min(a-l,b-t,r-c,h-d)>=12,(s,(a,b,c,d),rect(s))
    if '--draft' in sys.argv:
        for ch,(sc,slow,count,*_) in enumerate(chapters):
            s=sc[0];k=18 if s==9 else 17 if s<11 else 116
            frame(plate(ch,s),ch,s,k,takes[s][k]).resize((1280,720),Image.Resampling.LANCZOS).save(root/f'shot{ch}.png')
        return
    ff=next(Path('build/video-runtime/imageio_ffmpeg/binaries').glob('ffmpeg-*.exe'),'ffmpeg')
    proc=subprocess.Popen([str(ff),'-hide_banner','-loglevel','error','-y','-f','rawvideo','-framerate','60','-pix_fmt','rgb24','-s','1920x1080','-i','pipe:0','-an','-c:v','libx264','-preset','veryfast','-crf','15','-pix_fmt','yuv420p','-movflags','+faststart','-metadata','title=墨爪 1.5 | 拍爪与步态对比','-metadata','comment=Chrome capture of cat-cursor-xi.vercel.app and InkPaw 1.4, 1.5 motion replays. Same 60 Hz input.',str(root/'comparison.mp4')],stdin=subprocess.PIPE)
    frames=0
    try:
        for ch,(sc,slow,count,*_) in enumerate(chapters):
            print('part',ch+1,'starts at',round(frames/60,3),flush=True)
            for s in sc:
                base=plate(ch,s)
                assert len(takes[s])>=count
                for k,n in enumerate(takes[s][:count]):
                    block=frame(base,ch,s,k,n).tobytes()
                    for _ in range(slow):proc.stdin.write(block)
                    frames+=slow
    finally:
        proc.stdin.close()
        assert proc.wait()==0
    print(frames,'frames',round(frames/60,4),'seconds')
if __name__=='__main__':run()
