"""Quantify same-input screen movement. Uses captured pixels, not site code."""
import csv
import math
from pathlib import Path
import struct
import numpy as np
from PIL import Image

LAB=Path('build/lab18')
ROOT=LAB/'speed'
SCALE=1.5

def read(path):
    with path.open() as f:
        return [{k:float(v) for k,v in r.items()} for r in csv.DictReader(f)]

def patch(f,event):
    i,x,y,w,h=struct.unpack('<5i',f.read(20))
    assert i==event['id']
    sprite=Image.frombytes('RGBa',(w,h),f.read(w*h*4),'raw','BGRa').convert('RGBA')
    layer=Image.new('RGB',(1668,450),'#eaeaea')
    layer.paste(sprite,(x,y),sprite)
    return layer

def measure(frame,e):
    # Exclude the yarn and the empty bottom margin in the browser recording.
    y,x=np.where(np.asarray(frame.convert('L'))[:311,:]<45)
    assert len(x)>200
    return [round(x.mean()/SCALE+e['ox'],3),round(y.mean()/SCALE+e['oy'],3),
            round(np.ptp(x)/SCALE,2),round(np.ptp(y)/SCALE,2)]

def run():
    events=[r for r in read(ROOT/'mouse.csv') if r['scene']>=0]
    versions=['web','v17','fixed','v18']
    imageTracks={key:[] for key in versions}
    with (ROOT/'v17.bgra').open('rb') as old,(ROOT/'fixed.bgra').open('rb') as fixed,(ROOT/'v18.bgra').open('rb') as new:
        for e in events:
            name=f"{int(e['id']):04d}.png"
            with Image.open(ROOT/'web'/name) as page:
                for version,im in zip(versions,(page,patch(old,e),patch(fixed,e),patch(new,e))):
                    imageTracks[version].append(measure(im,e))
    with (ROOT/'silhouettes.csv').open('w',newline='') as out:
        w=csv.writer(out)
        w.writerow(['id','ms','scene','x','y']+[v+'_'+k for v in versions for k in ('darkX','darkY','width','height')])
        for j,e in enumerate(events):
            w.writerow([int(e[k]) for k in ('id','ms','scene','x','y')]+sum([imageTracks[v][j] for v in versions],[]))
    for key in versions[1:]:
        trace=read(ROOT/(key+'.csv'))
        assert len(trace)==len(events)
        assert all(all(r[k]==e[k] for k in ('id','ms','x','y','scene')) for r,e in zip(trace,events))
        dist=np.hypot(np.diff([r['centerX'] for r in trace]),np.diff([r['centerY'] for r in trace]))
        dt=np.diff([r['ms'] for r in trace])/1000
        scene=[j for j,e in enumerate(events) if e['scene']==1]
        y=dist[scene[7]]
        print(f'{key} | 788 DIP jump, first frame of center travel {y:.2f} DIP | peak follow speed across all 3 paths {max(dist/dt):.2f} DIP/s')
        if key=='fixed':assert max(dist/dt)<2400.1 and y<6
        if key=='v18':assert max(dist/dt)<7200.1 and y<6
    for s,name in enumerate(('fast sweep','788 DIP jump','fast reversal')):
        pick=[j for j,e in enumerate(events) if e['scene']==s]
        x=[np.array([imageTracks[v][j][0] for j in pick]) for v in versions]
        # The same 0.5 s starting with the first change of cursor position.
        start=next(i for i in range(1,len(pick)) if events[pick[i]]['x']!=events[pick[i-1]]['x'])
        errors=[np.abs(x[j]-x[0])[start:start+30].mean() for j in (1,2,3)]
        print(f'{name} | horizontal silhouette error vs. browser (mean, 0.5 s) | v17 {errors[0]:.2f} DIP | fixed 2400 {errors[1]:.2f} DIP | auto {errors[2]:.2f} DIP')
        if s==1:
            dx=abs(np.diff(x[0][12:25]))
            print(f'Browser | 12 intervals during pursuit, median {np.median(dx):.2f} DIP/frame at nominal 60 Hz')
            assert errors[2]<errors[0]
    for v in ('17','18'):
        turns=read(LAB/f'turn{v}.csv')
        assert len(turns)==720
        m=turns[479]
        print(f"v{v} | 4 s wobble, {int(m['turns'])} changes of side | horizontal range {m['spanPx']:.2f} DIP | peak yaw change {m['maxTurnDeg']:.2f} deg")
        assert math.sin(math.radians(turns[-1]['headingDeg']))<-.97
        if v=='18':assert m['turns']==0 and m['maxTurnDeg']<.5

def extended():
    # The test page is optional for reproducing the separate distance study.
    path=LAB/'spectrum'
    if not (path/'v18.bgra').exists():return
    rows=[r for r in read(path/'mouse.csv') if r['scene']>=0]
    series=[]
    with (path/'v18.bgra').open('rb') as tape,(path/'distance.csv').open('w',newline='') as output:
        w=csv.writer(output)
        w.writerow(['id','scene','ms','x','web_darkX','v18_darkX','deltaX'])
        for e in rows:
            with Image.open(path/'web'/f"{int(e['id']):04d}.png") as im:
                a=measure(im,e)[0]
            b=measure(patch(tape,e),e)[0]
            gap=round(abs(b-a),3)
            w.writerow([int(e[k]) for k in ('id','scene','ms','x')]+[a,b,gap])
            series.append((e['scene'],e['x'],gap))
    for j in range(14):
        x,diff=zip(*[(x,d) for s,x,d in series if s==j])
        print(f"Study {j:2d} | {int(x[0]-x[-1])} DIP over {np.count_nonzero(np.diff(x))} intervals | mean error {np.mean(diff[2:]):.2f} DIP")

if __name__=='__main__':
    run()
    extended()
