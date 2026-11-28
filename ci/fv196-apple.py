"""Upload the exact committed tree and fetch its Apple CI artifact.
Credentials are passed only on curl stdin, never printed or put in URLs.
"""
from pathlib import Path
import base64,hashlib,io,json,os,subprocess,sys,tempfile,time,zipfile
R=Path(__file__).resolve().parents[1]
API='https://api.github.com/repos/qingjiu3542-netizen/h'
def git(*args):return subprocess.check_output(['git',*args],cwd=R,text=True).strip()
def api(path,data=None,redirect=False):
 with tempfile.TemporaryDirectory() as td:
  headers=Path(td)/'headers'
  cmd=['curl','-sS','--fail','--connect-timeout','10','--max-time','90','--retry','2','--resolve','api.github.com:443:20.205.243.168','-A','Minis-fv196','-H','Accept: application/vnd.github+json','-D',str(headers),'-K','-']
  config='header = "Authorization: Bearer '+os.environ['GH_TOKEN']+'"\n'
  if data is not None:
   body=Path(td)/'body.json';body.write_text(json.dumps(data))
   cmd+=['-X','PATCH' if path=='/git/refs/heads/main' else 'POST','-H','Content-Type: application/json','--data-binary','@'+str(body)]
  result=subprocess.run(cmd+[API+path],input=config.encode(),capture_output=True)
  if result.returncode:raise RuntimeError('GitHub request failed; credentials and response intentionally hidden')
  if redirect:
   locations=[line.split(':',1)[1].strip() for line in headers.read_text().splitlines() if line.lower().startswith('location:')]
   assert len(locations)==1
   return locations[0]
  return json.loads(result.stdout)
if sys.argv[1]=='upload':
 base=sys.argv[2];commit=git('rev-parse','HEAD');tree=git('rev-parse','HEAD^{tree}')
 assert git('rev-parse','HEAD^')==base
 parent=api('/git/ref/heads/main')['object']['sha']
 assert parent==base,'Remote advanced: refuse to overwrite unrelated work'
 entries=[]
 for line in git('diff-tree','--no-commit-id','--name-status','-r',base,commit).splitlines():
  status,path=line.split('\t',1);assert status in ('A','M'),'No deletion/rename authorized'
  mode,kind,sha=git('ls-tree','HEAD','--',path).split('\t',1)[0].split();assert kind=='blob'
  raw=subprocess.check_output(['git','cat-file','blob',sha],cwd=R)
  uploaded=api('/git/blobs',{'content':base64.b64encode(raw).decode(),'encoding':'base64'})
  assert uploaded['sha']==sha
  entries.append({'path':path,'mode':mode,'type':'blob','sha':sha})
 remote_tree=api('/git/trees',{'base_tree':api('/git/commits/'+parent)['tree']['sha'],'tree':entries})
 assert remote_tree['sha']==tree
 fields=git('show','-s','--format=%an%n%ae%n%aI%n%cn%n%ce%n%cI%n%B','HEAD').split('\n',6)
 author={'name':fields[0],'email':fields[1],'date':fields[2]};committer={'name':fields[3],'email':fields[4],'date':fields[5]}
 remote=api('/git/commits',{'message':fields[6]+'\n','tree':tree,'parents':[parent],'author':author,'committer':committer})
 assert remote['sha']==commit,'Commit mismatch: ref not changed'
 api('/git/refs/heads/main',{'sha':commit,'force':False})
 print(json.dumps({'uploaded_commit':commit,'verified_tree':tree,'files':len(entries)}))
elif sys.argv[1]=='fetch':
 commit=sys.argv[2]
 runs=api('/actions/runs?head_sha='+commit+'&per_page=20')['workflow_runs']
 runs=[r for r in runs if r['head_sha']==commit and 'Apple toolchain' in r['name']]
 if not runs:print('No matching run yet');sys.exit(3)
 run=max(runs,key=lambda r:r['id'])
 print(json.dumps({k:run[k] for k in ('id','run_number','head_sha','status','conclusion')}),flush=True)
 if run['status']!='completed':sys.exit(3)
 assert run['conclusion']=='success'
 artifacts=api('/actions/runs/'+str(run['id'])+'/artifacts')['artifacts']
 artifacts=[a for a in artifacts if not a['expired'] and a['name']=='floatingview-apple-build-'+str(run['run_number'])]
 assert len(artifacts)==1;a=artifacts[0]
 signed=api('/actions/artifacts/'+str(a['id'])+'/zip?nonce='+str(time.time_ns()),redirect=True)
 x=subprocess.run(['curl','-fsS','--connect-timeout','15','--max-time','240','--retry','2','-L',signed],capture_output=True)
 if x.returncode:raise RuntimeError('Artifact download failed; signed URL intentionally hidden')
 data=x.stdout;digest=hashlib.sha256(data).hexdigest();assert a['digest']=='sha256:'+digest
 archive=R/('fv196-apple-'+str(run['run_number'])+'.zip');archive.write_bytes(data)
 with zipfile.ZipFile(io.BytesIO(data)) as z:
  assert z.testzip() is None and len(z.namelist())==len(set(z.namelist()))
  for n in z.namelist():assert not n.startswith('/') and '..' not in Path(n).parts
  z.extractall(R/'build-fv196')
 evidence={'run_id':run['id'],'build':run['run_number'],'head_sha':commit,'conclusion':'success','artifact_id':a['id'],'sha256':digest,'archive':str(archive),'bytes':len(data)}
 (R/'ci/fv196-run.json').write_text(json.dumps(evidence,indent=2)+'\n')
 print(json.dumps(evidence))
else:raise SystemExit('Use upload BASE or fetch COMMIT')
