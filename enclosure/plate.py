"""Pack one 220 mm square bed in a standard geometry-only 3MF."""
from assembly import load, np, tm, rotation_matrix
from zipfile import ZipFile,ZIP_DEFLATED
from xml.etree import ElementTree as ET
from math import pi
import sys
model=ET.Element('model',unit='millimeter',xmlns='http://schemas.microsoft.com/3dmanufacturing/core/2015/02')
res=ET.SubElement(model,'resources')
build=ET.SubElement(model,'build')
bounds=[]
volume=0
def place(n,x,y,turn=0):
    global volume
    index=str(len(bounds)+1)
    m=(tm.load_mesh('checks/lcd_fit.stl') if n=='lcd_fit' else load(n)).apply_transform(rotation_matrix(turn*pi/2,[0,0,1]))
    m.apply_translation(np.array([x,y,0])-m.bounds[0])
    assert m.bounds[1,:2].max()<216
    for b in bounds:
        assert np.min(np.minimum(m.bounds[1,:2],b[1,:2])-np.maximum(m.bounds[0,:2],b[0,:2]))<=-4
    bounds.append(m.bounds)
    volume+=m.volume
    obj=ET.SubElement(res,'object',id=index,type='model',name=n+'_'+index)
    mesh=ET.SubElement(obj,'mesh')
    vert=ET.SubElement(mesh,'vertices')
    tris=ET.SubElement(mesh,'triangles')
    for p in m.vertices: ET.SubElement(vert,'vertex',dict(zip('xyz',['%.7f'%v for v in p])))
    for f in m.faces: ET.SubElement(tris,'triangle',dict(zip(['v1','v2','v3'],map(str,f))))
    ET.SubElement(build,'item',objectid=index)
mode=sys.argv[1] if len(sys.argv)>1 else 'all'
dest={'all':'Hub-220.3mf','face':'Front-R8.3mf','lcd_fit':'checks/LCD-test-R8.3mf'}[mode]
if mode=='all':
    place('base',7,6,1)
    place('hood',7,135)
    place('face',112,7)
    for k in range(3): place('bridge',125+k*15,146)
    for k in range(4): place('tab',177,139+k*14)
else:
    place(mode,7,7)
with ZipFile(dest,'w',ZIP_DEFLATED) as z:
    z.writestr('[Content_Types].xml','<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/></Types>')
    z.writestr('_rels/.rels','<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Target="/3D/3dmodel.model" Id="rel0" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/></Relationships>')
    z.writestr('3D/3dmodel.model',ET.tostring(model,encoding='utf-8',xml_declaration=True))
r=tm.load_scene(dest)
assert len(r.geometry)==(10 if mode=='all' else 1) and all(m.is_volume for m in r.geometry.values()) and abs(r.volume-volume)<.01
print('Plate verified',r.bounds,round(volume,2))
# With sensors at the top, the face is exterior-down and the LCD lamp is
# on the RIGHT of the bed view. This also checks the standalone fit coupon.
panel=next(m for m in r.geometry.values() if np.allclose(m.extents[:2],[87,59] if mode=='lcd_fit' else [102,117]))
def contours(depth):
    return panel.section([0,0,1],[0,0,depth]).discrete
def limits(depth,width):
    a=next(a for a in contours(depth) if np.isclose(np.ptp(a[:,0]),width))
    return np.array([a[:,0].min(),a[:,0].max()])
win=limits(.75,61.2)
pocket=limits(2,74)
margins=np.abs(win-pocket)
assert np.allclose(margins,[4.9,7.9]),margins
assert np.isclose(win.mean(),panel.bounds[:,0].mean()-1.5)
if mode!='lcd_fit':
    cans=[a for a in contours(.75) if np.isclose(np.ptp(a[:,0]),18)]
    centre=panel.bounds[:,0].mean()
    xs=sorted((a[:,0].min()+a[:,0].max())/2-centre for a in cans)
    assert np.allclose(xs,[-32,-6])
    assert np.isclose(limits(.75,13.6).mean()-centre,23)
    print("Bed view sensor centres",xs,23)
print('Bed view, left and right LCD recesses in mm:',margins)
if mode!='lcd_fit':
    # Check all six pillar tops directly in bed coordinates after reloading.
    x0,y0=panel.bounds[0,:2]
    for x,y,h in [(x,y,11.0) for x in (-32,-6) for y in (85,115)]+[(8,102,8.5),(38,102,8.5)]:
        radius=np.linalg.norm(panel.vertices[:,:2]-[x0+51+x,y0-5+y],axis=1)
        for r0 in (1.025,3.2):
            ring=panel.vertices[np.isclose(radius,r0,atol=0.0001),2]
            assert len(ring)>=64 and abs(ring.max()-h)<.0001
    print('Pillar tops and bores verified')
