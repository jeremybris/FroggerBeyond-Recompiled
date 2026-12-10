"""strref.py <xbe> <regex>  strings matching and the code addresses that reference them (imm32 anywhere in section 0)"""
import re,struct,sys
d=open(sys.argv[1],'rb').read()
base=struct.unpack_from("<I",d,0x104)[0]; nsec,secs=struct.unpack_from("<II",d,0x11C)
S=[]
for i in range(nsec):
    fl,va,vs,ra,rs,nm=struct.unpack_from("<IIIIII",d,secs-base+i*0x38); S.append((va,vs,ra,rs))
def tova(o):
    for va,vs,ra,rs in S:
        if ra<=o<ra+rs: return va+o-ra
for m in re.finditer(sys.argv[2].encode(),d):
    s=d.rfind(b'\0',0,m.start())+1; e=d.find(b'\0',m.start()); va=tova(s)
    if va is None: continue
    refs=[]
    for v,vs,ra,rs in S:
        blob=d[ra:ra+rs]; i=blob.find(struct.pack('<I',va))
        while i>=0: refs.append(hex(v+i)); i=blob.find(struct.pack('<I',va),i+1)
    print(hex(va),d[s:e][:60],refs[:12])
