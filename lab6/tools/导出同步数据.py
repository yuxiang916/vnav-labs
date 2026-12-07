from pathlib import Path
import sys,json,struct,bisect,collections
ROOT=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(ROOT/'整理检查/新实验/python'),str(ROOT/'整理检查/新实验/绘图依赖')]
from rosbags.highlevel import AnyReader
from rosbags.typesys import get_typestore,Stores
import cv2,numpy as np
from scipy.spatial.transform import Rotation

source=Path(sys.argv[1]);out=ROOT/'lab6/data/frames';out.mkdir(parents=True,exist_ok=True)
store=get_typestore(Stores.ROS2_HUMBLE)
RGB='/tesse/left_cam/rgb/image_raw';DEPTH='/tesse/depth_cam/mono/image_raw';ODOM='/tesse/odom';INFO='/tesse/left_cam/camera_info'
def stamp(msg,fallback):
    t=msg.header.stamp.sec*10**9+msg.header.stamp.nanosec
    return int(t if t else fallback)
def tf_matrix(t):
    a=np.eye(4);q=t.rotation;a[:3,:3]=Rotation.from_quat([q.x,q.y,q.z,q.w]).as_matrix()
    a[:3,3]=[t.translation.x,t.translation.y,t.translation.z];return a
poses=[];edges={};camera_info=None;body_frame=None;tf_count=0
with AnyReader([source],default_typestore=store) as reader:
    selected=[c for c in reader.connections if c.topic in [ODOM,INFO,'/tf','/tf_static']]
    for connection,t,raw in reader.messages(connections=selected):
        if connection.topic==INFO:
            if camera_info is None:camera_info=reader.deserialize(raw,connection.msgtype)
        elif connection.topic==ODOM:
            msg=reader.deserialize(raw,connection.msgtype);p=msg.pose.pose;q=p.orientation
            poses.append((stamp(msg,t),[p.position.x,p.position.y,p.position.z],[q.x,q.y,q.z,q.w]));body_frame=msg.child_frame_id.strip('/')
        elif tf_count<1500:
            msg=reader.deserialize(raw,connection.msgtype);tf_count+=1
            for transform in msg.transforms:
                parent=transform.header.frame_id.strip('/');child=transform.child_frame_id.strip('/')
                if parent not in ('world','map','odom') and child not in ('world','map','odom'):
                    edges.setdefault((parent,child),tf_matrix(transform.transform))
assert camera_info is not None and poses,'Missing supplied calibration or ground truth'
poses.sort(key=lambda p:p[0]);times=[p[0] for p in poses];positions=np.asarray([p[1] for p in poses]);quaternions=np.asarray([p[2] for p in poses])
camera_frame=camera_info.header.frame_id.strip('/')
graph=collections.defaultdict(list)
for (parent,child),T in edges.items():graph[parent].append((child,T));graph[child].append((parent,np.linalg.inv(T)))
extrinsic=None;queue=[(body_frame,np.eye(4))];visited=set()
while queue:
    name,T=queue.pop(0)
    if name==camera_frame:extrinsic=T;break
    if name in visited:continue
    visited.add(name)
    queue.extend((child,T@edge) for child,edge in graph[name] if child not in visited)
extrinsic_source='bag_tf'
if extrinsic is None:
    extrinsic=np.array([[0,0,1,0],[-1,0,0,.05],[0,-1,0,0],[0,0,0,1]],dtype=float)
    extrinsic_source='course_starter_extrinsic'
K=np.asarray(getattr(camera_info,'K',getattr(camera_info,'k',None)),dtype=float).reshape(3,3)
D=np.asarray(getattr(camera_info,'D',getattr(camera_info,'d',None)),dtype=float)
if not len(D):D=np.zeros(5)
storage=cv2.FileStorage('',cv2.FILE_STORAGE_WRITE|cv2.FILE_STORAGE_MEMORY)
storage.write('K',K);storage.write('D',D.reshape(1,-1))
(out/'calibration.yml').write_text(storage.releaseAndGetString(),encoding='utf-8',newline='\n')

def interpolate(t):
    i=bisect.bisect_left(times,t)
    if i==0:return positions[0],quaternions[0]
    if i==len(times):return positions[-1],quaternions[-1]
    a,b=i-1,i;alpha=(t-times[a])/(times[b]-times[a]);p=(1-alpha)*positions[a]+alpha*positions[b]
    q1=quaternions[a];q2=quaternions[b];dot=float(q1@q2)
    if dot<0:q2=-q2;dot=-dot
    if dot>.9995:q=(1-alpha)*q1+alpha*q2
    else:
        angle=np.arccos(np.clip(dot,-1,1));q=(np.sin((1-alpha)*angle)*q1+np.sin(alpha*angle)*q2)/np.sin(angle)
    return p,q/np.linalg.norm(q)

images={};depths={};encodings=set();sample_count=0
with AnyReader([source],default_typestore=store) as reader:
    selected=[c for c in reader.connections if c.topic in [RGB,DEPTH]]
    for connection,t,data in reader.messages(connections=selected):
        msg=reader.deserialize(data,connection.msgtype);ts=stamp(msg,t);encodings.add(msg.encoding)
        raw=np.asarray(msg.data,dtype=np.uint8).reshape(msg.height,msg.step)
        if connection.topic==RGB:
            name=f'{ts}.png'
            if msg.encoding in ('rgb8','bgr8'):
                color=raw[:,:msg.width*3].reshape(msg.height,msg.width,3)
                image=cv2.cvtColor(color,cv2.COLOR_RGB2GRAY if msg.encoding=='rgb8' else cv2.COLOR_BGR2GRAY)
                if sample_count in (0,1945):
                    bgr=cv2.cvtColor(color,cv2.COLOR_RGB2BGR) if msg.encoding=='rgb8' else color
                    cv2.imencode('.png',bgr)[1].tofile(ROOT/f'lab6/results/rgb_{sample_count}.png')
            elif msg.encoding=='mono8':image=raw[:,:msg.width]
            else:raise ValueError('RGB encoding '+msg.encoding)
            cv2.imencode('.png',image)[1].tofile(out/name);images[ts]=(name,msg.width,msg.height);sample_count+=1
        else:
            if msg.encoding=='32FC1':
                depth=raw[:,:msg.width*4].copy().view('>f4' if msg.is_bigendian else '<f4').reshape(msg.height,msg.width).astype('<f4')
            elif msg.encoding=='16UC1':depth=raw[:,:msg.width*2].copy().view('>u2' if msg.is_bigendian else '<u2').reshape(msg.height,msg.width).astype('<f4')*.001
            else:raise ValueError('Depth encoding '+msg.encoding)
            name=f'{ts}.depth'
            with (out/name).open('wb') as file:file.write(struct.pack('<II',msg.width,msg.height));file.write(depth.tobytes())
            depths[ts]=(name,msg.width,msg.height)
        if sample_count and sample_count%500==0 and connection.topic==RGB:print('RGB frames exported',sample_count,flush=True)

ordered=sorted(images);depth_times=sorted(depths);rows=[];body_rows=[];offsets=[];missing=[];origin=ordered[0]
for ts in ordered:
    i=bisect.bisect_left(depth_times,ts);candidates=depth_times[max(0,i-1):min(len(depth_times),i+2)];dt=min(candidates,key=lambda v:abs(v-ts))
    if abs(dt-ts)>10_000_000:missing.append(ts);continue
    assert images[ts][1:]==depths[dt][1:],'Depth must be registered to RGB'
    if ts<times[0] or ts>times[-1]:missing.append(ts);continue
    position,quaternion=interpolate(ts);body=np.eye(4);body[:3,:3]=Rotation.from_quat(quaternion).as_matrix();body[:3,3]=position
    camera=body@extrinsic;camera_q=Rotation.from_matrix(camera[:3,:3]).as_quat()
    paths=f'{out.resolve().as_posix()}/{images[ts][0]} {out.resolve().as_posix()}/{depths[dt][0]}'
    values=[(ts-origin)/1e9,*camera[:3,3],*camera_q]
    rows.append(f'{values[0]:.9f} {paths} '+' '.join(f'{v:.12g}' for v in values[1:]))
    body_rows.append([ts,*position,*quaternion]);offsets.append(abs(dt-ts)/1e6)
(out/'frames.txt').write_text('\n'.join(rows)+'\n',encoding='utf-8',newline='\n')
np.savetxt(out/'body_poses.csv',np.asarray(body_rows),delimiter=',',header='timestamp_ns,x,y,z,qx,qy,qz,qw',comments='',fmt='%.15g')
report={'rgb_messages':len(images),'depth_messages':len(depths),'synchronized_frames':len(rows),'missing_or_unbracketed_stamps':missing,'max_rgb_depth_offset_ms':max(offsets),'duration_s':(ordered[-1]-origin)/1e9,'intrinsics':K.tolist(),'distortion':D.tolist(),'body_frame':body_frame,'camera_frame':camera_frame,'T_body_camera':extrinsic.tolist(),'extrinsic_source':extrinsic_source,'encodings':sorted(encodings),'ground_truth_samples':len(poses)}
(out/'sequence.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
(ROOT/'lab6/results/数据核验.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps(report,ensure_ascii=True,indent=2),flush=True)
