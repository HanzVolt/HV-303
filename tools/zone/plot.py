import json, numpy as np, matplotlib; matplotlib.use('Agg'); import matplotlib.pyplot as plt
from matplotlib.colors import ListedColormap
z=json.load(open('zone_classes.json')); d=json.load(open('zone_sweep.json'))
R=[0,10,20,30,40,50,56,63,70,80,90,100,110,118,127]; C=[0,10,20,35,50,65,80,90,100,110,127]; M=['O','D28','D48','D68']
NM={'O':'ORIGINAL','D28':'DEVILFISH drive 28','D48':'DEVILFISH drive 48','D68':'DEVILFISH drive 68'}
code={'S':0,'X':1,'H':2,'L':3}; cm=ListedColormap(['#9fd59f','#3f6fd8','#e8453c','#e0b000'])
fig,ax=plt.subplots(1,4,figsize=(22,6))
for a,m in zip(ax,M):
    g=np.array([[code[z[f'{m} {r} {c}'][0]] for c in C] for r in R])
    a.imshow(g,cmap=cm,vmin=0,vmax=3,origin='lower',aspect='auto'); a.set_xticks(range(len(C))); a.set_xticklabels(C); a.set_yticks(range(len(R))); a.set_yticklabels(R)
    a.set_xlabel('CUTOFF'); a.set_ylabel('RESO'); a.set_title(NM[m]); a.axhline(7.5,color='k',lw=1,ls='--')
fig.suptitle('HV-303 RADIO zone map: green SAFE, blue EXTREME-GOOD, red HARSH, yellow LOUD (dashed: the sustained ceiling, RESO 63)')
plt.tight_layout(); plt.savefig('zone-map.png',dpi=70)
fig,ax=plt.subplots(2,4,figsize=(22,10))
for j,m in enumerate(M):
    for i,(k,lab,vmin,vmax) in enumerate((('r1','R1 p90 (dB), median of 24 contexts',-40,20),('low','40-250 Hz share (dB), median',-20,0))):
        g=np.array([[np.median([v[k] for kk,v in d.items() if kk.startswith(f'{m} {r} {c} ')]) for c in C] for r in R])
        im=ax[i,j].imshow(g,origin='lower',aspect='auto',vmin=vmin,vmax=vmax,cmap='coolwarm' if k=='r1' else 'viridis'); ax[i,j].set_xticks(range(len(C))); ax[i,j].set_xticklabels(C); ax[i,j].set_yticks(range(len(R))); ax[i,j].set_yticklabels(R)
        ax[i,j].set_title(f'{NM[m]}: {lab}',fontsize=9); plt.colorbar(im,ax=ax[i,j])
plt.tight_layout(); plt.savefig('zone-metrics.png',dpi=60)
