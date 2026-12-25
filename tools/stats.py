"""Resumo por quadro dos frames.csv. Uso: stats.py a.csv b.csv ..."""
import sys,csv
rows=[r for f in sys.argv[1:] for r in csv.DictReader(open(f))]
k=[c for c in rows[0] if c not in('frame',)]
v={c:sorted(int(r[c]) for r in rows) for c in k}; v['util']=sorted(int(r['instr'])-int(r['idle'])-int(r['polled']) for r in rows)
print(len(rows),'quadros'); q=lambda a,p:a[min(len(a)-1,int(p*len(a)))]
print('%-12s %9s %9s %9s %9s'%('','mediana','p95','p99','max'))
for c in v: print('%-12s %9d %9d %9d %9d'%(c,q(v[c],.5),q(v[c],.95),q(v[c],.99),v[c][-1]))
