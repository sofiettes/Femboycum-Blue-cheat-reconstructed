"""Author-only finite input oracle. Decodes original bytes; never executes a target.

Lower returns are explicit constructed software inputs, not recovered ABI facts.
No C++ parsing, fixture execution, native conformance or independent review claim.
"""
from pathlib import Path
import copy,hashlib,json,sys
sys.dont_write_bytecode=True
OUT=Path(__file__).resolve().parent
sys.path.insert(0,str(OUT.parent/'python'))
from capstone import Cs,CS_ARCH_X86,CS_MODE_32
from capstone.x86 import X86_OP_REG as REG,X86_OP_IMM as IMM,X86_OP_MEM as MEM

MASK=0xffffffff;ALL=0x8d5;REGS=['eax','ebx','ecx','edx','esi','edi','ebp','esp']
BASE=0x412a0000;PARENTS=[0x4204d016,0x4204d331];CHILD=0x4203d838
S=0x00120080;P=0x00200000;Q=0x00210000;SLOT=0x00300000;DRIVER=0x42100005
ENTRY=dict(zip(REGS,[0x11111111,0x22222222,0x33333333,0x44444444,0x55555555,0x66666666,0x77777777,S]))
def hx(v):return f'{v&MASK:08X}'
def pin(p):
 p=Path(p);b=p.read_bytes();return {'path':str(p),'bytes':len(b),'sha256':hashlib.sha256(b).hexdigest()}
raw=(OUT/'nl.bin').read_bytes();assert len(raw)==55578624 and hashlib.sha256(raw).hexdigest()=='682ce73b371349f87da6fd9365f8550e240dcdb97951e80445e70286275ad96e'
md=Cs(CS_ARCH_X86,CS_MODE_32);md.detail=True;rows={};owner={};stages={}
graph=json.loads((OUT/'runtime-math-context-reference40-potential-topology-draft.json').read_text())
for entry,length,count in [(PARENTS[0],254,88),(PARENTS[1],105,40),(CHILD,58,22)]:
 local=list(md.disasm(raw[entry-BASE:entry-BASE+length],entry));assert len(local)==count and sum(i.size for i in local)==length
 mapped=next(n['original_rows']for n in graph['nodes']if n['entry']==entry);assert len(mapped)==count
 for i,r in zip(local,mapped):
  pc=r.get('va',r.get('site',int(r['pc'],16)if'pc'in r else None));assert pc==i.address and r['size']==i.size and r['bytes'].lower()==i.bytes.hex()
  rows[i.address]=i;owner[i.address]=entry
 if entry in PARENTS:
  stages[entry]=[]
  for index,i in enumerate(local):
   if i.mnemonic!='call':continue
   assert i.operands[0].type==IMM and i.operands[0].imm==CHILD
   load,compare=local[index-4],local[index-3]
   assert load.mnemonic=='mov'and compare.mnemonic=='cmp'
   stages[entry].append({'site':i.address,'load':load.address,'cmp':compare.address,'displacement':load.operands[1].mem.disp,'global':compare.operands[1].mem.disp&MASK})
assert len(rows)==150 and[len(stages[p])for p in PARENTS]==[13,5]

def status(v):return(0x40 if v==0 else 0)|(0x80 if v&0x80000000 else 0)|(4 if(v&255).bit_count()%2==0 else 0)
def flags_sub(a,b):
 v=(a-b)&MASK
 return status(v)|(1 if a<b else 0)|(0x800 if((a^b)&(a^v)&0x80000000)else 0)|((a^b^v)&0x10)
class Guard(Exception):pass

class Replay:
 def __init__(self,c):
  self.c=copy.deepcopy(c);self.entry=c['entry'];self.S=c.get('S',S);self.P=c.get('P',P);self.lo=self.S-0x400;self.hi=self.S+0x400
  self.r={r:('known',v)for r,v in ENTRY.items()};self.r['esp']=('known',self.S);self.mem={a:0xcc for a in range(self.lo,self.hi)}
  self.known=set();self.phase=None;self.packets={};self.ordinal=1;self.frames=[];self.child=None;self.child_index=0
  self.pc=self.entry;self.tr=[];self.edges=[];self.headers=[];self.q=[];self.lower_q=[];self.reads=[];self.writes=[];self.calls=[];self.effects=[];self.returns=[];self.normals=[];self.occ={};self.poison=False;self.closed=False;self.flags=(ALL,0x811)
  for r in c.get('unbound_entry',[]):self.r[r]=('unavailable',None)
  self.seed(self.S,DRIVER);self.seed(self.S+4,0 if c.get('null_parent')else self.P);self.seed(SLOT,0xcccccccc)
  self.seed(0x425288c8,0x98760001);self.seed(0x421b8e7c,0x75550011);self.seed(0x421b8de8,0x75550022)
  for j,stage in enumerate(stages[self.entry],1):
   value=0 if c.get('path')=='null'and j in c.get('selected',[])else 0x88000000+j
   self.seed(stage['global'],value if j not in c.get('selected',[])else value^1)
   for base in [self.P,Q]:self.seed((base+stage['displacement'])&MASK,value)
  for at,value in c.get('setup_words',[]):self.seed(at,value)
  if c.get('seed_phase'):
   self.phase=1;gp={r:ENTRY[r]for r in REGS};gp['esp']=self.S+4
   for r in c.get('seed_missing',[]):gp[r]=None
   words={a:self.peek(a)for a in range(self.lo,self.hi,4)};words[self.S+4]=c.get('seed_formal',self.P)
   self.packets[1]={'label':'Seed','regs':gp,'words':words,'acquired':{}}
   self.r={r:('pending',(1,r))for r in REGS};self.flags=(0,0);self.ordinal=2
   # Fixture seed is an explicitly completed outside-scope opaque call. The
   # ordinary driver then issues a real ticket and overwrites only its RET.
   self.pc=0x42100000;sp=self.value(self.r['esp'],'esp');assert sp==self.S+4
   self.seed(self.S,DRIVER);self.known.update(range(self.S,self.S+4));self.r['esp']=('known',self.S);self.pc=self.entry
  self.frames=[{'ordinal':self.ordinal,'site':0x42100000,'size':5,'entry_esp':self.S,'return_eip':DRIVER,'kind':'driver'}]
  self.setup={'entry':self.entry,'S':self.S,'P':self.P,'bounds':[self.lo,self.hi],'configuration':copy.deepcopy(c),'driver_boundary':dict(self.frames[0]),'seed_phase':'explicit constructed predecessor'if c.get('seed_phase')else None}
 def seed(self,a,v):
  assert 0<=a and a+4<=1<<32
  for n in range(4):self.mem[a+n]=(v>>(8*n))&255
 def peek(self,a):return sum(self.mem.get(a+n,0xcc)<<(8*n)for n in range(4))
 def set(self,r,v):self.r[r]=('known',v&MASK)
 def alive(self):
  if self.poison:raise Guard('poisoned-ABI')
 def extent(self,a,stack):
  if a+4>1<<32:raise Guard('flat-DWORD-crossing')
  if stack and not(self.lo<=a and a+4<=self.hi):raise Guard('stack-envelope')
 def match(self,v):return v and v['pc']==self.pc and v.get('occ',1)==self.occ.get(self.pc,0)
 def effect_gp(self,r,v,reason):
  self.set(r,v);self.effects.append({'pc':self.pc,'kind':'define_GP','register':r,'value':v,'reason':reason})
 def effect_word(self,a,v,reason):
  self.seed(a,v);self.effects.append({'pc':self.pc,'kind':'backing_word','address':a,'value':v,'reason':reason})
 def value(self,desc,name,lower=False):
  self.alive();tag,v=desc
  if tag=='known':return v
  if tag=='unavailable':raise Guard('unbound-entry-'+name)
  phase,r=v;p=self.packets[phase]
  if r not in p['acquired']:
   ledger=self.lower_q if lower else self.q;ledger.append({'pc':self.pc,'phase_ordinal':phase,'phase_label':p['label'],'kind':'GP','register':r})
   if p['regs'][r]is None:raise Guard('missing-current-GP-'+r)
   captured=p['regs'][r]
   hook=self.c.get('GP_hook')
   if hook and hook['label']==p['label']and hook['register']==r:
    for dest,word in hook.get('define',{}).items():self.effect_gp(dest,word,'current-GP-provider after reply capture')
   p['acquired'][r]=captured
  return p['acquired'][r]
 def reg(self,r):return self.value(self.r[r],r)
 def declared(self,r):
  tag,v=self.r[r]
  return v if tag=='known'else self.packets[v[0]]['regs'][v[1]]if tag=='pending'else None
 def write(self,a,v,kind,stack=True):
  self.alive();self.extent(a,stack);fault=self.c.get('partial_import'if kind=='phase-import'else'partial_write');amount=fault['bytes']if self.match(fault)else 4
  before=self.peek(a);known_before=[n for n in range(a,a+4)if n in self.known]
  for n in range(amount):self.mem[a+n]=(v>>(8*n))&255
  event={'pc':self.pc,'occurrence':self.occ.get(self.pc,0),'address':a,'value':v,'kind':kind,'bytes_written':amount,'before':before,'after':self.peek(a),'known_before':known_before}
  self.writes.append(event)
  if amount!=4:event['known_after']=known_before;raise Guard('partial-'+kind)
  self.known.update(n for n in range(a,a+4)if self.lo<=n<self.hi);event['known_after']=[n for n in range(a,a+4)if n in self.known]
  hook=self.c.get('write_hook')
  if self.match(hook):
   for r,word in hook.get('define',{}).items():self.effect_gp(r,word,'physical source write after commit')
 def read(self,a,stack=False):
  self.alive();self.extent(a,stack);inside=[n for n in range(a,a+4)if self.lo<=n<self.hi]
  unknown=[n for n in inside if n not in self.known]
  if self.phase is not None and unknown:
   assert unknown==list(range(a,a+4)),'selected finite profiles use whole DWORD imports'
   p=self.packets[self.phase];q={'pc':self.pc,'occurrence':self.occ[self.pc],'phase_ordinal':self.phase,'phase_label':p['label'],'kind':'Stack','address':a,'count':4};self.q.append(q)
   if self.match(self.c.get('missing_word')):q['reply']='unavailable';raise Guard('missing-current-stack-word')
   assert a in p['words'],(hx(a),p['label'])
   value=p['words'][a]
   if self.match(self.c.get('short_word')):q['reply_extent']=3;raise Guard('short-current-stack-word')
   q['reply_word']=value;self.write(a,value,'phase-import')
  event={'pc':self.pc,'occurrence':self.occ[self.pc],'address':a,'count':4,'stack':bool(stack)};self.reads.append(event)
  if self.match(self.c.get('fail_read')):event['reply']='rejected';raise Guard('backing-read-rejected')
  assert all(n in self.mem for n in range(a,a+4)),(hx(self.pc),hx(a))
  value=self.peek(a)
  if self.match(self.c.get('short_read')):event['reply_extent']=3;raise Guard('short-backing-read')
  event['captured_word']=value
  hook=self.c.get('read_hook')
  if self.match(hook):
   for r,word in hook.get('define',{}).items():self.effect_gp(r,word,'backing read after word capture')
   for token,word in hook.get('words',[]):self.effect_word(a if token=='read_address'else token,word,'backing read after word capture')
  return value
 def address(self,op,saved):
  i=rows[self.pc];base=i.reg_name(op.mem.base)if op.mem.base else None;index=i.reg_name(op.mem.index)if op.mem.index else None
  return((self.value(saved[base],base)if base else 0)+(self.value(saved[index],index)*op.mem.scale if index else 0)+op.mem.disp)&MASK
 def operand(self,op,saved):
  i=rows[self.pc]
  if op.type==IMM:return op.imm&MASK
  if op.type==REG:
   r=i.reg_name(op.reg);return self.value(saved[r],r)
  a=self.address(op,saved);base=i.reg_name(op.mem.base)if op.mem.base else None
  return self.read(a,base in ['esp','ebp'])
 def make_packet(self,call):
  role={0x4203d84e:'I1',0x4203d859:'I2',0x4203d860:'I3',0x4203d868:'I4'}[self.pc];label=f'C{self.child_index}.{role}';ch=self.child
  # These cleanup amounts and GP values are chosen input data. No lower ABI
  # identity, preservation, body behavior or callee RET instruction is inferred.
  sp=call['entry_esp']+(16 if role=='I1'else 4)
  gp={r:0xaa000000+16*call['ordinal']+j for j,r in enumerate(REGS)}
  gp.update({'esp':sp,'ebp':ch['entry_esp']-4,'esi':ch['parent_esi'],'eax':1 if role=='I1'and self.c.get('path')=='success'else 0 if role=='I1'else 0x20 if role=='I2'else 0x47 if role=='I3'else SLOT})
  if role=='I4':gp['esi']=0xdead1234
  words={a:self.peek(a)for a in range(self.lo,self.hi,4)}
  if self.c.get('redirect_context')and role=='I1':gp['esi']=Q
  if self.c.get('slot_alias')and role=='I4':gp['eax']=self.c['slot_alias']
  if self.c.get('relocate')and role==('I1'if self.c.get('path')=='success'else'I4'):
   t=self.S+0x100;gp['esp']=t
   values=([ch['parent_esi']]if role=='I4'else[])+[ch['parent_bp'],ch['return_eip'],ch['argument'],ENTRY['esi'],ENTRY['ebp'],DRIVER]
   for n,v in enumerate(values):words[t+4*n]=v
  if self.c.get('wrong_ret')=='child':words[ch['entry_esp']]=ch['return_eip']^1
  if self.c.get('wrong_ret')=='parent':words[self.S]=DRIVER^1
  for missing_label,r in self.c.get('missing_GP',[]):
   if missing_label==label:gp[r]=None
  packet={'label':label,'regs':gp,'words':words,'acquired':{}}
  declared={'phase_label':label,'issued_call_ordinal':call['ordinal'],'site':self.pc,'normal_GP_inputs':dict(gp),'normal_stack_words_inputs':dict(words),'conditions_after_normal':'unknown','input_qualification':'Explicit constructed normal-return provider inputs. Matching earlier frame bytes is a selected test vector, never an ABI preservation default.'}
  self.normals.append(declared);self.packets[call['ordinal']]=packet
  return packet
 def call(self,i,saved):
  sp=self.value(saved['esp'],'esp');target=self.operand(i.operands[0],saved)
  self.write((sp-4)&MASK,(i.address+i.size)&MASK,'CALL-return');self.set('esp',sp-4);self.ordinal+=1
  call={'ordinal':self.ordinal,'site':self.pc,'size':i.size,'pre_call_esp':sp,'entry_esp':(sp-4)&MASK,'return_eip':(self.pc+i.size)&MASK,'target':target,'kind':'ordinary-source'if target==CHILD and i.operands[0].type==IMM else'actual-opaque'}
  self.calls.append(call);self.frames.append(call)
  if call['kind']=='ordinary-source':
   self.child_index+=1;self.child={'entry_esp':call['entry_esp'],'return_eip':call['return_eip'],'parent_esi':self.declared('esi'),'parent_bp':self.declared('ebp'),'argument':self.peek(call['entry_esp']+4)}
   return CHILD
  assert owner[self.pc]==CHILD and self.pc in [0x4203d84e,0x4203d859,0x4203d860,0x4203d868]
  if self.c.get('lower_reads_incoming_ESI')and self.pc==0x4203d868:
   try:self.value(self.r['esi'],'esi',lower=True)
   except Guard:self.poison=True;raise
  if self.c.get('lower_throw')==self.pc:
   self.effect_word(SLOT,0xbbaa9988,'explicit lower effect before throwing');self.poison=True;raise Guard('actual-opaque-lower-throw')
  packet=self.make_packet(call);self.phase=call['ordinal'];self.known.clear();self.flags=(0,0)
  self.r={r:('pending',(self.phase,r))for r in REGS};self.frames.pop()
  return call['return_eip']
 def run(self):
  error=None
  try:
   for _ in range(4096): # finite reference-case assertion; never a production cap
    i=rows[self.pc];self.occ[self.pc]=self.occ.get(self.pc,0)+1;self.tr.append(self.pc);self.headers.append({'pc':self.pc,'known_mask':self.flags[0],'bits':self.flags[1]})
    saved=dict(self.r);op=i.operands;nextpc=self.pc+i.size
    if i.mnemonic=='mov':
     if op[0].type==REG:
      dest=i.reg_name(op[0].reg)
      if op[1].type==REG:self.r[dest]=saved[i.reg_name(op[1].reg)]
      else:self.set(dest,self.operand(op[1],saved))
     else:
      address=self.address(op[0],saved);value=self.operand(op[1],saved);self.write(address,value,'source-store',False)
    elif i.mnemonic=='push':
     sp=self.value(saved['esp'],'esp');v=self.operand(op[0],saved);self.write((sp-4)&MASK,v,'source-PUSH');self.set('esp',sp-4)
    elif i.mnemonic=='pop':
     sp=self.value(saved['esp'],'esp');v=self.read(sp,True);self.set('esp',sp+4);self.set(i.reg_name(op[0].reg),v)
    elif i.mnemonic=='test':
     v=self.operand(op[0],saved)&self.operand(op[1],saved);self.flags=(ALL&~0x10,status(v))
    elif i.mnemonic=='cmp':
     left=self.operand(op[0],saved);right=self.operand(op[1],saved);self.flags=(ALL,flags_sub(left,right))
    elif i.mnemonic in ['je','jne']:
     assert self.flags[0]&0x40
     if bool(self.flags[1]&0x40)==(i.mnemonic=='je'):nextpc=op[0].imm&MASK
    elif i.mnemonic=='call':nextpc=self.call(i,saved)
    elif i.mnemonic=='ret':
     sp=self.value(saved['esp'],'esp');v=self.read(sp,True);frame=self.frames[-1];self.returns.append({'pc':self.pc,'address':sp,'reached':v,'expected':frame['return_eip'],'ordinal':frame['ordinal']})
     if v!=frame['return_eip']:raise Guard('wrong-reached-RET0')
     self.set('esp',sp+4);self.frames.pop()
     if owner[self.pc]in PARENTS:self.closed=True;break
     nextpc=v;self.child=None
    else:raise AssertionError(i.mnemonic)
    self.edges.append([self.pc,nextpc]);self.pc=nextpc
   else:raise AssertionError('finite reference-profile bound exceeded')
  except Guard as e:error=str(e)
  return self.result(error)
 def result(self,error):
  def state(desc):
   tag,v=desc
   if tag=='pending':
    p=self.packets[v[0]];return {'kind':tag,'phase_ordinal':v[0],'phase_label':p['label'],'register_identity':v[1],'provider_value':p['regs'][v[1]],'already_acquired':v[1]in p['acquired']}
   return {'kind':tag,'value':v}
  return {'configuration':self.c,'setup':self.setup,'expected_terminal':'normal-closed-parent'if self.closed else'coordinated-opaque-poison'if self.poison else'source-guard','expected_error':error,
   'source_PC_trace':self.tr,'source_edges':self.edges,'source_row_flag_headers':self.headers,'actual_issued_CALL_boundaries':self.calls,'constructed_normal_return_inputs':self.normals,
   'source_ABI_queries_before_inspectors':self.q,'explicit_lower_inspector_GP_queries_separate':self.lower_q,'source_directional_reads':self.reads,'source_and_import_writes':self.writes,
   'explicit_provider_backing_and_lower_effects':self.effects,'reached_RET0_records':self.returns,'retained_GP_before_inspectors':{r:state(d)for r,d in self.r.items()},
   'retained_conditions':{'known_mask':self.flags[0],'bits':self.flags[1]},'remaining_call_frames':copy.deepcopy(self.frames),'next_issued_call_ordinal':self.ordinal,
   'slot_DWORD_after_source':self.peek(SLOT),'poisoned':self.poison,'closed':self.closed,'Cplusplus_target_executed':False,'measured_assertions':None}
