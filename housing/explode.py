# blender -b housing/Oat.blend -P housing/explode.py
import bpy as B,os
from mathutils import Vector
s=B.context.scene
for o in s.objects:
 for prefix,d in [('01',35),('02',0),('03',12),('04',24)]:
  if o.name.startswith(prefix):o.location.z+=d
s.camera.location=(92,-135,103)
s.camera.rotation_euler=(Vector((0,0,20))-s.camera.location).to_track_quat('-Z','Y').to_euler()
s.camera.data.ortho_scale=111
s.render.filepath=os.path.join(os.path.dirname(__file__),'Exploded.png')
B.ops.render.render(write_still=True)
