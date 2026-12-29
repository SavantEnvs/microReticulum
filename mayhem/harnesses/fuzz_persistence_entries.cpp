// Decoders for the persisted known-destinations / path-table records (read back from flash/disk at
// start-up by Transport; the area of upstream fix 8b035d7 "no identity found in _known_destinations").
#include "microReticulum.h"
#include "microReticulum/Persistence/DestinationEntry.h"
#include "microReticulum/Persistence/IdentityEntry.h"
#include <cstdint>
#include <vector>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	if (size < 1) return -1;   // first byte selects the record type
	std::vector<uint8_t> payload(data + 1, data + size);
	if (data[0] & 1) {
		RNS::Persistence::DestinationEntry e;
		if (microStore::Codec<RNS::Persistence::DestinationEntry>::decode(payload, e))
			(void)microStore::Codec<RNS::Persistence::DestinationEntry>::encode(e);
	} else {
		RNS::Persistence::IdentityEntry e;
		if (microStore::Codec<RNS::Persistence::IdentityEntry>::decode(payload, e))
			(void)microStore::Codec<RNS::Persistence::IdentityEntry>::encode(e);
	}
	return 0;
}
