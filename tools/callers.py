"""callers.py <addr>... : call/jump sites of each address with the enclosing function and its callers count"""
import json,sys
x=json.load(open("analysis/disasm/xrefs.json")); fs=json.load(open("analysis/disasm/functions.json"))
fs=[(int(f["start"],16),int(f["end"],16),f) for f in fs]
def fn(v):
    for s,e,f in fs:
        if s<=v<e: return f
for a in sys.argv[1:]:
    t=int(a,16)
    for r in x:
        if int(r["to"],16)==t and r["type"] in("call","jump","data_imm","data_read"):
            f=fn(int(r["from"],16))
            print(a, r["type"], r["from"], "in", f["start"] if f else "?", "called_by", (f.get("called_by",[])[:5] if f else ""))
