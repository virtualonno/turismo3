#include <assert.h>
#include <stdlib.h>
#include <stdio.h>

void __assert(const char *file, int line, const char *failedexpr)
{
	(void)fiprintf(stderr,
		"assertion \"%s\" failed: file \"%s\", line %d\n",
		failedexpr, file, line);
	abort();
}
