from pathlib import Path
import cadquery as cq
import trimesh
p=Path(__file__).parent
coupon=cq.Workplane('XY').rect(38,38).extrude(3).cut(cq.Workplane('XY').rect(13.5,24).extrude(3))
coupon=coupon.cut(cq.Workplane('XY').center(13,0).rect(3.4,12).extrude(3))
for name,obj in [('fit-coupon',coupon),('fit-test-tab',cq.Workplane('XY').rect(10,18).extrude(3))]:
 cq.exporters.export(obj,str(p/(name+'.stl')))
 assert trimesh.load(p/(name+'.stl')).is_watertight
