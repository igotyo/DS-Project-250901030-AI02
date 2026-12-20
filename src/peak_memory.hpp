#pragma once
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
inline double peakRamMB() {
    PROCESS_MEMORY_COUNTERS counters{};
    if(!GetProcessMemoryInfo(GetCurrentProcess(),&counters,sizeof(counters))) return -1.0;
    return static_cast<double>(counters.PeakWorkingSetSize)/(1024.0*1024.0);
}
#else
#include <sys/resource.h>
inline double peakRamMB() {
    rusage usage{};
    if(getrusage(RUSAGE_SELF,&usage)!=0) return -1.0;
#ifdef __APPLE__
    return static_cast<double>(usage.ru_maxrss)/(1024.0*1024.0);
#else
    return static_cast<double>(usage.ru_maxrss)/1024.0;
#endif
}
#endif
