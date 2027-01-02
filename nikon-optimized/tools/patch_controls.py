# Title bar controls stay operable while a photo is being read/detected:
#  1) studio.ui MainWindow._select: self.top is no longer added to the widgets disabled during loading.
#  2) studio.ui MainWindow.closeEvent: ignore the busy guard so the close button closes the window while loading.
import struct, marshal, zlib, types, dis, sys
SRC_EXE = r'C:/Users/Administrator/AppData/Local/Programs/PixelTart/PixelTart.exe'
OUT_EXE = sys.argv[1]
MOD = 'studio.ui'

new_lc_src = "def _f(xs):\n    return [w for w in xs if w is not None and w.isEnabled()]\n"
m = compile(new_lc_src, 'studio\\ui.py', 'exec')
f = [c for c in m.co_consts if isinstance(c, types.CodeType)][0]
new_lc = [c for c in f.co_consts if isinstance(c, types.CodeType)][0]
assert new_lc.co_name == '<listcomp>' and new_lc.co_freevars == () and new_lc.co_varnames == ('.0', 'w')

data = open(SRC_EXE, 'rb').read()
ci = data.rfind(b'MEI\x0c\x0b\x0a\x0b\x0e')
magic, pkgLen, tocOff, tocLen, pyvers, pylib = struct.unpack('>8sIIII64s', data[ci:ci+88])
cs = ci - pkgLen + 88
toc = data[cs+tocOff:cs+tocOff+tocLen]
entries = []; pos = 0
while pos + 18 <= len(toc):
    el, off, cl, ul, flag, typ = struct.unpack('>IIIIBB', toc[pos:pos+18])
    if el == 0: break
    entries.append((toc[pos+18:pos+el].rstrip(b'\x00').decode('latin1'), typ, off, cl)); pos += el
pyz_e = [e for e in entries if e[1] == ord('z')][0]
pabs = cs + pyz_e[2]; Plen = pyz_e[3]
pyz = data[pabs:pabs+Plen]
toc_off = struct.unpack('>I', pyz[8:12])[0]
ptoc = marshal.loads(pyz[toc_off:])
meta = [m for n, m in ptoc if n == MOD][0]
raw = zlib.decompress(pyz[meta[1]:meta[1]+meta[2]])
co = marshal.loads(raw)

def find_all(c, name, line=None):
    res = []
    for k in c.co_consts:
        if isinstance(k, types.CodeType):
            if k.co_name == name and (line is None or k.co_firstlineno == line): res.append(k)
            res += find_all(k, name, line)
    return res
def repl(c, target, new):
    consts = list(c.co_consts); ch = False
    for i, k in enumerate(consts):
        if k is target:
            consts[i] = new; ch = True
        elif isinstance(k, types.CodeType):
            nk = repl(k, target, new)
            if nk is not k:
                consts[i] = nk; ch = True
    return c.replace(co_consts=tuple(consts)) if ch else c

# ---- patch 1: _select keeps self.top out of _read_controls ----
s = find_all(co, '_select', 770)[0]
ins = {x.offset: x for x in dis.get_instructions(s)}
assert ins[954].opname == 'LOAD_DEREF' and ins[954].argval == 'self'
assert ins[956].opname == 'LOAD_ATTR' and ins[956].argval == 'top'
assert ins[966].offset - 956 == 10
assert s.co_consts[0] is None
code = bytearray(s.co_code)
code[954] = 100; code[955] = 0          # LOAD_CONST 0 (None)
for off in range(956, 966, 2):
    code[off] = 9; code[off+1] = 0      # NOP
old_lc = [k for k in s.co_consts if isinstance(k, types.CodeType) and k.co_name == '<listcomp>'][0]
assert old_lc.co_firstlineno == 802
new_lc2 = new_lc.replace(co_firstlineno=old_lc.co_firstlineno, co_qualname=old_lc.co_qualname,
                         co_name=old_lc.co_name, co_filename=old_lc.co_filename)
consts = list(s.co_consts)
consts[consts.index(old_lc)] = new_lc2
s2 = s.replace(co_code=bytes(code), co_consts=tuple(consts))
co = repl(co, s, s2)

# ---- patch 2: closeEvent always skips the busy guard ----
ce = find_all(co, 'closeEvent', 2613)[0]
ins = {x.offset: x for x in dis.get_instructions(ce)}
i162 = ins[162]
assert i162.opname == 'POP_JUMP_FORWARD_IF_FALSE' and i162.argval == 250
cb = bytearray(ce.co_code)
cb[162] = dis.opmap['JUMP_FORWARD']
ce2 = ce.replace(co_code=bytes(cb))
co = repl(co, ce, ce2)

raw2 = marshal.dumps(co)
# ---- sanity on the patched module ----
chk = marshal.loads(raw2)
s_chk = find_all(chk, '_select', 770)[0]
d = {x.offset: x for x in dis.get_instructions(s_chk)}
assert d[954].opname == 'LOAD_CONST' and d[954].argval is None
assert d[966].opname == 'LOAD_DEREF'
lc_chk = [k for k in s_chk.co_consts if isinstance(k, types.CodeType) and k.co_name == '<listcomp>'][0]
assert any(x.opname == 'POP_JUMP_BACKWARD_IF_NONE' for x in dis.get_instructions(lc_chk)), 'filter missing'
ce_chk = find_all(chk, 'closeEvent', 2613)[0]
d2 = {x.offset: x for x in dis.get_instructions(ce_chk)}
assert d2[162].opname == 'JUMP_FORWARD' and d2[162].argval == 250

# ---- rebuild PYZ ----
out = bytearray(pyz[:17]); toc_new = []
for name, (ispkg, off, ln) in ptoc:
    mraw = zlib.decompress(pyz[off:off+ln]) if ln else b''
    if name == MOD: mraw = raw2
    comp = zlib.compress(mraw, 9); off2 = len(out); out += comp
    toc_new.append((name, (ispkg, off2, len(comp))))
new_toc_off = len(out); out += marshal.dumps(toc_new)
assert len(out) <= len(pyz), (len(out), len(pyz))
out += b'\x00' * (len(pyz) - len(out)); out[8:12] = struct.pack('>I', new_toc_off)
exe = bytearray(data); exe[pabs:pabs+Plen] = out
open(OUT_EXE, 'wb').write(exe)
print('PATCHED', OUT_EXE, 'pyz', len(pyz), '->', new_toc_off, 'toc', len(out) - new_toc_off)
