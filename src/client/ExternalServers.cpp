#include "ExternalServers.h"
#include "Minecraft.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>

static std::string serversFile(Minecraft* mc)
{
	std::string root = mc->externalStoragePath.empty() ? "." : mc->externalStoragePath;
	return root + "/games/com.mojang/externalServers.txt";
}

std::string ExternalServer::address() const
{
	char buf[16];
	sprintf(buf, "%d", port);
	return host + ":" + buf;
}

std::vector<ExternalServer> ExternalServers::load(Minecraft* mc)
{
	std::vector<ExternalServer> out;
	std::ifstream f(serversFile(mc).c_str());
	std::string line;
	while (std::getline(f, line)) {
		while (!line.empty() && (line[line.size() - 1] == '\r' || line[line.size() - 1] == '\n'))
			line.erase(line.size() - 1);
		// index:name:host:port, the name may contain ':' so parse from both ends
		std::string::size_type c1 = line.find(':');
		std::string::size_type c3 = line.rfind(':');
		if (c1 == std::string::npos || c3 == std::string::npos || c3 <= c1) continue;
		std::string::size_type c2 = line.rfind(':', c3 - 1);
		if (c2 == std::string::npos || c2 <= c1) continue;
		ExternalServer s;
		s.name = line.substr(c1 + 1, c2 - c1 - 1);
		s.host = line.substr(c2 + 1, c3 - c2 - 1);
		s.port = atoi(line.substr(c3 + 1).c_str());
		if (s.port <= 0 || s.port > 65535) s.port = 19132;
		if (s.host.empty()) continue;
		out.push_back(s);
	}
	return out;
}

void ExternalServers::save(Minecraft* mc, const std::vector<ExternalServer>& list)
{
	std::ofstream f(serversFile(mc).c_str(), std::ios::out | std::ios::trunc);
	if (!f) return;
	for (size_t i = 0; i < list.size(); ++i)
		f << i << ":" << list[i].name << ":" << list[i].host << ":" << list[i].port << "\n";
}

void ExternalServers::add(Minecraft* mc, const ExternalServer& server)
{
	std::vector<ExternalServer> list = load(mc);
	ExternalServer s = server;
	for (size_t i = 0; i < s.name.size(); ++i)
		if (s.name[i] == ':' || s.name[i] == '\n' || s.name[i] == '\r') s.name[i] = ' ';
	list.push_back(s);
	save(mc, list);
}

void ExternalServers::remove(Minecraft* mc, int index)
{
	std::vector<ExternalServer> list = load(mc);
	if (index < 0 || index >= (int)list.size()) return;
	list.erase(list.begin() + index);
	save(mc, list);
}
