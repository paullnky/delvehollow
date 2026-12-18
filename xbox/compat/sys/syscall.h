#pragma once
// Xbox: nur SYS_gettid (eigener Thread), für setpriority
#define SYS_gettid 178
long syscall(long number, ...);  // UwpPlatform.cpp
