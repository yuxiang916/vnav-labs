"""Convert ORB-SLAM3, Kimera and EuRoC ground truth into TUM trajectories."""
from pathlib import Path
import argparse,json
import numpy as np

def convert(source,quaternion_order,output):
    rows=[];rejected=0
    for line in Path(source).read_text().splitlines():
        line=line.strip()
        if not line or line.startswith('#'):continue
        try:values=[float(v) for v in line.replace(',',' ').split()]
        except ValueError:continue
        if len(values)<8:raise ValueError(f'Incomplete pose in {source}')
        pose=np.asarray(values[:8],dtype=float)
        if quaternion_order=='wxyz':pose[4:8]=pose[[5,6,7,4]]
        norm=np.linalg.norm(pose[4:8])
        if not np.isfinite(pose).all() or norm<1e-8:rejected+=1;continue
        pose[4:8]/=norm;rows.append(pose)
    if len(rows)<3:raise ValueError(f'Too few valid poses: {source}')
    data=np.asarray(rows);original_median=float(np.median(data[:,0]))
    scale=1e-9 if abs(original_median)>1e12 else 1.
    data[:,0]*=scale;data=data[np.argsort(data[:,0],kind='stable')]
    _,indices=np.unique(data[:,0],return_index=True);duplicates=len(data)-len(indices);data=data[indices]
    assert np.all(np.diff(data[:,0])>0)
    output=Path(output);output.parent.mkdir(parents=True,exist_ok=True)
    np.savetxt(output,data,fmt=['%.9f']+['%.12g']*7,header='timestamp_s tx ty tz qx qy qz qw')
    return {'source':str(source),'poses':len(data),'timestamp_multiplier':scale,'first_s':float(data[0,0]),'last_s':float(data[-1,0]),'duration_s':float(data[-1,0]-data[0,0]),'rejected_invalid_poses':rejected,'duplicate_timestamps':duplicates}

if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--orb',default='output/orbslam/CameraTrajectory.txt')
    parser.add_argument('--kimera',default='output/kimera/traj_vio.csv')
    parser.add_argument('--groundtruth',required=True)
    parser.add_argument('--output',default='output/trajectories')
    args=parser.parse_args();out=Path(args.output)
    summary={name:convert(source,order,out/(name+'.tum')) for name,source,order in [('orbslam',args.orb,'xyzw'),('kimera',args.kimera,'wxyz'),('groundtruth',args.groundtruth,'wxyz')]}
    (out/'conversion.json').write_text(json.dumps(summary,indent=2),encoding='utf-8')
    print(json.dumps(summary,indent=2))
