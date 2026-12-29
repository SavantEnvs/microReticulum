// Identity::from_file: loads a saved private identity (64 key bytes) from a path. The fuzz bytes are
// written as that file in a per-process scratch dir, then loaded through the library's own entry point.
#include <microStore/Adapters/UniversalFileSystem.h>
#include "microReticulum.h"
#include <cstdint>
#include <cstdlib>
#include <string>
#include <unistd.h>

static microStore::FileSystem filesystem{microStore::Adapters::UniversalFileSystem()};
static std::string file;

extern "C" int LLVMFuzzerInitialize(int*, char***) {
	const char* tmp = getenv("TMPDIR");
	std::string tmpl = std::string(tmp ? tmp : "/tmp") + "/rns-ident-XXXXXX";
	char* dir = mkdtemp(&tmpl[0]);
	if (!dir) abort();
	file = std::string(dir) + "/identity";
	filesystem.init();
	RNS::Utilities::OS::register_filesystem(filesystem);
	return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	if (size == 0) return -1;   // Identity::load treats an empty file as "no identity"
	RNS::Bytes raw(data, size);
	if (RNS::Utilities::OS::write_file(file.c_str(), raw) != size) return -1;
	RNS::Identity identity = RNS::Identity::from_file(file.c_str());
	if (identity) (void)identity.hash();
	return 0;
}
