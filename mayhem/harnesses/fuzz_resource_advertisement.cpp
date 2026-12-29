// Resource advertisement msgpack decoder (as reached by Resource::accept on a link packet).
#include "microReticulum/Resource.h"
#include <cstdint>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	RNS::Bytes packed(data, size);
	RNS::ResourceAdvertisement adv = RNS::ResourceAdvertisement::unpack(packed);
	// Re-pack whatever was decoded; the encoder must cope with any decoded field values.
	if (adv._h) {
		RNS::Bytes repacked = adv.pack(0);
		RNS::ResourceAdvertisement adv2 = RNS::ResourceAdvertisement::unpack(repacked);
		(void)adv2.get_parts(); (void)adv2.get_transfer_size();
	}
	return 0;
}
