"""Run with Blender 5.x in background. All model coordinates are millimetres."""
import bpy as B,bmesh,math,os
from math import sin,cos,pi
from mathutils import Vector
D=os.path.dirname(os.path.abspath(__file__))
os.makedirs(D+'/stl',exist_ok=True)
B.ops.wm.read_factory_settings(use_empty=True)
S=B.context.scene
S.unit_settings.system='METRIC'
S.unit_settings.scale_length=.001
S.unit_settings.length_unit='MILLIMETERS'
def mat(name,col):
 m=B.data.materials.new(name);m.diffuse_color=(*col,1);m.use_nodes=True
 n=m.node_tree.nodes.get('Principled BSDF');n.inputs['Base Color'].default_value=(*col,1)
 n.inputs['Roughness'].default_value=.59
 return m
oat=mat('Oat | PA12',(.84,.734,.58))
cap=mat('Sandstone',(.71,.574,.413))
def obj(name,verts,faces):
 m=B.data.meshes.new(name);m.from_pydata(verts,[],faces);m.update()
 ob=B.data.objects.new(name,m);S.collection.objects.link(ob);m.materials.append(oat)
 return ob
def loft(name,rings):
 n=len(rings[0]);v=sum(rings,[]);f=[tuple(reversed(range(n)))]
 for i in range(len(rings)-1):
  for j in range(n):
   a=i*n+j;b=i*n+(j+1)%n;f.append((a,b,b+n,a+n))
 f.append(tuple(range(len(v)-n,len(v))))
 return obj(name,v,f)
def outline(w,h,r,x=0,y=0,n=20):
 return [(x+sx*(w/2-r)+r*cos(a),y+sy*(h/2-r)+r*sin(a)) for k,(sx,sy) in enumerate([(1,1),(-1,1),(-1,-1),(1,-1)]) for a in [(k+i/n)*pi/2 for i in range(n+1)]]
def rr(w,h,r,z0,z1,x=0,y=0,b=0,t=0,name='tool'):
 layers=[(z0,0)] if not b else [(z0+b-b*cos(a),b-b*sin(a)) for a in [i*pi/32 for i in range(17)]]
 layers+= [(z1,0)] if not t else [(z1-t+t*sin(a),t-t*cos(a)) for a in [i*pi/32 for i in range(17)]]
 return loft(name,[[(u,v,z) for u,v in outline(w-2*d,h-2*d,r-d,x,y)] for z,d in layers])
def lathe(x,y,layers,name='tool'):
 return loft(name,[[(x+r*cos(i*pi/48),y+r*sin(i*pi/48),z) for i in range(96)] for r,z in layers])
def cyl(x,y,r,z0,z1):return lathe(x,y,[(r,z0),(r,z1)])
def select(o):
 B.ops.object.select_all(action='DESELECT');o.select_set(True);B.context.view_layer.objects.active=o
def boolean(o,c,op='DIFFERENCE'):
 select(o);m=o.modifiers.new('solid','BOOLEAN');m.solver='MANIFOLD';m.operation=op;m.object=c
 B.ops.object.modifier_apply(modifier=m.name);B.data.objects.remove(c,do_unlink=True)
 assert len(o.data.polygons)>0
def add(o,c):boolean(o,c,'UNION')
def cut(o,c):boolean(o,c)
# Split plane z=0. Front positive, rear negative. Four thread-forming screws.
W,H,R=41,56,11
F=rr(W,H,R,0,14.4,b=.34,t=5.4,name='01 Oat | front')
A=rr(W,H,R,-8.8,0,b=4.3,t=.34,name='02 Oat | rear')
P=rr(36.2,42.4,5.1,0,1.6,name='03 Insulating carrier')
cut(F,rr(37,43.2,5.5,-1,1.92))
cut(F,rr(36.6,41.2,5,-1,12.5,t=2.3))
cut(A,rr(33,41,3,-6.8,1,b=1.3))
for x in [-10.4,10.4]:
 for y in [-24,24]:
  cut(A,cyl(x,y,1.18,-10,1))
  cut(A,cyl(x,y,2.16,-10,-6.7))
  cut(F,cyl(x,y,.83,-1,6.7))
# Integral neck bridge with a through-slot
add(F,rr(20,9,4.4,3.2,9.4,y=29,b=1.7,t=1.7))
cut(F,rr(14.6,3.1,1.5,2,11,y=29.4))
# Lead opening at the lower-right of the carrier
cut(P,rr(5,6,1.4,-1,3,14.8,-14))
Y=-10.45
cut(F,lathe(0,Y,[(6.47,11),(6.47,14.05),(6.82,14.4),(6.82,16)]))
K=lathe(0,Y,[(2.3,9),(2.3,11.17),(7.65,11.17),(7.65,12.41),(6.1,12.41),(6.1,13.9),(6.03,14.02),(5.90,14.08),(5.45,14.08),(4.4,14.01),(3.1,13.89),(1.5,13.79),(.45,13.77)],'04 Bookmark | star key')
K.data.materials[0]=cap
def star(z):
 pts=[]
 for i in range(96):
  a=i*pi/48
  r=.98+1.92*(1-abs(sin(2*a)))**3
  pts.append((r*cos(a),Y+r*sin(a),z))
 return pts
cut(K,loft('engraving',[star(13.26),star(15)]))
add(P,rr(9,9,1.45,1.4,3.8,0,Y))
# Two switch guides with gaps for bent contacts
for x in [-3.85,3.85]:
 add(P,rr(1.1,4,.46,3.55,5.15,x,Y))
# Official STEP: main PCB 20.95 x 17.78, receptacle centre +2.36 above underside.
BX,BY=4.6,9.35
for y in [BY-7.45,BY+7.45]:
 add(P,rr(17.5,2.05,.8,1.38,2.42,BX,y))
for y in [BY-9.85,BY+9.85]:
 add(P,rr(14,1.2,.52,1.35,4.28,BX,y))
for x in [BX-11.46,BX+11.46]:
 for y in [BY-6.35,BY+6.35]:
  add(P,rr(1.23,2.7,.58,1.4,3.97,x,y))
# USB-C plug overmold passage rotated from XY profile to YZ
def side_port(w,h,r,cy,cz):
 u=rr(w,h,r,13,24)
 for v in u.data.vertices:
  x,y,z=v.co;v.co=(z,x+cy,y+cz)
 u.data.update();cut(F,u)
side_port(14,6.6,1.65,BY,5.06)
# STEP MicroSD v2 bounds in YZ: 4.58..15.76, 9.65..11.30
side_port(13.4,2.65,.65,10.17,10.475)
# Microphone grill and aperture for a separate fibre/LED
MX,MY=1.2,15.6
for x in [MX-2.5,MX,MX+2.5]:cut(F,cyl(x,MY,.65,11,16))
# Prewired 0603. Narrow throat supports the package, flared face diffuses light.
cut(F,rr(2.6,1.5,.25,11.9,13.20,0,BY))
cut(F,rr(5.6,1.05,.22,12.0,12.86,0,BY))
cut(F,lathe(0,BY,[(.50,13.05),(.50,13.48),(.91,14.4),(.91,16)]))
# Export each mesh in assembly coordinates; slicers can place it on the bed.
parts=[F,A,P,K]
B.context.preferences.filepaths.save_version=0
for o,name in zip(parts,['01_front','02_rear','03_carrier','04_key']):
 select(o)
 bm=bmesh.new();bm.from_mesh(o.data)
 bmesh.ops.remove_doubles(bm,verts=bm.verts[:],dist=.00002)
 bmesh.ops.triangulate(bm,faces=bm.faces[:])
 bmesh.ops.recalc_face_normals(bm,faces=bm.faces[:])
 print(name,'boundary',sum(not e.is_manifold for e in bm.edges),'volume',bm.calc_volume())
 bm.to_mesh(o.data);bm.free();o.data.update()
 B.ops.wm.stl_export(filepath=D+'/stl/'+name+'.stl',export_selected_objects=True,apply_modifiers=True)
# Studio scene, hide all non-printed details in the viewport
def studio(o):
 o.hide_set(True);o.hide_select=True
def point(o,p):o.rotation_euler=(Vector(p)-o.location).to_track_quat('-Z','Y').to_euler()
def light(x,y,z,power,size):
 B.ops.object.light_add(type='AREA',location=(x,y,z));o=B.context.object;o.data.energy=power;o.data.shape='DISK';o.data.size=size;point(o,(0,0,0));studio(o)
S.render.engine='CYCLES';S.cycles.samples=10;S.cycles.use_denoising=True
S.render.resolution_x=1050;S.render.resolution_y=1050;S.render.resolution_percentage=100
S.world=B.data.worlds.new('Gallery');S.world.color=(.35,.35,.35)
S.view_settings.view_transform='AgX'
B.ops.object.camera_add(location=(66,-73,188))
cam=B.context.object;cam.data.type='ORTHO';cam.data.ortho_scale=84;cam.data.clip_end=1500
point(cam,(0,2,2));S.camera=cam;studio(cam)
light(-70,30,115,185000,72);light(80,-30,85,77000,94);light(0,80,40,55000,45)
B.ops.mesh.primitive_plane_add(size=1000,location=(0,0,-8.85))
floor=B.context.object;floor.data.materials.append(mat('Limestone',(.33,.33,.31)));studio(floor)
for screen in B.data.screens:
 for ar in screen.areas:
  if ar.type=='VIEW_3D':
   sp=ar.spaces.active;sp.clip_start=.05;sp.clip_end=3000;sp.region_3d.view_distance=100;sp.region_3d.view_rotation=cam.rotation_euler.to_quaternion();sp.region_3d.view_perspective='ORTHO';sp.overlay.show_overlays=False;sp.shading.color_type='MATERIAL';sp.shading.show_cavity=True
B.ops.object.select_all(action='DESELECT')
B.ops.wm.save_as_mainfile(filepath=D+'/Oat.blend')
S.render.filepath=D+'/Oat.png';B.ops.render.render(write_still=True)
F.hide_render=True;K.hide_render=True
S.render.filepath=D+'/Inside.png';B.ops.render.render(write_still=True)
