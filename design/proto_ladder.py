# Prototype: linear diode-ladder core (TS1 topology, C18/C ratio) discretised two ways; find oscillation threshold k vs ring freq
import numpy as np, math
r1=0.033/0.018
def sim(G, k, scheme, n=6000, os=2):
    v=np.zeros(4); out=[]
    for i in range(n):
        x = 1e-3 if i==0 else 0.0
        for s in range(os):
            u = x - k*2*v[3]
            if scheme=='jac':
                d0=u; d1=v[0]-v[1]; d2=v[1]-v[2]; d3=v[2]-v[3]; d4=v[3]
                v[0]+=G*r1*(d0-d1); v[1]+=G*(d1-d2); v[2]+=G*(d2-d3); v[3]+=G*(d3-2*d4)
            else:
                v[0]+=G*r1*(u-(v[0]-v[1]))
                v[1]+=G*((v[0]-v[1])-(v[1]-v[2]))
                v[2]+=G*((v[1]-v[2])-(v[2]-v[3]))
                v[3]+=G*((v[2]-v[3])-2*v[3])
        out.append(v[3])
    out=np.array(out); a=np.abs(out[-2000:]).max(); b=np.abs(out[2000:4000]).max()
    return a/b if b>0 else 0
def thresh(G,scheme):
    lo,hi=0.0,60.0
    for _ in range(25):
        m=(lo+hi)/2; g=sim(G,m,scheme)
        if g>1: hi=m
        else: lo=m
    return lo
for f in (100,500,1000,2500,5000,8000,10000):
    G=2*math.pi*f/1.631/(2*44100)
    print(f, round(G,4), 'gs', round(thresh(G,'gs')*2,2), 'jac', round(thresh(G,'jac')*2,2))
