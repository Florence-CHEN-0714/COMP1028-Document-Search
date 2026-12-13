"""Regression suite for the narrow SYSTEM semantic-validation review.
python tools/verify_snapshot_review.py project_dir gcc.exe build_dir [clang.exe]
Works with the development tree or the separately packaged core submission.
"""
from pathlib import Path
import json,os,subprocess,sys
tests=Path(__file__).resolve().parents[1]/'tests'
project=Path(sys.argv[1]).resolve();gcc=Path(sys.argv[2]).resolve();build=Path(sys.argv[3]).resolve()
build.mkdir(parents=True,exist_ok=True)
sources=['members/A/src/loader.c','members/A/src/tokenizer.c','members/B/src/Index.c','members/B/src/persistence.c','members/B/src/index_stats.c','members/C/src/query_tokenizer.c','members/C/src/search.c','src/abc_adapter.c','src/system.c','src/report.c','src/benchmark.c','src/interface.c']
base=['-std=c11','-Wall','-Wextra','-Wpedantic','-Werror','-Iinclude','-I'+str(tests)]
cases=[]
def run(name,args,env=None,check_paths=False):
    result=subprocess.run([str(a) for a in args],cwd=project,env=env,capture_output=True,text=True,encoding='utf-8',errors='replace')
    output=result.stdout+result.stderr;(build/(name+'.txt')).write_text(output,encoding='utf-8')
    good=result.returncode==0 and 'ERROR: AddressSanitizer' not in output and 'runtime error:' not in output
    if check_paths:
        fixtures=Path(args[1])
        normalized=output.replace('\\','/')
        good=good and all((fixtures/(filename+suffix)).as_posix() in normalized for filename in ['conflict.snapshot','conflict.csv','conflict.idx'] for suffix in ['.tmp','.bak'])
    cases.append({'name':name,'passed':good,'exit_code':result.returncode})
    (build/'SUMMARY.json').write_text(json.dumps(cases,indent=2),encoding='utf-8')
    if not good:raise RuntimeError(name+' failed; see '+str(build/(name+'.txt')))
    print('PASS',name,flush=True)
for name,extra in [('GCC', ['-O2']),('UBSAN',['-O1','-g','-fsanitize=undefined','-fsanitize-trap=undefined'])]:
    exe=build/(name+'.exe');fixtures=build/name;fixtures.mkdir(exist_ok=True)
    run('BUILD_'+name,[gcc,*base,*extra,*sources,tests/'test_snapshot_review.c','-lm','-o',exe])
    run(name,[exe,fixtures],check_paths=True)
if len(sys.argv)>4:
    cc=Path(sys.argv[4]).resolve();env=os.environ.copy();env['PATH']=str(cc.parent)+os.pathsep+env.get('PATH','')
    env['ASAN_OPTIONS']='detect_leaks=0:halt_on_error=1:allocator_may_return_null=1:detect_stack_use_after_return=1:symbolize=1'
    env['UBSAN_OPTIONS']='halt_on_error=1:print_stacktrace=1';env['ASAN_SYMBOLIZER_PATH']=str(cc.parent/'llvm-symbolizer.exe')
    flags=[*base,'-O1','-g','-fno-omit-frame-pointer','-fsanitize=address,undefined','-fno-sanitize-recover=all']
    for guard in [False,True]:
        name='ASAN_GUARD' if guard else 'ASAN';exe=build/(name+'.exe');fixtures=build/name;fixtures.mkdir(exist_ok=True)
        if guard:
            objects=[]
            for i,source in enumerate(sources):
                obj=build/f'guard_{i}.o';run('GUARD_OBJ_'+str(i),[cc,*flags,'-include',tests/'hooks.h','-c',source,'-o',obj],env);objects.append(obj)
            run('BUILD_'+name,[cc,*flags,'-DSNAPSHOT_GUARD',*objects,tests/'test_snapshot_review.c',tests/'memory.c','-lm','-o',exe],env)
        else:run('BUILD_'+name,[cc,*flags,*sources,tests/'test_snapshot_review.c','-lm','-o',exe],env)
        run(name,[exe,fixtures],env,True)
print('ALL SNAPSHOT REVIEW REGRESSIONS PASSED',flush=True)
