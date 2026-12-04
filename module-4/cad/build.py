from pathlib import Path
import cadquery as cq
import math,json
import trimesh
out=Path(__file__).parent
# All dimensions mm. Panel prints face UP, rear flat on bed.
# Servo body opening: 24 x 13.5 mm. Assemble with output shaft facing front;
# check the flange and shaft placement on the actual servo before securing it.
panel=cq.Workplane('XY').box(150,130,3,centered=(True,False,False)).edges('|Z').fillet(4)
panel=panel.cut(cq.Workplane('XY').center(0,48).rect(13.5,24).extrude(3))
# Adjustable servo flange screw slots and adjacent tie channels.
for y in [33,63]:
    panel=panel.cut(cq.Workplane('XY').center(0,y).slot2D(7,2.8,90).extrude(3))
for x in [-12,12]:
    for y in [37,59]:
        panel=panel.cut(cq.Workplane('XY').center(x,y).rect(3,7).extrude(3))
# Lower, open ESP32 mount: screen faces out; two ties over board ends.
# These slots allow adjustment; board held off rear pins with foam/card spacer.
for x in [-30,30]:
    for y in [9,29]:
        panel=panel.cut(cq.Workplane('XY').center(x,y).rect(4,6).extrude(3))
# Five fixed accessory silhouettes on a 49 mm radius arc, measured from nominal shaft.
# Actual shaft position depends on orientation; check with printed full-size template.
shaft=(0,54)
angles=[150,120,90,60,30]
centres=[]
def poly(points): return cq.Workplane('XY').polyline(points).close().extrude(1)
def accessory(i):
    if i==0: # coat
        return poly([(-4,6),(-7,4),(-10,-2),(-6,-4),(-4,0),(-5,-9),(5,-9),(4,0),(6,-4),(10,-2),(7,4),(4,6),(2,3),(-2,3)])
    if i==1: # scarf
        return poly([(-6,6),(6,6),(6,2),(2,2),(5,-9),(1,-10),(-2,1),(-3,-7),(-7,-7),(-5,2),(-6,2)])
    if i==2: # umbrella
        top=cq.Workplane('XY').circle(9).extrude(1).intersect(cq.Workplane('XY').center(0,4.5).rect(18,9).extrude(1))
        return top.union(cq.Workplane('XY').center(0,-3).rect(1.8,9).extrude(1)).union(poly([(0,-7),(0,-9),(4,-9),(4,-6),(2.5,-6),(2.5,-7)]))
    if i==3: # hat
        return cq.Workplane('XY').center(0,1).rect(12,7).extrude(1).union(cq.Workplane('XY').center(0,-3).ellipse(11,2).extrude(1))
    # sunglasses
    return cq.Workplane('XY').center(-5,0).circle(4.5).extrude(1).union(cq.Workplane('XY').center(5,0).circle(4.5).extrude(1)).union(cq.Workplane('XY').rect(4,1.5).extrude(1))
for i,a in enumerate(angles):
    x=49*math.cos(math.radians(a)); y=54+49*math.sin(math.radians(a))
    centres.append((x,y))
    panel=panel.union(accessory(i).translate((x,y,3)))
    # index numerals are legible even with a single filament color; paint optionally.
    panel=panel.union(cq.Workplane('XY').text(str(i+1),5,0.6,combine=True).translate((x,y-14,3)))
panel=panel.union(cq.Workplane('XY').text('BEFORE YOU LEAVE',7,0.6,combine=True).translate((0,119,3)))
panel=panel.union(cq.Workplane('XY').text('IDLE',4,0.6,combine=True).translate((-62,54,3)))
# Pointer over stock plastic single arm: align screw holes, secure using fine wire/ties.
# No untested printed spline. Hub bore retains access to stock centre screw.
pointer=cq.Workplane('XY').circle(7).extrude(2)
pointer=pointer.union(cq.Workplane('XY').polyline([(-3,0),(-3,33),(-6,33),(0,41),(6,33),(3,33),(3,0)]).close().extrude(2))
pointer=pointer.cut(cq.Workplane('XY').circle(3).extrude(2))
for y in [10,19]:
    for x in [-1.8,1.8]:
        pointer=pointer.cut(cq.Workplane('XY').center(x,y).circle(0.8).extrude(2))
# Stand feet: print on broad side. A top slot grips the panel with 0.4 mm clearance.
foot=cq.Workplane('XY').polyline([(-24,0),(35,0),(35,9),(10,27),(-6,27),(-24,9)]).close().extrude(8)
foot=foot.cut(cq.Workplane('XY').center(0,20).rect(3.4,16).extrude(8))
# Each foot slot receives the panel bottom edge; two feet are required.
parts={'rack-panel':panel,'pointer-stock-horn-adapter':pointer,'foot-print-two':foot}
report={}
for name,obj in parts.items():
    shape=obj.val()
    assert shape.isValid(),name
    assert len(obj.solids().vals())==1,(name,len(obj.solids().vals()))
    cq.exporters.export(obj,str(out/(name+'.step')))
    cq.exporters.export(obj,str(out/(name+'.stl')),tolerance=0.08,angularTolerance=0.15)
    mesh=trimesh.load(out/(name+'.stl'))
    assert mesh.is_watertight,name
    report[name]={'bounds_mm':mesh.extents.tolist(),'volume_cm3':float(mesh.volume/1000),'watertight':bool(mesh.is_watertight)}
(out/'validation.json').write_text(json.dumps(report,indent=2))
# Full-size front template in SVG for checking component fit before printing.
s=['<svg xmlns="http://www.w3.org/2000/svg" width="150mm" height="130mm" viewBox="-75 0 150 130">','<g transform="translate(0 130) scale(1 -1)" fill="none" stroke="black" stroke-width="0.3">','<rect x="-75" y="0" width="150" height="130"/>','<rect x="-6.75" y="36" width="13.5" height="24"/>','<circle cx="0" cy="54" r="2"/>']
for x,y in centres:s.append(f'<circle cx="{x}" cy="{y}" r="9"/>')
s.append('</g></svg>');(out/'fit-template-100-percent.svg').write_text('\n'.join(s))
print(json.dumps(report,indent=2))
