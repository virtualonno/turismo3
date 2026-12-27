#define _exit _newlib_noreturn_exit
#include <stdlib.h>
#include <signal.h>
#undef _exit

extern int raise(int);
extern void _exit(int status);

void abort(void)
{
	while (1) {
		raise(SIGABRT);
		_exit(1);
	}
}
