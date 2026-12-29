#!/usr/bin/env python3
"""
Runs the loader (src/boot/stackette) on the model of the system and talks to
it as a terminal program with XMODEM would. The model of the chip
(epcs_model.py) says if the loader did anything that the real chip would not
like.

    python3 test_loader.py [loader.bin]       (build it with build.sh first, and
    the stand-in for the kernel, stub.bin, with build-test.sh)

STACKETTE is the stackette repository (default: next to this one).
"""
import os
import random
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.environ.get('STACKETTE', os.path.join(HERE, '..', '..', 'stackette')))

from ide_model import CFCard  # noqa: E402
from epcs_model import BASE, SECTOR  # noqa: E402
from system_model import SystemModel  # noqa: E402

SOH, STX, EOT, ACK, NAK, CAN = 1, 2, 4, 6, 21, 24
IMAGE = os.environ.get('LOADER_BIN', '/tmp/loader/loader.bin')


def crc16(data):
    crc = 0
    for b in data:
        crc ^= b << 8
        for _ in range(8):
            crc = (crc << 1 ^ 0x1021 if crc & 0x8000 else crc << 1) & 0xffff
    return crc


def packet(no, data, size):
    data = data + b'\x1a' * (size - len(data))
    c = crc16(data)
    return bytes([SOH if size == 128 else STX, no & 255, ~no & 255]) + data + bytes([c >> 8, c & 255])


class Terminal:
    def __init__(self, image, config=b'', id=0):
        self.m = SystemModel(image)
        # an instruction costs more clocks than in the default model: the
        # waits of the loader (half a second after a transfer) take fewer steps
        self.m.cycles = 50
        self.m.id = id
        self.m.epcs.mem[:len(config)] = config
        self.seen = 0

    @property
    def chip(self):
        return self.m.epcs

    def run(self, until, limit=3000000):
        """Run until `until(new output)`; the new output."""
        m = self.m
        n = 0
        while n < limit:
            for _ in range(500):
                m.step_one()
            n += 500
            new = bytes(m.out[self.seen:])
            if until(new):
                self.seen = len(m.out)
                return new
        raise AssertionError('no answer, the output so far: %r' % bytes(m.out[self.seen:])[-200:])

    def expect(self, text, limit=3000000):
        """Run until `text` is in the output; what follows it stays unread."""
        if isinstance(text, str):
            text = text.encode()
        m = self.m
        n = 0
        while n < limit:
            for _ in range(500):
                m.step_one()
            n += 500
            i = bytes(m.out).find(text, self.seen)
            if i >= 0:
                self.seen = i + len(text)
                return
        raise AssertionError('no %r, the output so far: %r' % (text, bytes(m.out[self.seen:])[-200:]))

    def send(self, data):
        self.m.uart_feed(data)

    def transfer(self, data, size=128, corrupt=(), dup=()):
        """XMODEM-CRC from the first C: returns when the EOT is ACKed."""
        self.expect('...\r\nC')
        blocks = [data[i:i + size] for i in range(0, len(data), size)] or [b'']
        for k, b in enumerate(blocks, 1):
            p = packet(k, b, size)
            if k in corrupt:
                bad = bytearray(p)
                bad[10] ^= 0x40
                self.send(bytes(bad))
                assert self.run(lambda o: o != b'')[-1:] == bytes([NAK])
            self.send(p)
            assert self.run(lambda o: o != b'')[-1:] == bytes([ACK]), k
            if k in dup:
                self.send(p)
                assert self.run(lambda o: o != b'')[-1:] == bytes([ACK]), k
        self.send(bytes([EOT]))
        self.expect(bytes([ACK]))


def boot(config=b'', id=0):
    image = open(IMAGE, 'rb').read()
    t = Terminal(image, config, id)
    t.expect('> ')
    return t, image


STUB = os.environ.get('STUB_BIN', os.path.join(os.path.dirname(IMAGE), 'stub.bin'))


def card_image(stub, parts=1, active=1):
    """An MBR and a Minix file system with /boot/image, as the Makefile makes it."""
    with tempfile.TemporaryDirectory() as d:
        os.makedirs(os.path.join(d, 'root', 'boot'))
        os.makedirs(os.path.join(d, 'root', 'etc'))
        open(os.path.join(d, 'root', 'etc', 'rc'), 'w').write('x' * 3000)
        if stub is not None:
            open(os.path.join(d, 'root', 'boot', 'image'), 'wb').write(stub)
        fs = os.path.join(d, 'root.img')
        out = os.path.join(d, 'cf.img')
        subprocess.check_call([sys.executable, os.path.join(HERE, 'mkminixfs.py'), '-o', fs,
                               '--blocks', '2048', '--inodes', '64', os.path.join(d, 'root')])
        subprocess.check_call([sys.executable, os.path.join(HERE, 'mkmbr.py'), '-o', out, fs])
        img = bytearray(open(out, 'rb').read())
    if not active:
        img[446] = 0
    return img


def boot_card(img, id=0):
    t, _ = boot(id=id)
    card = CFCard(sectors=len(img) // 512)
    card.image[:] = img
    t.m.ide_dev = card
    return t


def test_after_reboot():
    """The kernel's reboot is a TRAP 63 of the system context: the ID is 0xbf,
    and the loader and the kernel start as after a power-up; another ID is a fault."""
    stub = open(STUB, 'rb').read()
    t = boot_card(card_image(stub), id=0xbf)
    t.send(b'1')
    t.expect('Stackette: Minix boot', 30000000)
    image = open(IMAGE, 'rb').read()
    t = Terminal(image, b'', 0xc1)
    t.expect('!')


def test_menu():
    t, _ = boot()
    t.send(b'x')
    t.expect('> ')
    t.send(b'x')
    t.expect('> ')


def test_config_write():
    rng = random.Random(1)
    config = bytes(rng.getrandbits(8) for _ in range(5000))
    t, image = boot()
    window = bytes(t.chip.mem[BASE:BASE + len(image)])
    assert window == image
    t.send(b'2')
    t.transfer(config, 1024, corrupt=(2,), dup=(3,))
    t.expect('Received 5 KiB')
    t.expect('Blocks sent again: 1, the first was 2 (reason 5')
    t.expect('YES')
    t.send(b'YES')
    t.expect('Written and verified')
    c = t.chip
    padded = config + b'\x1a' * (5120 - len(config))
    # the bits of every byte are reversed: the .rpd is the other way round
    assert c.mem[:5120] == bytes(int('{:08b}'.format(b)[::-1], 2) for b in padded)
    assert c.mem[5120:SECTOR] == b'\xff' * (SECTOR - 5120)
    assert c.erased == [0], c.erased
    assert c.programmed == 20, c.programmed
    assert bytes(c.mem[BASE:BASE + len(image)]) == image        # the window is untouched
    assert c.violations == [], c.violations
    t.expect('> ')


def test_config_cancelled():
    t, image = boot(config=b'\x55' * 1000)
    t.send(b'2')
    t.expect('...\r\nC')
    t.send(bytes([CAN, CAN]))
    t.expect('Cancelled')
    t.expect('> ')
    assert t.chip.mem[:1000] == b'\x55' * 1000 and t.chip.erased == []


def test_config_declined():
    t, image = boot(config=b'\x55' * 1000)
    t.send(b'2')
    t.transfer(b'abc' * 100)
    t.expect('YES')
    t.send(b'no')
    t.expect('Not done')
    assert t.chip.mem[:1000] == b'\x55' * 1000 and t.chip.erased == []


def test_cancel_after_a_block():
    t, image = boot()
    t.send(b'2')
    t.expect('...\r\nC')
    # nothing is written until the transfer is complete and confirmed
    t.send(packet(1, b'x' * 1024, 1024))
    t.expect(bytes([ACK]))
    t.send(bytes([CAN, CAN]))
    t.expect('Cancelled')
    assert t.chip.erased == []


def test_update():
    t, image = boot(config=b'\xaa' * 3000)
    # another build: the sizes in the first instructions differ, the signature is the same
    assert image[2:10] == b'STLKAOD1'
    new = image[:12] + b'\x99\x99\x99\x99' + image[16:] + bytes(range(256)) * 4
    t.send(b'3')
    t.transfer(new, 1024)
    t.expect('YES')
    t.send(b'YES')
    t.expect('Written and verified')
    c = t.chip
    assert c.mem[BASE:BASE + len(new)] == new
    assert c.erased == [BASE], c.erased
    assert c.mem[:3000] == b'\xaa' * 3000
    assert c.violations == [], c.violations


def test_update_refuses_other_files():
    t, image = boot()
    t.send(b'3')
    t.transfer(b'not a loader' * 20)
    t.expect('not a loader image')
    assert t.chip.erased == []


def test_boot_cf():
    stub = open(STUB, 'rb').read()
    t = boot_card(card_image(stub))
    t.send(b'1')
    t.expect('Loading /boot/image: 12 KiB')
    t.expect('Stackette: Minix boot', 30000000)
    t.expect('image 1ffd table 2 code 0040')


def test_boot_cf_errors():
    t = boot_card(card_image(None))
    t.send(b'1')
    t.expect('No /boot/image on the card')
    t.expect('> ')
    t = boot_card(card_image(b'x', active=0))
    t.send(b'1')
    t.expect('No active Minix partition')
    t.expect('> ')
    t = boot_card(bytearray(1024 * 1024))
    t.send(b'1')
    t.expect('No partition table')
    t.expect('> ')


def main():
    n = 0
    for name, f in sorted(globals().items()):
        if name.startswith('test_') and callable(f):
            print(name, '...', flush=True)
            f()
            n += 1
    print(n, 'loader tests passed')


if __name__ == '__main__':
    main()

