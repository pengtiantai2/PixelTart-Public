#pragma once
#include <windows.h>
#include <cstdio>
struct LrTrace {
  const char* n; DWORD t0;
  LrTrace(const char*n_):n(n_),t0(GetTickCount()){}
  ~LrTrace(){
    DWORD dt=GetTickCount()-t0;
    FILE* f=fopen("C://Users//Administrator//AppData//Local//Temp//libraw_trace.log","a");
    if(f){ fprintf(f,"%lu %-24s %6lums tid=%lu\n",(unsigned long)GetCurrentProcessId(),n,dt,(unsigned long)GetCurrentThreadId()); fclose(f); }
  }
};
