"""Run with python3 -I -B tests/server/verify.py on Linux, without sudo.

Exercise the real ingest handler and scheduler through a private Unix socket.
The small synthetic packets test ordering and integrity, not video decoding.
No SSH, systemd, Caddy, public listener or installed instance is needed.
"""
import asyncio
import hashlib
import json
import os
from contextlib import asynccontextmanager, suppress
from pathlib import Path
from tempfile import TemporaryDirectory
from types import ModuleType, SimpleNamespace

SOURCE = Path(__file__).resolve().parents[2] / "server" / "playout.py"


def sandbox(tmp):
    # Fail before running any module initialization if its path layout changes.
    paths = {
        "/var/lib/streamcast": tmp / "private",
        "/srv/streamcast/media": tmp / "media",
        "/run/streamcast/control": tmp / "socket",
    }
    text = SOURCE.read_text(encoding="utf-8").rstrip()
    for path, replacement in paths.items():
        literal = f'Path("{path}")'
        if text.count(literal) != 1 or text.count(path) != 1:
            raise RuntimeError("Unexpected server path layout")
        text = text.replace(literal, f"Path({str(replacement)!r})")
    if not text.endswith("asyncio.run(main())"):
        raise RuntimeError("Unexpected server entry point")
    (tmp / "private").mkdir()
    (tmp / "media").mkdir()
    service = ModuleType("test_playout")
    exec(compile(text.removesuffix("asyncio.run(main())"), str(SOURCE), "exec"), vars(service))
    # A small test volume need not have the production disk reserve.
    service.shutil = SimpleNamespace(disk_usage=lambda _: SimpleNamespace(free=16 * 1024**3))
    return service


class Tick(Exception):
    """Stop one scheduler iteration at its normal sleep point."""


async def pause(_):
    raise Tick


async def step(service, now):
    service.time.monotonic = lambda: now
    with suppress(Tick):
        await service.scheduler()
    return json.loads((service.MEDIA / "status.json").read_text())


@asynccontextmanager
async def client(service):
    reader, writer = await asyncio.open_unix_connection(service.SOCK)

    async def request(header, payload=b"", error=None):
        writer.write(header.encode("ascii") + b"\n" + payload)
        await writer.drain()
        reply = (await reader.readline()).decode("ascii").strip()
        if error is not None:
            assert reply == "ERR " + error, reply
            return
        assert reply.startswith("OK "), reply
        _, seconds, state, sequence, size = reply.split()
        return float(seconds), state, int(sequence), int(size)

    try:
        yield request
    finally:
        if not reader.at_eof():
            writer.write_eof()
            await reader.read()  # Wait for the handler to relinquish its writer.
        writer.close()
        await writer.wait_closed()


def data(index, cut=False, corrupt=False):
    packet = b"\x47" + bytes([index]) * 187
    digest = "0" * 64 if corrupt else hashlib.sha256(packet).hexdigest()
    return f"DATA {index} 2000000 {int(cut)} 188 {digest}", packet


def window(service, first, last, cut=None):
    rows = (service.MEDIA / "live.m3u8").read_text().splitlines()
    assert rows[0] == "#EXTM3U"
    assert f"#EXT-X-MEDIA-SEQUENCE:{first + 1}" in rows
    names = [name for name in rows if not name.startswith("#")]
    assert len(names) == len(set(names)) == last - first + 1
    assert rows.count("#EXTINF:2.000000,") == len(names)
    assert rows.count("#EXT-X-DISCONTINUITY") == int(cut is not None)
    if cut is not None:
        assert rows[rows.index(names[cut - first]) - 2] == "#EXT-X-DISCONTINUITY"
    for index, name in enumerate(names, first):
        assert name == Path(name).name and name.endswith(".ts")
        assert (service.MEDIA / name).read_bytes() == data(index)[1]
    return rows


async def exercise(service):
    begin = "BEGIN " + "a" * 32
    other = "BEGIN " + "b" * 32
    async with client(service) as send:
        assert await send("STATUS") == (0, "idle", 0, 0)
        await send(begin)
        async with client(service) as competing:
            await competing(other, error="channel busy")
        for i in range(5):
            await send(*data(i, cut=i in (0, 2)))
        assert (await step(service, 0))["state"] == "buffering"
        assert not (service.MEDIA / "live.m3u8").exists()
        assert len(list(service.ROOT.glob("*.ts"))) == 5
        assert not list(service.MEDIA.glob("*.ts"))

    async with client(service) as send:
        assert await send(begin) == (10, "buffering", 5, 5 * 188)
        await send(*data(5, corrupt=True), error="segment integrity failed")
    async with client(service) as send:
        assert await send(begin) == (10, "buffering", 5, 5 * 188)
        await send(*data(5))
        assert (await step(service, 0))["state"] == "live"
        window(service, 0, 2, cut=2)
        assert await send("STATUS") == (6, "live", 6, 3 * 188)
        for i in range(6, 16):
            await send(*data(i))
        await send("FINISH")
    print("PASS private buffering, publisher exclusion, reconnect and checksum rejection")

    await step(service, 1.99)
    window(service, 0, 2, cut=2)
    for i in range(3, 16):
        await step(service, (i - 2) * 2)
        first = max(0, i - 11)
        rows = window(service, first, i, cut=2 if first <= 2 else None)
        assert f"#EXT-X-DISCONTINUITY-SEQUENCE:{int(first > 2)}" in rows
    assert (await step(service, 31))["state"] == "ending"
    assert window(service, 4, 15)[-1] == "#EXT-X-ENDLIST"
    assert (await step(service, 47))["state"] == "idle"
    assert not list(service.MEDIA.glob("*.ts"))
    print("PASS timed playout after disconnect, rolling discontinuity, end marker and expiry")

    async with client(service) as send:
        await send(other)
        await send(*data(0, cut=True))
        await send("FINISH")
    assert (await step(service, 48))["state"] == "live"
    async with client(service) as send:
        await send("BEGIN " + "c" * 32)
        await send(*data(0, cut=True))
        async with client(service) as control:
            assert await control("STOP") == (0, "idle", 0, 0)
        await send("FINISH", error="no active stream")
    assert not list(service.ROOT.glob("*.ts"))
    assert not list(service.MEDIA.glob("*.ts"))
    assert not (service.MEDIA / "live.m3u8").exists()
    print("PASS short queue, explicit stop, stale publisher rejection and media cleanup")


async def test(tmp):
    service = sandbox(tmp)
    try:
        service.time = SimpleNamespace(time=service.time.time, monotonic=lambda: 0)
        service.asyncio = SimpleNamespace(sleep=pause, wait_for=asyncio.wait_for,
                                          IncompleteReadError=asyncio.IncompleteReadError)
        async with await asyncio.start_unix_server(service.ingest, path=service.SOCK, limit=4096):
            await asyncio.wait_for(exercise(service), timeout=15)
    finally:
        service.db.close()


if __name__ == "__main__":
    if not __debug__ or os.geteuid() == 0:
        raise SystemExit("Run as a non-root user with Python assertions enabled")
    with TemporaryDirectory(prefix="stream-check-", dir="/tmp") as name:
        asyncio.run(test(Path(name)))
