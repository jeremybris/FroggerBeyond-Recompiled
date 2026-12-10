"""xdis.py <xbe> <va> [count]  disassemble | xdis.py <xbe> find <hexbytes> | xdis.py <xbe> dd <va> [n]"""
import struct, sys
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
d = open(sys.argv[1], "rb").read()
base = struct.unpack_from("<I", d, 0x104)[0]
nsec, secs = struct.unpack_from("<II", d, 0x11C)
S = []
for i in range(nsec):
    fl, va, vs, ra, rs, nm = struct.unpack_from("<IIIIII", d, secs - base + i * 0x38)
    name = d[nm - base: d.index(b"\0", nm - base)].decode()
    S.append((name, va, vs, ra, rs))
def off(va):
    for n, v, vs, ra, rs in S:
        if v <= va < v + rs: return ra + va - v
    raise SystemExit(f"va {va:#x} not in file")
def sec(va):
    for n, v, vs, ra, rs in S:
        if v <= va < v + vs: return n
    return "?"
if sys.argv[2] == "find":
    pat = bytes.fromhex(sys.argv[3])
    for n, v, vs, ra, rs in S:
        blob = d[ra:ra + rs]; i = blob.find(pat)
        while i >= 0:
            print(f"{v + i:#x} {n}"); i = blob.find(pat, i + 1)
elif sys.argv[2] == "dd":
    va = int(sys.argv[3], 16); n = int(sys.argv[4]) if len(sys.argv) > 4 else 8
    for i in range(n):
        x = struct.unpack_from("<I", d, off(va + i * 4))[0]; print(f"{va + i * 4:#x}: {x:#010x} {sec(x)}")
else:
    va = int(sys.argv[2], 16); n = int(sys.argv[3]) if len(sys.argv) > 3 else 40
    md = Cs(CS_ARCH_X86, CS_MODE_32); o = off(va)
    for k, ins in enumerate(md.disasm(d[o:o + n * 15], va)):
        if k >= n: break
        print(f"{ins.address:#x}: {ins.mnemonic} {ins.op_str}")
