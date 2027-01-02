import os,subprocess,sys,numpy
B=r'C:/Users/Administrator/AppData/Local/Temp/pixeltart-build'
TC=os.path.join(B,'toolchain','ucrt64','bin')
env=os.environ.copy(); env['PATH']=TC+';'+env.get('PATH','')
lr=os.path.join(B,'LibRaw-master')
src=os.path.join(B,'rawpy-0.28.0','rawpy')
pyinc=os.path.join(B,'py311','Include')
pycfg=os.path.join(B,'py311','PC')
out=os.path.join(B,'out')
pydll=r'C:/Users/Administrator/AppData/Local/Programs/PixelTart/_internal/python311.dll'
cmd=[os.path.join(TC,'g++.exe'),'-O2','-shared','-std=c++11','-DWIN32','-DMS_WIN64',
     '-I'+pyinc,'-I'+pycfg,'-I'+lr,'-I'+os.path.join(lr,'libraw'),'-I'+src,'-I'+numpy.get_include(),
     os.path.join(src,'_rawpy.cpp'),
     os.path.join(out,'raw_r.dll'),pydll,
     '-static-libgcc','-static-libstdc++',
     '-o',os.path.join(out,'_rawpy.cp311-win_amd64.pyd')]
print('COMPILING _rawpy.pyd ...',flush=True)
r=subprocess.run(cmd,env=env,capture_output=True,text=True)
print('G++',r.returncode,flush=True)
if r.stderr: print(r.stderr[-4000:],flush=True)
if r.returncode==0: print('pyd',os.path.getsize(os.path.join(out,'_rawpy.cp311-win_amd64.pyd')),flush=True)
