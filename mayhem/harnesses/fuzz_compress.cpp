// Heatshrink decompression wrapper (hostile stream) plus an encode/decode known-answer round trip.
#include "microReticulum/Utilities/Compress.h"
#include <cstdint>
#include <cstdlib>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	RNS::Bytes out = RNS::Utilities::Compress::decode(data, size, 1 << 20);
	if (out.size() > (1u << 20)) abort();

	RNS::Bytes enc = RNS::Utilities::Compress::encode(data, size);
	if (enc.size() > 0) {
		RNS::Bytes dec = RNS::Utilities::Compress::decode(enc.data(), enc.size(), size + 1);
		if (dec.size() != size) abort();
		for (size_t i = 0; i < size; i++) if (dec.data()[i] != data[i]) abort();
	}
	return 0;
}
