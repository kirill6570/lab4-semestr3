from pathlib import Path
import subprocess,random,itertools,json
p=Path(__file__).resolve().parents[1];log={};count=0

def run(lang,task,data,ok=True):
 global count
 cmd=[str(p/'bin'/('lab4_'+lang))]+([] if task is None else [str(task)])
 r=subprocess.run(cmd,input=data,text=True,capture_output=True,timeout=30);count+=1
 if ok: assert r.returncode==0,(cmd,r.stderr)
 else: assert r.returncode!=0,cmd
 return r.stdout+r.stderr
for lang in ['cpp','go']:
 out=run(lang,'--self-test','');assert 'SELF_TEST_OK' in out
 for task,name in [(1,'race'),(2,'bank'),(3,'banker')]:
  out=run(lang,task,(p/'examples'/f'{name}.in').read_text())
  (p/'examples'/f'{name}_{lang}.txt').write_text(out)
  if task==1:
   for s in ['Mutex','Semaphore','Barrier','SpinLock','SpinWait','Monitor']:assert s in out
   assert out.count('событий=80')==6
  elif task==2:assert out.count('300.30 руб.')==2
  else:assert 'P1 P3 P4 P0 P2' in out and 'WAIT_UNSAFE' in out and 'GRANTED' in out
 out=run(lang,None,'1\n1\n2\n1\n2\n0\n3\n2\n2\n2026-01-01\n2026-12-31\n3\n1\n0\n0\n')
 assert 'Результаты совпадают' in out and 'Безопасная последовательность' in out
 for data in ['1\n0\n1\n','0\n0\n2\n','0\n1\n2\n2\n2025-02-29\n2026-01-01\n','0\n1\n2\n2\n2026-02-01\n2026-01-01\n']:
  run(lang,1 if data.startswith('1\n0') else 2,data,False)
 # Крупный сгенерированный массив, замеры берутся с реального исполнения.
 out=run(lang,2,'200000\n4\n2\n2\n2026-01-01\n2026-12-31\n');assert 'Результаты совпадают' in out
 (p/'examples'/f'bank_large_{lang}.txt').write_text(out)
rng=random.Random(2026)
for case in range(15):
 n=rng.randint(0,50);workers=rng.choice([1,2,4,64]);op=rng.randint(1,4);data=[];total=0
 for i in range(n):
  month=rng.choice([1,2,3]);day=rng.randint(1,28);kind=rng.randint(1,4);cents=rng.randint(0,999999)
  data += [f'Тест {i}','4000000000000001',f'2026-{month:02}-{day:02}',str(kind),f'{cents//100}.{cents%100:02}']
  if kind==op and month==2:total+=cents
 s='\n'.join([str(n),str(workers),'1']+data+[str(op),'2026-02-01','2026-02-28'])+'\n'
 expected=f'{total//100}.{total%100:02} руб.'
 for lang in ['cpp','go']:assert run(lang,2,s).count(expected)==2
for case in range(20):
 n=rng.randint(1,5);m=rng.randint(1,3);a=[[rng.randint(0,2) for _ in range(m)] for _ in range(n)];mx=[[x+rng.randint(0,4) for x in row] for row in a];av=[rng.randint(0,3) for _ in range(m)]
 def safe(order):
  w=av.copy()
  for i in order:
   if any(mx[i][j]-a[i][j]>w[j] for j in range(m)):return False
   w=[w[j]+a[i][j] for j in range(m)]
  return True
 expected=any(safe(order) for order in itertools.permutations(range(n)))
 lines=['2',str(n),str(m),' '.join(map(str,av))]+[' '.join(map(str,row)) for row in a+mx]+['0']
 for lang in ['cpp','go']:
  out=run(lang,3,'\n'.join(lines)+'\n');assert ('Безопасная последовательность:' in out)==expected,(a,mx,av,out)
result={'status':'passed','process_runs':count,'random_bank_cases_per_language':15,'banker_states_checked_by_exhaustive_permutations_per_language':20,'languages':['cpp','go']}
(p/'examples'/'verification.json').write_text(json.dumps(result,ensure_ascii=False,indent=2)+'\n');print(result)
