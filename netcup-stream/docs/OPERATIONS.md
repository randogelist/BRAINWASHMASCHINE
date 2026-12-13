# Operating the buffered video channel

[Package overview](../README.md) · [Server installation](SERVER.md) · [Publisher code](../encoder/Broadcast.cs.in) · [Playout code](../server/playout.py)

The channel has one publisher at a time. Viewers share a live timeline. A person who opens the page halfway through a long programme joins near the current point. There is no permanent replay library.

## Running a programme

1. **Prepare the queue.** Open `NetcupEncoder.exe`, add local files and check their order. Move a selected file with the buttons or Alt + Up / Down. The order becomes fixed when you start the batch.
2. **Check the destination.** Open the public player and confirm the address. Anyone who can reach this URL can view and record the programme. Reusing the address lets earlier viewers watch future broadcasts.
3. **Go live.** The app starts encoding the first clip. Once the server holds 12 seconds of video, it starts releasing segments. A completed shorter programme can start with less.
4. **Watch the buffer.** A stable or rising private queue during transmission means the server is keeping up with playout. A shrinking queue during transmission means the safety margin is falling. After delivery, a falling queue is normal.
5. **Continue or finish.** After the app reports delivery, it clears the local list. You can close it while the server plays the remainder. For continuous programming, start a new batch early enough to deliver its first segment before the previous queue drains. If an end marker has already appeared, new material waits for the next session.
6. **Stop immediately if needed.** Confirm **End broadcast** to cancel the local transfer and discard the server queue for the entire channel. Closing the window during an active transfer offers this same action. Viewers may still have downloaded data. **Clear** only edits a local list when the app is available for editing.

### Console equivalents

Run these commands from the directory containing the built executables. The second command starts a **public** broadcast. Substitute two files you intend to share.

```powershell
.\StreamTool.exe status
.\StreamTool.exe send "D:\Videos\Opening.mp4" "D:\Videos\Second clip.mkv"
```

The console reports transfer progress for each file. The GUI's overall bar weights files equally, so a two-minute clip and a two-hour clip each account for half a two-file batch. **Last buffer reading** is a snapshot. Use `.\StreamTool.exe status` for an up-to-date reading.

Ctrl+C cancels the console transfer. Segments already accepted may still air. To remove pending material and take the channel off air, run `.\StreamTool.exe stop`. The console command acts immediately without a confirmation prompt.

## From file to viewer

```text
Windows PC                          Server                           Browser
local video files
  -> ffprobe and FFmpeg
  -> closed MPEG-TS segments
  -> one SSH connection   ------->  restricted bridge
                                     -> private Unix socket
                                     -> SQLite and queued segments
      segment confirmation <------   -> paced release
                                     -> HLS files served by Caddy  -> public player
```

| Stage | What happens | Where to inspect |
|---|---|---|
| Selection | The Windows app snapshots the file order and checks that every path exists. Each file is probed when its turn arrives. | [QueueWindow.cs](../encoder/QueueWindow.cs), [Program.cs](../encoder/Program.cs) |
| Encoding | Each file gets a fresh FFmpeg process. It writes closed segments under a unique temporary directory and sends a rolling index through standard output. The sender reads each segment into memory, deletes its temporary file and waits for confirmation. A slow upload eventually stalls the output pipe, slowing FFmpeg. | [Transcode.cs](../encoder/Transcode.cs) |
| Upload | The client sends a sequence number, duration, boundary flag, length, digest and video bytes. It omits local source paths, titles and the original container. | [Broadcast.cs](../encoder/Broadcast.cs.in) |
| Ingest | A forced SSH command accepts `publish` and relays standard input and output to `/run/streamcast/control`. The service validates the header and payload, flushes a private file to disk, renames it and commits the queue row and next sequence in SQLite before acknowledging. | [bridge.py](../server/bridge.py), [playout.py](../server/playout.py) |
| Playout | A scheduler copies the oldest queued segment to the media directory using a temporary file and rename. It removes the private queue entry and publishes the updated HLS index atomically. | [playout.py](../server/playout.py) |
| Viewing | Caddy serves the player, status, playlist and released segments. A browser polls status, starts muted on a live session and offers **Unmute**, fullscreen and a way to jump forward when far behind. | [live.caddy](../server/live.caddy), [player.js](../player/player.js) |

### Media contract

The app uses the first non-cover video and the first audio track. It drops subtitles, data tracks, chapters and source metadata. A missing audio track gets silence. Short audio is padded and long audio is cut to video length. Anything visible or audible in the selected tracks remains public.

| Setting | Value |
|---|---|
| Canvas | 1280 × 720, square pixels, aspect-preserving scaling and black padding |
| Video | H.264 High level 3.1, yuv420p, 30 fps, libx264 veryfast, CRF 20 |
| Rate control | 3,800 kbit/s maximum video rate setting and a 7,600 kbit encoder buffer |
| Audio | 48 kHz stereo AAC at 128 kbit/s |
| Segmentation | Closed 60-frame groups, nominal two-second MPEG-TS segments starting at keyframes |
| File change | The first segment of each input carries a boundary flag. The server emits `#EXT-X-DISCONTINUITY` between inputs so the decoder can handle restarted timestamps. |
| Playlist | HLS version 3, declared target duration 3 seconds, up to 12 entries |

All clips use the same display format. The final segment of a clip can be shorter than two seconds. There is no inserted break or crossfade between queued clips. Actual playback can pause if video arrives too late or the viewer loses connectivity.

### Worked timeline for two files

Suppose A is a 20-second landscape MP4 with sound and B is an 18-second silent portrait MKV. At the configured frame rate they contain 600 and 540 output frames. Assume the publisher stays ahead of playout and finishes sending before the last segment is due.

The table uses **server time measured from the first playlist**, with a fresh channel for this example. The sender's sequence starts at zero for each batch. The HLS media sequence comes from the database and can start at a different number.

| Time | Server action | Consequence |
|---|---|---|
| Before zero | A0 through A5 arrive | Six segments supply 12 seconds. The private queue can already be larger if upload is fast. |
| 0 s | Publish A0, A1 and A2 together | The viewer has an initial six-second window. At the threshold exactly six more seconds remain private. |
| 2–14 s | Release A3 through A9 at two-second intervals | The client can finish sending both files and disconnect while this is happening. |
| 16 s | Release B0, sender sequence 10 | The playlist signals the file change. B starts at programme time 20 s for a viewer playing from A0. |
| 18–32 s | Release B1 through B8 | The full programme contains 19 segments. Older entries leave the rolling window. |
| About 34 s | The next release would be due | The private queue is empty. The scheduler briefly allows more material to arrive. |
| About 37 s | Publish `#EXT-X-ENDLIST` | The final playlist remains available to let viewers finish. |
| About 53 s | Remove the playlist and released segments | The public page waits for a new session. |

Network transfer, browser polling and decoding add their own delay. The 12-second threshold describes media accumulated on the server. It does not set a fixed wall-clock startup time or guarantee a particular viewer delay.

## Reading channel state

The server keeps three different quantities. Confusing them makes normal playback look like a fault.

- **Private queue** measures future media held on disk. SSH reports its duration and bytes. A segment leaves these totals as soon as the server releases it.
- **Published window** lists up to 12 released segments, normally about 24 seconds. During a long stream, files stay available for about 35 seconds after leaving the playlist. Channel cleanup can remove them sooner.
- **Viewer buffer** depends on the client and connection. The bundled hls.js settings use a live sync count of 3, a maximum latency count of 10 and 30-second forward and back buffer settings. Browsers using native HLS manage their own timing.

The player polls `https://video.example.org/live/status.json` approximately every three seconds. The session value changes when a new programme starts. The public `buffered` value reports startup progress only, capped at 12 seconds. It reads zero during normal live playback, even when hours of material remain queued.

| State | Meaning | Next transition |
|---|---|---|
| `idle` | No active playlist. The player shows a waiting screen. | Pending video creates a new session. |
| `buffering` | Segments are arriving privately. | Start once 12 seconds accumulate or the sender finishes a shorter batch. An interrupted short batch can also air after the writer disconnects and more than 15 seconds pass since the last input. |
| `live` | The server initially releases up to three segments, then paces new entries by their durations using a monotonic timer. | After the queue empties, a completed batch can end three seconds after the next release was due. A stalled stream ends at most about 15 seconds past that deadline. |
| `ending` | The playlist carries an end marker. | After 16 seconds the server clears the published files. Any newly queued material starts in a fresh session. |

### Checks that leave the channel unchanged

On the sender, `.\StreamTool.exe status` checks the private connection. On a viewer machine, substitute your public domain in the following commands. The playlist normally returns HTTP 404 in `idle` and `buffering`.

```sh
curl -fsS https://video.example.org/live/status.json
curl -fsS https://video.example.org/live/live.m3u8
curl -sSI https://video.example.org/live/live.m3u8
```

While live, inspect the playlist twice a few seconds apart. New segment names should appear as media is released. Once the playlist fills, the media sequence advances as entries fall out. The manifest should have the content type `application/vnd.apple.mpegurl` and each segment `video/mp2t`. The public page, status and media use the same origin.

On the server, use an administrator account for these read-only checks.

```sh
systemctl is-active streamcast.service
systemctl is-enabled streamcast.service
journalctl -u streamcast.service -n 40 --no-pager
df -h /var/lib/streamcast /srv/streamcast/media
du -sh /var/lib/streamcast /srv/streamcast/media
```

## Publisher protocol

The SSH client requests `publish` without a terminal. The forced command relays bytes between the connection and the private Unix socket. The stock client uses one outstanding request at a time. Never log the payload or add a shell banner to this byte stream.

Send ASCII headers with single spaces and a terminating LF. The server requires a header shorter than 180 bytes including its newline. Read one line of response per request. A `DATA` header is immediately followed by exactly `size` raw bytes, with no trailing separator.

```text
STATUS
BEGIN <batch>
DATA <n> <micros> <cut> <size> <sha256>
FINISH
STOP
```

| Field or command | Contract |
|---|---|
| `STATUS` | Return a snapshot without reserving the channel. A separate status connection can run while a publisher is connected. |
| `BEGIN` | Reserve the sole writer on a fresh connection. Supply a batch ID of 32 lowercase hexadecimal characters. Reusing the same unfinished ID after disconnection retrieves its next sequence. Beginning a different batch closes earlier batch records. |
| `n` | Zero-based decimal integer, incrementing by one per accepted segment across all files in this batch. |
| `micros` | Segment duration in whole microseconds from 1 through 3,000,000. The client rounds the FFmpeg playlist duration multiplied by one million. |
| `cut` | Decimal 1 on each source's first segment and 0 otherwise. The first segment of a new window at session start needs no discontinuity tag. |
| `size` | Positive byte count at most 4,194,304 and divisible by 188. The first byte must equal hexadecimal `47`. |
| `sha256` | Exactly 64 lowercase hexadecimal characters for SHA-256 of the raw segment. The server checks length, the first sync byte and digest. It does not decode the video to validate the codec or duration. |
| `FINISH` | Mark this batch complete and release the writer. Previously accepted segments continue to air. |
| `STOP` | Invalidate the current writer, close all batch records, purge pending and published media, and return to idle. Any authorized publisher connection can issue this channel-wide command. |

A successful response has five space-separated fields.

```text
OK <pending_seconds> <state> <next> <pending_bytes>
OK 30.000 live 19 9374256
```

The illustrative second line confirms 19 accepted segments on this connection, 30 seconds pending and 9,374,256 bytes still private. `next` is connection-specific. A fresh `STATUS` connection reports zero in this field. The other fields describe the whole channel. The scheduler runs separately, so a response can briefly show `idle` with queued bytes.

A rejected command normally returns `ERR <reason>` and closes the connection. Timeouts or incomplete payloads can close it without a line. The bundled client uses a 60-second request timer. The server allows 135 seconds for a command line and 100 seconds for the payload. The bridge has a separate 180-second inactivity timeout.

### Lost replies and restarts

Suppose segment 7 was sent and the connection broke before the reply. The sender reconnects with the same batch ID. If `next` is 7, it resends the segment. If `next` is 8, the server already accepted it, so the sender advances. Any other next sequence is an error. On transport I/O failures during a segment transfer, the client can retry three times with delays of 1, 2 and 4 seconds. It does not apply this retry loop to the initial handshake, explicit server rejections or the final `FINISH`.

A new invocation generates a new ID. Relaunching the encoder and sending the same queue again can repeat already accepted material. Batch records older than three days are pruned on a subsequent `BEGIN`. These records support short reconnects. The app does not save a resumable local playlist.

The private queue uses SQLite with a write-ahead log. At service startup, the daemon clears the old public window, removes incomplete and unreferenced private segments, and recomputes pending totals from the database. Already released material is gone. A restart can interrupt viewing and skip content that had been released but had not yet reached every viewer. Schedule maintenance while idle and keep the original videos separately.

## Sizing and troubleshooting

Use **measured segment bytes** for planning. Divide total bytes by programme seconds and multiply by eight to estimate the bitrate in bits per second. Variable compression, the transport container and network overhead affect the result. The progress display measures one upload and its confirmation. It excludes time spent encoding. Watch the queue trend as well as that rate.

For a worked estimate, assume 4 Mbit/s of segment data. Each two-second segment averages 1 MB. Delivering an hour to one viewer transfers about 1.8 GB. Twenty simultaneous viewers need roughly 80 Mbit/s of server egress and 36 GB per hour before overhead. The source PC sends one copy regardless of viewer count. Caddy serves every viewer directly. There is one quality level and no audience capacity guarantee.

| Resource | Current behaviour |
|---|---|
| Private queue | Above 14 GiB the sender waits and polls every four seconds. At the example bitrate, 14 GiB holds roughly 8.35 hours of future video. |
| Storage limit | The server rejects a segment that would take pending bytes above 16 GiB. It also requires more than 8 GiB free on the private queue filesystem before each write. Check the media filesystem separately if it is mounted elsewhere. |
| CPU and network | The PC must encode and transfer enough media per second on average. If it delivers only 0.8 seconds per second, a 30-second private reserve lasts about 150 seconds before running dry. |
| Server service | The supplied unit limits service memory to 180 MiB and tasks to 12. It restarts after failure with a two-second delay. Caddy and SSH run separately. |

Before increasing the audience, measure sustained outgoing bandwidth, playback stalls and traffic consumption with a small group. For a larger audience, evaluate a distribution layer that preserves the live playlist and status updates. This release sets `Cache-Control: no-store` throughout the live route. Any caching policy must account for delayed viewers and the effect of **End broadcast** on copies outside the origin.

### First checks by symptom

| Symptom | Likely explanation and action |
|---|---|
| The player is waiting while the app says delivered | Check the private status. A short batch can still be entering playout. A new batch queued during `ending` must wait for cleanup. If the private service is live but the page is idle, check that the configured SSH host and public URL serve the same channel. |
| The app cannot connect | Run the private status command first. Check the installed SSH client, publisher key and trusted host entry. On the server check the service and socket. The restricted connection accepts only `publish`. |
| `channel busy` or `batch already closed` | Look for another sender or a connection still closing. Do not use `stop` merely to release a lock, as it also clears the programme. Review what is still pending before starting again. |
| `segment integrity failed` or `unexpected segment` | The submitted bytes, duration or sequence failed validation. For a custom client, check the exact byte count, hash and LF framing. Compare the next sequence from the resumed `BEGIN` reply. |
| `queue capacity reached` | Check pending bytes and free space. Let playout drain. If the application reported failure, check which clips aired before retrying. |
| A later clip fails | Existence checks run up front, but probing is per file. Check that the input is on a local drive, has a decodable video stream and uses an allowed container. Earlier clips may still be playing. |
| The picture stalls at a join | Inspect the playlist near the join for a discontinuity marker. Check the first segment of the new clip for a starting keyframe and the same output format. Also check the private reserve. A late segment can produce a stall even with a correct marker. |
| The viewer falls behind | Use **Jump to live** when available. Pausing beyond the rolling window can leave the requested segment unavailable. Reload the player to rejoin the current session. |
| No audio | The page starts muted. Click **Unmute**, then check the first source audio track. An input without audio deliberately produces silence. |
| A stop request fails | Check both the private status and the public playlist. A disconnected sender alone does not clear pending video. Retry the stop only if the channel should be taken off air. |
