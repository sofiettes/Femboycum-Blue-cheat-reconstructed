"""Original-byte611 selected graph evaluator, not target execution.

Finite software profiles only: literal GP/FS0/lower packets, whole-DWORD stack
imports and the existing synthetic initialized backing. No heap/atomic/SEH
algorithm, native cleanup/preservation or runtime/game integration is inferred.
"""
from pathlib import Path
import copy,hashlib,importlib.util,json,sys
sys.dont_write_bytecode=True
OUT=Path(__file__).resolve().parent
parent_path=OUT/'context-allocation451-original-reference-core-r1.py'
assert hashlib.sha256(parent_path.read_bytes()).hexdigest()=='7080cfaa74b8098676b95fe86c5af897fd399585d5c79cd0da2f6cac46dc7456'
spec=importlib.util.spec_from_file_location('context611_original_parent451',parent_path)
parent=importlib.util.module_from_spec(spec);spec.loader.exec_module(parent)
m=parent.m
MASK=m.MASK;ALL=m.ALL;REG=m.REG;IMM=m.IMM;MEM=m.MEM;REGS=m.REGS
ALLOCATION=parent.ALLOCATION
scope_path=OUT/'context611-r1-original-connected-scope-proposal.json'
assert hashlib.sha256(scope_path.read_bytes()).hexdigest()=='9a463b8914a0ad037ea334f24d96820b92af59ea3515175f3888f12cdcb2fb59'
scope=json.loads(scope_path.read_text())
row_path=Path(scope['original_rows']['path'])
assert hashlib.sha256(row_path.read_bytes()).hexdigest()=='0072da1117d9c182ff83ef352e34d08cbbc072d7ea80ce1a853aed597280a8f9'
original_rows=json.loads(row_path.read_text())['rows']
assert len(m.rows)==451
for r in original_rows:
    local=list(m.md.disasm(m.raw[r['pc']-m.BASE:r['pc']-m.BASE+r['size']],r['pc']))
    assert len(local)==1
    i=local[0]
    assert i.size==r['size'] and i.bytes.hex()==r['bytes_hex']
    assert i.mnemonic==r['mnemonic'] and i.op_str==r['operand']
    if r['pc'] in m.rows:
        assert m.rows[r['pc']].bytes==i.bytes and m.owner[r['pc']]==r['owner_entry']
    else:
        m.rows[r['pc']]=i;m.owner[r['pc']]=r['owner_entry']
    m.stages.setdefault(r['owner_entry'],[])
assert len(m.rows)==611 and set(m.rows)=={r['pc'] for r in original_rows}
TYPED={v['site']:v['target_entry'] for v in scope['typed_CALL5']}
OPAQUE={v['site']:{**v,'call_length_bytes':v['size']} for v in scope['actual_remaining_opaque_CALLs']}
assert len(TYPED)==60 and len(OPAQUE)==18 and not TYPED.keys()&OPAQUE.keys()
# The separately imported parent module is private to this evaluator instance.
# Its CALL implementation now sees this exact611 static site classification.
parent.TYPED=TYPED;parent.OPAQUE=OPAQUE

class Replay(parent.Replay):
    def __init__(self,configuration):
        assert not configuration.get('seed_phase'), 'Use explicit actual normal packets, not inherited synthetic predecessor defaults.'
        literal=configuration['literal_entry_GP']
        assert set(literal)==set(REGS)
        assert all(v is None or isinstance(v,int) and 0<=v<=MASK for v in literal.values())
        assert 'entry_FS0' in configuration
        assert configuration['entry_FS0'] is None or 0<=configuration['entry_FS0']<=MASK
        for p in configuration.get('normal_inputs',[]):
            assert 'FS0' in p and (p['FS0'] is None or 0<=p['FS0']<=MASK)
        super().__init__(configuration)
        assert literal['esp']==self.S
        self.r={r:('unavailable',None) if v is None else ('known',v) for r,v in literal.items()}
        flags=configuration['literal_entry_conditions']
        assert flags['known_mask']&~ALL==0 and flags['bits']&~flags['known_mask']==0
        self.flags=(flags['known_mask'],flags['bits'])
        self.fs_known=None;self.fs_phase=None;self.fs_queries=[];self.fs_definitions=[];self.fs_transitions=[]
        self.rotation611=[]
        self.setup['entry_GP_policy']='All8 entry descriptors supplied explicitly; None means genuinely unavailable.'
        self.setup['FS0_policy']='Literal entry/actual-normal inputs; source definitions and narrow define-only provider mutations. No host FS access.'
        self.setup['selected_scope_rows']=611

    def is_FS0(self,op):
        if op.type!=MEM or not op.mem.segment:return False
        i=m.rows[self.pc]
        assert i.reg_name(op.mem.segment)=='fs' and not op.mem.base and not op.mem.index and op.mem.disp==0 and op.size==4
        return True

    def operand(self,op,saved):
        i=m.rows[self.pc]
        if op.type==REG and i.reg_name(op.reg)=='cl':
            value=self.value(saved['ecx'],'ecx')&31
            self.masked_operand_reads.append({'pc':self.pc,'register':'ecx','requested_bits':31,
                 'captured_value':value,'descriptor':saved['ecx']})
            return value
        assert not self.is_FS0(op), 'Virtual FS0 is handled explicitly by the selected PUSH and three MOV rows.'
        return super().operand(op,saved)

    def define_FS0(self,value,reason):
        self.alive();assert 0<=value<=MASK
        self.fs_known=value;self.fs_phase=None
        self.fs_definitions.append({'pc':self.pc,'value':value,'reason':reason})

    def read_FS0(self):
        self.alive()
        if self.fs_known is not None:return self.fs_known
        phase=self.fs_phase
        label='Entry' if phase is None else self.packets[phase]['label']
        value=self.c['entry_FS0'] if phase is None else self.packets[phase]['FS0']
        event={'pc':self.pc,'phase_ordinal':phase,'phase_label':label,'captured_reply':value}
        self.fs_queries.append(event)
        hook=self.c.get('FS0_hook')
        if self.match(hook):
            if 'define_FS0' in hook:self.define_FS0(hook['define_FS0'],'FS0 provider after captured reply')
            for reg,word in hook.get('define_GP',{}).items():
                assert reg in REGS and 0<=word<=MASK
                self.effect_gp(reg,word,'FS0 provider after captured reply')
            if hook.get('throw'):
                event['provider_threw']=True
                raise m.Guard('FS0-provider-rejected')
        if value is None:raise m.Guard('missing-current-FS0')
        if self.fs_known is None and self.fs_phase==phase:self.fs_known=value
        return value

    def call(self,i,saved):
        nextpc=super().call(i,saved)
        if self.pc in OPAQUE:
            configured=self.configured_packets[self.used_normal_inputs[-1]]
            self.packets[self.phase]['FS0']=configured['FS0']
            self.fs_known=None;self.fs_phase=self.phase
            self.fs_transitions.append({'pc':self.pc,'phase_ordinal':self.phase,'phase_label':configured['label']})
        return nextpc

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
                    if self.is_FS0(op[0]):
                        assert len(op)==2 and op[1].type==REG
                        self.define_FS0(self.operand(op[1],saved),'source MOV FS0')
                    elif self.is_FS0(op[1]):
                        assert op[0].type==REG
                        self.set(i.reg_name(op[0].reg),self.read_FS0())
                    elif op[0].type==REG:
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
                    if self.is_FS0(op[0]):
                        assert self.pc==0x41E02A15
                        value=self.read_FS0();sp=self.value(saved['esp'],'esp')
                    else:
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
                    assert op[0].type==REG and len(op) in [2,3]
                    destination=i.reg_name(op[0].reg)
                    if len(op)==2:
                        assert m.owner[self.pc]==ALLOCATION
                        left=self.operand(op[0],saved);right=self.operand(op[1],saved)
                    else:
                        assert m.owner[self.pc] in [0x4202A185,0x4202A19C] and op[2].type==IMM
                        left=self.operand(op[1],saved);right=self.operand(op[2],saved)
                    signed=lambda value:value if value<0x80000000 else value-(1<<32)
                    product=signed(left)*signed(right);value=product&MASK;overflow=product!=signed(value)
                    self.set(destination,value);self.flags=(0x801,0x801 if overflow else 0)
                    self.arithmetic451.append({'pc':self.pc,'kind':'IMUL32-low','left':left,'right':right,
                        'signed_product':product,'low32':value,'overflow':overflow,'flags_known_mask':0x801,'flags_bits':self.flags[1]})
                elif i.mnemonic=='lea':
                    self.set(i.reg_name(op[0].reg),self.address(op[1],saved))
                elif i.mnemonic=='xor':
                    if op[0].type==MEM:
                        assert self.pc==0x41E02A32 and op[0].size==4 and op[1].type==REG
                        address=self.address(op[0],saved);right=self.operand(op[1],saved)
                        value=self.read(address,True)^right
                        self.write_width(address,value,4,'source-store',True)
                    else:
                        assert op[0].type==REG
                        value=0 if op[1].type==REG and op[0].reg==op[1].reg else self.operand(op[0],saved)^self.operand(op[1],saved)
                        self.set(i.reg_name(op[0].reg),value)
                    self.flags=(ALL&~0x10,m.status(value))
                elif i.mnemonic=='ror':
                    assert m.owner[self.pc]==0x4202605E and op[0].type==REG
                    count=self.operand(op[1],saved)&31
                    before=self.flags;value=None;rotated=None
                    if count:
                        value=self.operand(op[0],saved)
                        rotated=((value>>count)|(value<<(32-count)))&MASK
                        self.set(i.reg_name(op[0].reg),rotated)
                        defined=1|(0x800 if count==1 else 0)
                        bits=(rotated>>31)&1
                        if count==1:bits|=(((rotated>>31)^(rotated>>30))&1)<<11
                        self.flags=((before[0]&~0x801)|defined,(before[1]&~0x801)|bits)
                    self.rotation611.append({'pc':self.pc,'input':value,'count':count,'result':rotated,
                        'zero_count_live_destination_metadata':copy.deepcopy(self.r[i.reg_name(op[0].reg)]) if not count else None,
                        'flags_before':before,'flags_after':self.flags})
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
                    assert len(op) in [0,1] and (not op or op[0].type==IMM)
                    argument_bytes=0 if not op else op[0].imm
                    assert argument_bytes in [0,12] and (not argument_bytes or m.owner[self.pc]==0x4203DFB9)
                    self.returns.append({'pc':self.pc,'address':sp,'reached':value,'expected':frame['return_eip'],
                        'ordinal':frame['ordinal'],'callee_argument_bytes':argument_bytes})
                    if value!=frame['return_eip']:
                        raise m.Guard('wrong-reached-RET'+str(argument_bytes))
                    self.set('esp',sp+4+argument_bytes);self.frames.pop();self.source_frames.pop()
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
        r.update({'reference_scope_rows':611,'production_core_rows':593,
          'source_virtual_FS0_queries_before_inspectors':copy.deepcopy(self.fs_queries),
          'virtual_FS0_definitions':copy.deepcopy(self.fs_definitions),
          'actual_normal_FS0_invalidations':copy.deepcopy(self.fs_transitions),
          'retained_virtual_FS0':{'known':self.fs_known,'phase_ordinal':self.fs_phase},
          'decoder_rotation_ledger':copy.deepcopy(self.rotation611),
          'reached_return_records':copy.deepcopy(self.returns),
          'model_limits':['Whole-DWORD imports and whole GP packets; low8/16 uses consume a whole supplied GP value in this profile.',
            'No actual atomic/lower allocator algorithm, heap ownership, exceptional unwind or live runtime acquisition.',
            'Virtual FS0 narrow define-only callback profile; no owner destruction, concurrency, poison recovery, arbitrary new-phase reentrancy or ABA claim.']})
        return r
