// version_selector.h
#ifndef VERSION_SELECTOR_H
#define VERSION_SELECTOR_H

// This will be overwritten by -DVERSION=... at compile time
#if defined(V1)
#include "../v1.c"
#elif defined(V2)
#include "../v2.c"
#elif defined(V8)
#include "../v8.c"
#elif defined(V16)
#include "../v16.c"
#elif defined(V32)
#include "../v32.c"
#elif defined(V64)
#include "../v64.c"
#else
#error "No version defined! Use -DV1 or -DV2 etc."
#endif

#endif // VERSION_SELECTOR_H
