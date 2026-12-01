import csv
import sys
from pathlib import Path
import matplotlib.pyplot as plt

src = Path(sys.argv[1] if len(sys.argv)>1 else 'results.csv')
rows = list(csv.DictReader(src.open()))
for r in rows:
    for key in ('method','N','BS','threads'):
        r[key] = int(r[key])
    for key in ('time','gflops'):
        r[key] = float(r[key])
labels = ['Serial', 'OpenMP', 'Blocked serial', 'Blocked OpenMP']

def plot(exp, x, y, filename, speedup=False):
    fig, ax = plt.subplots()
    for method in range(4):
        data = sorted((r for r in rows if r['experiment']==exp and r['method']==method), key=lambda r:r[x])
        if not data: continue
        values = [r[y] for r in data]
        if speedup:
            baseline = next((r['time'] for r in data if r['threads']==1), None)
            if baseline is None: continue
            values = [baseline/v for v in values]
        ax.plot([r[x] for r in data], values, 'o-', label=labels[method])
    if speedup:
        p=sorted({r['threads'] for r in rows if r['experiment']==exp})
        ax.plot(p,p,'--',label='Ideal')
    ax.set_xlabel({'N':'Matrix size N','BS':'Block size','threads':'Threads'}[x])
    ax.set_ylabel('Speedup' if speedup else {'time':'Time [s]','gflops':'GFLOPS'}[y])
    ax.grid(True, alpha=.3); ax.legend(); fig.tight_layout()
    fig.savefig(src.parent/filename,dpi=200); plt.close(fig)

plot('size','N','time','size_time.png')
plot('size','N','gflops','size_gflops.png')
plot('threads','threads','time','thread_time.png')
plot('threads','threads','time','thread_speedup.png',True)
plot('blocks','BS','gflops','block_gflops.png')
