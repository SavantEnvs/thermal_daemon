/*
 * libFuzzer target for thermald's ITMT PID configuration parser,
 * cthd_itmt_pid_config::load(filename) (src/thd_itmt_pid_config.cpp),
 * which reads TDCONFDIR/itmt-pid*.xml at start. fuzz_xml covers the
 * other XML configs; this one is not among them.
 *
 * Each input is written to TDCONFDIR/itmt-pid.xml and read by the real
 * load(), so the file checks, the DTD rejection and libxml2's options
 * are the daemon's. The build sets TDCONFDIR to a directory relative to
 * the working directory and links fstat_root.c, which reports regular
 * files as root-owned (load() only accepts root-owned files, as the
 * daemon runs as root). The parsed values then go through scale(), as
 * the ITMT PID controller uses them, and the input is also treated as
 * a DMI product name for product_file_part(), which builds the
 * per-product file name.
 */

#include "thd_itmt_pid_config.h"

#include <glib.h>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

static const std::string conf_dir = TDCONFDIR;
static const std::string file = conf_dir + "/itmt-pid.xml";

static void quiet_log(const gchar *, GLogLevelFlags, const gchar *, gpointer)
{
}

extern "C" int LLVMFuzzerInitialize(int *, char ***)
{
	if (!getenv("THD_FUZZ_LOG"))
		g_log_set_default_handler(quiet_log, nullptr);
	mkdir(conf_dir.c_str(), 0755);
	return 0;
}

static void write_file(const std::string &path, const uint8_t *data,
		size_t size)
{
	int fd = open(path.c_str(), O_CREAT | O_TRUNC | O_WRONLY, 0644);
	if (fd < 0) {
		perror(path.c_str());
		abort();
	}
	while (size) {
		ssize_t n = write(fd, data, size);
		if (n <= 0)
			abort();
		data += n;
		size -= n;
	}
	close(fd);
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	write_file(file, data, size);

	cthd_itmt_pid_config config;
	config.load(file);

	static const long long ranges[] = { 0, 1, 1000, 15000000, 28000000,
		64000000, -1, 1000000000000LL };
	for (long long r : ranges) {
		double s = config.scale(r);
		(void) s;
	}

	cthd_itmt_pid_config::product_file_part(
			std::string(reinterpret_cast<const char *>(data), size));
	return 0;
}
