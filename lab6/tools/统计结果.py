from pathlib import Path
import sys,csv,json
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT.parent/'整理检查/新实验/绘图依赖'))
import numpy as np
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
rows=list(csv.DictReader((ROOT/'results/per_frame.csv').open()))
expected=json.loads((ROOT/'data/frames/sequence.json').read_text())['synchronized_frames']-1
assert f'LAB6_BENCHMARK_COMPLETE pairs={expected}' in (ROOT/'results/run.log').read_text()
labels=['5-point','8-point','2-point (known R)','Arun 3D-3D']
groups={};summary={'pairs':expected,'methods':{}}
for method,label in enumerate(labels):
    selected=[r for r in rows if int(r['method'])==method]
    assert len(selected)==expected and len({r['frame'] for r in selected})==expected
    group={key:np.asarray([float(r[key]) for r in selected]) for key in selected[0]}
    groups[method]=group;ok=group['success']==1
    stats={'pairs':expected,'successful':int(ok.sum()),'failed':int((~ok).sum()),'success_rate':float(ok.mean()),'mean_matches':float(np.mean(group['matches'])),'median_inliers':float(np.median(group['inliers'][ok]))}
    for key in ['translation_error','rotation_chordal','rotation_degrees','compute_ms']:
        values=group[key][ok & np.isfinite(group[key])]
        stats[key]={'count':len(values),'mean':float(np.mean(values)),'median':float(np.median(values)),'p95':float(np.percentile(values,95)),'max':float(np.max(values)),'rmse':float(np.sqrt(np.mean(values**2)))}
    valid=ok & np.isfinite(group['translation_error'])
    stats['translation_below_05_fraction']=float(np.mean(group['translation_error'][valid]<.5))
    stats['translation_below_01_fraction']=float(np.mean(group['translation_error'][valid]<.1))
    stats['rotation_below_1deg_fraction']=float(np.mean(group['rotation_degrees'][ok]<1))
    stats['near_stationary_pairs_1um']=int(np.sum(group['gt_translation_m']<=1e-6))
    low,high=np.percentile(group['gt_translation_m'],[25,75])
    stats['baseline_m_quartiles']=[float(low),float(np.median(group['gt_translation_m'])),float(high)]
    stats['translation_error_median_low_baseline']=float(np.median(group['translation_error'][valid & (group['gt_translation_m']<=low)]))
    stats['translation_error_median_high_baseline']=float(np.median(group['translation_error'][valid & (group['gt_translation_m']>=high)]))
    summary['methods'][str(method)]={'label':label,**stats}
plt.rcParams.update({'font.size':10,'axes.grid':True,'grid.alpha':.22,'figure.dpi':160})
from PIL import Image
import struct
manifest=(ROOT/'data/frames/frames.txt').read_text().splitlines()[1945].split()
depthfile=ROOT/'data/frames'/Path(manifest[2]).name
if depthfile.exists():
    raw=depthfile.read_bytes();w,h=struct.unpack('<II',raw[:8]);depth=np.frombuffer(raw[8:],dtype='<f4').reshape(h,w).copy()
    depth[(~np.isfinite(depth))|(depth<=0)]=np.nan
    fig,axes=plt.subplots(1,2,figsize=(9,3.5),constrained_layout=True)
    axes[0].imshow(Image.open(ROOT/'results/rgb_1945.png'));axes[0].set_title('Recorded RGB image, frame 1945')
    heat=axes[1].imshow(depth,cmap='viridis',vmin=0,vmax=float(np.nanpercentile(depth,98)));axes[1].set_title('Registered optical-axis depth');fig.colorbar(heat,ax=axes[1],label='Depth (m)',shrink=.8)
    for ax in axes:ax.axis('off')
    fig.savefig(ROOT/'results/rgb_depth.png');plt.close(fig)
for key,ylabel,filename in [('translation_error','Unit translation direction error','translation_2d.png'),('rotation_chordal','Rotation chordal error (Frobenius)','rotation_2d.png')]:
    fig,ax=plt.subplots(figsize=(8.4,3.5),constrained_layout=True)
    for m in range(3):
        g=groups[m];values=g[key].copy();values[g['success']!=1]=np.nan
        ax.plot(g['t'],values,label=labels[m],linewidth=.6,alpha=.85)
    ax.set(xlabel='Time from first image (s)',ylabel=ylabel);ax.legend(loc='upper right');fig.savefig(ROOT/'results'/filename);plt.close(fig)
g=groups[3];fig,axes=plt.subplots(2,1,figsize=(8.4,5.6),constrained_layout=True,sharex=True)
for ax,key,ylabel in zip(axes,['translation_error','rotation_chordal'],['Translation error (m)','Rotation chordal error']):
    values=g[key].copy();values[g['success']!=1]=np.nan;ax.plot(g['t'],values,linewidth=.65,color='#3075a7');ax.set(ylabel=ylabel)
axes[-1].set_xlabel('Time from first image (s)');fig.savefig(ROOT/'results/arun_rpe.png');plt.close(fig)
fig,ax=plt.subplots(figsize=(8.4,3.4),constrained_layout=True)
for m in range(4):ax.plot(groups[m]['t'],groups[m]['inliers'],label=labels[m],linewidth=.55,alpha=.8)
ax.set(xlabel='Time from first image (s)',ylabel='RANSAC inliers');ax.legend(ncol=2);fig.savefig(ROOT/'results/inliers.png');plt.close(fig)
(ROOT/'results/summary.json').write_text(json.dumps(summary,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps(summary,ensure_ascii=True,indent=2))
