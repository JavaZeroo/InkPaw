from pathlib import Path
import csv, struct
from PIL import Image,ImageDraw,ImageFont
import numpy as np
root=Path('build/lab14')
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
import subprocess,sys,math
W,H=1920,1080
PANEL_W,PANEL_H=592,506
XS=[48,664,1280]
Y=236
names=['web','v13','v14']
labels=['Cat Cursor','InkPaw 1.3','InkPaw 1.4']
tags=['网页实录','优化前','优化后']
black='#1b1c21';paper='#fbfaf6';mute='#646560';gold='#ffb31a';line='#dcdcd6'
tints=['#dce9ff','#eeeae2','#bfead7']
accents=['#285691','#8a5430','#097959']
titles=[
('原地轻晃','鼠标只在中心附近偏移 1～2 像素。留意哪只猫会反复转身。'),
('缓慢起步','每次只移一两个像素，观察起身和转向。两版墨爪都保留了 12 秒入睡设置。'),
('快速滑动后急停','连续两次加速再停住，看小猫追上圆点后如何收步。'),
('左右连续折返','突然往回移，观察身体会不会在换向时明显上下绕行。'),
('竖直往返','鼠标沿一条竖线移动，留意身体会不会突然翻到指针下方。'),
('沿曲线转弯','绕一圈横向的 8 字，观察头、肩和尾巴转弯时的衔接。'),
('依次点击三键','左键、右键、中键依次按下。留意前爪落点和收回的节奏。'),
('连续滚动滚轮','先向上滚动，再反向滚动。观察蜷身、露出眼睛和站起的节奏。'),
('按住、停顿、反向拖动','网页拖动毛线球，桌面版重放同样的按键和位移。留意后腿何时收步。')]
# Common fixed field of view per chapter, in CSS / logical Windows pixels.
views=[(558,427,260),(588,416,322),(609,387,435),(615,414,422),(618,404,476),
       (616,412,400),(552,397,300),(603,391,246),(890,467,454)]
@lru_cache(maxsize=40)
def font(px,bold=False,latin=False):
    face=('segoeuib.ttf' if bold else 'segoeui.ttf') if latin else ('msyhbd.ttc' if bold else 'msyh.ttc')
    return ImageFont.truetype('C:/Windows/Fonts/'+face,px)
def text(draw,x,y,s,sz,color=black,bold=False,latin=False,align='l'):
    font_=font(sz,bold,latin)
    box=draw.textbbox((0,0),s,font=font_)
    width=box[2]-box[0];left=x-({'r':width,'m':width/2,'l':0}[align])
    assert left>=-2 and left+width<1922, (left,width,s)
    draw.text((round(left-box[0]),round(y-(box[1]+box[3])/2)),s,fill=color,font=font_)
    return left+width
def pill(d,x,y,w,h,label,c,ink=black,sz=22):
    d.rounded_rectangle((x,y-h//2,x+w,y+h//2),radius=h//2,fill=c)
    text(d,x+w*.5,y,label,sz,ink,True,False,'m')
def dot(d,x,y,r,c):
    d.ellipse((round(x-r),round(y-r),round(x+r),round(y+r)),fill=c)
def pointer(img,x,y,pressed):
    # Supersampled common marker, overlaid after each pane is captured.
    diam=48
    mark=Image.new('RGBA',(diam*3,diam*3))
    d=ImageDraw.Draw(mark)
    if pressed:
        d.ellipse((12,12,132,132),fill='#ef8e203a',outline='#ea8b15',width=5)
    for r,c in [(10,'white'),(8,black),(5,'#ff9132' if pressed else gold)]:
        dot(d,72,72,3*r,c)
    mark=mark.resize((48,48),Image.Resampling.LANCZOS)
    img.paste(mark,(round(x)-24,round(y)-24),mark)
def analyze(tag):
    src=Source(tag) if tag!='web' else None
    with (root/(tag+'.body.csv')).open('w',newline='') as f:
        out=csv.writer(f);out.writerow('id scene x y dx dy w h dark cx cy left top right bottom'.split())
        for e in events:
            n=e['id']
            a=src.take(n) if src else web(n)
            gray=np.array(a.convert('L'))
            yy,xx=np.nonzero(gray<45)
            x,y=e['x'],e['y']
            if not len(xx):raise RuntimeError('Missing silhouette at frame '+str(n))
            cx,cy=xx.mean()/1.5+e['ox'],yy.mean()/1.5+e['oy']
            out.writerow([n,e['scene'],x,y,*[round(v,3) for v in (cx-x,cy-y,np.ptp(xx)/1.5,np.ptp(yy)/1.5,len(xx)/2.25,cx,cy,xx.min()/1.5+e['ox'],yy.min()/1.5+e['oy'],xx.max()/1.5+e['ox'],yy.max()/1.5+e['oy'])]])
    print(tag,'complete')
def readBody(tag):
    if '--measure' in sys.argv or not (root/(tag+'.body.csv')).is_file():
        analyze(tag)
    data=np.genfromtxt(root/(tag+'.body.csv'),names=True,delimiter=',')
    assert [int(r['id']) for r in data]==[e['id'] for e in events]
    return data
metrics=[readBody(tag) for tag in names]
viewsByScene=[[e for e in events if e['scene']==s] for s in range(len(titles))]
def clockstr(n):
    return '%02d:%02d.%02d'%(n//3600,(n//60)%60,(n%60)*100//60)
def rectFor(s):
    x,y,width=views[s]
    e=viewsByScene[s][0]
    x-=e['ox'];y-=e['oy'];height=width*PANEL_H/PANEL_W
    x=max(width/2,min(x,520-width/2));y=max(height/2,min(y,412-height/2))
    box=tuple(round(v*1.5) for v in (x-width/2,y-height/2,x+width/2,y+height/2))
    assert box[0]>=0 and box[1]>=0 and box[2]<=780 and box[3]<=618
    return box

class Plate:
    def __init__(self,s):
        self.s=s
        self.takes=viewsByScene[s]
        self.crop=rectFor(s)
        self.base=Image.new('RGB',(W,H),paper)
        a=ImageDraw.Draw(self.base)
        name,caption=titles[s]
        pill(a,49,64,137,57,'%02d  /  09'%(s+1),gold,black,25)
        text(a,210,61,name,51,black,True)
        text(a,49,129,caption,28,'#555850')
        text(a,1870,48,'同轨迹回放   /   60 FPS',23,'#6b6c64',True,False,'r')
        a.line((48,164,1872,164),fill=line,width=2)
        self.mask=Image.new('L',(PANEL_W*2,PANEL_H*2))
        ImageDraw.Draw(self.mask).rounded_rectangle((0,0,PANEL_W*2-1,PANEL_H*2-1),32,fill=255)
        self.mask=self.mask.resize((PANEL_W,PANEL_H),Image.Resampling.LANCZOS)
        key='cy' if s in (3,4,5,6,7) else 'cx'
        self.axis='横向' if key=='cx' else '纵向'
        p=np.array([e['x'] if key=='cx' else e['y'] for e in self.takes])
        q=[data[data['scene']==s][key] for data in metrics]
        lo=min(min(row) for row in q+[p]);hi=max(max(row) for row in q+[p])
        margin=max(5,(hi-lo)*.08);lo-=margin;hi+=margin
        mult=98/(hi-lo)
        def curve(values):
            return [(round(12+i*(PANEL_W-24)/(len(p)-1)),round(7+(hi-t)*mult)) for i,t in enumerate(values)]
        self.ys=[curve(v) for v in q]
        self.cursor=curve(p)
        self.graphs=[]
        for j,x in enumerate(XS):
            text(a,x+2,201,labels[j],35,black,True,True)
            pill(a,x+PANEL_W-136,201,136,43,tags[j],tints[j],accents[j],23)
            text(a,x+2,779,'轮廓中心的'+self.axis+'范围',23,'#5d5e5b')
            text(a,x+PANEL_W-2,778,'%d px'%round(np.ptp(q[j])),28,accents[j],True,True,'r')
            def drawTrace(color):
                graph=Image.new('RGB',(PANEL_W*2,226),paper)
                gd=ImageDraw.Draw(graph)
                def poly(points,c,width):
                    gd.line([(x*2,y*2) for x,y in points],fill=c,width=width,joint='curve')
                for yy in [7,56,105]:
                    poly([(0,yy),(PANEL_W,yy)],'#e8e6e0',2)
                poly(self.cursor,'#efa410',5)
                poly(self.ys[j],color,6)
                return graph.resize((PANEL_W,113),Image.Resampling.LANCZOS)
            self.graphs.append(drawTrace(accents[j]))
            self.base.paste(drawTrace('#c6c5bd'),(x,809))
        for k in range(9):
            start=48+k*204
            a.rounded_rectangle((start,963,start+192,970),radius=3,fill='#e6a11c' if k<s else '#e3e1db')
        dot(a,58,1023,10,black);dot(a,58,1023,6,gold)
        text(a,82,1023,'黄点和黄线表示鼠标位置',22,'#585954')
        a.line((401,1023,436,1023),width=4,fill=accents[2])
        text(a,449,1023,'彩线表示小猫黑色轮廓的中心，三栏使用相同刻度',22,'#585954')
        text(a,1872,1023,'cat-cursor-xi.vercel.app     /     InkPaw · Windows',22,'#6d706c',False,True,'r')
    def frame(self,n,renders):
        i=index[n]
        k=i-index[self.takes[0]['id']]
        ev=self.takes[k]
        canvas=self.base.copy()
        a=ImageDraw.Draw(canvas)
        text(a,1871,106,clockstr(i)+'   /   '+clockstr(len(events)),29,black,True,True,'r')
        left,top,right,bottom=self.crop
        u=((ev['x']-ev['ox'])*1.5-left)*PANEL_W/(right-left)
        v=((ev['y']-ev['oy'])*1.5-top)*PANEL_H/(bottom-top)
        assert min(u,v,PANEL_W-u,PANEL_H-v)>14
        for j,src in enumerate([web(n),renders[0].take(n),renders[1].take(n)]):
            x=XS[j]
            area=src.crop(self.crop).resize((PANEL_W,PANEL_H),Image.Resampling.LANCZOS)
            canvas.paste(area,(x,Y),self.mask)
            pointer(canvas,x+u,Y+v,ev['buttons'])
            ix,iy=self.ys[j][k]
            canvas.paste(self.graphs[j].crop((0,0,ix+1,113)),(x,809))
            a.line((x+ix,814,x+ix,915),fill='#929892',width=1)
            dot(a,x+ix,809+self.cursor[k][1],5,gold)
            dot(a,x+ix,809+iy,8,paper)
            dot(a,x+ix,809+iy,6,accents[j])
        start=48+self.s*204
        a.rounded_rectangle((start,963,start+max(4,round(192*(k+1)/len(self.takes))),970),radius=3,fill='#e6a11c')
        return canvas

def verify():
    rows=(root/'record.log').read_text().strip().splitlines()
    assert len(rows)==len(events)
    for row,e in zip(rows,events):
        assert [int(x) for x in row.split(',')[:-1]]==list(e.values())
        assert int(row.split(',')[-1])==(root/'web'/('%04d.png'%e['id'])).stat().st_size
        s=e['scene'];i=index[e['id']]
        x,y,r,b=rectFor(s)
        for table in metrics:
            a=table[i]
            edge=min((a['left']-e['ox'])*1.5-x,(a['top']-e['oy'])*1.5-y,
                     r-(a['right']-e['ox'])*1.5,b-(a['bottom']-e['oy'])*1.5)
            assert edge>=10,(s,i,edge)
    print('All inputs, timestamps, frame sizes and cat margins verified.',flush=True)
def run():
    verify()
    inputs=[Source('v13'),Source('v14')]
    if '--draft' in sys.argv:
        for e in [390,488,807,1007,1195,1553,1826,1982,2412]:
            sc=paths[e]['scene']
            Plate(sc).frame(e,inputs).save(root/('layout-'+str(sc)+'.png'))
        return
    ffmpeg=next(Path('build/video-runtime/imageio_ffmpeg/binaries').glob('ffmpeg-*.exe'),None)
    if ffmpeg is None:ffmpeg='ffmpeg'
    proc=subprocess.Popen([str(ffmpeg),'-hide_banner','-loglevel','error','-y','-f','rawvideo','-vcodec','rawvideo','-framerate','60','-pix_fmt','rgb24','-s','1920x1080','-i','pipe:0','-an','-c:v','libx264','-preset','veryfast','-crf','15','-pix_fmt','yuv420p','-movflags','+faststart','-metadata','title=InkPaw | 同轨迹对比','-metadata','comment=Website captured in Chrome. InkPaw 1.3 and 1.4 replay the same timed mouse events.','-metadata','artist=InkPaw',str(root/'same-input.mp4')],stdin=subprocess.PIPE)
    try:
        for s in range(9):
            plate=Plate(s)
            print('Encoding scene',s+1,flush=True)
            for ev in plate.takes:
                proc.stdin.write(plate.frame(ev['id'],inputs).tobytes())
    finally:
        proc.stdin.close()
        assert proc.wait()==0
    print('Done.',len(events),'frames',flush=True)
if __name__=='__main__':run()
