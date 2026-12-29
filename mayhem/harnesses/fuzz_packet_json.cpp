// Packet::fromJson: the ArduinoJson Converter<RNS::Packet> that rebuilds a cached packet from the
// JSON the stack persists (Utilities/Persistence.h). The fuzz bytes are the JSON document, parsed by
// ArduinoJson's own deserializeJson and handed to the Converter the way a loader would.
#include "microReticulum.h"
#include "microReticulum/Packet.h"
#include "microReticulum/Utilities/Persistence.h"
#include <ArduinoJson.h>
#include <cstdint>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	JsonDocument doc;
	if (deserializeJson(doc, (const char*)data, size)) return -1;   // not JSON: nothing for the Converter to see
	JsonVariantConst src = doc.as<JsonVariantConst>();
	if (!src.is<RNS::Packet>()) return 0;   // the Converter's own checkJson contract
	RNS::Packet packet = src.as<RNS::Packet>();
	(void)packet.raw();
	return 0;
}
