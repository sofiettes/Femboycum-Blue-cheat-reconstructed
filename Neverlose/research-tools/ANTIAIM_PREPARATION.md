# Anti-aim movement preparation

I reconstructed the ordinary preparation body at `0x413611C0` in
`fc_antiaim_prepare`. This is the stage that conditionally writes a small forward
movement after prediction. Nested preparation, prediction internals and the
full anti-aim owner remain unfinished.

The body first clears the eligible/applied bytes, calls nested preparation, and
conditionally clears a word and four DWORDs. It then checks body yaw, the external
mode result, entity flags, freeze period, a published blocker, command button mask
`0x63A`, and the byte beside the resolved render-mode property. Reads stay lazy
and retain the native repeated entity lookups.

After these gates, eligible becomes 1. Command angles are saved as raw bits;
prediction is constructed before cached angles replace them. Normal prediction
return restores the saved angles. A squared-velocity result ordered greater than
or equal to 4 exits with eligible 1 and applied 0; unordered results continue.
The binary32 sum is `v2*v2 + (v0*v0 + v1*v1)` with separate rounding boundaries.

The remaining path sets applied to 1 and selects exactly +1.1 when the entire
phase byte is zero, otherwise -1.1. Ducking or a lazily reread flags bit selects
division by `1 + duck_amount * (-0.6599999666213989f)`. Phase then changes by
XOR 1, preserving its upper bits, before the forward write and final counter copy.

All engine/property/prediction operations are explicit effects. Tokens require
valid aligned objects and initialized offsets. Opaque pointer/offset paths, TLS
initialization and native engine bindings are outside this projection. Earlier
writes remain when an effect throws; prediction failure does not invent angle
restoration. The supported FP environment is binary32 nearest/even, masked
exceptions, gradual underflow and precise compilation. Full FP status parity is
not claimed.

Installed IDA Pro 9.4 corroborated **674 selected rows at 646 unique addresses**
in the pinned October 22 core. CTest `research.antiaim_prepare` passed **4,079
authored checks** with MSVC x86 `/W4 /WX /fp:strict /arch:SSE2`. Cases cover all
256 phase bytes, lazy gates and repeated reads, prediction ordering, raw angle
bits, speed-boundary rounding, duck scaling and failure retention. No original
core or game instructions were executed.
