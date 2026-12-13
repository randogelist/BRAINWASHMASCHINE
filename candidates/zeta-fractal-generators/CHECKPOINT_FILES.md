# Guarded checkpoint publication and fresh-session restore

Revision: zeta-checkpoint-files-v1. Scope: a native Windows save/load integration for the optional verified packed-brush preview and an independent Windows filesystem regression. Source is prepared; native execution is pending.

## 1. Save without replacement

The current checkpoint codec specifies the exact committed canonical word field, view controls, protection mask, retained chronological history and cursor. Only the single producer may save, and only while no brush/history transaction is pending. The UI command is revision-gated against the latest ready and painted frame. Saving does not issue a new transaction token, change the view, mutate the canonical field or change the undo/redo cursor.

For each explicit save, the worker verifies the full current device source against the committed canonical host field, encodes the idle state, and chooses a fresh checkpoint name in this preview's fresh output directory:
 
~~~text
checkpoint-r<committed-revision>-s<successful-save-serial>.zck
~~~

[checkpoint_files.h](checkpoint_files.h) implements this publication sequence:
1. Validate the complete encoded bytes and require the destination filename to be absent.
2. Open the corresponding .zck.partial candidate with CREATE_NEW, exclusive sharing and read/write access. If that path exists, stop; do not overwrite or remove it.
3. Write exactly the bounded checkpoint length, flush with FlushFileBuffers, seek to the beginning, read every byte and check the exact end of file and full structural validation.
4. Compare the candidate byte-for-byte to the original encoded buffer and close it.
5. Rename the candidate to its final name with MoveFileExA and MOVEFILE_WRITE_THROUGH, without REPLACE_EXISTING or COPY_ALLOWED. The two paths are in the same directory.
6. Reopen the final file read-only, validate, and compare the complete contents again.

A successful save receipt is emitted only after all steps complete. The code never deletes an existing file or requests replacement. A collision, partial write, readback mismatch or failed rename/readback stops the worker and retains the available artifacts for diagnosis. If the rename succeeded but the final readback failed, a final-named file may exist without a successful save receipt; it is not automatically removed or certified. No automatic retry.

This is an application-level guarded publication with Windows flush and same-directory rename requests. It assumes an ordinary trusted local directory, not hostile concurrent path mutation. It is not a proof of crash-atomic storage, power-loss durability across arbitrary filesystem/device configurations, or authentication. There is no hash/checksum. Structurally valid alterations outside the save/readback interval are not necessarily detectable. The Win32 narrow path interface has its normal platform path-length and encoding limitations.

## 2. Restore into a new session

The existing preview launcher accepts either a baseline candidate ID or an explicit existing file with the .zck extension. The restore route creates a new output directory and does not regenerate the original fractal or overwrite the input checkpoint. It starts a fresh process with no old device work, leases, transaction counters or replica debt.

Before the initial image becomes ready:
- Open the requested checkpoint read-only, bound its size, read the exact contents, and validate the entire binary representation.
- Require the preview's existing fixed protection mask 0xf800. The standalone codec accepts arbitrary valid protection masks, but this specific preview does not silently change its red-protection/blue-brush policy.
- Decode two mirrored host banks, restore tick/bend, retained history and cursor, reset session-local transaction counters to zero, and encode the resulting state again for exact byte equality.
- Create two new GPU source replicas, fully upload and compare each against the restored canonical field.
- Check every coordinate index and every rendered RGB565 word at the restored setting against the original CPU reference; then initialize the immutable publication mailbox at the new session's revision zero.
- Expose ready status only after this verification, including the recovered undo/redo counts.

The original checkpoint is never opened for writing. The UI starts paused. Brush radius is an ephemeral UI preference and returns to the existing default four; the exact checkpointed mathematical state and undo/redo history are retained. The renderer still uses the full diagnostic verified-step path.

## 3. User operation

From the repository root in an updated Windows checkout:

~~~powershell
.\candidates\zeta-fractal-generators\preview_zeta_brush.cmd 01
~~~

Press S while a complete verified frame is ready (not during a drag or another request) to save. The UI displays the count of successful saves, and the session log records the exact path, byte count, revision and undo/redo counts. The fresh output directory is printed by the launcher. Saving pauses automatic play; it does not advance the image revision or alter the history.

To restore, close the previous preview and invoke the same launcher with the full path of a saved .zck file in place of the candidate ID (quote paths containing spaces). The restore run receives its own new output directory and may save new checkpoints there. The launcher does not accept .partial files as restore inputs. It does not choose a checkpoint automatically.

Successful save and restore diagnostics are BRUSH_CHECKPOINT_SAVED and BRUSH_CHECKPOINT_GPU_RESTORE_VERIFIED respectively, with BRUSH_CHECKPOINT_DECODE_ROUNDTRIP_PASS for the exact decoded re-encoding check. These are expected markers from a future successful native run, not observed results. Ordinary single-pixel preview remains available unchanged.

## 4. Prepared filesystem regression

[test_zeta_checkpoint_files.c](test_zeta_checkpoint_files.c) is a native Windows test running in a new private work directory. It verifies:
- Create-new save, absence of the renamed partial, exact full-file comparison and checkpoint decode.
- Rejection of an existing destination while preserving every original byte.
- Rejection of a pre-existing partial candidate without changing or renaming it.
- Rejection of malformed input before any candidate is created, and read-only rejection of malformed, truncated and missing files.

The test launcher is test_zeta_checkpoint_files.cmd in this candidate directory. It builds the isolated C17 test, executes it only in its fresh directory, and preserves test files and diagnostics. Native success requires CHECKPOINT_FILES_REGRESSIONS_PASS and zero exit. This test does not execute GPU restoration or validate power-loss behavior.

## 5. Evidence boundary

The byte codec, guarded file publication, native regression, revision-bound UI save, and fresh verified GPU restore path have been prepared as source only. No local or remote Windows native build/test, actual checkpoint creation on the user's host, GPU restore, interactive behavior, frame-time result or production admission has been observed. The earlier codec, brush and thirteen-geometry native tests and the 2.50 ms admission requirement remain pending. No user checkpoint, service, cache, provider pin, active catalogue or frozen runner was modified by source publication.
