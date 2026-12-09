#!/usr/bin/env python3
"""Optional AVR emulator integration test, with an isolated real-service UART fixture."""

def main():
    import sys, threading, socket, struct, time, json, subprocess, ctypes, tempfile, shutil, os
    from pathlib import Path
    import argparse
    parser = argparse.ArgumentParser(description='CUzeBox UNFS UART/AT integration fixture; uses no production server')
    parser.add_argument('--emulator', type=Path, required=True)
    parser.add_argument('--server-tree', type=Path, required=True)
    parser.add_argument('--full', action='store_true', help='download the complete bundled demo instead of a small synthetic MOD')
    parser.add_argument('--cancel-connect', action='store_true')
    parser.add_argument('--cancel-download', action='store_true')
    parser.add_argument('--cancel-browse', action='store_true')
    parser.add_argument('--corrupt-first-read', action='store_true')
    args = parser.parse_args()
    project = Path(__file__).resolve().parents[1]
    BASE = args.server_tree / 'uzenet-unfs'
    sys.path.insert(0, str(BASE / 'tests'))
    from test_service import Service
    Service.setUpClass()
    fixture = Service()
    fixture.setUp()
    mod = bytearray(1084 + 1024 + 32)
    mod[:20] = b'NETWORK DREAM DEMO!!'
    mod[42:44] = b'\x00\x10'
    mod[45] = 64
    mod[48:50] = b'\x00\x10'
    mod[950] = 1
    mod[1080:1084] = b'M.K.'
    mod[1084:1088] = b'\x01\xac\x10\x00'
    mod[-32:] = bytes([0, 25, 49, 71, 90, 106, 118, 125, 127, 125, 118, 106, 90, 71, 49, 25, 0, 231, 207, 185, 166, 150, 138, 131, 129, 131, 138, 150, 166, 185, 207, 231])
    if args.full:
        mod = bytearray((project / 'default/DREAMOFF.MOD').read_bytes())
        mod[:20] = b'NETWORK DREAM DEMO!!'
    assert len(mod[:20]) == 20 and mod[1080:1084] == b'M.K.', 'invalid test MOD header'
    (fixture.root / 'dream_off.mod').write_bytes(mod)
    from test_service import indexer
    indexer.build(fixture.config, fixture.db)
    server = socket.socket()
    server.bind(('127.0.0.1', 0))
    server.listen()
    port = server.getsockname()[1]
    log = []
    stopping = False
    corrupted = [False]

    def bridge():
        (c, _) = server.accept()
        c.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        state = 'raw'
        line = bytearray()
        plus = 0
        probe = bytearray()
        packet = bytearray()
        left = None
        try:
            while True:
                raw = c.recv(1)
                if not raw:
                    break
                b = raw[0]
                if state == 'at':
                    line.append(b)
                    if b == 10:
                        text = bytes(line).strip()
                        line.clear()
                        log.append(text.decode(errors='replace'))
                        c.sendall(b'\r\nOK\r\n' + (b'>' if text == b'AT+CIPSEND' else b''))
                        if text == b'AT+CIPSEND':
                            state = 'raw'
                    continue
                if probe:
                    probe.append(b)
                    if len(probe) == 14:
                        c.sendall(b'6\x00\xff')
                        probe.clear()
                        log.append('identified')
                    continue
                if left is not None:
                    if left < 0:
                        left = b
                        packet.clear()
                        continue
                    packet.append(b)
                    if len(packet) == left:
                        out = ctypes.create_string_buffer(96)
                        n = fixture.lib.request(fixture.s, 42, 0, 1, str(fixture.db).encode(), bytes(packet), len(packet), out)
                        log.append(('op', packet[0], out.raw[4], time.monotonic()))
                        payload = bytearray(out.raw[:n])
                        if packet[0] == 5 and args.corrupt_first_read and (not corrupted[0]):
                            payload[-1] ^= 1
                            corrupted[0] = True
                        c.sendall(bytes([250, n]) + payload)
                        left = None
                    continue
                if b == 43:
                    plus += 1
                    if plus == 3:
                        state = 'at'
                        plus = 0
                    continue
                plus = 0
                if b == 55:
                    if not args.cancel_connect:
                        c.sendall(b'8')
                elif b == 32:
                    probe = bytearray([b])
                elif b == 250:
                    left = -1
        except (ConnectionResetError, OSError):
            pass
        finally:
            c.close()
    thread = threading.Thread(target=bridge, daemon=True)
    thread.start()
    d = Path(tempfile.mkdtemp(prefix='uzemod-net-emulator-'))
    shutil.copy(project / 'default/UzeMOD.uze', d / 'UZEMOD.UZE')
    (d / 'config.cfg').write_text('SpiRamPagesMode=3\nSdTimingPreset=3\nScreenshotXWidth=320\nScreenshotYScale=2\n')
    with socket.socket() as freeport:
        freeport.bind(('127.0.0.1', 0))
        apiport = freeport.getsockname()[1]
    with (d / 'emulator.log').open('w') as output:
        proc = subprocess.Popen([str(args.emulator), '--headless', '--paused', '--api-port', str(apiport), '--config', str(d / 'config.cfg'), str(d / 'UZEMOD.UZE')], cwd=d, stdout=output, stderr=output)
        try:
            until = time.monotonic() + 5
            while True:
                try:
                    s = socket.create_connection(('127.0.0.1', apiport))
                    break
                except ConnectionRefusedError:
                    if time.monotonic() > until:
                        raise
                    time.sleep(0.03)
            s.settimeout(30)
            f = s.makefile('rb')
            f.readline()

            def cmd(text):
                s.sendall((text + '\n').encode())
                while True:
                    r = json.loads(f.readline())
                    if 'event' not in r:
                        assert r.get('ok'), (text, r)
                        return r
            symbols = {}
            elf = str(project / 'default/UzeMOD.elf')
            cmd('LOAD_SYMBOLS ' + elf)
            for line in subprocess.check_output(['avr-nm', '-n', elf], text=True).splitlines():
                a = line.split()
                if len(a) == 3:
                    symbols[a[2]] = int(a[0], 16) & 65535

            def read(addr, n=1, region='SRAM'):
                return cmd(f'READ_MEM {region} {symbols.get(addr, addr)} {n}')['values']

            def write(addr, data):
                cmd('WRITE_MEM SRAM ' + str(symbols.get(addr, addr)) + ' ' + ' '.join(map(str, data)))

            def run(n):
                cmd('RUN_FRAMES ' + str(n))
                until = time.monotonic() + n / 40 + 10
                while not cmd('GET_STATE')['paused']:
                    assert time.monotonic() < until
                    time.sleep(0.04)
            for text in ['SERIAL_SET ROUTE 0', 'SERIAL_SET TCP_HOST 127.0.0.1', f'SERIAL_SET TCP_PORT {port}', 'SERIAL_SET TCP_MODE 0', 'SERIAL_SET ROUTE 5']:
                cmd(text)
            run(240)
            assert read('play_state')[0] & 2
            write('ptime_sec',[30])
            write('sprites', [144, 8])
            cmd('SET_INPUT 0 2 2')
            run(8)
            cmd('SET_INPUT 0 2048 2')
            if args.cancel_connect:
                run(90)
                cmd('SET_INPUT 0 1 2')
                run(90)
                assert read('play_state')[0] & 2 and read('network_loaded') == [0]
                assert read('ptime_sec')[0]>=30
                print('PASS: cancelling saved-link bootstrap promptly returns to bundled playback', flush=True)
                cmd('QUIT')
                return
            run(350)
            arena = symbols['accum_span']
            print('fixture', log, flush=True)
            print('link', read(arena + 96, 11), flush=True)
            cmd('SCREENSHOT ' + str(d / 'network.png'))
            cmd('SET_INPUT 0 512 2')
            run(8)
            write(arena + 389, list(b'AUTHOR:ALI\x00'))
            cmd('SET_INPUT 0 8 2')
            run(90)
            cmd('SCREENSHOT ' + str(d / 'search.png'))
            print('rows', read(arena + 470, 4), 'link', read(arena + 96, 11), flush=True)
            assert read(arena + 470)[0] == 1, 'expected one metadata search result'
            if args.cancel_browse:
                cmd('SET_INPUT 0 1 2');run(180)
                assert read('play_state')[0]&2 and read('network_loaded')==[0] and read('ptime_sec')[0]>=30
                print('PASS: cancelling browsing preserves the playing song and timer',flush=True)
                cmd('QUIT');return
            cmd('SET_INPUT 0 256 2')
            if args.cancel_download:
                run(12)
                assert read('play_state') == [0]
                cmd('SET_INPUT 0 1 2')
                run(180)
                assert read('network_loaded') == [0] and read('play_state')[0] & 2
                assert read('song_title_len') == [15]
                print('PASS: cancelling partial download reloads bundled fallback without extra SD data', flush=True)
                cmd('QUIT')
                return
            run(2500 if args.full else 700)
            print('loaded', read('network_loaded'), 'state', read('play_state'), 'log tail', log[-12:], 'link', read(arena + 96, 11), 'serial route', cmd('SERIAL_STATUS')['route'], flush=True)
            cmd('SCREENSHOT ' + str(d / 'playing.png'))
            assert read('network_loaded') == [1] and read('play_state')[0] & 2
            actual = bytearray()
            for off in range(0, len(mod), 128):
                actual.extend(read(off, min(128, len(mod) - off), 'SPIRAM'))
            assert actual == mod, ('SPI RAM differs', len(actual), len(mod), next(((i, a, b) for (i, (a, b)) in enumerate(zip(actual, mod)) if a != b), None))
            print('PASS: emulator bootstrap/current-baud exchange, search, full download, CRC, SPI bytes and playback on 128 KiB RAM', flush=True)
            print('Artifacts', d, flush=True)
            cmd('QUIT')
        except BaseException:
            print('FAIL artifacts', d, 'log tail', log[-20:], flush=True)
            raise
        finally:
            proc.terminate()
            try:
                proc.wait(timeout=3)
            except subprocess.TimeoutExpired:
                proc.kill()
                proc.wait()
            server.close()
            thread.join(timeout=2)
            fixture.tearDown()
            Service.tearDownClass()
if __name__ == '__main__':
    main()
