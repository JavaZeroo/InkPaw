from PIL import Image,ImageDraw,ImageFont
import subprocess, math,sys
from pathlib import Path
base=Path(__file__).resolve().parent.parent
exe=base/'build/art.exe'
def drawmany(seq,side=200,size=144):
    raw=base/'build/tmp.bgra'
    inp=''.join('%s %s %s %s\n'%s for s in seq)
    subprocess.run([exe,raw,str(side),str(size)],input=inp.encode(),check=True)
    with raw.open('rb') as f:
        for _ in seq:
            im=Image.frombytes('RGBA',(side,side),f.read(side*side*4),'raw','BGRa')
            yield im
def grid(name,seq,cols,side,size,labels=None):
    bg=Image.new('RGB',(side*cols,math.ceil(len(seq)/cols)*side),'#e7e7e9')
    pen=ImageDraw.Draw(bg)
    for i,im in enumerate(drawmany(seq,side,size)):
        x=side*(i%cols);y=side*(i//cols)
        if labels:pen.text((x+3,y+1),labels[i],fill='#423d43')
        bg.paste(im,(x,y),im)
    bg.save(base/f'build/{name}.png')
if __name__=='__main__':
    grid('poses',[(0,0,.13,y) for y in (0,-.65,-1.5,-2.3,math.pi)]+[(0,cl,u,-.675) for cl,u in [(1,.2),(2,.07),(3,.1),(4,.5),(5,.63),(6,.44),(7,.52),(8,.23),(8,.45),(9,.21),(10,.235),(10,.455),(11,.69),(12,.275),(13,.557),(14,.59),(15,.49),(16,.36),(1,.67),(2,.6)]],5,218,154)
    grid('pets',[(pet,cl,u,y) for cl,u,y in [(0,.22,-.69),(1,.21,0),(2,.86,-1.53),(6,.3,-.5)] for pet in range(8)],8,172,115)
    if 'more' in sys.argv:
        grid('angles',[(0,cl,u,math.pi*i/4) for cl,u in [(0,.09),(1,.1),(2,.1),(3,.08),(6,.5),(8,.24),(9,.4),(11,.64)] for i in range(8)],8,148,99)
        grid('small',[(0,cl,i/12,-.7854) for cl in range(17) for i in range(12)],12,102,66)
