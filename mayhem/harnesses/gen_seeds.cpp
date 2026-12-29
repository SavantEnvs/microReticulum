// One-off seed generator (not a fuzz target, not built by build.sh): runs a loopback node and writes every
// frame it puts on the wire to files, so the fuzzers start from valid announces / data / link requests.
#include <microStore/Adapters/UniversalFileSystem.h>
#include "microReticulum.h"
#include <cstdio>
#include <string>
#include <vector>
#include <unistd.h>

static std::vector<RNS::Bytes> frames;
class Cap : public RNS::InterfaceImpl {
public:
	Cap() : RNS::InterfaceImpl("cap") { _IN = true; _OUT = true; }
	virtual bool send_outgoing(const RNS::Bytes& data) { frames.push_back(data); return true; }
};
static void dump(const char* prefix, size_t from) {
	for (size_t i = from; i < frames.size(); i++) {
		std::string name = std::string(prefix) + "_" + std::to_string(i);
		FILE* f = fopen(name.c_str(), "wb");
		fwrite(frames[i].data(), 1, frames[i].size(), f); fclose(f);
	}
}
int main(int argc, char** argv) {
	if (argc > 1 && chdir(argv[1]) != 0) return 1;
	microStore::FileSystem fs{microStore::Adapters::UniversalFileSystem()};
	fs.init(); RNS::Utilities::OS::register_filesystem(fs);
	RNS::Interface iface(new Cap());
	RNS::Transport::register_interface(iface);
	RNS::Identity tid(true); RNS::Transport::identity(tid);
	RNS::Reticulum ret; ret.transport_enabled(true); RNS::Transport::start(ret);

	RNS::Identity a(true);
	RNS::Destination da(a, RNS::Type::Destination::IN, RNS::Type::Destination::SINGLE, "app", "aspects");
	RNS::Destination remote(RNS::Identity(true), RNS::Type::Destination::IN, RNS::Type::Destination::SINGLE, "remote", "node");
	remote.announce(RNS::bytesFromString("remote-app-data"));
	dump("announce", 0);
	size_t n = frames.size();
	RNS::Packet p(da, RNS::bytesFromString("hello reticulum"));
	p.send();
	dump("data", n);
	n = frames.size();
	RNS::Link link(da);
	dump("linkreq", n);
	return 0;
}
