#!/usr/bin/env python3
"""Would src/battery.c still match as a file per subsystem?

    tools/vc5/splittest.py

For each subsystem of data/battery_subsystems.txt: a copy of battery.c in .work/split where the functions of all others are
only declared, compiled and compared with the game. It prints the functions that stop matching. src/ does not change.
"""
import collections, os, re, subprocess
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
R = Path(__file__).resolve().parents[2]; os.chdir(R); W = R / '.work/split'; W.mkdir(parents=True, exist_ok=True)
sub={};cur=''
for l in open('data/battery_subsystems.txt'):
    if l.startswith('## '): cur=l[3:].strip()
    elif l[0]!='#':
        for w in l.split(): sub[w]=cur
t=open('src/battery.c',encoding='latin-1').read()
blank=re.sub(r'/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])+\'',lambda m:re.sub(r'[^\n]',' ',m[0]),t,flags=re.S)
F=[]
for m in re.finditer(r'^(?!extern|typedef|struct|#|\s)[^\n;{}=]*?\b(\w+) ?\((?:[^;{}])*?\)\s*?\n\{.*?^\}',blank,re.M|re.S):
    if m[1] in sub: F.append((m[1],m.start(),m.end(),t.index('{',m.start())))
addr={}
for m in re.finditer(r'^/\* (0x[0-9a-f]+)[: ]',t,re.M):
    f=next((x for x in F if x[1]>m.start()),None)
    if f: addr[f[0]]=m[1]
want=sum(1 for n in sub if re.search(r'^[^\n;]*\b%s ?\([^;]*?\)\s*\n\{'%n,blank,re.M))
print(len(F),'functions found, about',want)
for h in list(R.glob('src/*.h')): (W/h.name).write_bytes(h.read_bytes())
groups=collections.defaultdict(list)
for f in F: groups[sub[f[0]]].append(f)
def job(a):
    k,(g,fs)=a; keep={f[0] for f in fs}; out=[];last=0
    for n,s,e,b in F:
        if n in keep: continue
        out.append(t[last:b].rstrip()+';'); last=e
    out.append(t[last:]); (W/f's{k}.c').write_text(''.join(out),encoding='latin-1')
    r=subprocess.run([str(R/'tools/vc5/cl.sh'),'/nologo','/c','/O2',f'/FoS{k}.OBJ',f's{k}.c'],cwd=W,capture_output=True,text=True,encoding='latin-1').stdout
    err=re.findall(r'.* error .*',r)
    if err: return g,len(fs),None,err[:3]
    o=subprocess.run([str(R/'.work/venv/bin/python'),str(R/'tools/vc5/objmatch.py'),'--list',str(W/f'S{k}.OBJ')],input='\n'.join(f'{f[0]} {addr[f[0]]}' for f in fs if f[0] in addr),capture_output=True,text=True).stdout
    bad=re.findall(r'^(?!MATCH|#)\w+ +0x\w+ +_?@?(\w+)',o,re.M)
    return g,len(fs),len(re.findall(r'^MATCH',o,re.M)),bad
for p in W.glob('S*.OBJ'): p.unlink()
with ThreadPoolExecutor(4) as ex: res=list(ex.map(job,enumerate(groups.items())))
for r in res: print(r)
print('match',sum(r[2] or 0 for r in res),'of',sum(r[1] for r in res))
