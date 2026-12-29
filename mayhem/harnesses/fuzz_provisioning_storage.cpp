// Provisioning persistence: Storage::load_all reads "ns<id>.msgpack" from the storage root and
// decodes it (Codec::unpack_namespace_working). The fuzz bytes are written as that file in a per-process
// scratch dir, then loaded into a fresh Registry, so no state survives between inputs (the file is
// overwritten each time, the Registry is rebuilt). Provisioner::begin is not used: it also starts the
// built-in namespaces whose native heap getter trips UBSan (see fuzz_transport_inbound).
#include <microStore/Adapters/UniversalFileSystem.h>
#include "microReticulum.h"
#include "microReticulum/Provisioning/Registry.h"
#include "microReticulum/Provisioning/Storage.h"
#include <cstdint>
#include <cstdlib>
#include <string>
#include <unistd.h>

using namespace RNS::Provisioning;

static microStore::FileSystem filesystem{microStore::Adapters::UniversalFileSystem()};
static std::string root;
static std::string file;

extern "C" int LLVMFuzzerInitialize(int*, char***) {
	const char* tmp = getenv("TMPDIR");
	std::string tmpl = std::string(tmp ? tmp : "/tmp") + "/rns-prov-XXXXXX";
	char* dir = mkdtemp(&tmpl[0]);
	if (!dir) abort();
	root = dir;
	file = root + "/ns1.msgpack";
	filesystem.init();
	RNS::Utilities::OS::register_filesystem(filesystem);
	return 0;
}

static void add(Namespace& ns, fid_t id, const char* name, Type t, flen_t max_len = 0, bool range = false) {
	Field f;
	f.id = id; f.name = name; f.type = t; f.flags = FF_NONE;
	f.constraint.max_len = max_len;
	if (range) { f.constraint.has_range = true; f.constraint.imin = 0; f.constraint.imax = 100; f.constraint.fmin = 0.0; f.constraint.fmax = 1.0; }
	ns.add_field(f);
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	if (size == 0) return -1;   // load_namespace treats an empty file as "no file"
	RNS::Bytes raw(data, size);
	if (RNS::Utilities::OS::write_file(file.c_str(), raw) != size) return -1;
	Registry registry;
	Namespace* ns = registry.add_namespace(1, "fuzz");
	add(*ns, 1, "bool", Type::Bool);
	add(*ns, 2, "int", Type::Int, 0, true);
	add(*ns, 3, "float", Type::Float, 0, true);
	add(*ns, 4, "string", Type::String, 32);
	add(*ns, 5, "bytes", Type::Bytes, 64);
	add(*ns, 6, "bytelist", Type::BytesList);
	Storage storage(root.c_str(), &registry);
	(void)storage.load_all(registry);
	return 0;
}
