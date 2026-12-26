"""Validate the STL set, assemble, and add approximate electronics for visualization."""
from build import *
from trimesh.transformations import rotation_matrix
def cube(w,d,h,x,y,z):
    return tm.creation.box([w,d,h]).apply_translation([x,y,z])
def rod(r,h,x,y,z,axis='y'):
    m=tm.creation.cylinder(r,h,sections=64)
    if axis=='y': m.apply_transform(rotation_matrix(math.pi/2,[1,0,0]))
    if axis=='x': m.apply_transform(rotation_matrix(math.pi/2,[0,1,0]))
    return m.apply_translation([x,y,z])
def load(n):return tm.load_mesh('print/'+n+'.stl')
def faceplane(m):
    return m.apply_transform(np.eye(4)[[0,2,1,3]])
navy='263D52'; ivory='EEE9DC'; ink='151E27'; teal='378E94'; black='080C10'
parts={}
def put(n,m,col,group='front'):
    assert m.is_volume,n
    parts[n]=m,col,group
# Physical rotation from the face-down print to the installed panel.
bed_to_front=np.array([[-1,0,0,0],[0,0,1,0],[0,1,0,0],[0,0,0,1]])
assert np.linalg.det(bed_to_front[:3,:3])==1
put('Face',load('face').apply_transform(bed_to_front),navy)
put('Hood',load('hood').apply_transform(np.diag([1,-1,-1,1])).apply_translation([0,D,H]),ivory,'hood')
put('Base',load('base'),ivory,'base')
for i,(x,z,depth,ux,uz) in enumerate(BARS):
    bar=faceplane(load('bridge'))
    if ux: bar.apply_transform(rotation_matrix(math.pi/2,[0,1,0]))
    put('Bridge'+str(i),bar.apply_translation([x,depth,z]),teal)
for i,(x,z) in enumerate(TABS):
    m=faceplane(load('tab'))
    if x>0: m.apply_transform(np.diag([-1,1,1,1]))
    put('Tab'+str(i),m.apply_translation([x,LCD_SEAT+3.2,z]),teal)
printed=list(parts)
put('TFT PCB',cube(PCB_W,1.6,PCB_H,PCB_X,LCD_SEAT+.8,PCB_Z),'AB342D')
put('TFT lamp clearance',cube(4.5,4.8,15,32.5*WIDE,LCD_SEAT-2.4,PCB_Z),'D5BA6D')
put('Touch panel',cube(GLASS_W,5,GLASS_H,LCD_X,LCD_SEAT-2.5,LCD_Z),ink)
put('Display',cube(48.96,.15,36.72,LCD_X,LCD_SEAT-5.08,LCD_Z),'0E1118')
for sign in [-1,1]:
    put('TFT header'+str(sign),cube(48,17,2.6,PCB_X-5*WIDE,LCD_SEAT+10.1,PCB_Z+sign*24),'202020')
put('HC-SR04',cube(45.2,1.6,20.4,SONAR_X,9.8,ROW),'1B476D')
for i,x in enumerate(CANS):
    put('Transducer'+str(i),rod(8,12,x,3,ROW),'AFBBC2')
    put('Mesh'+str(i),rod(6.85,.12,x,-3.06,ROW),'131D23')
    put('Diaphragm'+str(i),rod(5.5,.08,x,-3.16,ROW),'25323B')
put('DHT board',cube(17,1.6,22,DHT_X,DHT_SEAT+.8,DHT_Z-3),ink)
put('DHT11',cube(12,5.5,15.5,DHT_X,DHT_SEAT-2.75,DHT_Z),'40B4DA')
for i in range(5):
    for j in range(4):
        put('DHT grid%d%d'%(i,j),cube(1.6,.12,1.55,DHT_X+(j-1.5)*2.54,DHT_SEAT-5.55,DHT_Z+(i-2)*2.7),'0F4D69')
# Allow a 2.5 mm header shoulder in addition to the measured 10 mm housing.
# Represent each outgoing lead with a 5/6 mm radius quarter turn toward the rear.
leads=[]
def lead(name,origin,direction,radius,color):
    o=np.array(origin)
    v=np.array(direction)
    back=np.array([0.,1.,0.])
    spans=np.where(v!=0,PLUG,2.5)
    put(name+' plug',cube(*spans,*(o+v*PLUG/2)),ink)
    end=o+v*PLUG
    path=[end+radius*(np.sin(a)*v+(1-np.cos(a))*back) for a in np.linspace(0,np.pi/2,15)]
    path.append(path[-1]+back*14)
    segments=[]
    for a,b in zip(path,path[1:]):
        segments.append(tm.creation.cylinder(.8,segment=np.stack([a,b]),sections=16))
    put(name+' lead',tm.util.concatenate(segments),color)
    leads.extend([name+' plug',name+' lead'])
dz=DHT_Z-14
dy=DHT_SEAT-1.6
sz=ROW-10.2
put('DHT shoulder',cube(7.62,2.54,2.5,DHT_X,dy,dz-1.25),ink)
put('HC shoulder',cube(10.16,2.54,2.5,SONAR_X,12.2,sz-1.25),ink)
for i,col in enumerate(['DB5550','E3B74F','5869B6']):
    lead('DHT'+str(i),[DHT_X+2.54*(i-1),dy,dz-2.5],[0,0,-1],5,col)
for i,col in enumerate(['DB5550','E3B74F','EAE7DB','5869B6']):
    lead('HC'+str(i),[SONAR_X+2.54*(i-1.5),12.2,sz-2.5],[0,0,-1],6,col)
put('LED',tm.creation.icosphere(subdivisions=3,radius=2.5).apply_translation([0,.25,11.6]),'248CFF')
for i,(x,z) in enumerate(FACE_HOLES):
    put('Screw'+str(i),rod(2.8,1.45,x,-.725,z),'4D6370')
    for j in [0,1]:put('Drive%d%d'%(i,j),cube(.55 if j else 3,.1,3 if j else .55,x,-1.48,z),black)
put('ESP32',cube(51.8,28.2,1.6,ESP_X+23.8,USB_Y,12.8),ink,'base')
put('Micro USB',cube(6,7.8,2.8,ESP_X-.5,USB_Y,15),'A2A7AC','base')
put('Socket',cube(.15,6.6,1.95,ESP_X-3.55,USB_Y,15),black,'base')
put('Perfboard',cube(PERF_W,PERF_D,1.6,-42+PERF_W/2,USB_Y,25),'186A54','base')
put('Stylus',rod(4.7,118,61.5,41,63,'z'),'D99246','base')
put('Cap',rod(4.72,6,61.5,41,125,'z'),navy,'base')
def save(name,exploded=False):
    sc=tm.Scene()
    for n,(m,c,g) in parts.items():
        a=m.copy()
        if exploded:a.apply_translation(dict(front=[0,-62,0],base=[0,0,0],hood=[0,14,80])[g])
        a.visual.face_colors=list(bytes.fromhex(c))+[255]
        a.apply_transform(rotation_matrix(-math.pi/2,[1,0,0])).apply_scale(.001)
        sc.add_geometry(a,node_name=n,geom_name=n)
    sc.export(name+'.glb')
def check():
    checks=0
    def clear(n,m,p,b):
        nonlocal checks
        checks+=1
        if np.all(np.minimum(m.bounds[1],b.bounds[1])-np.maximum(m.bounds[0],b.bounds[0])>1e-5):
            overlap=m.intersection(b).volume
            assert abs(overlap)<.001,(n,p,overlap)
    for n,(m,_,_) in parts.items():
        for p in printed:
            if p!=n:clear(n,m,p,parts[p][0])
    for n in leads+['DHT shoulder','HC shoulder','Perfboard']:
        m=parts[n][0]
        for p in ['TFT PCB','TFT header1','TFT header-1','HC-SR04','DHT board','DHT11']:
            clear(n,m,p,parts[p][0])
    # Conservative swept volumes also cover a forward-facing HC pin strip.
    for p,(m,_,_) in parts.items():
        if p in printed or p.startswith('TFT'):
            clear('DHT cable corridor',cube(9,23,18.6,DHT_X,14.5,dz-9.3),p,m)
            clear('HC cable corridor',cube(11,25,19.5,SONAR_X,18.5,sz-9.75),p,m)
    # Check straight insertion of the display and the entire lamp envelope.
    face=parts['Face'][0]
    clear('window',cube(GLASS_W+.8,12,GLASS_H+.8,LCD_X,4,LCD_Z),'face',face)
    for width in [PCB_W,PCB_MAX]:
        cx=WIDE*(PCB_MAX-width)/2
        clear('PCB pocket',cube(width+.8,4,PCB_H+.8,cx,LCD_SEAT+2,PCB_Z),'face',face)
        assert abs((LCD_X+WIDE*GLASS_W/2)-(cx+WIDE*width/2))==MARGIN
        for x,z in TABS:
            assert abs(x-cx)-width/2 < 9.8-2.5  # tab overlap
    for n in printed:
        m=parts[n][0]
        clear(n,m,'plug path',cube(24,16,9,ESP_X-15.7,USB_Y,15))
        for x,y in BASE_HOLES:clear(n,m,'base pilot',rod(1.2,9,x,y,7.1,'z'))
        for x,z in FACE_HOLES:clear(n,m,'face pilot',rod(1.2,10,x,5,z))
        for x,z in TABS:clear(n,m,'tab pilot',rod(.96,8,x,LCD_SEAT+2.4,z))
        for bar in BARS:
            for x,z,depth in bar_holes(bar):clear(n,m,'bridge pilot',rod(.96,8,x,depth-1,z))
        for s in [-1,1]:clear(n,m,'ESP bolt',rod(1,14,ESP_X,USB_Y+s*ESP_PITCH/2,7,'z'))
    print('Clearance checks passed:',checks)
    print('Printed volume (solid) cm3',sum(parts[n][0].volume for n in printed)/1000)
if __name__=='__main__':
    check()
    save('assembled')
    save('exploded',True)
