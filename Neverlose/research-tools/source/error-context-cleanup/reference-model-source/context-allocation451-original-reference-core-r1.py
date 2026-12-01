"""Author original-byte evaluator for allocation451 (433 core plus18 setter).

This module executes no C++ or target code. Remaining opaque return effects
are supplied as literal finite input packets. No native preservation, callee
cleanup convention, allocation policy or atomic implementation is inferred.
"""
from pathlib import Path
import copy, hashlib, importlib.util, json, sys

sys.dont_write_bytecode=True
OUT=Path(__file__).resolve().parent
definition=json.loads((OUT/'context-cycle391-r1-next-input-model-work-definition.json').read_text(encoding='utf-8'))
parent=Path(definition['prior_reference_core']['path'])
assert hashlib.sha256(parent.read_bytes()).hexdigest()==definition['prior_reference_core']['sha256']
spec=importlib.util.spec_from_file_location('cycle391_prior_original263',parent)
prior=importlib.util.module_from_spec(spec);spec.loader.exec_module(prior)
m=prior.m
MASK=m.MASK;ALL=m.ALL;REG=m.REG;IMM=m.IMM;MEM=m.MEM;REGS=m.REGS
SLOT_ENTRY=0x42026FB4;GETTER=0x4203DC15;FIELDS=0x4203DE01
RANGE=prior.RANGE;UPPER=prior.UPPER;MAPPER=prior.MAPPER
inventory_path=OUT/'context-cycle391-r1-original-static-scope-inventory.json'
inventory=json.loads(inventory_path.read_text(encoding='utf-8'))
row_path=Path(definition['original_rows']['path'])
assert hashlib.sha256(row_path.read_bytes()).hexdigest()==definition['original_rows']['sha256']
frozen_rows=json.loads(row_path.read_text(encoding='utf-8'))['rows']
for entry,length,count in [(SLOT_ENTRY,19,7),(GETTER,177,67),(FIELDS,153,54)]:
    local=list(m.md.disasm(m.raw[entry-m.BASE:entry-m.BASE+length],entry))
    assert len(local)==count and sum(i.size for i in local)==length
    original=[r for r in frozen_rows if int(r['owner_entry'],16)==entry]
    assert len(original)==count
    for i,r in zip(local,original,strict=True):
        assert i.address==int(r['pc'],16) and i.size==r['size'] and i.bytes.hex()==r['bytes_hex']
        assert i.address not in m.rows
        m.rows[i.address]=i;m.owner[i.address]=entry
    m.stages[entry]=[]
assert len(m.rows)==391
scope451_path=OUT/'context-allocation451-r1-original-scope.json'
assert hashlib.sha256(scope451_path.read_bytes()).hexdigest()=='c9d19f2d11d4ae9ba5e2082e57bf0c7ddae17e85e736d3857af8443c8038d1b4'
scope451=json.loads(scope451_path.read_text(encoding='utf-8'))
rows451_path=Path(scope451['original_rows']['path'])
assert hashlib.sha256(rows451_path.read_bytes()).hexdigest()==scope451['original_rows']['sha256']
rows451=json.loads(rows451_path.read_text(encoding='utf-8'))['rows']
ALLOCATION=0x42040C56;MODE_QUERY=0x4204C914;SETTER=0x42027255
for entry,length,count in [(ALLOCATION,93,39),(MODE_QUERY,7,3),(SETTER,49,18)]:
    local=list(m.md.disasm(m.raw[entry-m.BASE:entry-m.BASE+length],entry))
    assert len(local)==count and sum(i.size for i in local)==length
    original=[r for r in rows451 if r['owner_entry']==entry]
    assert len(original)==count
    for i,r in zip(local,original,strict=True):
        assert i.address==r['pc'] and i.size==r['size'] and i.bytes.hex()==r['bytes_hex']
        assert i.address not in m.rows
        m.rows[i.address]=i;m.owner[i.address]=entry
    m.stages[entry]=[]
assert len(m.rows)==451
TYPED={v['site']:v['target_entry'] for v in scope451['typed_CALL5']}
OPAQUE={v['site']:{**v,'call_length_bytes':v['size']} for v in scope451['actual_remaining_opaque_CALLs']}
assert len(TYPED)==47 and len(OPAQUE)==13 and not TYPED.keys()&OPAQUE.keys()

class Replay(m.Replay):
    def __init__(self,configuration):
        super().__init__(configuration)
        self.source_frames=[{'entry':self.entry,'call':copy.deepcopy(self.frames[0]),'parent_source_entry':None}]
        self.source_frame_entries=[];self.source_frame_returns=[];self.entry_state_ledger=[]
        self.max_source_depth=1;self.used_normal_inputs=[];self.opaque_occ={};self.masked_operand_reads=[]
        self.arithmetic451=[]
        self.configured_packets=copy.deepcopy(configuration.get('normal_inputs',[]))
        assert all(p['site'] in OPAQUE and p.get('occurrence',1)>0 for p in self.configured_packets), 'Only actual remaining opaque sites accept normal-input packets.' 
        assert len({(p['site'],p.get('occurrence',1)) for p in self.configured_packets})==len(self.configured_packets)
        for r,v in configuration.get('entry_GP',{}).items():
            assert r in REGS and 0<=v<=MASK
            self.set(r,v)
        # These45 pairs are an explicit synthetic live table fixture, shared
        # with the previous finite plans. They are never original table data.
        for j in range(45):
            self.seed(prior.TABLE+j*8,0x90000000+j)
            self.seed(prior.TABLE+j*8+4,0x12340000+j)
        for a,v in configuration.get('setup_words',[]):
            self.seed(a,v)
        for a,values in configuration.get('setup_bytes',[]):
            assert 0<=a and a+len(values)<=1<<32
            for n,v in enumerate(values):
                assert 0<=v<256
                self.mem[a+n]=v
        self.setup['normal_return_input_policy']='Literal per-actual-site/occurrence GP and sparse current-stack packets; no preservation or cleanup inference.'
        self.setup['table_input']='45 explicit synthetic key/result DWORD pairs; not production data.'
        self.setup['source_frame_policy']='Independent nested ordinary-call frames, preserved through opaque normal phases; no single mutable storage-child cursor.'

    def operand(self,op,saved):
        i=m.rows[self.pc]
        if op.type==REG and i.reg_name(op.reg)=='cx':
            desc=saved['ecx'];value=self.value(desc,'ecx')&0xFFFF
            self.masked_operand_reads.append({'pc':self.pc,'register':'ecx','requested_bits':0xFFFF,'captured_value':value,'descriptor':desc})
            return value
        return super().operand(op,saved)

    def write_width(self,address,value,width,kind,stack=False):
        if width==4:
            return self.write(address,value,kind,stack)
        assert width==2
        self.alive()
        if not(0<=address and address+width<=1<<32):
            raise m.Guard('flat-WORD-crossing')
        if stack and not(self.lo<=address and address+width<=self.hi):
            raise m.Guard('stack-envelope')
        fault=self.c.get('partial_write')
        amount=fault['bytes'] if self.match(fault) else width
        assert 0<=amount<=width
        before=[self.mem.get(address+n) for n in range(width)]
        known_before=[n for n in range(address,address+width) if n in self.known]
        for n in range(amount):
            self.mem[address+n]=(value>>(8*n))&255
        event={'pc':self.pc,'occurrence':self.occ[self.pc],'address':address,'value':value&0xFFFF,
               'width':width,'kind':kind,'bytes_written':amount,'before_bytes':before,
               'after_bytes':[self.mem.get(address+n) for n in range(width)],'known_before':known_before}
        self.writes.append(event)
        if amount!=width:
            event['known_after']=known_before
            raise m.Guard('partial-'+kind)
        self.known.update(n for n in range(address,address+width) if self.lo<=n<self.hi)
        event['known_after']=[n for n in range(address,address+width) if n in self.known]
        hook=self.c.get('write_hook')
        if self.match(hook):
            for r,word in hook.get('define',{}).items():
                self.effect_gp(r,word,'physical source WORD write after commit')

    def call(self,i,saved):
        sp=self.value(saved['esp'],'esp')
        target=self.operand(i.operands[0],saved)
        self.write((sp-4)&MASK,(self.pc+i.size)&MASK,'CALL-return')
        self.set('esp',sp-4);self.ordinal+=1
        ordinary=self.pc in TYPED
        if ordinary:
            assert i.size==5 and i.operands[0].type==IMM and target==TYPED[self.pc]
        else:
            assert self.pc in OPAQUE and i.size==OPAQUE[self.pc]['call_length_bytes']
        call={'ordinal':self.ordinal,'site':self.pc,'size':i.size,'pre_call_esp':sp,
              'entry_esp':(sp-4)&MASK,'return_eip':(self.pc+i.size)&MASK,'target':target,
              'kind':'ordinary-source' if ordinary else 'actual-opaque'}
        self.calls.append(call);self.frames.append(call)
        self.entry_state_ledger.append({'call':copy.deepcopy(call),'source_depth_before_child':len(self.source_frames),
             'conditions_known_mask':self.flags[0],'conditions_bits':self.flags[1],
             'prior_actual_normal_ordinal':self.phase,
             'prior_actual_normal_label':None if self.phase is None else self.packets[self.phase]['label'],
             'GP_metadata':copy.deepcopy(self.r)})
        if ordinary:
            frame={'entry':target,'call':copy.deepcopy(call),'parent_source_entry':self.source_frames[-1]['entry']}
            self.source_frames.append(frame);self.source_frame_entries.append(copy.deepcopy(frame))
            self.max_source_depth=max(self.max_source_depth,len(self.source_frames))
            return target
        occurrence=self.opaque_occ.get(self.pc,0)+1;self.opaque_occ[self.pc]=occurrence
        matches=[(n,p) for n,p in enumerate(self.configured_packets) if p['site']==self.pc and p.get('occurrence',1)==occurrence]
        assert len(matches)==1,('missing/ambiguous explicit opaque packet',m.hx(self.pc),occurrence)
        index,p=matches[0];self.used_normal_inputs.append(index)
        for address,word in p.get('backing_effect_words',[]):
            self.effect_word(address,word,'literal opaque binding backing effect')
        if p.get('throw'):
            self.poison=True
            raise m.Guard('actual-opaque-lower-throw')
        assert set(p['GP'])==set(REGS)
        assert all(v is None or isinstance(v,int) and 0<=v<=MASK for v in p['GP'].values())
        words={int(a):v for a,v in p['stack_words'].items()}
        assert all(0<=a and a+4<=1<<32 and 0<=v<=MASK for a,v in words.items())
        label=p['label']
        self.packets[call['ordinal']]={'label':label,'regs':copy.deepcopy(p['GP']),'words':words,'acquired':{}}
        self.normals.append({'phase_label':label,'issued_call_ordinal':call['ordinal'],'site':self.pc,
            'normal_GP_inputs':copy.deepcopy(p['GP']),'normal_stack_words_inputs':words,
            'conditions_after_normal':'unknown','literal_configuration_packet_index':index,
            'input_qualification':'Explicit constructed finite input packet. No preservation, cleanup ABI or native conformance is inferred.'})
        self.phase=call['ordinal'];self.known.clear();self.flags=(0,0)
        self.r={r:('pending',(self.phase,r)) for r in REGS}
        self.frames.pop()
        return call['return_eip']

    def run(self):
        error=None
        try:
            for _ in range(65536): # Finite author-case assertion, never a production depth/loop cap.
                i=m.rows[self.pc]
                assert self.source_frames[-1]['entry']==m.owner[self.pc]
                self.occ[self.pc]=self.occ.get(self.pc,0)+1
                self.tr.append(self.pc);self.headers.append({'pc':self.pc,'known_mask':self.flags[0],'bits':self.flags[1]})
                saved=dict(self.r);op=i.operands;nextpc=self.pc+i.size
                if i.mnemonic=='mov':
                    if op[0].type==REG:
                        dest=i.reg_name(op[0].reg)
                        assert dest in REGS
                        if op[1].type==REG:
                            self.r[dest]=saved[i.reg_name(op[1].reg)]
                        else:
                            self.set(dest,self.operand(op[1],saved))
                    else:
                        address=self.address(op[0],saved);value=self.operand(op[1],saved)
                        base=i.reg_name(op[0].mem.base) if op[0].mem.base else None
                        self.write_width(address,value,op[0].size,'source-store',base in ['esp','ebp'])
                elif i.mnemonic=='push':
                    sp=self.value(saved['esp'],'esp');value=self.operand(op[0],saved)
                    self.write((sp-4)&MASK,value,'source-PUSH');self.set('esp',sp-4)
                elif i.mnemonic=='pop':
                    sp=self.value(saved['esp'],'esp');value=self.read(sp,True)
                    self.set('esp',sp+4);self.set(i.reg_name(op[0].reg),value)
                elif i.mnemonic=='nop':
                    pass
                elif i.mnemonic=='div':
                    assert m.owner[self.pc]==ALLOCATION and len(op)==1
                    high=self.value(saved['edx'],'edx');low=self.value(saved['eax'],'eax');divisor=self.operand(op[0],saved)
                    dividend=(high<<32)|low
                    if divisor==0 or dividend//divisor>MASK:
                        raise m.Guard('allocation-DIV-#DE-outside-selected-ordinary-path')
                    quotient=dividend//divisor;remainder=dividend%divisor
                    self.set('eax',quotient);self.set('edx',remainder);self.flags=(0,0)
                    self.arithmetic451.append({'pc':self.pc,'kind':'DIV32','high':high,'low':low,'divisor':divisor,
                        'quotient':quotient,'remainder':remainder,'flags_known_mask':0,'flags_bits':0})
                elif i.mnemonic=='imul':
                    assert m.owner[self.pc]==ALLOCATION and len(op)==2 and op[0].type==REG
                    destination=i.reg_name(op[0].reg);left=self.operand(op[0],saved);right=self.operand(op[1],saved)
                    signed=lambda value:value if value<0x80000000 else value-(1<<32)
                    product=signed(left)*signed(right);value=product&MASK;overflow=product!=signed(value)
                    self.set(destination,value);self.flags=(0x801,0x801 if overflow else 0)
                    self.arithmetic451.append({'pc':self.pc,'kind':'IMUL32-low','left':left,'right':right,
                        'signed_product':product,'low32':value,'overflow':overflow,'flags_known_mask':0x801,'flags_bits':self.flags[1]})
                elif i.mnemonic=='lea':
                    self.set(i.reg_name(op[0].reg),self.address(op[1],saved))
                elif i.mnemonic=='xor':
                    assert op[0].type==REG and op[1].type==REG and op[0].reg==op[1].reg
                    self.set(i.reg_name(op[0].reg),0);self.flags=(ALL&~0x10,m.status(0))
                elif i.mnemonic in ['add','inc','sub','neg']:
                    dest=i.reg_name(op[0].reg)
                    assert op[0].type==REG and dest in REGS
                    captured=self.operand(op[0],saved)
                    if i.mnemonic=='neg':
                        left=0;right=captured;value=(-captured)&MASK;flags=m.flags_sub(0,captured)
                    else:
                        left=captured;right=1 if i.mnemonic=='inc' else self.operand(op[1],saved)
                        value=(left-right if i.mnemonic=='sub' else left+right)&MASK
                        flags=m.flags_sub(left,right) if i.mnemonic=='sub' else (
                            m.status(value)|(1 if left+right>MASK else 0)|
                            (0x800 if (~(left^right)&(left^value)&0x80000000) else 0)|((left^right^value)&0x10))
                    self.set(dest,value)
                    self.flags=((self.flags[0]&1)|(ALL&~1),(self.flags[1]&1)|(flags&~1)) if i.mnemonic=='inc' else (ALL,flags)
                elif i.mnemonic=='sbb':
                    assert op[0].type==REG and op[1].type==REG and op[0].reg==op[1].reg
                    assert self.flags[0]&1
                    borrow=self.flags[1]&1
                    self.set(i.reg_name(op[0].reg),(-borrow)&MASK);self.flags=(ALL,0x95 if borrow else 0x44)
                elif i.mnemonic=='and':
                    address=self.address(op[0],saved) if op[0].type==MEM else None
                    left=self.read(address,i.reg_name(op[0].mem.base) in ['esp','ebp']) if address is not None else self.operand(op[0],saved)
                    value=left&self.operand(op[1],saved)
                    if address is None:
                        self.set(i.reg_name(op[0].reg),value)
                    else:
                        self.write_width(address,value,op[0].size,'source-store',i.reg_name(op[0].mem.base) in ['esp','ebp'])
                    self.flags=(ALL&~0x10,m.status(value))
                elif i.mnemonic=='test':
                    value=self.operand(op[0],saved)&self.operand(op[1],saved)
                    self.flags=(ALL&~0x10,m.status(value))
                elif i.mnemonic=='cmp':
                    left=self.operand(op[0],saved);right=self.operand(op[1],saved)
                    self.flags=(ALL,m.flags_sub(left,right))
                elif i.mnemonic in ['je','jne','jb','ja']:
                    needed=1 if i.mnemonic=='jb' else 0x41 if i.mnemonic=='ja' else 0x40
                    assert self.flags[0]&needed==needed
                    take=(bool(self.flags[1]&1) if i.mnemonic=='jb' else
                          not bool(self.flags[1]&0x41) if i.mnemonic=='ja' else
                          bool(self.flags[1]&0x40)==(i.mnemonic=='je'))
                    if take:nextpc=op[0].imm&MASK
                elif i.mnemonic=='jmp':
                    nextpc=op[0].imm&MASK
                elif i.mnemonic=='call':
                    nextpc=self.call(i,saved)
                elif i.mnemonic=='leave':
                    self.r['esp']=saved['ebp']
                    sp=self.value(self.r['esp'],'esp')
                    value=self.read(sp,True);self.set('esp',sp+4);self.set('ebp',value)
                elif i.mnemonic=='ret':
                    sp=self.value(saved['esp'],'esp');value=self.read(sp,True)
                    frame=self.frames[-1];source=self.source_frames[-1]
                    assert frame['ordinal']==source['call']['ordinal'] and m.owner[self.pc]==source['entry']
                    self.returns.append({'pc':self.pc,'address':sp,'reached':value,'expected':frame['return_eip'],'ordinal':frame['ordinal']})
                    if value!=frame['return_eip']:
                        raise m.Guard('wrong-reached-RET0')
                    self.set('esp',sp+4);self.frames.pop();self.source_frames.pop()
                    self.source_frame_returns.append({'entry':source['entry'],'ordinal':frame['ordinal'],'return_eip':value,
                         'remaining_source_depth':len(self.source_frames),'resumed_parent_entry':None if not self.source_frames else self.source_frames[-1]['entry']})
                    if not self.frames:
                        assert not self.source_frames
                        self.closed=True;break
                    assert self.source_frames and m.owner[value]==self.source_frames[-1]['entry']
                    nextpc=value
                else:
                    raise AssertionError(('unsupported original mnemonic',i.mnemonic,m.hx(self.pc)))
                self.edges.append([self.pc,nextpc]);self.pc=nextpc
            else:
                raise AssertionError('finite author-profile instruction bound exceeded')
        except m.Guard as e:
            error=str(e)
        return self.result(error)

    def result(self,error):
        r=super().result(error)
        r.update({'source_frame_entry_ledger':copy.deepcopy(self.source_frame_entries),
                  'source_frame_return_ledger':copy.deepcopy(self.source_frame_returns),
                  'remaining_nested_source_frames':copy.deepcopy(self.source_frames),
                  'actual_CALL_entry_state_ledger':copy.deepcopy(self.entry_state_ledger),
                  'maximum_source_frame_depth':self.max_source_depth,
                  'consumed_literal_normal_input_indices':list(self.used_normal_inputs),
                  'unconsumed_literal_normal_input_indices':[i for i in range(len(self.configured_packets)) if i not in self.used_normal_inputs],
                  'masked_source_operand_reads':copy.deepcopy(self.masked_operand_reads),
                  'watched_backing_words':{str(a):self.peek(a) for a in self.c.get('watch_words',[])},
                  'reference_scope_rows':451,'production_core_rows':433,'existing_setter_rows':18,
                  'allocation_arithmetic_ledger':copy.deepcopy(self.arithmetic451),'native_or_Cplusplus_execution':False})
        return r
