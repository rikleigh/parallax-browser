/*
 * ps5strtof.c - strtof for small numbers (linked with --wrap=strtof).
 *
 * Processes on the console start with denormals flushed to zero (MXCSR
 * 0x9fc0: FTZ and DAZ), and the system's strtof depends on them: near the
 * smallest normal float it loses digits (1.2e-38), and 1.1755e-38 is 0 with
 * ERANGE. Skia has that constant in its elliptical clip shaders and ends the
 * process when its own shader doesn't parse (SkMakeRuntimeEffect, SIGILL;
 * seen on YouTube, 2026-12-29). With both off for the call it is right
 * (measured on 13.60). C++ streams and strtof_l come here too.
 */
#include <xmmintrin.h>

#define MXCSR_DAZ 0x0040u
#define MXCSR_FTZ 0x8000u

float __real_strtof(const char* text, char** end);
float __wrap_strtof(const char* text, char** end);
float __wrap_strtof(const char* text, char** end)
{
    const unsigned mode = _mm_getcsr();
    _mm_setcsr(mode & ~(MXCSR_DAZ | MXCSR_FTZ));
    const float value = __real_strtof(text, end);
    _mm_setcsr(mode);
    return value;
}
