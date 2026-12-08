from pathlib import Path
import sys,json,csv
ROOT=Path(__file__).resolve().parents[1]
folder=ROOT/'data/MH_01_easy/mav0'
summary={}
for name in ['cam0','cam1','imu0','state_groundtruth_estimate0']:
    source=folder/name/'data.csv'
    rows=[r for r in csv.reader(source.open()) if r and not r[0].startswith('#')]
    times=[int(r[0]) for r in rows]
    assert all(a<b for a,b in zip(times,times[1:])),name
    if name.startswith('cam'):
        assert len(rows)==3682
        assert all((folder/name/'data'/r[1].strip()).is_file() for r in rows)
    summary[name]={'samples':len(rows),'first_ns':times[0],'last_ns':times[-1],'duration_s':(times[-1]-times[0])*1e-9}
left=[r[0] for r in csv.reader((folder/'cam0/data.csv').open()) if r and not r[0].startswith('#')]
right=[r[0] for r in csv.reader((folder/'cam1/data.csv').open()) if r and not r[0].startswith('#')]
assert left==right
summary['stereo_timestamps_identical']=True
(ROOT/'results/数据核验.json').write_text(json.dumps(summary,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps(summary,indent=2))
