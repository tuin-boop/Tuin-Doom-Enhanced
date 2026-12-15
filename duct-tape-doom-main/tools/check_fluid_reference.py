"""Replay original engine overlay snapshots with identical initial transforms and RNG inputs."""
from pathlib import Path
import json, os, subprocess, sys
root=Path(__file__).resolve().parents[1]
fixtures=root/'tests/fixtures/fluid-103'
executable=str(Path(sys.argv[1]).resolve())
def snapshots(text,ids):
    out={}
    for line in text.splitlines():
        v=line.split()
        if v and v[0]=='TRACE' and int(v[2]) in ids:
            out[int(v[1]),int(v[2])]=list(map(float,v[4:]))
    return out
checked=0
for case in json.loads((fixtures/'cases.json').read_text()):
    path=fixtures/(case['name']+'.trace')
    expected=snapshots(path.read_text(),case['ids'])
    env=dict(os.environ,DOOM_TEST_SOURCE_TRACE=str(case['weapon']),DOOM_TEST_SOURCE_RNG=str(path),DOOM_TEST_SOURCE_BODY=' '.join(case['body']))
    result=subprocess.run([executable],env=env,capture_output=True,text=True,check=True)
    actual=snapshots(result.stdout,case['ids'])
    last=max(t for t,overlay in expected)
    actual={k:v for k,v in actual.items() if k[0]<=last}
    assert actual.keys()==expected.keys(), (case['name'],'overlay lifetime mismatch', sorted(expected.keys()-actual.keys())[:5],sorted(actual.keys()-expected.keys())[:5])
    for key,values in expected.items():
        indices=range(1,8) if key[1]==case['skip_frame_id'] else range(8)
        assert max(abs(values[i]-actual[key][i]) for i in indices)<0.00015,(case['name'],key,values,actual[key])
    checked+=len(expected)
    print(f"PASS {case['name']}: {len(expected)} original overlay snapshots and lifetimes")
print(f'Original-mod reference checks passed: {checked} snapshots')
