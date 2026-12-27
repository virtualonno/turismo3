#include "new"

extern "C" void free (void *);

#define WEAK(x) \
  x __attribute__ ((weak)); \
  x

WEAK (void operator delete[] (void *ptr) __THROW (__nothing))
{
  if (ptr)
    free (ptr);
}
