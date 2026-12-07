from pathlib import Path
import sys,json,hashlib,tarfile
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'整理检查/新实验/python'))
from rosbags.highlevel import AnyReader
from rosbags.typesys import get_typestore,Stores
import cv2,numpy as np

folder=Path(sys.argv[1]);name=sys.argv[2]
out=ROOT/'lab5/data/frames'/name
out.mkdir(parents=True,exist_ok=True)
store=get_typestore(Stores.ROS2_HUMBLE)
count=0;first=None;last=None;rows=[]
with AnyReader([folder],default_typestore=store) as reader:
    selected=[c for c in reader.connections if c.msgtype=='sensor_msgs/msg/Image' and ('rgb' in c.topic or 'color' in c.topic) and 'depth' not in c.topic]
    if not selected:raise RuntimeError('RGB image topic not found')
    topic=selected[0].topic
    for conn,stamp,data in reader.messages(connections=[selected[0]]):
        msg=reader.deserialize(data,conn.msgtype)
        if first is None:first=stamp
        last=stamp
        raw=np.asarray(msg.data,dtype=np.uint8).reshape(msg.height,msg.step)
        if msg.encoding in ('rgb8','bgr8'):
            image=raw[:,:msg.width*3].reshape(msg.height,msg.width,3)
            image=cv2.cvtColor(image,cv2.COLOR_RGB2GRAY if msg.encoding=='rgb8' else cv2.COLOR_BGR2GRAY)
        elif msg.encoding=='mono8':image=raw[:,:msg.width]
        elif msg.encoding in ('rgba8','bgra8'):
            image=raw[:,:msg.width*4].reshape(msg.height,msg.width,4)
            image=cv2.cvtColor(image,cv2.COLOR_RGBA2GRAY if msg.encoding=='rgba8' else cv2.COLOR_BGRA2GRAY)
        else:raise RuntimeError('Unexpected encoding '+msg.encoding)
        filename=f'{count:06d}.png'
        cv2.imencode('.png',image)[1].tofile(out/filename)
        rows.append(f'{(stamp-first)/1e9:.9f} {out.resolve().as_posix()}/{filename}')
        count+=1
        if count%500==0:print(name,count,flush=True)
(out/'frames.txt').write_text('\n'.join(rows)+'\n',encoding='utf-8',newline='\n')
report={'source':str(folder),'topic':topic,'frames':count,'duration_s':(last-first)/1e9,'resolution_wh':[int(image.shape[1]),int(image.shape[0])],'encoding':msg.encoding}
(out/'sequence.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
archive=ROOT/'lab5/data/frames'/(name+'.tar.gz')
with tarfile.open(archive,'w:gz') as t:t.add(out,arcname=name)
print(json.dumps(report,ensure_ascii=True),flush=True)
