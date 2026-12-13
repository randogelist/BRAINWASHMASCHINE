# Instantiate the playout server

[Package overview](../README.md) · [Windows sender](WINDOWS.md) · [Channel operations](OPERATIONS.md)

This guide builds one public channel on a fresh Debian 13 server. One Windows encoder publishes through SSH. Caddy serves the player and released HLS segments under `/live/`. The server does no transcoding and needs no GPU, FFmpeg or container runtime. Existing installations should use the checks and operations sections below. The installer refuses to overwrite an existing account or deployment.

## 1. Prepare the host

Replace `video.example.org` throughout with your own DNS name. Point its A record at the server. Only publish an AAAA record if the server is also reachable over IPv6. Check the SSH host key fingerprint using a trusted provider console before accepting it on the sending PC. Keep administrative access separate from the video publisher.

On a dedicated host, log in as an administrator and use a root Bash shell. Install the packages you need. If the machine already has an HTTPS proxy, identify its owner before installing a second service. Caddy's package can start a listener immediately.

```bash
apt-get update
apt-get install --no-install-recommends bash ca-certificates curl git openssh-client openssh-server passwd python3 util-linux
apt-get install --no-install-recommends caddy
python3 -V
caddy version
systemctl is-active ssh
df -h /var/lib /srv
ssh-keygen -lf /etc/ssh/ssh_host_ed25519_key.pub
```

The packaged service uses systemd and Python 3.13 on Debian 13. The normal [Caddy HTTPS configuration](https://caddyserver.com/docs/automatic-https) uses inbound TCP 80 and 443. Only the publisher and administrators need access to SSH. No public media ingest or control port is required. The installer leaves the firewall, SSH daemon and existing web configuration alone.

The private queue stops accepting data when its filesystem has 8 GiB or less free, or the pending payload would exceed 16 GiB. Allow over 24 GiB free on `/var/lib` for the full queue and its metadata. Leave space on `/srv` for the public rolling window and recently retired segments as well. If the two paths share a filesystem, budget for both.

## 2. Obtain the package and the public key

From a trusted administrative session, check out the frozen branch into a new staging directory. The following commands assume the Git remote is accessible from the server. A trusted copy of the standalone package works equally well. Run subsequent commands from the directory containing `setup`, `player` and `server`.

```bash
git clone --branch freeze_05 --single-branch --depth 1 \
  https://github.com/randogelist/BRAINWASHMASCHINE.git /root/streamcast-source
cd /root/streamcast-source/netcup-stream
git rev-parse HEAD
```

Compare the commit ID with the intended freeze before running any code as root. For a local archive, verify its published digest. Use LF line endings on the host.

On the sending PC, use a dedicated Ed25519 publisher key. The default name below corresponds to the Windows encoder. Generate it only if the intended key does not exist. Keep the private half on the PC. If using a passphrase, load the key into the Windows SSH agent for unattended publishing. The encoder uses SSH batch mode.

```powershell
$key = Join-Path $HOME '.ssh\id_ed25519_netcup_stream'
[void][System.IO.Directory]::CreateDirectory((Split-Path -Parent $key))
if (!(Test-Path -LiteralPath $key) -and !(Test-Path -LiteralPath "$key.pub")) {
    ssh-keygen -t ed25519 -f $key -C stream-publisher
}
ssh-keygen -lf "$key.pub"
scp "$key.pub" admin@video.example.org:publisher.pub
```

Substitute your actual administrator login for `admin`. Transfer only the `.pub` file. In the server root shell, supply the location of that transferred public key. Compare the fingerprint with the one displayed on the PC. The package check validates the single public key, reads the packaged assets and checks Python syntax without creating the service.

```bash
pub=/home/admin/publisher.pub
bash setup/install-server.sh --check "$pub"
```

The installer accepts one plain OpenSSH Ed25519 public key. It discards the comment, rejects additional keys and options, and generates its own restricted entry. The [OpenSSH authorized keys manual](https://man.openbsd.org/sshd.8#AUTHORIZED_KEYS_FILE_FORMAT) explains the forced command and forwarding restrictions.

## 3. Install and test the private side

```bash
bash setup/install-server.sh --install "$pub"
systemctl is-enabled streamcast.service
systemctl is-active streamcast.service
passwd -S streamcast
stat -c '%U %G %a %n' /opt/streamcast/.ssh/authorized_keys /run/streamcast/control
cat /srv/streamcast/media/status.json
```

The installer creates the system user and group, locks the password, installs the files, enables startup at boot and runs a local `STATUS` round trip before placing the authorized key. The initial result should be `OK 0.000 idle 0 0`. The user needs a valid `/bin/sh` login shell so OpenSSH can start the forced bridge. The publisher key runs only the bridge, which accepts the original command `publish`. Protect this key because it can both publish and clear the queue.

| Path | Contents and authority |
|---|---|
| `/opt/streamcast` | Root-owned application files, Caddy snippet and SSH home. The service cannot replace the bridge or add keys. |
| `/etc/systemd/system/streamcast.service` | Root-owned unit. The service runs as `streamcast`. |
| `/var/lib/streamcast` | Private SQLite state and unplayed segments. Mode 0700. |
| `/run/streamcast/control` | Private local socket. Mode 0600. Recreated on startup. |
| `/srv/streamcast/player` | Static player, bundled hls.js and license. Root-owned. |
| `/srv/streamcast/media` | Public status, rolling playlist and released segments. Writable by the service. |

Check the SSH round trip from Windows after verifying the host key. The host here must be the same SSH endpoint the encoder will use.

```powershell
'STATUS' | ssh -T -o BatchMode=yes -o StrictHostKeyChecking=yes -o IdentitiesOnly=yes -i $key streamcast@video.example.org publish
```

On an idle channel the reply should match the local check. If login fails, inspect the host's [OpenSSH policy](https://man.openbsd.org/sshd_config.5) for user restrictions, use of authorized keys and additional authentication sources. The setup assumes only the restricted key can authenticate as this account. Keep the account password locked. An application key gives no administrative access.

## 4. Attach the player to HTTPS

Inspect the running unit to find its active Caddyfile. The example uses the standard Debian Caddy unit. On a shared server, note the status codes of existing routes and make sure `/live` and `/live/*` are available. Record the backup path printed by the next step.

```bash
unit=caddy.service
cfg=/etc/caddy/Caddyfile
systemctl cat "$unit"
backup=$(mktemp /root/Caddyfile.before-streamcast.XXXXXXXX)
cp -p -- "$cfg" "$backup"
printf 'Backup %s\n' "$backup"
```

For a new hostname, add this block to the Caddyfile using your actual hostname. For an existing hostname, add just the [import](https://caddyserver.com/docs/caddyfile/directives/import) line inside that site's block beside the other route handlers. Review catch-all handlers, rewrites and site-wide authentication so the player remains public without changing access to any other route.

```caddyfile
video.example.org {
    import /opt/streamcast/live.caddy
}
```

The [route snippet](../server/live.caddy) strips the prefix, maps the status, playlist and segment requests to the media directory, and serves the remaining requests from the player directory. Keep the specific media root before the default root. Only static files are served. The player can be viewed and recorded by anyone who knows the address.

Validate and reload using the active service's normal configuration mechanism. For the standard Caddy unit with its normal admin endpoint, run the following command.

```bash
caddy validate --config "$cfg" --adapter caddyfile && systemctl reload "$unit"
```

If an existing service disables the admin endpoint, check its version and startup flags. With Caddy 2.11.4 started via `caddy run --config`, without `--resume` or later API changes, [Caddy's documented SIGUSR1 reload](https://caddyserver.com/docs/command-line#signals) is an alternative. Use it only when these conditions are met and the unit's main process is Caddy.

```bash
caddy validate --config "$cfg" --adapter caddyfile &&
  systemctl kill --kill-whom=main --signal=USR1 "$unit"
```

## 5. Verify the public side

Check from a separate network where possible. A fresh host may take a moment to obtain its certificate. Check the Caddy journal if HTTPS fails. Preserve certificate verification.

```bash
base=https://video.example.org/live
curl -fsS "$base/status.json"
for page in / /player.css /player.js /hls.min.js /status.json /live.m3u8 /queue.db; do
    curl -sS -o /dev/null -w "%{http_code} %{content_type} $page\n" "$base$page"
done
journalctl -u "$unit" -u streamcast.service --since '10 minutes ago' --no-pager
```

Expect HTTP 200 for the player, both scripts, stylesheet and status. Status should report `idle` before the first broadcast. A 404 for the playlist while idle is expected. The database path must always return 404. Confirm any existing site checks still have their original responses.

Open the public page in a browser. Queue two non-sensitive clips on the Windows sender and click **Go live** when ready to publish them. Verify that playback begins, the second clip follows the first and the page returns to standby when the queue drains. While live, `curl -fsS "$base/live.m3u8"` should show increasing sequence numbers as the window advances. Use **End broadcast** to clear the queue immediately. Existing viewer downloads cannot be recalled.

## 6. Operate, rotate or roll back

**Visibility.** Check the public status file for the player state. Use the private encoder status command for pending time and bytes. For a stalled channel inspect `journalctl -u streamcast.service -n 60 --no-pager` and free space. A restart recreates the public window and can interrupt viewers. Unplayed segments stored in the queue can resume after startup.

**Key rotation.** Finish the current transmission. Generate a new dedicated key on the sender and transfer its public half as above. From the package directory, compare its fingerprint, then replace the one authorized key atomically. Use a protected administrator session until the new credential has passed the Windows status check. Existing authenticated connections can outlive key replacement.

```bash
newpub=/home/admin/next-publisher.pub
bash setup/install-server.sh --check "$newpub"
(
    set -eu
    dir=/opt/streamcast/.ssh
    tmp=$(mktemp "$dir/.next.XXXXXXXX")
    bash setup/install-server.sh --key-line "$newpub" > "$tmp"
    chown root:root "$tmp"
    chmod 0644 "$tmp"
    mv -T -- "$tmp" "$dir/authorized_keys"
)
```

The stock sender reads a fixed filename. Keep the old pair in protected storage and place the replacement pair at the paths in the [Windows key guide](WINDOWS.md#3-prepare-the-publisher-key) before testing. In a suspected compromise, revoke the old key and terminate its active publisher sessions as well.

**Undo a route change.** Remove only the new import and any dedicated hostname block added for it. If the original file has no intervening changes, restoring the saved copy with `cp -p -- "$backup" "$cfg"` is equivalent. Validate and reload using the same method as above. Recheck all unrelated routes.

**Take the channel out of service.** After removing the public route, disable the service with `systemctl disable --now streamcast.service`. To revoke new publisher access, move the authorized key file to a private, unused root-only backup location. Leave the private state in place for recovery. For a partial installation inspect the service journal, account and path table before proceeding. The fresh installer deliberately refuses a second installation over existing files. It does not erase pending media, manage unrelated sites or uninstall shared packages.
