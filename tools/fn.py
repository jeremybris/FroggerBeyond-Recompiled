import json,sys
fs=json.load(open(sys.argv[1]))
for a in sys.argv[2:]:
    v=int(a,16)
    for x in fs:
        if int(x["start"],16)<=v<int(x["end"],16): print(a,x["start"],x["end"],x.get("called_by",[])[:6])
