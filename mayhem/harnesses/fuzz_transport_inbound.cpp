// Whole-packet fuzzing of the Reticulum stack: bytes arrive on an interface exactly as a radio/UDP
// driver would deliver them (Interface::handle_incoming -> Transport::inbound): packet unpack, announce
// validation, path table + known destinations, link requests/proofs, receipts, IFAC.
//
// State kept across inputs on purpose: the Transport singletons (path table, packet hashlist,
// known destinations) are process-global, and a real node keeps them too. Replaying the same packet is
// dropped by the hashlist, which only narrows what a repeat does; it cannot make an input crash that
// would not on a fresh process with the same history.
#include <microStore/Adapters/UniversalFileSystem.h>
#include "microReticulum.h"
#include <cstdint>
#include <cstdlib>
#include <string>
#include <unistd.h>

class LoopInterface : public RNS::InterfaceImpl {
public:
	LoopInterface(const char* name, bool in, bool out) : RNS::InterfaceImpl(name) { _IN = in; _OUT = out; }
	virtual ~LoopInterface() {}
	virtual bool send_outgoing(const RNS::Bytes& data) { InterfaceImpl::handle_outgoing(data); return true; }
};

static RNS::Reticulum reticulum({RNS::Type::NONE});
static RNS::Identity identity({RNS::Type::NONE});
static RNS::Destination destination({RNS::Type::NONE});
static RNS::Interface in_interface({RNS::Type::NONE});
static RNS::Interface out_interface({RNS::Type::NONE});
static microStore::FileSystem filesystem{microStore::Adapters::UniversalFileSystem()};
static unsigned iteration = 0;

static void on_packet(const RNS::Bytes& data, const RNS::Packet& packet) {}

extern "C" int LLVMFuzzerInitialize(int*, char***) {
	// Persistence files go to a private scratch dir (relative paths, cwd).
	const char* tmp = getenv("TMPDIR");
	std::string tmpl = std::string(tmp ? tmp : "/tmp") + "/rns-fuzz-XXXXXX";
	char* dir = mkdtemp(&tmpl[0]);
	if (dir && chdir(dir) != 0) abort();

	filesystem.init();
	RNS::Utilities::OS::register_filesystem(filesystem);

	in_interface = RNS::Interface(new LoopInterface("in", true, false));
	out_interface = RNS::Interface(new LoopInterface("out", false, true));
	RNS::Transport::register_interface(in_interface);
	RNS::Transport::register_interface(out_interface);

	RNS::Bytes transport_prv;
	transport_prv.assignHex("BABEBABEBABEBABEBABEBABEBABEBABEBABEBABEBABEBABEBABEBABEBABEBABEBABEBABEBABEBABEBABEBABEBABEBABEBABEBABEBABEBABEBABEBABEBABEBABE");
	RNS::Identity transport_identity(false);
	transport_identity.load_private_key(transport_prv);
	RNS::Transport::identity(transport_identity);

	reticulum = RNS::Reticulum();
	reticulum.transport_enabled(true);
	reticulum.probe_destination_enabled(true);
	// Transport::start() is what Reticulum::start() runs for the stack itself. Reticulum::start() also
	// starts the Provisioning subsystem, whose native "Heap Free (%)" getter divides by
	// heap_size() == 0 on a host build and trips UBSan (-nan -> unsigned) before any input arrives;
	// Provisioning is not on the packet path, so it is not started here.
	RNS::Transport::start(reticulum);

	identity = RNS::Identity(false);
	RNS::Bytes prv;
	prv.assignHex("E0D43398EDC974EBA9F4A83463691A08F4D306D4E56BA6B275B8690A2FBD9852E9EBE7C03BC45CAEC9EF8E78C830037210BFB9986F6CA2DEE2B5C28D7B4DE6B0");
	identity.load_private_key(prv);
	destination = RNS::Destination(identity, RNS::Type::Destination::IN, RNS::Type::Destination::SINGLE, "app", "aspects");
	destination.set_packet_callback(on_packet);
	destination.set_proof_strategy(RNS::Type::Destination::PROVE_ALL);
	return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
	in_interface.handle_incoming(RNS::Bytes(data, size));
	// Run the periodic jobs (announce culling, path expiry, receipt culling) now and then.
	if ((++iteration & 0x3F) == 0) RNS::Transport::loop();
	return 0;
}
