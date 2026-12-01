"""Author finite oracle for the current263-row source cohort; no target run.

All normal packets and lookup data are explicit synthetic inputs. The evaluator
decodes original x86 bytes and never parses C++ into an executable model.
"""
from pathlib import Path
import ast,copy,hashlib,importlib.util,json,sys
sys.dont_write_bytecode=True
out=Path(__file__).resolve().parent;parent_path=out/'context-cleanup-storage-r4-original-reference-core.py'
old_plan=json.loads((out/'runtime-math-context-storage-mapper-r5-root-focused-plan-draft.json').read_text());assert hashlib.sha256(parent_path.read_bytes()).hexdigest()==old_plan['parent_reference_core']['sha256']
spec=importlib.util.spec_from_file_location('cohort263_original_parent',parent_path);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
RANGE=0x4204d775;UPPER=0x4204d415;MAPPER=0x42026ffd;TABLE=0x42165198
for entry,length,count in[(RANGE,37,19),(UPPER,228,65),(MAPPER,67,29)]:
 local=list(m.md.disasm(m.raw[entry-m.BASE:entry-m.BASE+length],entry));assert len(local)==count and sum(i.size for i in local)==length
 mapped=next(n['original_rows']for n in m.graph['nodes']if n['entry']==entry)
 for i,r in zip(local,mapped):
  pc=r.get('va',r.get('site',int(r['pc'],16)if'pc'in r else None));assert pc==i.address and r['bytes'].lower()==i.bytes.hex();m.rows[i.address]=i;m.owner[i.address]=entry
 m.stages[entry]=[]
m.stages[m.CHILD]=[];assert len(m.rows)==263

class Replay(m.Replay):
 def __init__(self,c):
  super().__init__(c);self.range_frames=[];self.range_index=0;self.incoming_slot_inspections=[];self.call_entry_state_ledger=[];self.sparse_packet_records=[]
  if self.entry in[RANGE,UPPER]:
   words=c.get('payload_words',16 if self.entry==RANGE else 96)
   for base in[self.P,m.Q]:
    for n in range(words):
     address=(base+4*n)&m.MASK
     if address+4<=1<<32:self.seed(address,0 if c['path']=='null'else 0x88000000+n)
   if self.entry==RANGE:
    self.seed(self.S+8,c.get('count',2));self.range_index=1;self.range_frames=[{'call':dict(self.frames[0]),'range_index':1,'finish':None}]
    if c.get('seed_phase'):self.packets[1]['words'][self.S+8]=c.get('count',2)
  if self.entry==m.CHILD:
   self.child_index=1;self.child={'entry_esp':self.S,'return_eip':m.DRIVER,'parent_esi':self.declared('esi'),'parent_bp':self.declared('ebp'),'argument':self.peek(self.S+4),'source_call_site':self.frames[0]['site']}
  for j in range(45):self.seed(TABLE+j*8,0x90000000+j);self.seed(TABLE+j*8+4,0x12340000+j)
  self.setup['table_input']='45 explicit synthetic key/result DWORD pairs in live checked backing; never copied original table data or a cached result policy'
 def make_packet(self,call):
  p=super().make_packet(call)
  if self.pc==0x4203d859 and p['regs']['eax']is not None:p['regs']['eax']=self.c.get('error_code',0x20);self.normals[-1]['normal_GP_inputs']['eax']=p['regs']['eax']
  if self.pc==0x4203d868:
   p['label']='Storage.Slot';self.normals[-1]['phase_label']='Storage.Slot'
   for label,r in self.c.get('missing_GP',[]):
    if label=='Storage.Slot':p['regs'][r]=None;self.normals[-1]['normal_GP_inputs'][r]=None
  if self.range_frames:
   f=self.range_frames[-1];assert f['finish']is not None
   if p['regs']['edi']is not None:
    value=(self.child['parent_esi']+4)&m.MASK if self.c.get('return_finish_after_one')else f['finish'];p['regs']['edi']=value;self.normals[-1]['normal_GP_inputs']['edi']=value
   if self.c.get('return_SI_at_finish_minus_four'):
    value=(f['finish']-4)&m.MASK
    if self.pc==0x4203d84e and self.c['path']=='success':p['regs']['esi']=value;self.normals[-1]['normal_GP_inputs']['esi']=value
    if self.pc==0x4203d868:p['words'][p['regs']['esp']]=value;self.normals[-1]['normal_stack_words_inputs'][p['regs']['esp']]=value
   self.normals[-1]['range_input_choice']={'range_index':f['range_index'],'finish_from_actual_LEA':f['finish'],'actual_normal_DI_input':p['regs']['edi'],'not_a_native_preservation_assumption':True}
  relocate=self.c.get('sparse_relocate')
  role_matches=(self.pc==0x4203d84e if self.c['path']=='success'else self.pc==0x4203d868)
  if relocate and role_matches and self.child['source_call_site']==relocate['source_site']:
   t=self.S+0x100;p['regs']['esp']=t;self.normals[-1]['normal_GP_inputs']['esp']=t;ch=self.child
   values=([ch['parent_esi']]if self.c['path']=='error'else[])+[ch['parent_bp'],ch['return_eip']]
   words={t+4*j:v for j,v in enumerate(values)};after=t+4*len(values)
   if self.entry==RANGE:
    frame=self.range_frames[-1]['call'];values=[ch['argument'],self.peek(frame['entry_esp']-12),self.peek(frame['entry_esp']-8),self.peek(frame['entry_esp']-4),frame['return_eip']]
    words.update({after+4*j:v for j,v in enumerate(values)})
   elif self.entry==UPPER:
    # The actual tail is ADD ESP,28h. The skipped40 bytes are not reads.
    tail=m.rows[ch['return_eip']];assert tail.mnemonic=='add'and tail.reg_name(tail.operands[0].reg)=='esp';gap=tail.operands[1].imm&m.MASK
    after+=gap;words.update({after:self.peek(self.S-8),after+4:self.peek(self.S-4),after+8:self.frames[0]['return_eip']})
   else:
    values=[ch['argument'],self.peek(self.S-8),self.peek(self.S-4),self.frames[0]['return_eip']];words.update({after+4*j:v for j,v in enumerate(values)})
   p['words'].update(words);self.normals[-1]['normal_stack_words_inputs'].update(words)
   self.sparse_packet_records.append({'source_site':ch['source_call_site'],'normal_ordinal':call['ordinal'],'normal_phase_label':p['label'],'current_ESP':t,'declared_current_words':words,'input_choice_not_native_preservation':True})
  return p
 def call(self,i,saved):
  sp=self.value(saved['esp'],'esp');target=self.operand(i.operands[0],saved);self.write((sp-4)&m.MASK,(self.pc+i.size)&m.MASK,'CALL-return');self.set('esp',sp-4);self.ordinal+=1
  ordinary=i.operands[0].type==m.IMM and target in[RANGE,m.CHILD,MAPPER]
  call={'ordinal':self.ordinal,'site':self.pc,'size':i.size,'pre_call_esp':sp,'entry_esp':(sp-4)&m.MASK,'return_eip':self.pc+i.size,'target':target,'kind':'ordinary-source'if ordinary else'actual-opaque'};self.calls.append(call);self.frames.append(call)
  self.call_entry_state_ledger.append({'site':self.pc,'issued_ordinal':self.ordinal,'kind':call['kind'],'conditions_known_mask_before_callee':self.flags[0],'conditions_bits_before_callee':self.flags[1],'previous_actual_normal_phase_ordinal':self.phase,'previous_actual_normal_phase_label':None if self.phase is None else self.packets[self.phase]['label'],'phase_note':'No selected source instruction changes FP/FS ownership. This records the pending normal-input phase before any new opaque coordinator, not native hardware state.'})
  if ordinary:
   if target==RANGE:
    self.range_index+=1;self.range_frames.append({'call':dict(call),'range_index':self.range_index,'finish':None})
   elif target==m.CHILD:
    self.child_index+=1;self.child={'entry_esp':call['entry_esp'],'return_eip':call['return_eip'],'parent_esi':self.declared('esi'),'parent_bp':self.declared('ebp'),'argument':self.peek(call['entry_esp']+4),'source_call_site':self.pc}
   return target
  assert m.owner[self.pc]==m.CHILD and self.pc in[0x4203d84e,0x4203d859,0x4203d868]
  if self.pc==0x4203d868 and self.c.get('inspect_slot_input',True):
   value=self.value(self.r['esi'],'esi',lower=True);self.incoming_slot_inspections.append({'site':self.pc,'actual_issued_ordinal':self.ordinal,'incoming_SI_value':value,'source_descriptor':self.r['esi'],'provider_request_needed':False})
  if self.c.get('lower_throw')==self.pc:
   self.effect_word(m.SLOT,0xbbaa9988,'explicit lower effect before throwing');self.poison=True;raise m.Guard('actual-opaque-lower-throw')
  self.make_packet(call);self.phase=call['ordinal'];self.known.clear();self.flags=(0,0);self.r={r:('pending',(self.phase,r))for r in m.REGS};self.frames.pop();return call['return_eip']
 def result(self,error):
  r=super().result(error);r['explicit_slot_incoming_source_value_inspections']=copy.deepcopy(self.incoming_slot_inspections);r['call_entry_state_ledger']=copy.deepcopy(self.call_entry_state_ledger);r['remaining_range_source_frames']=copy.deepcopy(self.range_frames);r['explicit_sparse_packet_records']=copy.deepcopy(self.sparse_packet_records);return r

# Extend the same original-instruction evaluator with the already pinned
# mapper handlers plus actual Range LEA/JMP and multi-level source RETs.
mapper_path=out/'context-storage-mapper-r5-original-reference-core.py';assert hashlib.sha256(mapper_path.read_bytes()).hexdigest()==old_plan['reference_core']['sha256']
mt=ast.parse(mapper_path.read_text());extra=ast.literal_eval(next(n.value for n in mt.body if isinstance(n,ast.Assign)and any(isinstance(t,ast.Name)and t.id=='extra'for t in n.targets)))
before="elif i.mnemonic=='lea':self.set(i.reg_name(op[0].reg),self.address(op[1],saved))";after="""elif i.mnemonic=='lea':
     dest=i.reg_name(op[0].reg);value=self.address(op[1],saved);self.set(dest,value)
     if owner[self.pc]==RANGE and dest=='edi':self.range_frames[-1]['finish']=value""";assert extra.count(before)==1;extra=extra.replace(before,after)
tree=ast.parse(parent_path.read_text());cls=next(n for n in tree.body if isinstance(n,ast.ClassDef)and n.name=='Replay');fn=next(n for n in cls.body if isinstance(n,ast.FunctionDef)and n.name=='run');code=ast.get_source_segment(parent_path.read_text(),fn)
assert code.count("elif i.mnemonic=='test':")==1;code=code.replace("elif i.mnemonic=='test':",extra)
marker="elif i.mnemonic=='call':nextpc=self.call(i,saved)";assert code.count(marker)==1;code=code.replace(marker,"elif i.mnemonic=='jmp':nextpc=op[0].imm&MASK\n    "+marker)
before="if owner[self.pc]in PARENTS:self.closed=True;break\n     nextpc=v;self.child=None";after="if owner[self.pc]==RANGE:self.range_frames.pop()\n     if not self.frames:self.closed=True;break\n     nextpc=v\n     if owner[self.pc]==CHILD:self.child=None";assert code.count(before)==1;code=code.replace(before,after)
assert code.count('range(4096)')==1;code=code.replace('range(4096)','range(65536)') # author finite-case assertion only, never production
ns=dict(m.__dict__);ns['RANGE']=RANGE;exec(compile(code,str(__file__)+'[original263-handlers]','exec'),ns);Replay.run=ns['run']
