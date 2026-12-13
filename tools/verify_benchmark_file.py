"""Query-file benchmark regressions, independent of the production executable.
python tools/verify_benchmark_file.py project_dir gcc.exe build_dir [clang.exe]
All fixtures, logs and test executables are written below build_dir.
"""
from pathlib import Path
import csv,json,os,subprocess,sys,time

project=Path(sys.argv[1]).resolve();gcc=Path(sys.argv[2]).resolve();build=Path(sys.argv[3]).resolve()
build.mkdir(parents=True,exist_ok=True);tests=project/'tests';cases=[]
sources=['members/A/src/loader.c','members/A/src/tokenizer.c','members/B/src/Index.c','members/B/src/persistence.c','members/B/src/index_stats.c','members/C/src/query_tokenizer.c','members/C/src/search.c','src/abc_adapter.c','src/system.c','src/report.c','src/benchmark.c','src/interface.c']
base=['-std=c11','-Wall','-Wextra','-Wpedantic','-Werror','-Iinclude','-I'+str(tests)]
old_fields='query,round,method,repetitions,seconds_per_query,matches,ranking,documents,unique_terms,top_k,clock_ticks_per_second,output_fields,queries_per_second'.split(',')

def run(name,args,env=None):
    start=time.perf_counter()
    p=subprocess.run([str(x) for x in args],cwd=project,env=env,capture_output=True,text=True,encoding='utf-8',errors='replace')
    output=p.stdout+p.stderr;(build/(name+'.txt')).write_text(output,encoding='utf-8')
    good=p.returncode==0 and 'ERROR: AddressSanitizer' not in output and 'runtime error:' not in output
    cases.append({'name':name,'passed':good,'exit_code':p.returncode,'seconds':time.perf_counter()-start})
    (build/'SUMMARY.json').write_text(json.dumps(cases,indent=2),encoding='utf-8')
    if not good:raise RuntimeError(name+' failed: '+str(build/(name+'.txt')))
    print('PASS',name,flush=True)

def check_csv(directory):
    for filename,queries,ranking in [('file_bm25.csv',{'17':'SoLaR, "wind"!','42':'zzzznomatchword'},'BM25'),('file_tf.csv',{'17':'SoLaR, "wind"!','42':'zzzznomatchword'},'TF'),('grow.csv',{str(i):"'+zzzznomatchword" for i in range(1,10)},'TF'),('long.csv',{'9':'a'*65536},'TF')]:
        with (directory/filename).open(newline='',encoding='utf-8') as f:
            reader=csv.DictReader(f);rows=list(reader);assert reader.fieldnames==old_fields+['query_id']
        assert len(rows)==len(queries)*10
        assert {(r['query_id'],r['round'],r['method']) for r in rows}=={(i,str(round),m) for i in queries for round in range(1,6) for m in ['linear','indexed']}
        for r in rows:
            assert r['query']==queries[r['query_id']] and r['ranking']==ranking
            assert r['documents']=='3' and r['unique_terms']=='3' and r['top_k']=='10' and r['output_fields']=='ID_score'
            assert int(r['repetitions'])>0 and float(r['seconds_per_query'])>=0 and float(r['queries_per_second'])>=0
            assert int(r['matches'])==(3 if r['query_id']=='17' and filename.startswith('file_') else 0)
    with (directory/'legacy.csv').open(newline='',encoding='utf-8') as f:
        reader=csv.DictReader(f);rows=list(reader);assert reader.fieldnames==old_fields and len(rows)==50
    assert set(r['query'] for r in rows)=={'subject','aaj','zzzznonexistentbenchmarkword','space energy wind','SPACE space, energy!'}
    print('PASS CSV oracle',directory.name,flush=True)

variants=[('GCC',gcc,['-O2'],False,None),('UBSAN',gcc,['-O1','-g','-fsanitize=undefined','-fsanitize-trap=undefined'],False,None)]
if len(sys.argv)>4:
    cc=Path(sys.argv[4]).resolve();env=os.environ.copy();env['PATH']=str(cc.parent)+os.pathsep+env.get('PATH','')
    env['ASAN_OPTIONS']='detect_leaks=0:halt_on_error=1:allocator_may_return_null=1:detect_stack_use_after_return=1:symbolize=1'
    env['UBSAN_OPTIONS']='halt_on_error=1:print_stacktrace=1';env['ASAN_SYMBOLIZER_PATH']=str(cc.parent/'llvm-symbolizer.exe')
    flags=['-O1','-g','-fno-omit-frame-pointer','-fsanitize=address,undefined','-fno-sanitize-recover=all']
    variants.extend([('ASAN',cc,flags,False,env),('ASAN_GUARD',cc,flags,True,env)])
for name,cc,flags,guard,env in variants:
    directory=build/name;directory.mkdir(exist_ok=True);exe=build/(name+'.exe')
    if guard:
        objects=[]
        for i,source in enumerate(sources):
            obj=build/f'guard_{i}.o';run('GUARD_OBJ_'+str(i),[cc,*base,*flags,'-include',tests/'hooks.h','-c',source,'-o',obj],env);objects.append(obj)
        run('BUILD_'+name,[cc,*base,*flags,'-DBENCHMARK_GUARD',*objects,tests/'test_benchmark_file.c',tests/'memory.c','-lm','-o',exe],env)
    else:run('BUILD_'+name,[cc,*base,*flags,*sources,tests/'test_benchmark_file.c','-lm','-o',exe],env)
    run(name,[exe,directory],env);check_csv(directory)
print('ALL QUERY-FILE BENCHMARK REGRESSIONS PASSED',flush=True)
