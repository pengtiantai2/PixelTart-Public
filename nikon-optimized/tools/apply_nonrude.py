# Generic patcher: replaces WindowTitle._fit_actions in studio.ui_workspace with NEW_SRC from file argv[1]
import struct, marshal, zlib, types, os, shutil, sys
EXE = r'C:/Users/Administrator/AppData/Local/Programs/PixelTart/PixelTart.exe'
MOD = 'studio.ui_workspace'
SRC = open(sys.argv[1], encoding='utf-8').read()
top = compile(SRC, 'studio\\ui_workspace.py', 'exec')
cls = [c for c in top.co_consts if isinstance(c, types.CodeType) and c.co_name == 'WindowTitle'][0]
new_fn = [c for c in cls.co_consts if isinstance(c, types.CodeType) and c.co_name == '_fit_actions'][0]
data = bytearray(open(EXE, 'rb').read())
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
pyz = bytes(data[pabs:pabs+Plen])
toc_off = struct.unpack('>I', pyz[8:12])[0]
ptoc = marshal.loads(pyz[toc_off:])
meta = [m for n, m in ptoc if n == MOD][0]
raw = zlib.decompress(pyz[meta[1]:meta[1]+meta[2]])
co = marshal.loads(raw)
def rep(c):
    changed = [0]
    consts = list(c.co_consts); ch = False
    for i, k in enumerate(consts):
        if isinstance(k, types.CodeType):
            if k.co_qualname == 'WindowTitle._fit_actions':
                consts[i] = new_fn; changed[0] += 1; ch = True
            elif k.co_qualname == 'WindowTitle':
                n2, k2 = rep(k)
                if n2: consts[i] = k2; changed[0] += n2; ch = True
    return (changed[0], c.replace(co_consts=tuple(consts)) if ch else c)
cnt, co2 = rep(co)
assert cnt == 1, cnt
new_raw = marshal.dumps(co2)
out = bytearray(pyz[:17]); toc_new = []
for name, (ispkg, off, ln) in ptoc:
    mraw = zlib.decompress(pyz[off:off+ln]) if ln else b''
    if name == MOD: mraw = new_raw
    comp = zlib.compress(mraw, 9); off2 = len(out); out += comp
    toc_new.append((name, (ispkg, off2, len(comp))))
new_toc_off = len(out); out += marshal.dumps(toc_new)
assert len(out) <= len(pyz), ('pyz overflow', len(out), len(pyz))
out += b'\x00' * (len(pyz) - len(out)); out[8:12] = struct.pack('>I', new_toc_off)
with open(EXE, 'r+b') as f:
    f.seek(pabs); f.write(out)
print('APPLIED', len(out), 'toc', new_toc_off)
