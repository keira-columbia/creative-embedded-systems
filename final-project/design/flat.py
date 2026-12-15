from pathlib import Path
Path("Flat").mkdir(exist_ok=True)
import cadquery as cq
import trimesh
W=cq.Workplane
depth=99
wall=1.24
# X across the front, Y up, Z from face to back. Both prints sit on XY.
def slab(w,z,h):
    return W("XY").add(w).toPending().extrude(h).translate((0,0,z))
def block(x,y,z,w,h,d):
    return W('XY').box(w,h,d,centered=(True,True,False)).translate((x,y,z))
def pill(x,y,z,w,h,d,r):
    return block(x,y,z,w,h,d).edges('|Z').fillet(r)
def disc(x,y,z,r,h):
    return W('XY').circle(r).extrude(h).translate((x,y,z))
# Tangent radii at silhouette corners
def rounded(pts):
    w=W("XY").polyline([(x,y) for x,y,r in pts]).close().val()
    for r in sorted(set(p[2] for p in pts), reverse=True):
        verts=[v for v in w.Vertices() if any(abs(v.X-x)+abs(v.Y-y)<.001 and a==r for x,y,a in pts)]
        if r and verts:w=w.fillet2D(r,verts)
    return w
half=[(59,0,12),(59,75,11),(39,89,10),(72,117,34),(65,164,34),(28,179,55)]
outline=rounded(half+[(-x,y,r) for x,y,r in reversed(half)])
inner=outline.offset2D(-wall)[0]
# 45 degree transition at the face, offset in parallel inside
def soften(w,z,h,c,r):
    p=slab(w,z,h).faces('<Z').edges().chamfer(c)
    return p.edges(cq.selectors.BoxSelector((-200,-10,z+c-.01),(200,230,z+c+.01))).fillet(r)
outside=soften(outline,0,depth,6,16)
inside=soften(inner,wall,depth,5.28,14.76)
shell=outside.cut(inside)
# hollow decorative crest, toes, flippers and tail with open backs
def fin(points,h):
    global shell
    w=rounded(points)
    shell=shell.union(soften(w,0,h,1.7,2.65).cut(soften(w.offset2D(-wall)[0],wall,h,1,1.41)).cut(slab(inner,wall,h)))
for x,y in [(-26,199),(0,206),(26,199)]:
    fin([(x-13,172,3),(x+1,y,4.8),(x+14,172,3)],21)
for s in [-1,1]:
    fin([(s*54,80,4),(s*73,64,10),(s*70,38,10),(s*51,48,5)],21)
    fin([(s*27,0,5),(s*71,0,11),(s*67,32,15),(s*31,30,13)],28)
# Paint guides cut shallowly into the face. Keep a continuous skin underneath.
belly=W('XY').center(0,47).ellipse(35,38).extrude(.48).cut(W('XY').center(0,47).ellipse(33.6,36.6).extrude(1))
shell=shell.cut(belly)
for sign in [-1,1]:
    for x,y,r in [(37,122,2.4),(45,126,1.7),(45,119,1.25)]:
        shell=shell.cut(disc(sign*x,y,-.1,r,.58))
    for x,y in [(38,8),(46,10),(54,8)]:
        shell=shell.cut(pill(sign*x,y,-.1,4.4,7,.58,2))
# Screen aperture overlaps the board edges. Finger scallops at the USB end.
shell=shell.cut(pill(0,137,-1,47,21.8,6,3))
for y in [128,146]: shell=shell.cut(disc(-23,y,-1,7,6))
shell=shell.cut(block(-50,137,1.24,54,19,17))
for y in [122.4,151.6]: shell=shell.union(block(6,y,1,42,2.4,7))
shell=shell.union(block(-51,126,1,29,3,12))
# Twin transducer holes and split shelf to let the four sensor pins through.
for x in [-13,13]:shell=shell.cut(disc(x,59,-1,9.6,6))
for x in [-18,18]:shell=shell.union(block(x,44,1,12,2.5,16))
# Right side adhesive mount. 87 mm clear longitudinally.
shell=shell.union(block(52,13.5,1,11.5,2.6,93))
shell=shell.union(block(57.1,43,1,1.8,59,92))
shell=shell.mirror("YZ")
lid=slab(outline,0,1.24)
# Scalloped dorsal ridge doubles as upright lid reinforcement.
ridge=rounded([(31,.55,0),(31,-4,1.8),(47,-18,4),(56,-5,2.5),(73,-20,4),(83,-5,2.5),(101,-21,4),(111,-5,2.5),(128,-20,4),(138,-5,2.5),(154,-17,4),(162,-3,2),(162,.55,0)])
spine=slab(ridge,-2.2,4.4).rotate((0,0,0),(1,1,1),120)
lid=lid.union(spine)
lid=lid.cut(disc(0,180,-1,10,5))
# Tail, integrated into the exterior. Broad flat sole and an upturned tip.
sections=[]
for distance,w,base,top in [(-.6,34,0,42),(5,33,0,38),(12,30,0,31),(19,26,0,26),(26,21,0,22),(30,18,1,21),(35,15,6,22),(38,11,10,24),(41,7,14,25),(43,3,17,24)]:
    r=min(w*.45,(top-base)*.42)
    profile=pill(0,(top+base)/2,-distance,w,top-base,1,r)
    sections.append(profile.faces('<Z').val().outerWire())
tail=cq.Solid.makeLoft(sections,ruled=True)
lid=lid.union(W(obj=tail))
# Check assembled lid for unintended intersections.
back=lid.rotate((0,0,0),(0,1,0),180).translate((0,0,depth+1.24))
assert shell.intersect(back).val().Volume()<.001

flat=back.translate((0,0,-depth))
print("lid area",slab(outline,0,1).val().Volume())
cq.exporters.export(flat,"Flat/02-Back-flat.stl",tolerance=.05,angularTolerance=.1)
cq.exporters.export(cq.Compound.makeCompound([shell.val(),back.val()]),"Flat/Pebble-flat.step")
cq.exporters.export(shell,"Shell.stl",tolerance=.05,angularTolerance=.1)
body=trimesh.load("Shell.stl")
cover=trimesh.load("Flat/02-Back-flat.stl")
for m in [body,cover]:
    assert m.is_volume and len(m.split())==1 and abs(m.bounds[0,2])<.01
    print(m.extents, m.area_faces[(m.triangles[:,:,2].max(axis=1)<.001)].sum())
import shutil
shutil.copyfile("Shell.stl","Flat/01-Body.stl")
cover.apply_translation([body.bounds[1,0]+10-cover.bounds[0,0],9,0])
pair=trimesh.util.concatenate([body,cover])
print(pair.extents)
pair.export("Flat/Large-bed-only.stl")
# Bench envelopes after mirror, axis from display towards lid
checks={
'board 52x26':block(0,137,3,52,26,4),
'screen 33x19': block(-3,137,-1,33,19,5),
'header sockets':block(0,137,7,50,26,32),
'USB overmold 15x10':block(48,137,1.5,46,15,10),
'HC-SR04 PCB':block(0,59,12,46,23,4),
'sensor leads':block(0,35,11,13,27,7),
'breadboard':block(-51.2,42.6,6.5,10,55.5,84),
'jumpers':block(-33.7,43,19,25,47,68)}
for sign in [-1,1]:
    checks['sensor '+str(sign)]=disc(sign*13,59,-3,8.4,16)
    checks['button '+str(sign)]=disc(22,137+sign*9,-2,4.5,6)
for label,c in checks.items():
    overlap=sum(p.intersect(c).val().Volume() for p in (shell,back))
    print(label,round(overlap,3))
    assert overlap<.001,label