#!/usr/bin/env bash
# Install only on a fresh Debian 13 host. The web server is configured separately.
set -euo pipefail
umask 077
export LC_ALL=C

die() { printf 'Error: %s\n' "$*" >&2; exit 1; }
usage() {
    printf '%s\n' \
        'bash setup/install-server.sh --check [publisher.pub]' \
        'bash setup/install-server.sh --install publisher.pub' \
        'bash setup/install-server.sh --key-line publisher.pub' >&2
    exit 2
}

[[ $# -ge 1 && $# -le 2 ]] || usage
mode=$1
case "$mode" in
    --check) ;;
    --install|--key-line) [[ $# == 2 ]] || usage ;;
    *) usage ;;
esac
pkg=$(cd -- "$(dirname -- "$0")/.." && pwd -P)
py=python3
if [[ $mode == --install ]]; then
    [[ $EUID == 0 ]] || die 'Run --install as root.'
    export PATH=/usr/sbin:/usr/bin:/sbin:/bin
    py=/usr/bin/python3
fi

if [[ $# == 2 ]]; then
    [[ $2 == *.pub && -f $2 && ! -L $2 ]] || die 'Supply one regular OpenSSH .pub file.'
    # Rebuild the key from validated fields. Never copy key options or comments.
    key=$("$py" -I -B - "$2" <<'PY'
import base64, pathlib, re, sys
p = pathlib.Path(sys.argv[1])
if p.stat().st_size > 8192:
    raise SystemExit("Key file too large")
m = re.fullmatch(rb'ssh-ed25519[ \t]+([a-zA-Z0-9+/]{68})(?:[ \t]+[^\x00-\x1f]*)?(?:\r?\n)?', p.read_bytes())
if not m:
    raise SystemExit("Expected exactly one plain ssh-ed25519 public key")
blob = base64.b64decode(m[1], validate=True)
if len(blob) != 51 or blob[:19] != b'\0\0\0\x0bssh-ed25519\0\0\0\x20':
    raise SystemExit("Invalid Ed25519 public key encoding")
print('ssh-ed25519', m[1].decode('ascii'))
PY
    )
    fingerprint=$(printf '%s\n' "$key" | ssh-keygen -l -f -)
    line='restrict,command="/usr/bin/python3 -I -B /opt/streamcast/bridge.py" '"$key"
    if [[ $mode == --key-line ]]; then
        printf '%s\n' "$line"
        exit 0
    fi
    printf 'Publisher fingerprint %s\n' "$fingerprint"
fi

cd -- "$pkg"
assets=(index.html player.css player.js hls.min.js hls-license.txt)
for name in server/{bridge.py,playout.py,streamcast.service,live.caddy} "${assets[@]/#/player/}"; do
    [[ -s $name && -f $name && ! -L $name ]] || die "Missing or invalid package file $name"
done
"$py" -I -B - <<'PY'
import asyncio, json, pathlib, socket, sqlite3, sys
if sys.version_info < (3, 11):
    raise SystemExit('Python 3.11 or newer required')
for f in ('server/bridge.py', 'server/playout.py'):
    compile(pathlib.Path(f).read_bytes(), f, 'exec')
PY
if [[ $mode == --check ]]; then
    echo 'Package check passed. No system changes made.'
    exit 0
fi

[[ -f /etc/debian_version && -d /run/systemd/system ]] || die 'Debian with a running systemd is required.'
for cmd in useradd passwd getent runuser systemctl systemd-analyze install timeout; do
    command -v "$cmd" >/dev/null || die "Missing $cmd"
done
if getent passwd streamcast >/dev/null || getent group streamcast >/dev/null; then
    die 'streamcast user or group already exists.'
fi
for p in /opt/streamcast /srv/streamcast /var/lib/streamcast /run/streamcast \
    /etc/systemd/system/multi-user.target.wants/streamcast.service \
    /{etc,run,usr/lib,usr/local/lib}/systemd/system/streamcast.service{,.d}; do
    [[ ! -e $p && ! -L $p ]] || die "Existing installation path $p"
done
[[ $(systemctl show streamcast.service -p LoadState --value) == not-found ]] ||
    die 'A systemd unit named streamcast.service already exists.'
systemd-analyze verify server/streamcast.service
/usr/bin/python3 -I -B - <<'PY'
import shutil
if shutil.disk_usage("/var/lib").free <= 8 * 1024**3:
    raise SystemExit("Need over 8 GiB free for the queue")
PY

trap 'echo "Installation interrupted. Review the partial install using docs/SERVER.md before retrying." >&2' ERR
install -d -o root -g root -m 0755 /opt/streamcast /opt/streamcast/.ssh \
    /srv/streamcast /srv/streamcast/player
useradd --system --user-group --home-dir /opt/streamcast --no-create-home --shell /bin/sh streamcast
passwd -l streamcast
install -d -m 0755 -o streamcast -g streamcast /srv/streamcast/media
install -o root -g root -m 0644 server/{bridge.py,playout.py,live.caddy} /opt/streamcast/
install -o root -g root -m 0644 "${assets[@]/#/player/}" /srv/streamcast/player/
install -o root -g root -m 0644 server/streamcast.service /etc/systemd/system/streamcast.service
systemctl daemon-reload
systemctl enable --now streamcast.service
for i in {1..50}; do
    if [[ -S /run/streamcast/control && -s /srv/streamcast/media/status.json ]]; then break; fi
    sleep .1
done
systemctl is-active --quiet streamcast.service
reply=$(printf 'STATUS\n' | timeout 10s runuser -u streamcast -- env SSH_ORIGINAL_COMMAND=publish \
    /usr/bin/python3 -I -B /opt/streamcast/bridge.py)
[[ $reply == 'OK 0.000 idle 0 0' ]] || die 'Channel not ready. Inspect journalctl -u streamcast.'
printf '%s\n' "$line" > /opt/streamcast/.ssh/authorized_keys
chmod 0644 /opt/streamcast/.ssh/authorized_keys
echo 'The local bridge is ready. Configure the Caddy route and test publisher SSH as described in docs/SERVER.md.'
