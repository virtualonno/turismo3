#include "new"

#define WEAK(x) \
  x __attribute__ ((weak)); \
  x

WEAK(void * operator new[] (size_t sz) __THROW (std::bad_alloc))
{
  return ::operator new(sz);
}
