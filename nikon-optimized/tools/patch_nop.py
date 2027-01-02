import struct, marshal, zlib, types, dis, os, shutil

EXE = r'C:/Users/Administrator/AppData/Local/Programs/PixelTart/PixelTart.exe'
data = bytearray(open(EXE, 'rb').read())
ci = data.rfind(b'MEI\x0c\x0b\x0a\x0b\x0e')
magic, pkgLen, tocOff, tocLen, pyvers, pylib = struct.unpack('>8sIIII64s', data[ci:ci+88])
cs = ci - pkgLen + 88
toc = bytes(data[cs+tocOff:cs+tocOff+tocLen])
entries = []; pos = 0
while pos+18 <= len(toc):
    el, off, cl, ul, flag, typ = struct.unpack('>IIIIBB', toc[pos:pos+18])
    if el == 0: break
    name = toc[pos+18:pos+el].rstrip(b'\x00').decode('latin1')
    entries.append((name, typ, off, cl)); pos += el
pyz_e = [e for e in entries if e[1] == ord('z')][0]
pabs = cs + pyz_e[2]; Plen = pyz_e[3]
pyz = bytes(data[pabs:pabs+Plen])
toc_off = struct.unpack('>I', pyz[8:12])[0]
ptoc = marshal.loads(pyz[toc_off:])

target = None
for name, meta in ptoc:
    if name == 'studio.ui': target = meta
assert target, 'studio.ui not found'
ispkg, toff, tlen = target
orig_comp = pyz[toff:toff+tlen]
raw = zlib.decompress(orig_comp)
co = marshal.loads(raw)

def find_code(c, nm):
    for x in c.co_consts:
        if isinstance(x, types.CodeType):
            if x.co_name == nm: return x
            r = find_code(x, nm)
            if r: return r
    return None

lock = find_code(co, '_locking')
assert lock, '_locking missing'
names = lock.co_names
print('names', names)
ins = list(dis.get_instructions(lock))
# locate sequence: LOAD_FAST self / LOAD_ATTR top / LOAD_METHOD setEnabled / LOAD_FAST value / UNARY_NOT / PRECALL 1 / CALL 1 / POP_TOP
start = end = None
for i in range(len(ins)-7):
    a = ins[i:i+8]
    if (a[0].opname == 'LOAD_FAST' and a[0].arg == 0 and
        a[1].opname == 'LOAD_ATTR' and names[a[1].arg] == 'top' and
        a[2].opname in ('LOAD_METHOD','LOAD_ATTR') and names[a[2].arg] == 'setEnabled' and
        a[3].opname == 'LOAD_FAST' and a[3].arg == 1 and
        a[4].opname == 'UNARY_NOT' and a[5].opname == 'PRECALL' and
        a[6].opname == 'CALL' and a[7].opname == 'POP_TOP'):
        start = a[0].offset; end = a[7].offset + 2
        break
assert start is not None, 'sequence not found'

code_bytes = bytearray(lock.co_code)
n = end - start
print('patching bytes', start, end, 'len', n, 'orig', bytes(code_bytes[start:end]).hex())
code_bytes[start:end] = bytes([9, 0]) * (n // 2)   # NOP x (n/2)
new_lock = lock.replace(co_code=bytes(code_bytes))

def rep(c):
    consts = list(c.co_consts); ch = False
    for i, x in enumerate(consts):
        if isinstance(x, types.CodeType):
            if x.co_name == '_locking':
                consts[i] = new_lock; ch = True
            else:
                n2 = rep(x)
                if n2 is not x: consts[i] = n2; ch = True
    return c.replace(co_consts=tuple(consts)) if ch else c
new_co = rep(co)
new_raw = marshal.dumps(new_co)
for lvl in (9, 6):
    comp = zlib.compress(new_raw, lvl)
    print('level', lvl, 'new comp', len(comp), 'orig comp', len(orig_comp), 'fits', len(comp) <= len(orig_comp))
comp = zlib.compress(new_raw, 9)
assert len(comp) <= len(orig_comp), 'compressed block grew beyond original slot'
# write back same slot, zero-padded; TOC untouched
newpyz = bytearray(pyz)
newpyz[toff:toff+tlen] = comp + b'\x00' * (tlen - len(comp))
# verify decompress
chk = zlib.decompress(bytes(newpyz[toff:toff+tlen]))
ccc = marshal.loads(chk)
lk = find_code(ccc, '_locking')
print('verify ok, new code len', len(lk.co_code), 'nop run', bytes(lk.co_code[start:start+math_min(n,16)]).hex() if False else 'n/a')
bak = EXE + '.bak_nop'
if not os.path.exists(bak): shutil.copy2(EXE, bak)
with open(EXE, 'r+b') as f:
    f.seek(pabs); f.write(newpyz)
print('WROTE_OK')
