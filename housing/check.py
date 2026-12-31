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
