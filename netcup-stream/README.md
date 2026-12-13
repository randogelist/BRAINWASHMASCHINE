# Netcup Stream · freeze_05

Turn a queue of local video files into one public live channel. A Windows sender encodes the files while it uploads them. A Debian server stores confirmed segments, releases them on a clock and serves a browser player over HTTPS. Viewers all use the same address.

[Set up the Windows encoder](docs/WINDOWS.md) · [Install the Debian service](docs/SERVER.md) · [Run and troubleshoot the channel](docs/OPERATIONS.md) · [Reproduce the checks](docs/VERIFICATION.md)

## Choose a starting point

| Your situation | First step |
|---|---|
| The channel is already installed | Start **Netcup Stream** on the sender. [Check the destination and queue](docs/OPERATIONS.md#running-a-programme) before going live. |
| You want to try the package without a server | Use the local checks below. They generate synthetic files and never start a broadcast. |
| You want a new channel | Follow the installation sequence below with your own hostnames and publisher key. |
| You need to restore the original deployment | Reuse the existing hostnames and securely held key. Check the service and destination first. The installer targets a fresh machine. |

## Get just this package

The parent Git branch includes the earlier fractal explorer. This directory also works on its own. With a recent Git client, a sparse checkout avoids downloading the gallery images when the remote supports partial clones.

```powershell
git clone --branch freeze_05 --depth 1 --single-branch --filter=blob:none --sparse https://github.com/randogelist/BRAINWASHMASCHINE.git stream-freeze
Set-Location stream-freeze
git sparse-checkout set netcup-stream
git rev-parse HEAD
Set-Location netcup-stream
```

If using the standalone ZIP, extract it first and open the directory containing `Build.cmd`. Compare the package with the [integrity manifest](SHA256SUMS) before using it. Do not copy a configured Windows working directory to the web server.

## Local checks

On Windows x64, install the [encoder dependencies](docs/WINDOWS.md#1-check-the-workstation). Open Windows PowerShell in this directory.

```powershell
.\setup\Configure.ps1 -Offline
.\Build.cmd
.\tests\transcode\Verify.ps1
```

The offline build uses reserved names ending in `.invalid`. Reconfigure and rebuild before connecting to a channel. Run the following separately in Linux from the same package directory, as a regular user with Python 3.11 or later.

```bash
bash setup/install-server.sh --check
python3 -I -B tests/server/verify.py
```

## Bring up a new channel

1. **Plan the endpoints.** The example uses `video.example.org` for both SSH and HTTPS. Substitute your own DNS name. A separate SSH hostname or IPv4 address is supported. The viewer path is fixed at `/live/`.
2. **Prepare the sender.** [Check the tools and make a dedicated Ed25519 key](docs/WINDOWS.md). Transfer only the public half to the administrator.
3. **Prepare the server.** [Install the service and attach the HTTPS route](docs/SERVER.md). Use a new Debian 13 host or adapt the route to an existing Caddy installation. Check the private socket before exposing the player.
4. **Build for your destination.** Run `.\setup\Configure.ps1 -WatchHost video.example.org` and `.\Build.cmd` on Windows. The configuration step fills in the two hostnames in [Broadcast.cs.in](encoder/Broadcast.cs.in). The generated source and executables stay local.
5. **Check both sides.** Verify the SSH host key independently. Run `.\StreamTool.exe status` and open `https://video.example.org/live/`. The initial channel should be idle.
6. **Test with public material.** Follow the [two-clip test](docs/VERIFICATION.md). Starting a broadcast makes the selected audio and video available to anyone with the link. End it from the sending application to clear the queue.

## What happens when you click Go live

```text
Windows                       Netcup                         Viewer
Video files                   Restricted SSH command
    |                                  |
FFmpeg, H.264 + AAC   ------>  Private queue and SQLite
2-second segments      SSH           |
    ^                           Clocked release
    |                                  |
    +---- confirmation           Caddy + HLS    ----HTTPS---> Browser
```

The server starts after receiving 12 seconds of media or the end of a shorter queue. At 720p and 30 frames per second, clips with different orientations, frame rates and audio tracks can share one player. The server marks each change of source. It continues playing confirmed segments after the sender disconnects. The channel returns to standby once the queue finishes. See the [worked example](docs/OPERATIONS.md#worked-timeline-for-two-files) for exact timing.

The package contains the C# sender, both build targets, Python playout and bridge, service unit, Caddy route, browser assets, installation helpers, tests and [third-party notices](docs/THIRD-PARTY.md). FFmpeg, OpenSSH, Caddy and operating system tools are supplied by the machines. No private key, production address configuration, queue, test recording or user video is required in the repository.
