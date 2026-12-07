/*
 * Environment mock for the XML targets (linked with -Wl,--wrap=fstat).
 * thermald runs as root and open_validated_xml_file() (src/thd_util.cpp)
 * only accepts config files owned by uid 0. The fuzzers run unprivileged,
 * so the files they write are owned by the fuzzing user; report regular
 * files as owned by root so the parsers read them. The group/other write
 * check still sees the real mode. Nothing else about the file changes.
 */
#include <sys/stat.h>

int __real_fstat(int fd, struct stat *st);

int __wrap_fstat(int fd, struct stat *st)
{
	int ret = __real_fstat(fd, st);

	if (ret == 0 && S_ISREG(st->st_mode))
		st->st_uid = 0;
	return ret;
}
