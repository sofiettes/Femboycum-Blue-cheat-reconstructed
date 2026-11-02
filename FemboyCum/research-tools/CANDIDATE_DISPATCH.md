# Candidate task dispatch

`fc_candidate_dispatch` implements the complete supported ordinary dispatcher
at `0x41494D80`, the shared claim helper at `0x41496170` and the six-row callback
thunk at `0x414A2500`. The thunk invokes the real recovered candidate worker.
Pool scheduling, allocation, stack probing and handle operations remain actual
typed effects. No successful worker callback replaces the worker calculation.

## Shared descriptor and work claims

An actual unsigned POD object owns the four native DWORDs: callback, context,
cursor and end. Its cursor has the alignment and lifetime required by
`std::atomic_ref`. Source does not reinterpret an arbitrary byte array as an
atomic object.

The dispatcher acquires the pool, atomically exchanges the initial cursor,
publishes the wrapped end, then queries the pool. Signed minimum of wrapped
`count-1` and the query result determines helper-task creation. Both main and
helper paths capture end once and perform sequentially consistent atomic
`fetch_add(0x170)` claims. Callback/context cells are read at each callback.
The supported native callback is `0x414A2500`; another unproved token raises
unsupported when reached, after the actual claim increment.

The callback thunk reads context `+C` first, then supplies live reference XYZ,
the actual candidate and required worker scratch/components/effects to the
recovered worker. The context is a live view, not a copied reference vector.

## Tasks, handles and failure prefixes

Explicit baseline dispatcher, claim and thunk entry points carry a required
runtime operand provider into the real baseline worker. Scheduled jobs retain
a typed claim binding through their joins and consume the actual task target
and descriptor words. Unknown redirection fails explicitly. Native task and
descriptor bytes keep their original layout; the pool's scheduling remains an
actual dependency. Missing baseline submission support fails at that call.
The raw-reference APIs retain their own route.

Each `0x18`-byte task receives the five observed DWORD stores; `+4` retains its
incoming value. Submissions fill the supplied stack-handle backing backward.
The source requires actual initialized/replay bytes for that backing and its
x86 token. It does not infer initialized handle values or replace the native
stack-probe boundary with a heap allocation.

After consuming work, the main path visits handles forward. It joins the
current handle, rereads that slot, loads the fresh handle vtable and releases
through virtual `+4`. Partial stores, claimed cursor values and completed
submissions remain visible if a later dependency fails. Native exception
cleanup is not invented.

The supplied pool must synchronize publication/lifetime of descriptor metadata
and worker inputs. Cursor accesses remain atomic while jobs run. Metadata is
stable during concurrent execution, bindings/effects are thread-safe, ranges
and claims remain within the supported nonwrapping domain, and joins must
complete actual work before return.

## Validation and remaining work

Installed IDA Pro 9.4 corroborated 141 ordinary dispatcher rows, 33 claim-helper
rows, six thunk rows and 21 exact builder caller rows. Independent review
checked all controller/header contracts and final fixtures.

The strict MSVC x86 suite passes 4,484 checks. It calls the real worker with
explicit native inputs, including jobs during submission and a seven-thread,
24-record uniqueness test. Other fixtures cover live context/timing, task and
handle order, retained task bytes/handle seeds, post-join replacement, signed
count/wrap boundaries and failures at actual input/effect stages. Review also
corrected synchronization of the fixture's shared exception reporting.

Pool internals, live bindings, native stack/vtable faults and unwind remain
unverified. Enclosing candidate building/evaluation and the aim/fire owner
remain unfinished. Tests execute authored source only; the portable release
continues to use the original compiled core.
