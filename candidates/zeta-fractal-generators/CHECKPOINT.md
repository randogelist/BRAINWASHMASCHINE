# Exact canonical history checkpoint

Revision: zeta-checkpoint-v1. Scope: a standalone C17 byte codec, bounded stream I/O and native CPU regression for the reversible brush model. The subsequent optional Windows save/restore integration is described in [CHECKPOINT_FILES.md](CHECKPOINT_FILES.md); execution remains pending. No Windows native build, execution, durable filesystem publication, device restore, or performance result has been observed.

## 1. Sufficient checkpoint state

Let the retained history be \(A_1,\ldots,A_n\), with cursor \(h\) and committed canonical field
\[
F_h=F_*\oplus\bigoplus_{j=1}^{h} A_j.
\]
By XOR involution the earliest retained backing field is uniquely determined by the current field and the applied prefix:
\[
F_*=F_h\oplus\bigoplus_{j=1}^{h}A_j .
\]
Thus the current canonical field, ordered retained history, cursor and view metadata determine all reachable retained history states and the current exact displayed word field. This remains true after ring eviction: contributions of forgotten strokes remain in the backing field, even though their individual records are no longer recoverable. The unapplied suffix must be retained for redo.

The serialized state is the committed canonical field, not the current scaled screen presentation. It includes the tick, bend numerator and protection mask. It excludes device replica debt, source-buffer ownership, pending operations, read leases, old session-local revision counters, and native GPU resources. Those are transient runtime state, not mathematical image content.

## 2. Exact binary format

All multi-byte values are explicitly little-endian. No native C struct dumps or ABI-dependent padding are written. Header length is 24 bytes:

| Offset | Bytes | Value |
|---:|---:|---|
| 0 | 8 | ASCII ZETACKP1 |
| 8 | 2 | version 1 |
| 10 | 2 | side 1080 |
| 12 | 2 | clock tick 0 through 1024 |
| 14 | 2 | bend numerator plus 256 (0 through 512) |
| 16 | 2 | 16-bit protection mask |
| 18 | 2 | retained history length \(n\), at most 32 |
| 20 | 2 | undo cursor \(h\), at most \(n\) |
| 22 | 2 | reserved, zero |

The header is followed by all 1,166,400 canonical RGB565 words in the original row-major index convention, two bytes per word. Each history entry then contains a two-byte positive record count (at most 4096), followed by exactly that many five-byte records in increasing canonical index order.

For canonical index \(k\) and nonzero XOR mask \(m\), encode the record as
\[
R=2^{16}k+m.
\]
Since \(k<1,166,400<2^{21}\), this requires at most 37 bits and fits in five bytes. The index and mask are recovered uniquely as \(\lfloor R/2^{16}\rfloor\) and \(R\bmod 2^{16}\). Three high bits remain unused. Every raw decoded index must be in range, masks must be nonzero and disjoint from the protection mask, and all indices in an entry must strictly increase. Ring storage is serialized in logical chronological order, not physical slot order.

The exact serialized length is
\[
S=24+2N+\sum_{j=1}^n(2+5|\operatorname{supp} A_j|),
\]
where \(N=1,166,400\). It ranges from 2,332,824 bytes for no history to a maximum of
\[
24+2(1,166,400)+32(2+5\cdot4096)=2,988,248\ {\rm bytes}.
\]
This is a fixed-format size bound, not a compression-performance claim or a bound on all in-memory runtime buffers.

## 3. Encoding and validation contract

[zeta_checkpoint.h](zeta_checkpoint.h) serializes only an idle single-owner brush session with no pending transaction/history operation, matching mirrored host fields, valid settings, and normalized retained history. Capacity and the complete logical record list are checked before output writes. Decode validates the entire header, exact length, ordered entries, every index/mask and all bounds before touching a new disconnected output session. Truncation, trailing bytes, bad magic/version/dimensions, nonzero reserved bits, invalid controls or history cursor, zero or oversized entries, duplicate indices and prohibited masks are rejected.

Successful decode creates two mirrored host banks, the exact control map and chronological history, with revision/issued counters reset to zero, no pending operation and zero modeled device debt. The caller must retire the previous session and create a fresh device/mailbox session with both source replicas fully uploaded and compared with the restored canonical field before enabling new transactions. No persisted token or device debt constitutes runtime evidence. Loading into a live session with outstanding readers or GPU work is forbidden by the interface contract.

The codec's stream helpers write/flush and bounded-read/validate bytes through caller-owned FILE handles. They do not publish or overwrite user files, choose paths, promise crash-atomic filesystem saves or authenticate file contents. There is intentionally no hash/checksum. Structural validation cannot detect valid-but-altered pixel or history values; protection validation constrains future retained XOR operations but does not certify the provenance of the stored field. The initial geometric baseline is not needed to reconstruct a checkpoint, and a valid checkpoint alone does not establish that its field came from a particular zeta generator. A later explicit save/load integration must add guarded file creation, complete readback, publication policy and session retirement.

## 4. Prepared native work check

[test_zeta_checkpoint.c](test_zeta_checkpoint.c) uses full-sized canonical and display fields plus independently maintained dense CPU replica arrays. Its regression exercises:
- 34 committed edits, two ring evictions, two undos and an aborted redo; the checkpoint must retain both forgotten effects and the redo suffix.
- Exact header fields and explicit little-endian words, a binary temporary-stream write/readback and byte-for-byte re-encoding after restore.
- Complete backing and viewed frame equality at restore, fresh token numbering, both host banks mirrored and device replicas explicitly reinitialized.
- Undo of all 30 applied retained strokes, leaving exactly the two evicted contributions, then redo of all 32 retained strokes, recovering the full 34-edit field.
- Maximum 2,988,248-byte capacity with a valid synthetic normalized history; exact re-encoding.
- Rejection of malformed, truncated and oversized input, invalid settings/cursor/reserved fields, zero entries, zero/protected masks, out-of-range or duplicate indices, insufficient output capacity and checkpointing during pending transactions.

Run from an updated BRAINWASHMASCHINE Windows checkout:

~~~powershell
.\candidates\zeta-fractal-generators\test_zeta_checkpoint.cmd
~~~

The launcher creates a fresh work directory, builds the standalone native C17 regression, and retains build and result logs. The test uses a temporary binary stream rather than modifying any user's saved checkpoint. A native work-check pass requires the marker CHECKPOINT_REGRESSIONS_PASS and zero exit. No execution receipt is present.

## 5. Evidence boundary

The XOR reconstruction and packed-record size bound are derived. The codec, stream helpers and native regression are source-prepared and statically inspected only. Durable save/load, actual device/mailbox restore, native compilation and execution, interactive validation and the previously required full thirteen-geometry parity/400 FPS checks remain pending. The 5-byte record and versioned binary layout are new implementation choices. No active catalogue, provider pin, service, cache, saved user state or frozen runner was changed.

## 6. Guarded native save and fresh-session restore

[CHECKPOINT_FILES.md](CHECKPOINT_FILES.md) specifies exclusive create-new file publication, flush and exact readback, no replacement of existing checkpoints, revision-bound explicit saves and full fresh-session device restoration. The Windows filesystem regression and opt-in preview integration are prepared; actual native results remain pending.
