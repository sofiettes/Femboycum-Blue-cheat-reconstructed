"""Normalize saved source traces by actual ordinary-call frame, without Replay."""
from pathlib import Path
import json,hashlib
B=Path(__file__).resolve().parent

def load(p):return json.loads(Path(p).read_text(encoding='utf-8-sig'))
def static_scope():
 data=load(B/'original-scope.json');rows={r['pc']:{k:r[k] for k in ['owner','mnemonic','size','operand']} for r in data['rows']}
 edges=set(map(tuple,data['normal_edges']));typed={r['site']:r['target'] for r in data['typed_calls']};opaque=set(data['actual_sites']);returns=set(data['return_sites'])
 assert len(rows)==746 and len(edges)==786 and len(typed)==78 and len(opaque)==17 and len(returns)==28
 return rows,edges,typed,opaque,returns

def audit(case,scope=None):
 rows,edges,typed,opaque,retpcs=scope or static_scope();r=case['oracle'];trace=r['source_PC_trace'];calls=r['actual_issued_CALL_boundaries'];returns=r['reached_return_records'];ci=ri=0
 driver=case['initial']['driver'];stack=[{'entry':case['configuration']['entry'],'ordinal':driver['ordinal'],'call':driver,'parent_source_entry':None,'last':None}]
 visited=set();local=set();actual=set();source=set();retseen=set();normalret=set()
 for index,pc in enumerate(trace):
  assert stack and rows[pc]['owner']==stack[-1]['entry'],('owner',case['id'],index,hex(pc),stack)
  frame=stack[-1];previous=frame['last']
  if previous is not None:
   edge=(previous,pc);assert edge in edges,('nonlocal-edge',case['id'],hex(previous),hex(pc));local.add(edge)
  frame['last']=pc;visited.add(pc);mnemonic=rows[pc]['mnemonic']
  if mnemonic=='call':
   if ci<len(calls) and calls[ci]['site']==pc:
    c=calls[ci];ci+=1;assert c['size']==rows[pc]['size'] and c['return_eip']==pc+c['size']
    if c['kind']=='ordinary-source':
     assert pc in typed and c['target']==typed[pc];source.add(pc);stack.append({'entry':c['target'],'ordinal':c['ordinal'],'call':c,'parent_source_entry':frame['entry'],'last':None})
    else:assert c['kind']=='actual-opaque' and pc in opaque;actual.add(pc)
   else:assert index==len(trace)-1 and not r['closed'],('missing-call',case['id'],hex(pc))
  elif mnemonic=='ret':
   retseen.add(pc)
   if ri<len(returns) and returns[ri]['pc']==pc and returns[ri]['ordinal']==frame['ordinal']:
    ret=returns[ri];ri+=1;assert ret['expected']==frame['call']['return_eip'],('originating-call-return',case['id'],hex(pc))
    if ret['reached']==ret['expected']:normalret.add(pc);stack.pop()
    else:assert index==len(trace)-1 and not r['closed']
   else:assert index==len(trace)-1 and not r['closed'],('missing-ret',case['id'],hex(pc))
 assert ci==len(calls) and ri==len(returns)
 actual_remaining=[{'entry':f['entry'],'call':f['call'],'parent_source_entry':f['parent_source_entry']} for f in stack]
 assert actual_remaining==r['remaining_nested_source_frames'],('remaining-source-identities',case['id'],actual_remaining,r['remaining_nested_source_frames'])
 return {'PCs':visited,'local_edges':local,'typed_sites':source,'actual_sites':actual,'RET_sites':retseen,'normal_RET_sites':normalret}

def union(cases):
 scope=static_scope();result={k:set() for k in ['PCs','local_edges','typed_sites','actual_sites','RET_sites','normal_RET_sites']}
 for c in cases:
  for k,v in audit(c,scope).items():result[k].update(v)
 return result
if __name__=='__main__':
 import argparse
 parser=argparse.ArgumentParser(description='Audit saved source traces only; never execute the binary or reference model.')
 parser.add_argument('--baseline',type=Path,help='Optional historical611 inputs from repository commit5dcd363.')
 args=parser.parse_args();cases=load(B/'reference-foundation.json')['cases']
 if args.baseline:
  raw=args.baseline.read_bytes();assert hashlib.sha256(raw).hexdigest()=='704e1d4ad57430db8d0fdf103827280dbc3ff26da90bc6c8acbabae709cc5974'
  old=[c for c in json.loads(raw)['cases'] if c['id']!='C611_0274'];assert len(old)==293;cases=old+cases
 coverage=union(cases)
 print(json.dumps({'saved_cases_audited':len(cases),'counts':{k:len(v) for k,v in coverage.items()},'model_or_binary_executions':0},indent=2))
