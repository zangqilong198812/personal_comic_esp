# uv run --with trimesh --with manifold3d python housing/check.py
import manifold3d as md,numpy as np
import trimesh as t,itertools,pathlib
d=pathlib.Path(__file__).resolve().parent
meshes={}
for f in sorted((d/'stl').glob('*.stl')):
 m=t.load_mesh(f)
 solid=md.Manifold(md.Mesh(m.vertices.astype(np.float32),m.faces.astype(np.uint32)))
 count=len(solid.decompose())
 print(f.stem, m.extents.round(3),round(m.volume/1000,3),'cm3',m.is_volume,count,m.euler_number)
 assert m.is_volume and count==1
 meshes[f.stem]=m
assert len(meshes)==4
for (a,x),(b,y) in itertools.combinations(meshes.items(),2):
 v=t.boolean.intersection([x,y],engine='manifold').volume
 print(a,b,round(v,6),'mm3')
 assert abs(v)<.001
# Sweep to the outside with 0.30 mm clearance around the STEP card.
for name,low,high in [
 ('0603 body',[-.80,8.95,12.50],[.80,9.75,13.15]),
 ('leads',[-2.55,9.05,12.16],[2.55,9.65,12.48]),
 ('microSD',[2.82,4.28,9.35],[25,16.06,11.60]),
 ('USB plug',[16.7,3.35,2.16],[26,15.35,8.16])]:
 tool=t.creation.box(bounds=[low,high])
 for part,m in meshes.items():
  v=t.boolean.intersection([tool,m],engine='manifold').volume
  print(name,part,round(v,6),'mm3')
  assert abs(v)<.001
