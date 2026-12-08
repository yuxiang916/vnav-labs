from pathlib import Path
import json
import numpy as np
from PIL import Image,ImageDraw,ImageFont

ROOT=Path(__file__).resolve().parents[1]
observations=[[1,2],[1,2,4],[1,2,4],[1,3,4,6],[3,4,5,6],[5,6,7,8],[6,8,9,10],[7,9,10,11,12]]
names=[f'x{i+1}' for i in range(8)]+[f'l{i+1}' for i in range(12)]
graph={n:set() for n in names}
for i in range(7):graph[f'x{i+1}'].add(f'x{i+2}');graph[f'x{i+2}'].add(f'x{i+1}')
for i,landmarks in enumerate(observations):
    for j in landmarks:graph[f'x{i+1}'].add(f'l{j}');graph[f'l{j}'].add(f'x{i+1}')
def eliminate(g,variables):
    g={k:set(v) for k,v in g.items()}
    for var in variables:
        adjacent=g.pop(var)
        for a in adjacent:
            g[a].discard(var)
            g[a].update(adjacent-{a})
    return g
preserves=[]
for var in names:
    adjacent=graph[var]
    if all(b in graph[a] for a in adjacent for b in adjacent-{a}):preserves.append(var)
after_landmark=eliminate(graph,['l2'])
after_poses=eliminate(graph,[f'x{i}' for i in range(1,8)])
def added_edges(g):
    return sorted([[a,b] for a in g for b in g[a] if a<b and b not in graph[a]])

try:font=ImageFont.truetype('DejaVuSans.ttf',13)
except OSError:font=ImageFont.load_default()
def draw(g,title):
    selected=[n for n in names if n in g];cell=25;left=55;top=55
    image=Image.new('RGB',(left+cell*len(selected)+15,top+cell*len(selected)+15),'white');d=ImageDraw.Draw(image)
    d.text((10,10),title,font=font,fill='black')
    for i,a in enumerate(selected):
        d.text((8,top+i*cell+5),a,font=font,fill='black');d.text((left+i*cell+2,top-25),a,font=font,fill='black')
        for j,b in enumerate(selected):
            color=(70,100,145) if a==b or b in g[a] else 'white'
            d.rectangle((left+j*cell,top+i*cell,left+(j+1)*cell,top+(i+1)*cell),fill=color,outline='#bbbbbb')
    return image
out=ROOT/'results';out.mkdir(exist_ok=True)
draw(graph,'Original block sparsity').save(out/'information_original.png')
draw(after_landmark,'Eliminate landmark 2').save(out/'information_without_l2.png')
draw(after_poses,'Retain last pose and landmarks').save(out/'information_last_pose.png')

# Check linear-variable elimination for arbitrary fixed rotations.
rng=np.random.default_rng(314159);edges=[];rhs=[]
for i,ls in enumerate(observations):
    for l in ls:edges.append((i,8+l-1));rhs.append(rng.normal(size=3))
for i in range(7):edges.append((i,i+1));rhs.append(rng.normal(size=3))
A=np.zeros((len(edges),20))
for i,(a,b) in enumerate(edges):A[i,a]=-1;A[i,b]=1
A=A[:,1:];B=np.asarray(rhs);X=np.linalg.lstsq(A,B,rcond=None)[0]
P=np.eye(len(A))-A@np.linalg.pinv(A)
full=float(np.linalg.norm(A@X-B)**2);reduced=float(np.linalg.norm(P@B)**2)
assert abs(full-reduced)<1e-10
report={'poses':8,'landmarks':12,'pose_observations':observations,'last_pose_landmarks':observations[-1],
        'most_landmarks_pose':8,'landmark2_observed_by':[1,2,3],
        'eliminate_landmark2_new_edges':added_edges(after_landmark),
        'preserve_sparsity_variables':preserves,'eliminate_past_poses_new_edges':added_edges(after_poses),
        'linear_elimination_cost_error':abs(full-reduced)}
(out/'spy_analysis.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps({k:v for k,v in report.items() if k!='eliminate_past_poses_new_edges'},ensure_ascii=True,indent=2))
