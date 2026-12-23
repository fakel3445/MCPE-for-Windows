#ifndef NET_MINECRAFT_CLIENT__ExternalServers_H__
#define NET_MINECRAFT_CLIENT__ExternalServers_H__

#include <string>
#include <vector>

class Minecraft;

struct ExternalServer {
	std::string name;
	std::string host;
	int port;
	std::string address() const;   // "host:port" for Minecraft::joinMultiplayerByAddress
};

/** The "Add server" list of the Play screen. Stored like in 0.7.x in
    <root>/games/com.mojang/externalServers.txt, one server per line: "index:name:host:port". */
class ExternalServers
{
public:
	static std::vector<ExternalServer> load(Minecraft* mc);
	static void save(Minecraft* mc, const std::vector<ExternalServer>& list);
	static void add(Minecraft* mc, const ExternalServer& server);
	static void remove(Minecraft* mc, int index);
};

#endif
