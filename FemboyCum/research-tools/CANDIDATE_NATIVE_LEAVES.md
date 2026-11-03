# Native candidate helpers

`candidate_native_leaf.cpp` owns four complete selected x86 source entries:

| Entry | Address | Installed IDA rows |
| --- | --- | ---: |
| `candidate_history_suppressed_with_abi_ordinary` | `0x41B8AD90` | 10 |
| `candidate_population_fast_gate_with_abi_ordinary` | `0x413F6DB0` | 12 |
| `candidate_entry_geometry_with_abi_ordinary` | `0x413F45C0` | 25 |
| `candidate_context_float_classification_with_abi_ordinary` | `0x42026D1B` | 37 |

The entries validate the issued call and physical entry ESP before source
effects. Their actual register operations, saved cells, arguments and RETs use
the shared native ABI state. Partial-register results retain unknown preserved
bits. Suppression and the fast gate capture the real virtual target before
their actual external invocation; returned registers and stack data belong to
that precise call phase.

Geometry owns its two real stack arguments and RET 8. The classifier owns its
saved BP/SI, high/low WORD reads, NaN PUSH/POP sequence and plain RET. The native
generator calls this same implementation. No classifier implementation is
copied into the generator or replaced by a whole-policy callback.

The 233-check suite covers complete entry/return behavior, argument and saved
cell aliases, changed actual returned state, missing upper-register bits,
poisoned calls and failure prefixes. Installed IDA Pro 9.4
corroborates the complete 84-row cluster. FP control/status/trap behavior and
actual runtime acquisition remain separate requirements. These helpers do not
complete final preparation, the resolver or gameplay integration.
