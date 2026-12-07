from pathlib import Path
import sys,csv,json,statistics
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT.parent/'整理检查/新实验/绘图依赖'))
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

methods=['SIFT','SURF','ORB','FAST_BRIEF','HARRIS_LK']
summary={}
all_rows={}
for name,expected in [('box',1),('lab5_30fps',1583),('lab5_smooth',1385)]:
    folder=ROOT/'results'/name
    if name!='box':assert f'LAB5_BENCHMARK_COMPLETE {expected}' in (folder/'run.log').read_text()
    rows=list(csv.DictReader((folder/'per_frame.csv').open(encoding='utf-8')))
    groups={}
    for method in methods:
        selected=[r for r in rows if r['method']==method]
        if not selected:continue
        assert len(selected)==expected,(name,method,len(selected))
        assert len({r['frame'] for r in selected})==expected
        values={key:[float(r[key]) for r in selected] for key in selected[0] if key!='method'}
        groups[method]={key:statistics.mean(nums) for key,nums in values.items()}
        groups[method]['median_compute_ms']=statistics.median(values['compute_ms'])
        groups[method]['pairs']=expected
        groups[method]['pooled_inlier_ratio']=sum(values['inliers'])/max(1,sum(values['good']))
    summary[name]=groups;all_rows[name]=rows

plt.rcParams.update({'font.size':9,'axes.grid':True,'grid.alpha':.2,'figure.dpi':160})
fig,axes=plt.subplots(2,1,figsize=(8.4,5.5),constrained_layout=True)
for ax,name,title in zip(axes,['lab5_30fps','lab5_smooth'],['Recorded sequence: 424 x 240','Smooth trajectory: 720 x 480']):
    for method in methods:
        rows=[r for r in all_rows[name] if r['method']==method]
        ax.plot([float(r['t']) for r in rows],[float(r['inliers']) for r in rows],linewidth=.7,label=method.replace('_','+'))
    ax.set(title=title,xlabel='Time from first image [s]',ylabel='Geometric inliers')
axes[0].legend(ncol=3,fontsize=7,loc='upper right')
fig.savefig(ROOT/'results/inliers_over_time.png');plt.close(fig)
fig,axes=plt.subplots(1,2,figsize=(8.4,3.5),constrained_layout=True)
for ax,name,title in zip(axes,['SIFT_1_keypoints1.png','SIFT_1_keypoints2.png'],['Image 1: SIFT keypoints','Image 2: SIFT keypoints']):
    ax.imshow(plt.imread(ROOT/'results/box'/name));ax.set_title(title);ax.axis('off')
fig.savefig(ROOT/'results/box/SIFT_keypoint_detection.png');plt.close(fig)
(ROOT/'results/summary.json').write_text(json.dumps(summary,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps(summary,ensure_ascii=True,indent=2))
