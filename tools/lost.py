"""Quadros perdidos por vaga (sem os 2 primeiros): lost.py vaga..."""
import csv,sys
for k in sys.argv[1:]:
    r=list(csv.DictReader(open('data_local/emu%s/res/log.csv'%k)))[2:];b=[x for x in r if int(x['vblanks'])>1]
    print('vaga',k,'quadros',len(r),'perdidos',len(b))
    for x in b:print('  ',x['frame'],' '.join('%s=%.1f'%(c[:-3],int(x[c])/1000) for c in x if c.endswith('_us')),'vb',x['vblanks'],'chr',x['chr_bytes'],'lidos',x['sd_reads'],'tiles',x['tiles_up'])
