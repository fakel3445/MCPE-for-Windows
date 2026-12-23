// Gamespace client for the browser build (see Gamespace.h for the interface).
//
// The browser demo does not keep worlds, so only the account part is needed:
//  - the login of the website is handed over by the page (demo/index.html writes
//    games/com.mojang/gamespace.txt into the virtual file system before the game starts),
//  - login / registration from inside the game work too,
//  - statistics and achievements are sent to the server, and "playing now" is kept up to date.
// All requests are made by the browser (fetch) and polled from the game loop, no threads needed.
#include "Gamespace.h"

#ifdef MCPE_WEB

#include "../Minecraft.h"
#include "../Stats.h"
#include "../Achievements.h"
#include "../../locale/I18n.h"
#include <emscripten.h>
#include <sys/stat.h>
#include <string>
#include <vector>
#include <cstdio>
#include <cstring>
#include <cstdlib>

// NOTE: inside EM_JS bodies only block comments may be used (the body is a macro argument)

/* starts a request, returns its id. body == NULL: GET */
EM_JS(int, mcpe_http_start, (const char* url, const char* body), {
	var cs = function (p) { var e = p; while (HEAPU8[e]) e++; return new TextDecoder().decode(HEAPU8.subarray(p, e)); };
	var H = Module.mcpeHttp || (Module.mcpeHttp = { next: 1, reqs: {} });
	var id = H.next++;
	var r = H.reqs[id] = { done: false, status: 0, text: '' };
	var opts = { method: 'GET', credentials: 'same-origin', cache: 'no-store' };
	if (body) {
		opts.method = 'POST';
		opts.body = cs(body);
		opts.headers = { 'Content-Type': 'application/x-www-form-urlencoded' };
	}
	try {
		fetch(cs(url), opts).then(function (resp) {
			r.status = resp.status;
			return resp.text();
		}).then(function (t) {
			r.text = t;
			r.done = true;
		}).catch(function (e) {
			r.status = 0;
			r.text = '';
			r.done = true;
		});
	} catch (e) {
		r.done = true;
	}
	return id;
});

/* -1 while the request is running, otherwise the HTTP status (0 = network error) */
EM_JS(int, mcpe_http_status, (int id), {
	var H = Module.mcpeHttp;
	var r = H && H.reqs[id];
	if (!r) return 0;
	return r.done ? r.status : -1;
});

/* copies the answer (UTF-8, 0 terminated) into buf, returns its length, and forgets the request */
EM_JS(int, mcpe_http_take, (int id, char* buf, int cap), {
	var H = Module.mcpeHttp;
	var r = H && H.reqs[id];
	if (!r) return 0;
	delete H.reqs[id];
	var bytes = new TextEncoder().encode(r.text);
	var n = Math.min(bytes.length, cap - 1);
	HEAPU8.set(bytes.subarray(0, n), buf);
	HEAPU8[buf + n] = 0;
	return n;
});

/* the page that hosts the game (used when no url= is stored in the session file) */
EM_JS(int, mcpe_site_base, (char* buf, int cap), {
	var u = '';
	try { u = new URL('../', location.href).href; } catch (e) { u = ''; }
	var bytes = new TextEncoder().encode(u);
	var n = Math.min(bytes.length, cap - 1);
	HEAPU8.set(bytes.subarray(0, n), buf);
	HEAPU8[buf + n] = 0;
	return n;
});

namespace {

enum Kind { K_LOGIN, K_REGISTER, K_STAT, K_PING, K_LOGOUT };

struct Pending { int id; Kind kind; std::string user; };

std::vector<Pending> g_pending;
std::string g_user, g_token, g_url, g_cfgFile;
std::string g_statusKey = "gs.status.signedout", g_statusExtra;
bool g_inited = false;

std::string urlEncode(const std::string& s) {
	static const char* hex = "0123456789ABCDEF";
	std::string o;
	for (size_t i = 0; i < s.size(); ++i) {
		unsigned char c = (unsigned char)s[i];
		if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '-' || c == '_' || c == '.')
			o += (char)c;
		else { o += '%'; o += hex[c >> 4]; o += hex[c & 15]; }
	}
	return o;
}

std::string bodyValue(const std::string& body, const std::string& key) {
	size_t pos = 0;
	while (pos < body.size()) {
		size_t nl = body.find('\n', pos);
		if (nl == std::string::npos) nl = body.size();
		std::string line = body.substr(pos, nl - pos);
		while (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
		if (line.compare(0, key.size() + 1, key + "=") == 0) return line.substr(key.size() + 1);
		pos = nl + 1;
	}
	return "";
}

void setStatus(const std::string& key, const std::string& extra = "") { g_statusKey = key; g_statusExtra = extra; }

std::string errorText(const std::string& code) {
	std::string key = "gs.err." + code;
	std::string t = I18n::get(key);
	if (t == key || t.empty()) return I18n::get("gs.err.other") + " (" + code + ")";
	return t;
}

void saveSession() {
	if (g_cfgFile.empty()) return;
	FILE* f = fopen(g_cfgFile.c_str(), "wb");
	if (!f) return;
	fprintf(f, "user=%s\ntoken=%s\nauto=0\nshots=0\nurl=%s\n", g_user.c_str(), g_token.c_str(), g_url.c_str());
	fclose(f);
}

void loadSession() {
	FILE* f = fopen(g_cfgFile.c_str(), "rb");
	if (!f) return;
	char line[512];
	while (fgets(line, sizeof(line), f)) {
		std::string s(line);
		while (!s.empty() && (s[s.size() - 1] == '\n' || s[s.size() - 1] == '\r')) s.erase(s.size() - 1);
		size_t eq = s.find('=');
		if (eq == std::string::npos) continue;
		std::string k = s.substr(0, eq), v = s.substr(eq + 1);
		if (k == "user") g_user = v;
		else if (k == "token") g_token = v;
		else if (k == "url" && v.size() > 8) g_url = v;
	}
	fclose(f);
}

// sends api.php?a=<action>; the answer is handled in pump()
void request(Kind kind, const std::string& action, const std::string* post, const std::string& user = "") {
	if (g_url.empty()) return;
	std::string url = g_url + "api.php?i=1&a=" + action;
	if (!g_token.empty()) url += "&t=" + urlEncode(g_token);
	Pending p;
	p.kind = kind;
	p.user = user;
	p.id = mcpe_http_start(url.c_str(), post ? post->c_str() : NULL);
	g_pending.push_back(p);
}

void authFailed() { g_token.clear(); g_user.clear(); saveSession(); setStatus("gs.status.expired"); }

// collects the answers of finished requests
void pump() {
	for (size_t i = 0; i < g_pending.size(); ) {
		const int status = mcpe_http_status(g_pending[i].id);
		if (status < 0) { ++i; continue; }
		Pending p = g_pending[i];
		g_pending.erase(g_pending.begin() + i);

		std::string raw;
		{
			static char buf[16384];
			int n = mcpe_http_take(p.id, buf, sizeof(buf));
			raw.assign(buf, n);
		}
		std::string err, head, body;
		bool ok = false;
		if (status == 0) err = "net";
		else if (status != 200) { char b[32]; sprintf(b, "http%d", status); err = b; }
		else {
			size_t at = raw.find("GS1 ");
			if (at == std::string::npos) err = "proto";
			else {
				size_t nl = raw.find('\n', at);
				std::string first = raw.substr(at + 4, (nl == std::string::npos ? raw.size() : nl) - (at + 4));
				while (!first.empty() && first[first.size() - 1] == '\r') first.erase(first.size() - 1);
				if (nl != std::string::npos) body = raw.substr(nl + 1);
				if (first.compare(0, 2, "OK") == 0) { ok = true; head = first.size() > 3 ? first.substr(3) : ""; }
				else {
					err = first.size() > 4 ? first.substr(4) : "unknown";
					size_t sp = err.find(' ');
					if (sp != std::string::npos) err = err.substr(0, sp);
				}
			}
		}

		switch (p.kind) {
		case K_LOGIN:
		case K_REGISTER: {
			if (!ok) { setStatus("gs.status.error", errorText(err)); break; }
			std::string token = bodyValue(body, "token"), name = bodyValue(body, "user");
			if (token.empty()) { setStatus("gs.status.error", errorText("proto")); break; }
			g_token = token;
			g_user = name.empty() ? p.user : name;
			saveSession();
			setStatus("gs.status.signedin");
			break;
		}
		case K_STAT:
		case K_PING:
			if (!ok && err == "auth") authFailed();
			break;
		case K_LOGOUT:
			break;
		}
	}
}

bool busyNow() { return !g_pending.empty(); }

// "statput": absolute totals, the server keeps the maximum per field
void sendStats(bool playing) {
	if (g_token.empty()) return;
	std::string body = Stats::toQuery() + "&playing=" + (playing ? "1" : "0") + "&ach=" + Achievements::ids();
	request(K_STAT, "statput", &body);
}

} // namespace

Gamespace& Gamespace::get() { static Gamespace g; return g; }

void Gamespace::init(Minecraft* mc) {
	g_inited = true;
	std::string root = mc->externalStoragePath.empty() ? "." : mc->externalStoragePath;
	mkdir((root + "/games").c_str(), 0755);
	mkdir((root + "/games/com.mojang").c_str(), 0755);
	g_cfgFile = root + "/games/com.mojang/gamespace.txt";
	loadSession();
	if (g_url.empty()) {
		char buf[512];
		int n = mcpe_site_base(buf, sizeof(buf));
		g_url.assign(buf, n);
	}
	if (!g_url.empty() && g_url[g_url.size() - 1] != '/') g_url += "/";
	if (loggedIn()) setStatus("gs.status.signedin");
}

void Gamespace::shutdown() {}

bool Gamespace::loggedIn() { pump(); return g_inited && !g_token.empty(); }
std::string Gamespace::user() { pump(); return g_user; }
bool Gamespace::autoSync() { return false; }
void Gamespace::setAutoSync(bool) {}
bool Gamespace::busy() { pump(); return busyNow(); }

std::string Gamespace::statusText() {
	pump();
	if (!g_inited) return "";
	std::string t = I18n::get(g_statusKey);
	if (g_statusKey == "gs.status.signedin") return t + " " + g_user;
	if (!g_statusExtra.empty()) t += " " + g_statusExtra;
	return t;
}

void Gamespace::login(const std::string& u, const std::string& p) {
	if (!g_inited || busyNow()) return;
	setStatus("gs.status.working");
	std::string body = "user=" + urlEncode(u) + "&pass=" + urlEncode(p);
	request(K_LOGIN, "login", &body, u);
}

void Gamespace::registerAccount(const std::string& u, const std::string& p) {
	if (!g_inited || busyNow()) return;
	setStatus("gs.status.working");
	std::string body = "user=" + urlEncode(u) + "&pass=" + urlEncode(p);
	request(K_REGISTER, "register", &body, u);
}

void Gamespace::logout() {
	if (!g_inited) return;
	if (!g_token.empty()) request(K_LOGOUT, "logout", NULL); // best effort: the server forgets the token
	g_token.clear();
	g_user.clear();
	saveSession();
	setStatus("gs.status.signedout");
}

// Worlds and screenshots are not stored in the browser demo: the sync functions do nothing.
bool Gamespace::includeShots() { return false; }
void Gamespace::setIncludeShots(bool) {}
void Gamespace::refreshItems(Minecraft*, bool) {}
bool Gamespace::itemsReady() { return false; }
std::vector<GsItem> Gamespace::items() { return std::vector<GsItem>(); }
void Gamespace::transfer(Minecraft*, const std::vector<GsItem>&, bool) {}
void Gamespace::syncNow(Minecraft*) { if (g_inited && !g_token.empty()) sendStats(false); }
void Gamespace::uploadAll(Minecraft*) {}
void Gamespace::downloadAll(Minecraft*) {}

// "last seen" when the game starts
void Gamespace::onGameStart(Minecraft*) {
	if (!g_inited || g_token.empty()) return;
	std::string body = "playing=0";
	request(K_PING, "ping", &body);
}

// the player left the world: final numbers of this session, not playing any more
void Gamespace::onLeaveGame(Minecraft*) {
	if (!g_inited || g_token.empty()) return;
	sendStats(false);
}

// about once a minute while a world is open: numbers + "currently playing"
void Gamespace::heartbeat(Minecraft*) {
	if (!g_inited || g_token.empty()) return;
	sendStats(true);
}

#endif /*MCPE_WEB*/
