"""Only transport available to the publisher key. No shell, paths or filenames."""
import os, select, socket, sys
if os.environ.get("SSH_ORIGINAL_COMMAND") != "publish":
    sys.exit(2)
with socket.socket(socket.AF_UNIX) as s:
    s.connect("/run/streamcast/control")
    inputs = [s, 0]
    while True:
        ready, _, _ = select.select(inputs, [], [], 180)
        if not ready:
            break
        if s in ready:
            chunk = s.recv(8192)
            if not chunk: break
            sys.stdout.buffer.write(chunk)
            sys.stdout.buffer.flush()
        if 0 in ready:
            chunk = os.read(0, 65536)
            if not chunk:
                inputs.remove(0)
                s.shutdown(socket.SHUT_WR)
            else:
                s.sendall(chunk)
