/*
 * libFuzzer target for thermald's kernel uevent parser,
 * cthd_kobj_uevent::parse_event(buffer, len) (src/thd_kobj_uevent.cpp):
 * the NUL-separated KEY=value fields that check_for_event() receives
 * from the NETLINK_KOBJECT_UEVENT socket. No socket is opened; the
 * constructor does not open one (only kobj_uevent_open() does).
 *
 * Input: if it starts with '/', the bytes up to the first '\n' are the
 * device path the engine registers (register_dev_path(), as for the
 * INT3400 or a zone's device) and the rest is the uevent message;
 * otherwise the whole input is the message. The message is copied into
 * a heap buffer of exactly its length, as recv() fills only len bytes.
 */

#include "thd_kobj_uevent.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
	cthd_kobj_uevent uevent;

	if (size && data[0] == '/') {
		const uint8_t *nl = (const uint8_t *) memchr(data, '\n', size);
		size_t path_len = nl ? (size_t)(nl - data) : size;
		std::vector<char> path(data, data + path_len);
		path.push_back('\0');
		uevent.register_dev_path(path.data());
		size_t used = nl ? path_len + 1 : size;
		data += used;
		size -= used;
	}

	char *buf = (char *) malloc(size ? size : 1);
	if (!buf)
		return 0;
	if (size)
		memcpy(buf, data, size);
	uevent.parse_event(buf, size);
	free(buf);
	return 0;
}
