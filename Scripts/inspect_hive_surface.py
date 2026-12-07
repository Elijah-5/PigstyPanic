from pathlib import Path
import unreal,json,math
root=Path(unreal.Paths.project_dir()).resolve();m=unreal.load_asset('/Game/Pigsty/Models/13_beehive/Parts/Hive');assert m
s=next(x for x in unreal.load_asset('/Game/Pigsty/Data/DA_Balance').defenses if x.kind==unreal.DefenseKind.BEEHIVE)
d=m.get_static_mesh_description(0);pts=[]
for i in range(d.get_vertex_count()):
 v=d.get_vertex_position(unreal.VertexID(i));pts.append([v.y*s.mesh_scale.x+s.mesh_offset.x,-v.x*s.mesh_scale.y+s.mesh_offset.y,v.z*s.mesh_scale.z+s.mesh_offset.z])
triangles=[]
for i in range(d.get_polygon_count()):
 pid=unreal.PolygonID(i)
 vs=[d.get_vertex_position(d.get_vertex_instance_vertex(vi)) for vi in d.get_polygon_vertex_instances(pid)]
 pp=[[v.y*s.mesh_scale.x+s.mesh_offset.x,-v.x*s.mesh_scale.y+s.mesh_offset.y,v.z*s.mesh_scale.z+s.mesh_offset.z] for v in vs]
 for j in range(1,len(pp)-1):triangles.append([pp[0],pp[j],pp[j+1]])
rows=[]
for z in [65,75,85,95,100,105,115,125,135,139,145,150]:
 v=[(math.hypot(p[0],p[1]),p) for p in pts if abs(p[2]-z)<5]
 rows.append({'z':z,'max_radius':max((r for r,_ in v),default=0),'front_points':sorted([p for _,p in v if p[1]>0],key=lambda p:-p[1])[:3]})
out=root/'Saved/Validation/tier5-evolution/hive-surface.json';out.write_text(json.dumps({'bounds':[[min(p[j] for p in pts) for j in range(3)],[max(p[j] for p in pts) for j in range(3)]],'profile':rows,'vertices':pts,'triangles':triangles},indent=2)+'\n');print(json.dumps(rows))
