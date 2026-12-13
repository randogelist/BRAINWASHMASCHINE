# Set up the Windows encoder

[Overview](../README.md) · [Server setup](SERVER.md) · [Testing](VERIFICATION.md) · [Operations](OPERATIONS.md)

The workstation runs FFmpeg and sends one copy of each encoded segment over SSH. The server serves the audience. No screen capture, OBS, GPU, Visual Studio project or browser extension is needed. The graphical app and the console tool share the same sender and encoder.

## 1. Check the workstation

Use an x64 Windows machine. Open **Windows PowerShell** in the extracted `netcup-stream` directory. Run the scripts as your usual Windows user so the sender sees your profile, SSH keys and known hosts.

| Component | Purpose and location |
|---|---|
| .NET Framework 4.8 and Windows Forms | Builds and runs the two x64 applications using the Framework compiler in `%SystemRoot%\Microsoft.NET\Framework64\v4.0.30319`. |
| [Windows OpenSSH Client](https://learn.microsoft.com/en-us/windows-server/administration/openssh/openssh_install_firstuse) | The sender calls `%SystemRoot%\System32\OpenSSH\ssh.exe` directly. Only the client is needed on the workstation. |
| [FFmpeg and ffprobe](https://ffmpeg.org/download.html#build-windows) | Use a full Windows build with libx264, AAC, lavfi and HLS support. Both executables must be in the same directory on PATH. The tested version was 9.0.2. |
| Writable temporary directory | Short-lived MPEG-TS files are written below the current user's TEMP folder. Leave room for several segments. |

```powershell
$compiler = Join-Path $env:SystemRoot 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$ssh = Join-Path $env:SystemRoot 'System32\OpenSSH\ssh.exe'
Test-Path -LiteralPath $compiler
Test-Path -LiteralPath $ssh
Get-Command ffmpeg.exe,ffprobe.exe,ssh-keygen.exe,scp.exe | Select-Object Name,Source
ffmpeg -version | Select-Object -First 1
ffmpeg -hide_banner -encoders 2>&1 | Select-String 'libx264| aac '
ffmpeg -hide_banner -muxers 2>&1 | Select-String ' hls '
```

Both path checks should print `True`. The two FFmpeg tools should resolve to the same folder. After a PATH change, reopen PowerShell and the encoder. If scripts from a downloaded ZIP are blocked, verify the release and consider checking it out through Git. Use your normal script policy.

## 2. Choose two endpoints

| Input | Example | Used for |
|---|---|---|
| `WatchHost` | `video.example.org` | **Open player** and **Copy link** use `https://video.example.org/live/`. |
| `PublishHost` | `upload.example.org` | SSH connects as `streamcast` on port 22. If you omit this value, SSH uses `WatchHost`. |

Use just the DNS name or IPv4 address. Leave out the scheme, port, user, path and any additional options. The public name must have a valid HTTPS certificate. If the public name points at a web proxy that does not carry SSH traffic, use the origin's SSH name for `PublishHost`. The example addresses below are placeholders.

```powershell
$watchHost = 'video.example.org'
$publishHost = 'upload.example.org'
```

If both services share one address, set `$publishHost = $watchHost`. Keep these values in the same PowerShell session for the remaining commands.

## 3. Prepare the publisher key

[Windows SSH key management](https://learn.microsoft.com/en-us/windows-server/administration/openssh/openssh_keymanagement) describes how to protect private keys and use the agent. The frozen sender looks for exactly `%USERPROFILE%\.ssh\id_ed25519_netcup_stream`. The public half has the same name with a `.pub` suffix.

```powershell
$keyDir = Join-Path $HOME '.ssh'
[void][System.IO.Directory]::CreateDirectory($keyDir)
$key = Join-Path $keyDir 'id_ed25519_netcup_stream'
if (!(Test-Path -LiteralPath $key) -and !(Test-Path -LiteralPath "$key.pub")) {
    ssh-keygen -t ed25519 -C stream-publisher -f $key
}
ssh-keygen -lf "$key.pub"
```

If only one half already exists, locate the matching key before continuing. For a passphrase-protected key use `ssh-add $key` with the Windows SSH agent running, then check `ssh-add -l`. Batch mode cannot display an interactive passphrase prompt. Verify the destination host's key through a trusted administrative channel before accepting it for the first time.

Send the **public file only** to the server administrator. If you are also the administrator, use your normal administrative login to transfer it to your home directory.

```powershell
scp "$key.pub" "admin@${publishHost}:publisher.pub"
```

Keep the private file outside the checkout. The holder of the private key can send video and stop the public channel. Complete the [Debian installation](SERVER.md) with the public file before attempting the publisher login.

## 4. Build the two programs

```powershell
.\setup\Configure.ps1 -WatchHost $watchHost -PublishHost $publishHost
.\Build.cmd
if ($LASTEXITCODE -ne 0) { throw 'Encoder build failed' }
Get-Item .\NetcupEncoder.exe,.\StreamTool.exe
```

The configuration script replaces two literal markers in `encoder\Broadcast.cs.in` and writes the local `encoder\Broadcast.cs`. It never opens the key. Run it before the first build. After a hostname change, close any running copy, configure again and rebuild both tools. These executables contain the chosen addresses. The repository excludes both executables and the generated source.

The optional `-Offline` mode builds for reserved `.invalid` names. It is useful for developing the UI and testing the transcoder before choosing a destination. Run the real configuration again before using **Go live**.

## 5. Verify the SSH identity and player

Compare the server host key fingerprint with the administrator's copy from a trusted console. This is different from the publisher fingerprint in step 3. For a new host the following interactive command can ask whether to trust the fingerprint. Accept it only after checking the match. The input is a read-only status request.

```powershell
'STATUS' | ssh -T -o IdentitiesOnly=yes -i $key "streamcast@$publishHost" publish
.\StreamTool.exe status
curl.exe -fsS "https://$watchHost/live/status.json"
```

A ready, empty server replies `OK 0.000 idle 0 0` to both private checks. The public JSON should have `state` set to `idle`. A missing playlist at this point is expected. If the server is already live, leave it running and check with the operator before sending anything. The client enforces strict host-key checking. Investigate any changed key with the administrator before updating known hosts.

## 6. Start the interface

Run `.\NetcupEncoder.exe`. Opening it does not transmit files. Select **Add files** or drop files from a local drive. Queue order determines playback order. **Open player** opens the destination, and **Copy link** copies its address. Use **Go live** only with material intended for public playback.

For a Desktop shortcut, right-click the compiled application in File Explorer and choose **Send to → Desktop (create shortcut)**. Keep the executable in a stable folder. For a predictable first run, follow [the acceptance test](VERIFICATION.md) before using personal footage.

## Common Windows issues

| Symptom | Check |
|---|---|
| Compiler cannot find `Broadcast` | Run the configuration script in the package directory, then rebuild. |
| The app cannot find FFmpeg | Confirm the two tools are in one absolute drive directory on PATH. Close and reopen the app. |
| Permission denied during SSH | Check the exact host, account name, key path, fingerprint, agent and server-side restricted entry. |
| A video is rejected | Copy it to a local drive. Playlists, URLs, network paths and some containers are excluded. Check the first non-cover video and audio tracks with `ffprobe -hide_banner "file.mp4"`. |
| Progress stops while the server is playing | Check `.\StreamTool.exe status`. A full private queue deliberately slows the sender. [Operations](OPERATIONS.md) explains the thresholds. |
