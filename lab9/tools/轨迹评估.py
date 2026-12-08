from pathlib import Path
import sys,json,copy
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT.parent/'整理检查/新实验/绘图依赖'))
import numpy as np
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from evo.tools import file_interface
from evo.core import sync,metrics
folder=ROOT/'results/trajectories';out=ROOT/'results'
reference=file_interface.read_tum_trajectory_file(str(folder/'groundtruth.tum'))
estimates={name:file_interface.read_tum_trajectory_file(str(folder/(name+'.tum'))) for name in ['orbslam','kimera']}
labels={'orbslam':'ORB-SLAM3','kimera':'Kimera-VIO'}
data_info=json.loads((out/'数据核验.json').read_text(encoding='utf-8'))
input_first_s=data_info['cam0']['first_ns']*1e-9
colors={'orbslam':'#d17b24','kimera':'#287fa4'}
plt.rcParams.update({'font.size':10,'axes.grid':True,'grid.alpha':.2,'figure.dpi':160})
aligned={};errors={};summary={}
for name,estimate in estimates.items():
    ref,matched=sync.associate_trajectories(reference,estimate,max_diff=.01)
    assert ref.num_poses>100 and ref.num_poses==matched.num_poses
    fixed=copy.deepcopy(matched);R,t,scale=fixed.align(ref,correct_scale=False)
    assert scale==1.
    ape=metrics.APE(metrics.PoseRelation.translation_part);ape.process_data((ref,fixed))
    rot=metrics.APE(metrics.PoseRelation.rotation_angle_deg);rot.process_data((ref,fixed))
    raw=metrics.APE(metrics.PoseRelation.translation_part);raw.process_data((ref,matched))
    aligned[name]=(ref,fixed);errors[name]=(ref.timestamps-ref.timestamps[0],ape.error,rot.error)
    summary[name]={'poses':estimate.num_poses,'associated_poses':ref.num_poses,'max_time_difference_s':.01,'duration_s':float(estimate.timestamps[-1]-estimate.timestamps[0]),'reference_duration_s':float(reference.timestamps[-1]-reference.timestamps[0]),'reference_path_length_m':float(ref.path_length),'estimated_path_length_m':float(matched.path_length),'raw_translation_ape_m':raw.get_all_statistics(),'aligned_translation_ape_m':ape.get_all_statistics(),'aligned_rotation_ape_deg':rot.get_all_statistics(),'alignment_rotation':R.tolist(),'alignment_translation_m':t.tolist(),'alignment_scale':float(scale)}
    summary[name].update(first_output_s=float(estimate.timestamps[0]),last_output_s=float(estimate.timestamps[-1]),first_output_offset_from_input_s=float(estimate.timestamps[0]-input_first_s),median_output_interval_s=float(np.median(np.diff(estimate.timestamps))),maximum_output_interval_s=float(np.max(np.diff(estimate.timestamps))))
    file_interface.write_tum_trajectory_file(str(folder/(name+'_aligned.tum')),fixed)
    np.savetxt(out/(name+'_ape.csv'),np.column_stack([ref.timestamps,ape.error,rot.error]),delimiter=',',header='timestamp_s,translation_ape_m,rotation_ape_deg',comments='')
for stage in ['raw','aligned']:
    fig=plt.figure(figsize=(8.5,5.7),constrained_layout=True);ax=fig.add_subplot(111,projection='3d')
    gt=reference.positions_xyz;ax.plot(*gt.T,c='#333333',linewidth=1.2,label='Ground truth')
    all_positions=[gt]
    for name,estimate in estimates.items():
        p=(estimate if stage=='raw' else aligned[name][1]).positions_xyz
        ax.plot(*p.T,c=colors[name],linewidth=.85,label=labels[name]);all_positions.append(p)
    points=np.concatenate(all_positions);center=(points.max(axis=0)+points.min(axis=0))/2;radius=max(np.ptp(points,axis=0).max()/2,.1)
    for setter,c in zip([ax.set_xlim,ax.set_ylim,ax.set_zlim],center):setter(c-radius,c+radius)
    ax.set_box_aspect((1,1,1));ax.set(xlabel='x (m)',ylabel='y (m)',zlabel='z (m)',title='Original coordinate frames' if stage=='raw' else 'SE(3) alignment, scale fixed at 1');ax.legend()
    fig.savefig(out/(stage+'_trajectories.png'));plt.close(fig)
    fig,axes=plt.subplots(1,2,figsize=(9.2,4),constrained_layout=True)
    for ax,(i,j,xlabel,ylabel) in zip(axes,[(0,1,'x (m)','y (m)'),(0,2,'x (m)','z (m)')]):
        ax.plot(gt[:,i],gt[:,j],c='#333333',label='Ground truth',linewidth=1.1)
        for name,estimate in estimates.items():
            p=(estimate if stage=='raw' else aligned[name][1]).positions_xyz;ax.plot(p[:,i],p[:,j],c=colors[name],label=labels[name],linewidth=.8)
        ax.set(xlabel=xlabel,ylabel=ylabel);ax.axis('equal')
    axes[0].legend(fontsize=8);fig.savefig(out/(stage+'_projections.png'));plt.close(fig)
fig,axes=plt.subplots(2,1,figsize=(8.5,5.4),constrained_layout=True)
for name,(t,translation,rotation) in errors.items():
    axes[0].plot(t,translation,c=colors[name],label=labels[name],linewidth=.8)
    axes[1].plot(t,rotation,c=colors[name],label=labels[name],linewidth=.8)
axes[0].set_ylabel('Aligned translation APE (m)');axes[1].set_ylabel('Aligned rotation APE (deg)');axes[1].set_xlabel('Time from first associated pose (s)');axes[0].legend()
fig.savefig(out/'aligned_ape.png');plt.close(fig)
(out/'trajectory_summary.json').write_text(json.dumps(summary,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps(summary,indent=2))
