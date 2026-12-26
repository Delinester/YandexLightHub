"""Generate the Hub enclosure with Sculta 0.4.7. Dimensions in mm.
Run with Python 3.10+, numpy, trimesh, manifold3d and Node 18+.
"""
import math, os, subprocess, pathlib, itertools
import trimesh as tm
import numpy as np
os.chdir(pathlib.Path(__file__).resolve().parent)
for d in ['print','source','checks']: pathlib.Path(d).mkdir(exist_ok=True)

# Assembly coordinates X right, Y rear, Z up. Face drawn in X, height, inward depth.
W,H,D=102,122,80
B,F,T=5,3.2,2.6  # bottom, face, hood wall
USB_Y=48
ESP_X=-45                  # USB-end hole line
ESP_PITCH=24               # slots also allow +/-2 per hole
PEN_ID=13.2
LED_D=5.35
PCB_W,PCB_H=70,54
GLASS_W,GLASS_H=60,44
# Wide margin as seen from outside. -1 left, +1 right.
WIDE=-1
MARGIN,BOTTOM=8,5
PCB_MAX=73
PCB_X=WIDE*(PCB_MAX-PCB_W)/2
PCB_Z=42.5
LCD_X=PCB_X-WIDE*(MARGIN+(GLASS_W-PCB_W)/2)
LCD_Z=PCB_Z+BOTTOM+(GLASS_H-PCB_H)/2
GLASS_GAP=.6
LCD_W,LCD_H=GLASS_W+2*GLASS_GAP,GLASS_H+2*GLASS_GAP
LCD_SEAT=6.6
SONAR_X,ROW=19,100
SONAR_PITCH,SONAR_D=26,18
DHT_X,DHT_Z,DHT_W,DHT_H=-23,105,13.6,17
DHT_SEAT=6.6
# Sensor screw pillar tops, measured from the outside face (bed).
SONAR_BAR=11.0
DHT_BAR=8.5
PLUG=10
PERF_W,PERF_D=60,40
PILOT25,PILOT3=2.05,2.5    # plastic thread-forming screws
XPOST=W/2-4.3
BASE_HOLES=list(itertools.product([-XPOST,XPOST],[8.5,D-5.4]))
FACE_HOLES=list(itertools.product([-XPOST,XPOST],[20,H-7]))
TABS=list(itertools.product([-39.85,39.85],[PCB_Z-17,PCB_Z+17]))
CANS=[SONAR_X-SONAR_PITCH/2,SONAR_X+SONAR_PITCH/2]
# Retainer centre, seat depth, and direction of the screw line (X, Z).
BARS=[(x,ROW,SONAR_BAR,0,1) for x in CANS]+[(DHT_X,DHT_Z-3,DHT_BAR,1,0)]
def bar_holes(bar):
    x,z,level,ux,uz=bar
    return [(x+t*ux,z+t*uz,level) for t in (-15,15)]
def fmt(p): return str(tuple(round(float(v),5) for v in p))
def rect(w,h,r,x,y,front=True):
    pts=[]
    for i,(sx,sy) in enumerate([(1,1),(-1,1),(-1,-1),(1,-1)]):
        if sy<0 and not front:
            pts.append((x+sx*w/2,y-h/2))
            continue
        for j in range(11):
            a=(i+j/10)*math.pi/2
            pts.append((x+sx*(w/2-r)+r*math.cos(a),y+sy*(h/2-r)+r*math.sin(a)))
    return '['+','.join(map(fmt,pts))+']'
def plate(w,h,r,x,y,a,b,front=True):
    return f'extrude2d({rect(w,h,r,x,y,front)}, {a}, {b})'
def box(w,h,x,y,a,b):
    return f'box({w},{h},{b-a},at={fmt((x,y,(a+b)/2))})'
def cyl(d,x,y,a,b):
    return f'cyl({d/2},{b-a},segs=64,at={fmt((x,y,(a+b)/2))})'
def cut(s): return '\n  | cut('+s+')'
def add(s): return '\n  | add('+s+')'
def backslot(x,z,h,w,y):
    return plate(w,h,w*.485,x,z,-5,5)+f' | rot(90,0,0) | move(0,{y},0)'
def front():
    s=box(W,H-B,0,(H+B)/2,0,F)
    for x,z in FACE_HOLES:s+=cut(cyl(3.5,x,z,-1,5))
    # Through-window sized to the whole raised display, not just active pixels.
    s+=cut(plate(LCD_W,LCD_H,.5,LCD_X,LCD_Z,-1,11))
    # Blind component clearance follows the wide PCB margin. Allow projections
    # on the opposite side too, without cutting either side all the way through.
    for sign in [-1,1]:
        a=LCD_W/2+sign*LCD_X-1.5
        s+=cut(plate(37-a,24,1,sign*(a+37)/2,PCB_Z,1.4,5))
    for x,z in TABS:
        sign=x/abs(x)
        inner=LCD_W/2+sign*LCD_X+.5
        s+=add(box(39-inner,7,sign*(39+inner)/2,z,F-.6,LCD_SEAT))
        s+=add(cyl(5.6,x,z,F-.9,LCD_SEAT+3.2))
        s+=cut(cyl(PILOT25,x,z,1.6,12.5))
    # Corner lands support the top/bottom PCB margins on a board with
    # only 2 mm along the narrow side. Leave room for side-to-side adjustment.
    for x in (-32,32):
        for t in [-1,1]:
            s+=add(box(5,4,x,PCB_Z+t*25.35,F-.6,LCD_SEAT))
            s+=add(box(6,1.7,x,PCB_Z+t*(PCB_H/2+.6+.85),F-.4,LCD_SEAT+1.55))
    # Twin collars leave the transducers proud. Space between for oscillator and header.
    for x in CANS:
        s+=add(cyl(21.8,x,ROW,F-.4,9))
        s+=cut(cyl(SONAR_D,x,ROW,-1,11))
    # Clear the end of the lowered DHT bridge at the outer rim of the inner can.
    s+=cut(box(3,12,CANS[0]-11.5,ROW,8.0,10))
    s+=cut(plate(DHT_W,DHT_H,1.3,DHT_X,DHT_Z,-1,5))
    # The plug sits on the grille side, directly below the upright DHT11.
    s+=cut(plate(10,26.5,1,DHT_X,DHT_Z-20.75,1.5,5))
    for x in (-10,-36,-41):
        for z in (93,111):
            s+=cut(plate(2.6,6.4,1.25,x,z,-1,5))
    for bar in BARS:
        for x,z,level in bar_holes(bar):
            s+=add(cyl(6.4,x,z,F-.55,level))
            s+=cut(cyl(PILOT25,x,z,1.5,level+1))
    s+=cut(cyl(LED_D,0,11.6,-1,5))
    for sign in [-1,1]:
        for k in range(3):
            s+=cut(plate(9,2.4,1.18,sign*(12+k*12),11.6,-1,5))
    # We draw looking at the finished outside. On the bed the inside
    # faces up, sensors still at +Y. Reverse X once at export.
    return s+' | scale(-1,1,1)'
def hood():
    s=plate(W,D-F,7,0,(D+F)/2,B,H,False)
    s+=cut(plate(W-2*T,D-T-F+1,7-T,0,(D-T+F-1)/2,B-1,H-T,False))
    for x,y in BASE_HOLES:
        # Long rails make the hood printable inverted with no unsupported posts.
        s+=add(box(6,10.6,x,y,B,H-1) if y==8.5 else cyl(7.4,x,y,B,H-1))
        s+=cut(cyl(PILOT3,x,y,B-1,B+11))
    # Right rail relief, ramp at lower edge prints with the roof on the bed.
    s+=cut(f'extrude2d([(42,{ROW-14}),(48.2,{ROW-7.8}),(48.2,{ROW+8}),(42,{ROW+8})],-15,-2) | rot(90,0,0)')
    for x,z in FACE_HOLES:
        s+=cut(f'cyl({PILOT3/2},13,axis=y,segs=48,at={fmt((x,7,z))})')
    # USB cable can enter from below as the hood is lowered.
    s+=cut(plate(22,21,3,USB_Y,10,-5,5)+' | rot(0,0,90) | rot(0,90,0) | move(-50,0,0)')
    for i in range(-6,7):
        for z in (26,91): s+=cut(backslot(i*5.6,z,21,2.7,D-1))
    for i in range(6):s+=cut(plate(2.7,16,1.3,4+5*i,19,H-5,H+1))
    return s
def base():
    s=plate(W,D,7,0,D/2,0,B,False)
    # Continuous pedestal and closed-bottom pen socket, free of the removable hood.
    s+=add(plate(27,22,10.8,57,41,0,B))
    s+=add(cyl(18.6,61.5,41,0,67))
    s+=cut(cyl(PEN_ID,61.5,41,4,68))
    s+=cut(f'cone({PEN_ID/2-.1},{PEN_ID/2+1.3},1.4,segs=64,at=(61.5,41,66.5))')
    for x,y in BASE_HOLES:
        s+=cut(cyl(3.5,x,y,-1,B+1))
        s+=cut(cyl(6.8,x,y,-1,2.6))
    for sign in [-1,1]:
        y=USB_Y+sign*ESP_PITCH/2
        s+=add(plate(5.8,10,2,ESP_X,y,B-.4,12))
        s+=cut(plate(2.5,6.5,1.23,ESP_X,y,-1,13))
        s+=cut(plate(5.5,9.5,2.73,ESP_X,y,-1,2.65))
    # Free-end bearing for an insulating pad, clear of the pin rows.
    s+=add(plate(8,14,2,-1,USB_Y,B-.3,10.5))
    return s
def bridge():
    s=plate(7,37,3.3,0,0,0,3)
    for y in [-15,15]: s+=cut(cyl(2.9,0,y,-1,4))
    return s
def tab():
    return plate(13,6.4,2,3.3,0,0,3)+cut(cyl(2.9,0,0,-1,4))
def generate(name,code,out='print'):
    src=pathlib.Path('source',name+'.sculta')
    src.write_text('units("mm")\n'+name+' = '+code+'\n')
    dst=pathlib.Path(out,name+'.stl')
    result=subprocess.run(['npx','-y','sculta-3d@0.4.7','eval','--strict','--out',str(dst),str(src)],capture_output=True,text=True)
    print(result.stdout[:280],result.stderr[:650],flush=True)
    result.check_returncode()
    m=tm.load_mesh(dst)
    assert m.is_volume and m.body_count==1 and abs(m.bounds[0,2])<.001, (name,m.bounds,m.is_volume,m.body_count)
    return m
if __name__=='__main__':
    parts={n:generate(n,c) for n,c in [('face',front()),('base',base()),('hood',hood()+f' | rot(180,0,0) | move(0,{D},{H})'),('bridge',bridge()),('tab',tab())]}
    # Fast cut-down replicas of the actual mounts.
    generate('lcd_fit',front()+' | intersect('+box(87,59,0,PCB_Z,-1,12)+')','checks')
    generate('sensor_fit',front()+' | intersect('+box(90,49,0,95,-1,20)+')','checks')
    generate('usb_base_fit',base()+' | intersect('+box(18,43,-44,USB_Y,-1,14)+')','checks')
    generate('usb_wall_fit',hood()+' | intersect('+box(7,43,-51,USB_Y,B-1,25)+') | rot(0,90,0) | move(0,0,-48.4)','checks')
    generate('gauge',plate(44,21,3,0,0,0,3)+cut(cyl(PEN_ID,-11,0,-1,4))+cut(cyl(LED_D,3,0,-1,4))+cut(cyl(PILOT25,11,0,-1,4))+cut(cyl(PILOT3,17,0,-1,4)),'checks')
