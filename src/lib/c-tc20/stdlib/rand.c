#include <stdlib.h>
#include <reent.h>

void srand(unsigned int seed)
{
	_REENT->_new._reent._rand_next = seed;
}

int rand(void)
{
	_REENT->_new._reent._rand_next = (_REENT->_new._reent._rand_next * 1103515245 + 12345);
	return (_REENT->_new._reent._rand_next & RAND_MAX);
}
