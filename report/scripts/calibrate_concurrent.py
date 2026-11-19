import subprocess, statistics
B="./bin/parallel_islands"
names={1:"HO",2:"WOA",3:"GWO"}
def go(f, g_it, w_it, topo, n=4, gens=20):
    p=subprocess.run([B,"-f",str(f),"--gwo",str(n),"--ho",str(n),"--woa",str(n),"-g",str(gens),
        "--gwo-iterations",str(g_it),"--ho-iterations","60","--woa-iterations",str(w_it),
        "--topology",topo,"--reconfiguration","none","--migration-rate","5"],
        stdout=subprocess.DEVNULL,stderr=subprocess.PIPE,text=True,check=True)
    d={}
    for l in p.stderr.splitlines():
        if l.startswith("TIMING"):
            _,i,ms=l.split(); d.setdefault(names[int(i)],[]).append(float(ms))
    return {k:statistics.median(v[n:]) for k,v in d.items()}  # drop gen-0 (initialization)
start={1:(1160,11700),3:(1120,7000),11:(1120,7000),12:(1130,6800),2:(1900,5600),18:(2200,2840)}
fn={1:"Sphere",3:"Rastrigin",11:"Ackley",12:"Griewank",2:"Rosenbrock",18:"Eggholder"}
for f,(g,w) in start.items():
    for topo in ["graph","tree"]:
        for _ in range(2):
            t=go(f,g,w,topo)
            g=round(g*t["HO"]/t["GWO"]); w=round(w*t["HO"]/t["WOA"])
        t=go(f,g,w,topo)
        print(f"{fn[f]:10s} {topo:5s} GWO={g:5d} WOA={w:6d} | per-generation ms HO={t['HO']:.1f} GWO={t['GWO']:.1f} WOA={t['WOA']:.1f}",flush=True)
