#define MISSING_SYSCALL_NAMES 1
#include <reent.h>
#include <unistd.h>
#include <_syslist.h>

#undef errno
extern int errno;

long _write_r(struct _reent *ptr, int fd, const void *buf, size_t cnt)
{
	long ret;

	errno = 0;
	if ((ret = _write(fd, buf, cnt)) == -1 && errno != 0)
		ptr->_errno = errno;
	return ret;
}
