#define MISSING_SYSCALL_NAMES 1
#include <reent.h>
#include <unistd.h>
#include <_syslist.h>

#undef errno
extern int errno;

off_t _lseek_r(struct _reent *ptr, int fd, off_t pos, int whence)
{
	off_t ret;

	errno = 0;
	if ((ret = _lseek(fd, pos, whence)) == (off_t)-1 && errno != 0)
		ptr->_errno = errno;
	return ret;
}
