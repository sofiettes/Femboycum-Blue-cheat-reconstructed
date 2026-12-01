"""Original-byte746 cleanup graph evaluator; no target or profile runs at import.

Extends the accepted611 model only with the fresh135 original rows and eighteen
fixed source CALL edges (including the previous opaque LinkDDE7). The ordinary
instruction evaluator is inherited unchanged. Prior consumed oracle results are
retained only through a separately reviewed explicit293-route reuse manifest.
"""
from pathlib import Path
import copy,hashlib,importlib.util,json,sys
sys.dont_write_bytecode=True
OUT=Path(__file__).resolve().parent
previous=OUT/'context-composed611-original-reference-core-r2.py'
assert hashlib.sha256(previous.read_bytes()).hexdigest()=='bcab5f89710285d431fa0cd55016ab765f8a83513c89f168305152bf0e858a3f'
spec=importlib.util.spec_from_file_location('context746_original_parent611',previous)
parent=importlib.util.module_from_spec(spec);spec.loader.exec_module(parent)
m=parent.m;MASK=parent.MASK;ALL=parent.ALL;REG=parent.REG;IMM=parent.IMM;MEM=parent.MEM;REGS=parent.REGS
new_scope_path=OUT/'context746-r1-new-original-cleanup-rows.json'
assert hashlib.sha256(new_scope_path.read_bytes()).hexdigest()=='7f9064226fa7e0573d3231091b657e237510cc606c02a7621184b43e2a777672'
new_scope=json.loads(new_scope_path.read_text())
assert len(m.rows)==611
TYPED=dict(parent.TYPED);OPAQUE=copy.deepcopy(parent.OPAQUE)
removed=OPAQUE.pop(0x4203DDE7);assert removed['target_entry']==0x4204CA19
TYPED[0x4203DDE7]=0x4204CA19
for node in new_scope['nodes']:
    m.stages.setdefault(node['entry'],[])
    for row in node['rows']:
        assert row['va'] not in m.rows
        local=list(m.md.disasm(m.raw[row['va']-m.BASE:row['va']-m.BASE+row['size']],row['va']))
        assert len(local)==1
        i=local[0]
        assert i.size==row['size'] and i.bytes.hex()==row['bytes'] and i.mnemonic==row['mnemonic'] and i.op_str==row['operands']
        m.rows[row['va']]=i;m.owner[row['va']]=node['entry']
    for call in node['calls']:
        assert call['site'] not in TYPED and call['site'] not in OPAQUE
        assert call['target_entry'] in m.owner or call['target_entry'] in [n['entry'] for n in new_scope['nodes']]
        TYPED[call['site']]=call['target_entry']
assert len(m.rows)==746 and len(TYPED)==78 and len(OPAQUE)==17 and not TYPED.keys()&OPAQUE.keys()
# Both parent CALL layers refer to these explicit original-site maps. Neither
# owns a nullable route selector or opaque fallback for reconstructed children.
parent.TYPED=TYPED;parent.OPAQUE=OPAQUE
parent.parent.TYPED=TYPED;parent.parent.OPAQUE=OPAQUE
class Replay(parent.Replay):
    def __init__(self,configuration):
        super().__init__(configuration)
        self.setup['selected_scope_rows']=746
    def result(self,error):
        result=super().result(error)
        result.update({'reference_scope_rows':746,'production_core_rows':728,
            'reference_extension':'Complete CA19/CBB3 normal bodies; no new atomic, tail or EH-entry model.'})
        return result