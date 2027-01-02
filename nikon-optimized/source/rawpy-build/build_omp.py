import os,subprocess,sys,glob
B=r'C:/Users/Administrator/AppData/Local/Temp/pixeltart-build'
TC=os.path.join(B,'toolchain','ucrt64','bin')
env=os.environ.copy(); env['PATH']=TC+os.pathsep+env.get('PATH','')
src=os.path.join(B,'rawpy-0.28.0','rawpy')
from Cython.Compiler.Main import compile as cycompile, CompilationOptions
opts=CompilationOptions(cplus=True, language_level=3,
    output_file=os.path.join(src,'_rawpy.cpp'),
    compile_time_env={'UNAME_SYSNAME':'Windows'})
res=cycompile(os.path.join(src,'_rawpy.pyx'),options=opts)
print('CYTHON num_errors',res.num_errors,flush=True)
assert res.num_errors==0
lr=os.path.join(B,'LibRaw-master')
cpp=sorted(os.path.relpath(os.path.join(r,f),lr) for r,d,fs in os.walk(os.path.join(lr,'src')) for f in fs if f.endswith('.cpp') and not f.endswith('_ph.cpp'))
print('LibRaw cpp count',len(cpp),flush=True)
out=os.path.join(B,'out','omp'); os.makedirs(out,exist_ok=True)
cmd=[os.path.join(TC,'g++.exe'),'-O2','-shared','-fopenmp','-DLIBRAW_FORCE_OPENMP','-D_USE_MATH_DEFINES','-Wno-macro-redefined','-static-libgcc','-static-libstdc++','-std=c++11',
     '-I.','-Ilibraw',
     '-Wl,--export-all-symbols','-o',os.path.join(out,'raw_r.dll'),
     '-Wl,--out-implib,'+os.path.join(out,'libraw_r.dll.a')]+cpp+['-lws2_32']
print('COMPILING LibRaw...',flush=True)
r=subprocess.run(cmd,env=env,cwd=lr,capture_output=True,text=True)
print('G++',r.returncode,flush=True)
if r.stdout: print('STDOUT',r.stdout[-2000:],flush=True)
if r.stderr: print('STDERR',r.stderr[-4000:],flush=True)
if r.returncode==0: print('raw_r.dll',os.path.getsize(os.path.join(out,'raw_r.dll')),flush=True)
