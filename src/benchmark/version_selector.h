// version_selector.h
#ifndef VERSION_SELECTOR_H
#define VERSION_SELECTOR_H

// This will be overwritten by -DVERSION=... at compile time
#if defined(V1)
#include "../v1.c"
#elif defined(V2)
#include "../v2.c"
#elif defined(V3)
#include "../v3.c"
#elif defined(V4)
#include "../v4.c"
#elif defined(V5)
#include "../v5.c"
#elif defined(V6)
#include "../v6.c"
#else
#error "No version defined! Use -DV1 or -DV2 etc."
#endif

#endif // VERSION_SELECTOR_H
