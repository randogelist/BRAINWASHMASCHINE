# Immutable concurrent frame publication

Revision: zeta-publication-v1. Scope: a native Windows single-producer/single-reader frame mailbox and an opt-in headless GPU publication work check. This is separate from the active explorer. Native build, execution, interactive presentation and frame-budget evidence remain pending.

## 1. Three-bank publication theorem

A snapshot is \((r,t_r,b_r,I_r)\), with \(I_r=\mathcal U_{t_r,b_r}F_r\). Its complete word payload and all metadata must be published as one immutable revision. The producer exclusively owns the canonical transaction and device resources. The display reader owns at most one read lease and only reads the immutable leased pixels.

Use three disjoint frame banks. Let \(f\) be the current published bank, \(\ell\) the leased bank if any, and \(w\) the exclusively reserved producer bank if any. Invariants:
\[
w\notin\{f,\ell\},\qquad \ell\text{ is immutable until release},\qquad
f\text{ is immutable until superseded and unleased}.
\]
Initially \(f=0\) holds a verified initial frame at revision zero; no lease or writer exists. An acquisition pins the current bank and its exact revision/control descriptor. A release must match its unique session-local lease record. A reservation selects a bank distinct from the current and leased banks. Filling it outside the lock is safe because neither reader acquisition nor another producer may access it as a published bank. Commit atomically changes the current descriptor; the previous front remains pinned if leased. Abort discards the reservation without changing the front.

There are at most two excluded banks at reservation. Therefore three banks guarantee availability of one writable bank, assuming one producer and no outstanding writer. Two banks cannot provide that guarantee when the reader pins a superseded frame and another bank is current. This minimality is for the stated immutable snapshot model with a writable spare and without blocking on the reader or dropping the current frame; it is not a claim about all conceivable buffering architectures.

The three frame banks have \(3\cdot2,332,800=6,998,400\) bytes of word payload. Including the two prior canonical banks gives 11,664,000 bytes, excluding metadata, device buffers, shadows, staging and other validation storage. There is no full-frame copy inside the publication lock.

## 2. Revision binding, visibility and concurrency contract

[zeta_publication.h](zeta_publication.h) implements this mailbox using a Windows SRWLOCK for descriptor access. Pixel reads and filling a reserved bank happen outside the lock. The single producer owns the transaction state and GPU resources; the sole consumer acquires and releases snapshot leases without reading transaction state. The caller must guarantee disjoint full-size buffers, no accesses after releasing a read lease or committing a write, and retirement of any asynchronous producer writing into the reserved bank before commit or abort.

Each write reservation is bound to the exact pending token, base committed revision and staged tick/bend. Reservations consume their token even on abort, and the last-reserved token must increase. Commit requires the exact matching reservation and the still-pending transaction. The matching transaction commit and front descriptor switch occur in the same exclusive lock interval. The reader never observes mixed metadata/pixels. Release checks bank, lease ID, pixel address and metadata; an old lease cannot release a newer acquisition. Session-local counters do not wrap. The initial caller and producer are trusted to supply already verified frames. A descriptor commit is not itself a GPU verifier or a cross-process/durable exactly-once protocol.

Publication is latest-frame semantics: a reader may skip intermediate revisions, but any acquired frame is immutable until release. A renderer may continue publishing while the reader holds an old frame. A stale user intervention referring to that old frame's revision is rejected by the existing revision-bound transaction stage unless the caller deliberately supplies a separately specified canonical edit. No silent reinterpretation of an old screen coordinate at the latest setting is allowed. UI event handling, journaling, presentation feedback, and frame scheduling are outside this source-only stage.

## 3. Prepared native two-owner regression

[test_zeta_publication.c](test_zeta_publication.c) creates a producer Windows thread and uses native event barriers to force publication while the consumer retains an older frame lease. It aborts token 1 before the threaded portion, pins revision 0 while revisions 2 and 3 publish, then pins revision 3 while revisions 4 and 5 publish. It independently reconstructs all checked frames from the original integer inverse and known canonical XOR parity. It rejects duplicate or mismatched reservations/commits, duplicate acquisitions, stale or modified releases, and verifies unchanged old pixels, coherent metadata and final backing-field recovery. The barriers exercise overlapping lease lifetimes, not an exhaustive stress test of every thread interleaving. The work check does not create a window.

From an updated BRAINWASHMASCHINE Windows checkout:

~~~powershell
.\candidates\zeta-fractal-generators\test_zeta_publication.cmd
~~~

This builds the native C17 headless test and retains compile and execution logs.

## 4. Prepared verified GPU publication integration

The existing GPU transaction harness now records the slot and token of the most recently verified frame in shared staging. Any subsequent upload, source verification or frame attempt invalidates that readback receipt. A source-readback success alone remains insufficient for commit. The opt-in publication mode checks the exact staged device source, inverse-index field and RGB565 frame; copies that matching verified frame into a reserved immutable display bank; compares the copy against the CPU reference; and commits the exact transaction/front descriptor under the publication lock. The producer alone switches the active GPU source slot, before starting another operation. The reader never sees the GPU resources. The publication mode is synchronous in the GPU work-check path.

In this mode, hold the revision-zero display lease across GPU commits 1 and 2, verify every retained word and its metadata, acquire revision 2, hold it across the deliberate abort at 3 and injected corruption rejection at 4 and recovery commit at 5, then verify every retained word and acquire the recovered neutral frame at revision 5. The GPU mode checks snapshot ownership in one headless owner; the separate CPU work check exercises two native threads. These tests are complementary, not a demonstration of a real concurrent GPU/UI renderer. Existing transport benchmark modes and ordinary GPU transaction mode remain available.

Native work-check command:

~~~powershell
.\candidates\zeta-fractal-generators\test_zeta_gpu_publication.cmd
~~~

The launcher uses the existing AMD HIP 7 / COMGR 3 C interface and logs the work check. Success requires a zero exit and matching native log, including GPU_SNAPSHOT_PUBLICATION_WORK_CHECK_PASS. No result has been observed; no fallback or automatic retry.

## 5. Admission boundary

On-paper invariants and source publication are established for the specified ownership model. Native CPU/GPU build and tests, actual UI ownership and painting, asynchronous device-to-display handoff under the real scheduler, sustained full-resolution timing and the earlier thirteen-geometry transport admission remain pending. A real user presentation must be a separate verified integration, preserving the existing explorer workflow. No provider pin, service, cache, active catalogue or frozen runner was changed.

## 6. Prepared interactive diagnostic preview

[INTERACTIVE_PREVIEW.md](INTERACTIVE_PREVIEW.md) adds an opt-in Windows window with a dedicated HIP producer, revision-gated keyboard and pointer controls, canonical undo and immutable RGB565 GDI painting. It verifies every step rather than claiming the production frame budget. The native execution and active explorer admission remain pending.
