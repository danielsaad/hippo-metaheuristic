import subprocess, time, sys
B="/Users/mauricioayalarincon/hippo-metaheuristic/bin/parallel_islands"
G=20
def run(opt, f, it, reps=3):
    best=1e9
    for _ in range(reps):
        t=time.perf_counter()
        subprocess.run([B,"-f",str(f),f"--{opt}","1","-g",str(G),f"--{opt}-iterations",str(it),
                        "--reconfiguration","none","--migration-rate","100000"],
                       stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,check=True)
        best=min(best,time.perf_counter()-t)
    return best
base={"ho":60,"gwo":600,"woa":2000}
funcs={1:"Sphere(30)",3:"Rastrigin(30)",11:"Ackley(30)",12:"Griewank(30)",2:"Rosenbrock(5)",18:"Eggholder(2)"}
print("func,opt,us_per_iter,gwo_iters,woa_iters")
for f,name in funcs.items():
    per={}
    for o,I in base.items():
        t1=run(o,f,I); t2=run(o,f,2*I)
        per[o]=(t2-t1)/((G+1)*I)
    g=60*per["ho"]/per["gwo"]; w=60*per["ho"]/per["woa"]
    print(f"{name}: us/iter HO={per['ho']*1e6:.1f} GWO={per['gwo']*1e6:.2f} WOA={per['woa']*1e6:.2f} -> GWO={g:.0f} WOA={w:.0f}",flush=True)
