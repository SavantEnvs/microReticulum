// Bytes hex parsing / slicing (upstream fix b2dc394 "Fix Bytes hex parsing").
#include "microReticulum/Bytes.h"
#include <cstdint>
#include <cstdlib>
#include <string>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	// 1) Untrusted text parsed as hex.
	RNS::Bytes parsed;
	parsed.assignHex(data, size);
	RNS::Bytes appended; appended.assignHex("0a0b");
	appended.appendHex(data, size);

	// 2) Known-answer round trip: toHex then assignHex must give the input back.
	RNS::Bytes raw(data, size);
	std::string hex = raw.toHex();
	RNS::Bytes back;
	back.assignHex(hex.c_str());
	if (!(back == raw) && size > 0) abort();
	if (hex.size() != 2 * size) abort();

	// 3) Slicing with input-derived offsets.
	if (size >= 2) {
		size_t a = data[0], b = data[1];
		RNS::Bytes m = raw.mid(a, b);
		RNS::Bytes m2 = raw.mid(a);
		(void)raw.left(b); (void)raw.right(a);
		RNS::Bytes c = raw;
		c.append(m);
		c.append(m2);
	}
	return 0;
}
