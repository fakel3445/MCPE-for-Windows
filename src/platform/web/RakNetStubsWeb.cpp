// Browser build only. The networking code is compiled (the game still contains the multiplayer
// classes) but never used: -DNO_NETWORK makes Minecraft use IRakNetInstance's "no network" object.
// These few RakNet entry points are only referenced by code that cannot run in the browser, so the
// big RakNet files (sockets, threads) are left out of the build and these empty versions are linked.
#ifdef MCPE_WEB

#include "../../raknet/RakPeerInterface.h"
#include "../../raknet/TCPInterface.h"
#include "../../raknet/HTTPConnection.h"
#include "../../raknet/SocketLayer.h"

namespace RakNet {

RakPeerInterface* RakPeerInterface::GetInstance() { return 0; }
void RakPeerInterface::DestroyInstance(RakPeerInterface*) {}
uint64_t RakPeerInterface::Get64BitUniqueRandomNumber(void) {
	static uint64_t n = 0x1234567ULL;
	n = n * 6364136223846793005ULL + 1442695040888963407ULL;
	return n;
}

// no DNS in the browser: names are not resolved (used by SystemAddress::SetBinaryAddress only)
const char* SocketLayer::DomainNameToIP(const char* domainName) { return domainName; }

TCPInterface::TCPInterface() {}
TCPInterface::~TCPInterface() {}
bool TCPInterface::Start(unsigned short, unsigned short, unsigned short, int, unsigned short) { return false; }
void TCPInterface::PushBackPacket(Packet*, bool) {}

HTTPConnection::HTTPConnection() {}
HTTPConnection::~HTTPConnection() {}
void HTTPConnection::Init(TCPInterface*, const char*, unsigned short) {}
void HTTPConnection::Post(const char*, const char*, const char*) {}
bool HTTPConnection::IsBusy(void) const { return false; }

} // namespace RakNet

#endif
