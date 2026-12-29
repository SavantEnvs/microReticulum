// Identity::decrypt: Token/Fernet parsing + X25519 ECDH on a hostile ciphertext, fixed identity.
#include <microStore/Adapters/UniversalFileSystem.h>
#include "microReticulum.h"
#include <cstdint>

static RNS::Identity identity({RNS::Type::NONE});

extern "C" int LLVMFuzzerInitialize(int*, char***) {
	identity = RNS::Identity(false);
	RNS::Bytes prv;
	prv.assignHex("E0D43398EDC974EBA9F4A83463691A08F4D306D4E56BA6B275B8690A2FBD9852E9EBE7C03BC45CAEC9EF8E78C830037210BFB9986F6CA2DEE2B5C28D7B4DE6B0");
	identity.load_private_key(prv);
	return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	RNS::Bytes plain = identity.decrypt(RNS::Bytes(data, size));
	(void)plain.size();
	return 0;
}
