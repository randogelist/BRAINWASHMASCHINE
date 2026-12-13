"""Buffered ingest from one SSH publisher, paced HLS for public viewers."""
import asyncio, hashlib, json, os, re, secrets, shutil, sqlite3, time
from pathlib import Path
from collections import deque
ROOT=Path("/var/lib/streamcast")
MEDIA=Path("/srv/streamcast/media")
SOCK=Path("/run/streamcast/control")
START=12.0
LIMIT=16*1024**3
db=sqlite3.connect(ROOT/"queue.db")
db.execute("pragma journal_mode=WAL")
db.execute("pragma synchronous=FULL")
db.executescript("""
CREATE TABLE IF NOT EXISTS queue(id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT UNIQUE, duration REAL, cut INTEGER, size INTEGER);
CREATE TABLE IF NOT EXISTS ingest(batch TEXT PRIMARY KEY, next INTEGER, done INTEGER, updated REAL);
""")
def atomic(path, content):
    tmp=path.with_name("."+path.name+".part")
    tmp.write_bytes(content)
    tmp.replace(path)
def playlist():
    rows=["#EXTM3U","#EXT-X-VERSION:3","#EXT-X-INDEPENDENT-SEGMENTS","#EXT-X-TARGETDURATION:3",
          "#EXT-X-MEDIA-SEQUENCE:"+str(window[0][0]),
          "#EXT-X-DISCONTINUITY-SEQUENCE:"+str(discontinuities)]
    for seq,name,seconds,cut in window:
        if cut: rows.append("#EXT-X-DISCONTINUITY")
        rows.extend(("#EXTINF:%.6f,"%seconds,name))
    if state=="ending": rows.append("#EXT-X-ENDLIST")
    atomic(MEDIA/"live.m3u8",("\n".join(rows)+"\n").encode())
def public_status():
    status=dict(state=state,session=session,playlist="live.m3u8",
                buffered=round(min(START,max(0,seconds)),1) if state=="buffering" else 0)
    data=json.dumps(status,separators=(",",":")).encode()
    if data!=public_status.last:
        atomic(MEDIA/"status.json",data)
        public_status.last=data
public_status.last=None

def clear_media():
    global state,session,due,discontinuities,ending_at
    state="idle"
    session=""
    due=ending_at=discontinuities=0
    window.clear()
    retired.clear()
    public_status()
    (MEDIA/"live.m3u8").unlink(missing_ok=True)
    for p in MEDIA.glob("s-*.ts"):
        p.unlink(missing_ok=True)

def stop_now():
    global writer,seconds,total,generation,last_input
    generation+=1
    writer=None
    with db:
        db.execute("DELETE FROM queue")
        db.execute("UPDATE ingest SET done=1")
    seconds=total=last_input=0
    clear_media()
    for p in ROOT.glob("s-*.ts"): p.unlink(missing_ok=True)

def release():
    global seconds,total,discontinuities
    seq,name,dur,cut,size=db.execute("SELECT id,name,duration,cut,size FROM queue ORDER BY id LIMIT 1").fetchone()
    atomic(MEDIA/name,(ROOT/name).read_bytes())
    with db: db.execute("DELETE FROM queue WHERE id=?",(seq,))
    (ROOT/name).unlink()
    total-=size
    seconds=max(0.,seconds-dur) if total else 0.
    window.append((seq,name,dur,cut if window else 0))
    if len(window)>12:
        _,old,_,shift=window.popleft()
        discontinuities+=shift
        retired.append((time.monotonic()+35,old))
    return dur

def next_batch_done():
    return writer is None and (time.monotonic()-last_input>15 or
          not db.execute("SELECT 1 FROM ingest WHERE done=0 LIMIT 1").fetchone())

async def scheduler():
    global state,session,due,ending_at
    while True:
        now=time.monotonic()
        while retired and retired[0][0]<=now:
            (MEDIA/retired.popleft()[1]).unlink(missing_ok=True)
        if state=="ending" and now>=ending_at:
            clear_media()
        if state=="idle" and total:
            state="buffering"
            session=secrets.token_hex(10)
        if state=="buffering" and total and (seconds>=START or next_batch_done()):
            state="live"
            while total and len(window)<3: duration=release()
            due=now+duration
            playlist()
        if state=="live" and now>=due:
            if total:
                due=max(due,now-.25)+release()
                playlist()
            elif (now>=due+3 and next_batch_done()) or now>=due+15:
                state="ending"
                ending_at=now+16
                playlist()
        public_status()
        await asyncio.sleep(.1)

def validate(condition,reason):
    if not condition: raise ValueError(reason)
async def ingest(reader,stream):
    global writer,seconds,total,last_input
    owner=object()
    epoch=generation
    batch=""
    expected=0
    try:
        while True:
            line=await asyncio.wait_for(reader.readline(),135)
            if not line: break
            validate(len(line)<180 and line.isascii(),"invalid header")
            args=line.decode('ascii').strip().split()
            if args==["STATUS"]: pass
            elif args==["STOP"]: stop_now()
            elif len(args)==2 and args[0]=="BEGIN":
                validate(not batch and writer is None and epoch==generation,"channel busy")
                batch=args[1]
                validate(re.fullmatch("[a-f0-9]{32}",batch),"invalid batch")
                now=time.time()
                with db:
                    db.execute("DELETE FROM ingest WHERE updated<?",(now-86400*3,))
                    db.execute("UPDATE ingest SET done=1 WHERE batch!=?",(batch,))
                    db.execute("INSERT OR IGNORE INTO ingest VALUES(?,0,0,?)",(batch,now))
                expected,done=db.execute("SELECT next,done FROM ingest WHERE batch=?",(batch,)).fetchone()
                validate(not done,"batch already closed")
                writer=owner
                last_input=time.monotonic()
            elif args==["FINISH"]:
                validate(writer is owner and epoch==generation,"no active stream")
                with db: db.execute("UPDATE ingest SET done=1 WHERE batch=?",(batch,))
                writer=None
            elif len(args)==6 and args[0]=="DATA":
                validate(writer is owner and epoch==generation,"broadcast stopped")
                n,micros,cut,size=map(int,args[1:5])
                validate(n==expected and cut in (0,1) and 0<micros<=3000000,"unexpected segment")
                validate(0<size<=4194304 and size%188==0 and re.fullmatch("[a-f0-9]{64}",args[5]),"bad transport header")
                data=await asyncio.wait_for(reader.readexactly(size),100)
                validate(data[0]==71 and hashlib.sha256(data).hexdigest()==args[5],"segment integrity failed")
                validate(total+size<=LIMIT and shutil.disk_usage(ROOT).free>8*1024**3,"queue capacity reached")
                validate(writer is owner and epoch==generation,"broadcast stopped")
                name="s-"+secrets.token_hex(16)+".ts"
                tmp=ROOT/(".partial-"+name)
                with open(tmp,"xb") as f:
                    f.write(data)
                    f.flush()
                    os.fsync(f.fileno())
                tmp.replace(ROOT/name)
                duration=micros/1000000.
                with db:
                    db.execute("INSERT INTO queue(name,duration,cut,size) VALUES(?,?,?,?)",(name,duration,cut,size))
                    db.execute("UPDATE ingest SET next=?,updated=? WHERE batch=?",(n+1,time.time(),batch))
                total+=size
                seconds+=duration
                expected+=1
                last_input=time.monotonic()
            else: raise ValueError("unrecognized request")
            stream.write(("OK %.3f %s %d %d\n"%(seconds,state,expected,total)).encode())
            await stream.drain()
    except (ValueError,OverflowError) as e:
        stream.write(("ERR "+str(e)[:120]+"\n").encode())
        await stream.drain()
    except (TimeoutError,ConnectionError,asyncio.IncompleteReadError):
        pass
    finally:
        if writer is owner: writer=None
        stream.close()

window=deque()
retired=deque()
writer=None
generation=0
last_input=0
clear_media()
for p in ROOT.glob(".partial-*"): p.unlink()
for p in ROOT.glob("s-*.ts"):
    if not db.execute("SELECT 1 FROM queue WHERE name=?",(p.name,)).fetchone(): p.unlink()
seconds,total=db.execute("SELECT coalesce(sum(duration),0),coalesce(sum(size),0) FROM queue").fetchone()
async def main():
    SOCK.unlink(missing_ok=True)
    server=await asyncio.start_unix_server(ingest,path=SOCK,limit=4096)
    os.chmod(SOCK,0o600)
    async with server:
        await asyncio.gather(server.serve_forever(),scheduler())
asyncio.run(main())
