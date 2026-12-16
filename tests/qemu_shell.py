"""Boot real ELF, inspect serial, use real PS/2 via QMP, capture VGA screens."""
import json, pathlib, queue, socket, subprocess, tempfile, threading, time

ROOT = pathlib.Path(__file__).resolve().parents[1]
OUT = ROOT / 'build'
with tempfile.TemporaryDirectory() as tmp:
    path = str(pathlib.Path(tmp) / 'qmp.sock')
    p = subprocess.Popen(['qemu-system-i386', '-kernel', str(OUT/'skellos.elf'), '-display', 'none', '-serial', 'stdio', '-monitor', 'none', '-qmp', 'unix:'+path+',server=on,wait=off', '-no-reboot', '-device', 'isa-debug-exit,iobase=0xf4,iosize=0x04'], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    q = queue.Queue(); log = bytearray()
    def reader():
        while True:
            b = p.stdout.read(1)
            if not b: break
            q.put(b)
    threading.Thread(target=reader, daemon=True).start()
    def expect(token, timeout=10):
        end = time.monotonic()+timeout; buf = bytearray()
        while token not in buf:
            if time.monotonic()>=end: raise TimeoutError(token)
            b=q.get(timeout=max(.01,end-time.monotonic()));buf.extend(b);log.extend(b)
    def send(s):
        p.stdin.write(s); p.stdin.flush()
    try:
        expect(b'Boot memory map:');expect(b'Physical candidate inventory: 256 slots / ownership tested');expect(b'Paging / software interrupt / cooperative context');expect(b'Ring 3 application / supervisor read denied');expect(b'SkellLang compiled SIGNAL application / ring 3');expect(b'SKELLOS R7 BOOT PASS');expect(b'skellos> ')
        with socket.socket(socket.AF_UNIX) as s:
            s.settimeout(5);s.connect(path);f=s.makefile('rwb')
            assert 'QMP' in json.loads(f.readline())
            def cmd(name,args=None):
                f.write(json.dumps({'execute':name,**({'arguments':args} if args else {})}).encode()+b'\n');f.flush()
                while True:
                    reply=json.loads(f.readline())
                    if 'error' in reply: raise RuntimeError(reply)
                    if 'return' in reply: return reply['return']
            cmd('qmp_capabilities');cmd('screendump',{'filename':str(OUT/'boot.ppm')})
            # Exercise the actual PS/2 input path, not just serial input.
            for key in ('h','e','l','p','ret'):
                cmd('human-monitor-command',{'command-line':'sendkey '+key});time.sleep(.12)
            expect(b'help status mem tasks devices clear signal halt reboot vm apps run');expect(b'skellos> ')
            for line, answer in [(b'status',b'boot self-test PASS'),(b'mem',b'boot map usable pages:'),(b'tasks',b'2 (no CPU'),(b'vm',b'64 cooperative context switches'),(b'apps',b'native user app returned 42; supervisor access rejected'),(b'run signal',b'SIGNAL returned 80 / native ring 3'),(b'run signal',b'SIGNAL returned 80 / native ring 3'),(b'xyz',b'ERR unknown command')]:
                send(line+b'\r\n');expect(answer);expect(b'skellos> ')
            cmd('screendump',{'filename':str(OUT/'shell.ppm')})
            send(b'halt\r');expect(b'SYSTEM HALTED');assert p.wait(timeout=5)==33
        print('PASS real emulator boot, VGA capture, PS/2 help, serial commands, halt')
    finally:
        if p.poll() is None:p.kill();p.wait(timeout=5)
        (OUT/'boot.log').write_bytes(log)
