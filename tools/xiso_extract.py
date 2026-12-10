"""Minimal XDVDFS (Xbox disc image) lister/extractor. Usage: xiso_extract.py <iso> [outdir]"""
import os, struct, sys
SECTOR = 2048
MAGIC = b"MICROSOFT*XBOX*MEDIA"
BASES = (0, 0x18300000, 0x0FD90000, 0x02080000, 0x89D80000)

def find_base(f):
    for b in BASES:
        f.seek(b + 32 * SECTOR)
        if f.read(20) == MAGIC:
            return b
    raise SystemExit("no XDVDFS volume descriptor found")

def walk(f, base, sector, size, path, out):
    if size == 0:
        return
    f.seek(base + sector * SECTOR)
    table = f.read(size)
    stack, seen = [0], set()
    while stack:
        off = stack.pop()
        if off in seen or off + 14 > len(table):
            continue
        seen.add(off)
        l, r, sec, sz, attr, nlen = struct.unpack_from("<HHIIBB", table, off)
        if l == 0xFFFF:
            continue
        name = table[off + 14: off + 14 + nlen].decode("latin-1")
        if l: stack.append(l * 4)
        if r: stack.append(r * 4)
        p = path + "/" + name if path else name
        if attr & 0x10:
            out.append((p, None, 0, 0))
            walk(f, base, sec, sz, p, out)
        else:
            out.append((p, sec, sz, attr))

def main():
    iso = sys.argv[1]
    outdir = sys.argv[2] if len(sys.argv) > 2 else None
    with open(iso, "rb") as f:
        base = find_base(f)
        f.seek(base + 32 * SECTOR + 20)
        root_sec, root_size = struct.unpack("<II", f.read(8))
        print(f"# partition base 0x{base:X} root sector {root_sec} size {root_size}")
        out = []
        walk(f, base, root_sec, root_size, "", out)
        total = 0
        for p, sec, sz, attr in sorted(out):
            if sec is None:
                if outdir: os.makedirs(os.path.join(outdir, p), exist_ok=True)
                continue
            total += sz
            print(f"{sz:>12} {p}")
            if outdir:
                dst = os.path.join(outdir, p)
                os.makedirs(os.path.dirname(dst) or ".", exist_ok=True)
                f.seek(base + sec * SECTOR)
                with open(dst, "wb") as o:
                    left = sz
                    while left:
                        chunk = f.read(min(left, 1 << 22))
                        if not chunk: break
                        o.write(chunk); left -= len(chunk)
        print(f"# {len(out)} entries, {total} bytes")
main()
