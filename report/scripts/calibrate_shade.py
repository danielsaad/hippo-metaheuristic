import subprocess, statistics
B="./bin/parallel_islands"
names={1:"HO",2:"WOA",3:"GWO",4:"SHADE"}
def go(it, n=3, gens=20, topo="graph"):
    p=subprocess.run([B,"-f","8","--gwo",str(n),"--ho",str(n),"--woa",str(n),"--shade",str(n),"-g",str(gens),
        "--gwo-iterations",str(it["GWO"]),"--ho-iterations","60","--woa-iterations",str(it["WOA"]),
        "--shade-iterations",str(it["SHADE"]),"--topology",topo,"--reconfiguration","none","--migration-rate","5"],
        stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True,check=True)
    d={}
    for l in p.stderr.splitlines():
        if l.startswith("TIMING"):
            _,i,ms=l.split(); d.setdefault(names[int(i)],[]).append(float(ms))
    return {k:statistics.median(v[n:]) for k,v in d.items()}
it={"GWO":1000,"WOA":2100,"SHADE":2000}
for r in range(3):
    t=go(it)
    print("round",r,it,{k:round(v,1) for k,v in t.items()},flush=True)
    it["SHADE"]=round(it["SHADE"]*t["HO"]/t["SHADE"])
for topo in ("graph","tree"):
    t=go(it,topo=topo); print("check",topo,it,{k:round(v,1) for k,v in t.items()})
