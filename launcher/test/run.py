"""The launcher on the simulated Atari of the spasm project: run.py SPASM AMIGA.PRG [test...]"""
import glob, os, shutil, struct, subprocess, sys, tempfile, unittest

SPASM, PRG = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
NAME = os.path.basename(PRG)
WORK = tempfile.mkdtemp(prefix='gem')
EMU = os.path.join(WORK, 'emu68')


class Tests(unittest.TestCase):
    def setUp(self):
        self.d = tempfile.mkdtemp(dir=WORK)
        os.mkdir(os.path.join(self.d, 'CLIPBRD'))
        shutil.copy(PRG, os.path.join(self.d, NAME))

    def put(self, n, s):
        p = os.path.join(self.d, n)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, 'wb') as f:
            f.write(s if isinstance(s, bytes) else s.replace('\n', '\r\n').encode('latin-1'))

    def get(self, n, how='latin-1'):
        with open(os.path.join(self.d, n), 'rb') as f:
            s = f.read()
        return s.decode(how).replace('\r\n', '\n') if how else s

    def there(self, n):
        return os.path.exists(os.path.join(self.d, n))

    def run_(self, script, *args, multi=True, limit=9000, **env):
        self.put('../s', script)
        e = dict(os.environ, EMU_LONG='1', **{k: str(v) for k, v in env.items()})
        if multi:
            e.update(EMU_MULTI='1', EMU_MINT='1')
        r = subprocess.run([EMU, '-max', str(limit), '-gem', '../s', NAME, *args], cwd=self.d, env=e, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=300)
        out = r.stdout.decode('latin-1')
        for p in glob.glob(os.path.join(self.d, '*.ppm')):
            if os.environ.get('SHOTS'):
                shutil.copy(p, os.path.join(os.environ['SHOTS'], self._testMethodName + '-' + os.path.basename(p)))
            os.remove(p)
        self.assertEqual(r.returncode, 0, out)
        self.assertNotIn('left open', out)
        return out

    MODES = {}, {'EMU_MONO': 1}, {'EMU_FONT': '8x8'}, {'EMU_FONT': '10x20'}


    def kick(self, name, version, revision, size=524288, head=0x11144EF9, good=True):       # no real one: only what the launcher looks at
        l = [0] * (size // 4); l[0] = head; l[3] = version << 16 | revision; s = 0
        for x in l:
            s += x; s = (s & 0xffffffff) + (s >> 32)
        l[8] = 0xffffffff - s + (not good); self.put('KICK/' + name, struct.pack('>%dL' % len(l), *l))

    def setup(self):
        for f in glob.glob(os.path.join(os.path.dirname(PRG), '..', 'configs', '*.UAE')):
            shutil.copy(f, self.d)
        self.kick('A.ROM', 34, 5, 262144, 0x11114EF9); self.kick('B.ROM', 37, 175); self.kick('BAD.ROM', 40, 68, good=False); self.kick('C.BIN', 40, 63)
        self.put('UAE.TTP', 'x'); self.put('DISKS/WB13.ADF', 'x'); self.put('DISKS/WB31.ADF', 'x'); self.put('DISKS/GAME-1.ADF', 'x'); self.put('DISKS/GAME-2.ADF', 'x')

    def run_cfg(self):
        return dict(l.split('=', 1) for l in self.get('RUN0.CFG').split('\n') if '=' in l)

    def test_window(self):
        self.setup()
        for env in {}, {'EMU_MONO': 1}, {'EMU_COLOURS': 256}:
            self.run_('idle\nexpect Workbench 1.3\nexpect Workbench 3.1\nexpect Kickstarts in KICK: 1.3, 2.04, 3.1\nshot a.ppm\nclicktext Workbench 3.1\nexpect Amiga 4000\nkey ^E\nidle\nshot b.ppm\nkey Esc\nkey ^Q\n', **env)

    def test_start(self):
        self.setup(); out = self.run_('idle\nclicktext Workbench 1.3 2\nidle\nkey ^Q\n'); self.assertIn('UAE.TTP', out)
        c = self.run_cfg(); self.assertEqual(c['kickstart_rom_file'], '/dev/c/KICK/A.ROM'); self.assertEqual(c['floppy0'], '/dev/c/DISKS/WB13.ADF'); self.assertEqual(c['cpu_model'], '68000'); self.assertIn('-f /dev/c/RUN0.CFG', out)

    def test_double_click(self):                # in the desktop: no window, and it is gone again
        self.setup(); out = self.run_('', 'C:\\WB31.UAE'); self.assertIn('UAE.TTP', out); self.assertEqual(self.run_cfg()['kickstart_rom_file'], '/dev/c/KICK/C.BIN')
        self.run_('', 'C:\\DISKS\\GAME-1.ADF'); c = self.run_cfg(); self.assertEqual((c['floppy0'], c['floppy1'], c['joyport1']), ('/dev/c/DISKS/GAME-1.ADF', '/dev/c/DISKS/GAME-2.ADF', 'kbd1'))

    def test_missing(self):
        self.setup(); os.remove(os.path.join(self.d, 'KICK', 'B.ROM'))
        self.run_('idle\nclicktext Workbench 2.04 2\nidle\nexpect Kickstart 2.04 is missing\nkey Return\nidle\nkey ^Q\n')
        self.kick('B.ROM', 37, 175); self.run_('idle\nclicktext Workbench 2.04 2\nidle\nexpect WB204.ADF\nkey Return\nidle\nkey ^Q\n')

    def test_settings(self):
        self.setup(); os.mkdir(os.path.join(self.d, 'HD'))
        self.run_('idle\nclicktext Games\nkey ^N\nidle\nkey Esc\ntype My Amiga\nclicktext 49 kHz\nidle\nclicktext 25 kHz\nidle\nclicktext All, 50\nidle\nclicktext Every second\nidle\nclicktext Fast disk\nclicktext Graphics card\nshot c.ppm\nkey Return\nidle\nexpect My Amiga\nkey ^Q\n')
        t = self.get('AMIGA1.UAE'); self.assertIn('amiga name=My Amiga', t); self.assertIn('sound_output=exact', t); self.assertIn('sound_frequency=24585', t); self.assertIn('gfx_framerate=2', t); self.assertIn('floppy_speed=800', t); self.assertIn('joyport1=kbd1', t); self.assertIn('cpu_compatible=true', t); self.assertIn('gfxcard_size=16\ngfxcard_type=ZorroIII\n', t)
        self.put('AMIGA1.UAE', t + '; amiga drive=HD\n'); self.run_('', 'C:\\AMIGA1.UAE'); self.assertEqual(self.run_cfg()['filesystem2'], 'rw,DH0:Harddisk:/dev/c/HD,0')

    def test_twice(self):                       # a second double click does nothing while the first Amiga is coming; one that runs is asked about
        self.setup(); out = self.run_('idle\nclicktext Workbench 1.3 2\nidle\nexpect Starting Workbench 1.3\nshot a.ppm\nclicktext Workbench 1.3 2\nidle\nkey ^R\nidle\nkey ^Q\n')
        self.assertEqual(out.count('SHEL_WRITE 1'), 1, out)
        out = self.run_('idle\nclicktext Workbench 3.1 2\nidle\nexpect running already\nshot b.ppm\nclicktext No\nidle\nkey ^Q\n', EMU_RUNS='UAE'); self.assertNotIn('SHEL_WRITE 1', out)
        out = self.run_('idle\nclicktext Workbench 3.1 2\nidle\nexpect running already\nkey Return\nidle\nkey ^Q\n', EMU_RUNS='UAE'); self.assertIn('SHEL_WRITE 1', out)

    def test_old_size(self):                    # an earlier version could be made smaller, and remembered it
        self.setup(); self.put('AMIGA.INF', 'window main=100 60 300 180\n'); self.run_('idle\nexpect Settings...\nexpect Kickstarts in KICK\nshot a.ppm\nkey ^Q\n')


if __name__ == '__main__':
    subprocess.run(['cc', '-O2', '-w', '-o', EMU, *glob.glob(SPASM + '/tests/emu/*.c'), '-lm'], check=True)
    names = [a if '.' in a else 'Tests.' + a for a in sys.argv[3:]]
    del sys.argv[1:]
    try:
        r = unittest.TextTestRunner(verbosity=1).run(unittest.defaultTestLoader.loadTestsFromNames(names or ['Tests'], sys.modules['__main__']))
    finally:
        shutil.rmtree(WORK, True)
    sys.exit(not r.wasSuccessful())
