"""Exercise SAVE with synthetic 1 MiB images. These tests use the host executable only."""
import struct
import subprocess
import sys
import tempfile
import zlib
from pathlib import Path

program = Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)

    def run(script):
        (root / 'case.txt').write_text(script)
        subprocess.run([str(program), 'case.txt', '.'], cwd=root, check=True)

    empty = bytearray(b'\xff' * 0x100000)
    # Sentinels in both AMB project sectors and the two calibration sectors.
    for s in (0xfc000, 0xfd000, 0xdc000, 0xdd000):
        empty[s:s+8] = b'PRESERVE'
    (root/'input.bin').write_bytes(empty)
    save = """wait 100
flash_load input.bin
reboot
wait 600
spin K2 4
wait 50
tap SAVE
wait 80
"""
    run(save + 'expect store_writes 1\nflash_dump saved.bin\n')
    first = bytearray((root/'saved.bin').read_bytes())
    assert first[:0xb7000] == empty[:0xb7000]
    assert first[0xb8000:] == empty[0xb8000:]
    assert first[0xb7000:0xb7004] == b'X0X0'
    assert first[0xb7100:0xb7104] == b'1PLS'
    # Simulate a valid, newer B record in the same format the platform writes.
    both = first.copy()
    both[0xb8000:0xb9000] = both[0xb7000:0xb8000]
    struct.pack_into('<HI', both, 0xb8006, 1, 2)
    struct.pack_into('<I', both, 0xb801c, zlib.crc32(both[0xb8000:0xb801c]))
    for img in (first, both):
        (root/'input.bin').write_bytes(img)
        run(save + 'expect store_tries 1\nexpect store_writes 1\nexpect offset 32\n')
    for sector in (0xb7000, 0xb8000):
        for offset in (0, 256, 4095):
            older = both.copy()
            older[sector+offset] ^= 1
            (root/'input.bin').write_bytes(older)
            run(save + 'expect store_tries 0\nexpect store_writes 0\n')
    print('Flash guard passed. Existing records accepted, foreign data on either side blocked, AMB and calibration sentinels preserved.')
