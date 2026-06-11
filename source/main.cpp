/**
 * NM-Play Overlay — Tesla overlay for Nintendo Switch
 * Shows NM-Play lobbies and players directly on Switch without PC
 * Part of NetworkMemories project
 */

#define TESLA_INIT_IMPL
#include <tesla.hpp>
#include <switch.h>
#include <curl/curl.h>
#include <string>
#include <vector>
#include <sstream>

// ── Config (injected at build time, no NM info in public repo) ──────────────
#ifndef NM_API_HOST
#define NM_API_HOST "localhost"
#endif
#ifndef NM_API_PORT
#define NM_API_PORT "8080"
#endif

static const std::string NM_API_BASE = "http://" NM_API_HOST ":" NM_API_PORT;

// ── Colors (NetworkMemories theme) ──────────────────────────────────────────
static constexpr tsl::Color COLOR_ACCENT  = {0xE, 0x4, 0x5, 0xF}; // #E94560
static constexpr tsl::Color COLOR_GREEN   = {0x0, 0xC, 0x8, 0xF}; // #00C896
static constexpr tsl::Color COLOR_DIM     = {0x8, 0x8, 0xA, 0xF}; // #8888AA
static constexpr tsl::Color COLOR_WHITE   = {0xF, 0xF, 0xF, 0xF};
static constexpr tsl::Color COLOR_BG      = {0x1, 0x1, 0x2, 0xF}; // #1A1A2E

// ── HTTP helper ─────────────────────────────────────────────────────────────
static size_t writeCallback(void* contents, size_t size, size_t nmemb, std::string* output) {
    output->append((char*)contents, size * nmemb);
    return size * nmemb;
}

static std::string httpGet(const std::string& url) {
    std::string response;
    CURL* curl = curl_easy_init();
    if (!curl) return "";
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 5L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
    curl_easy_perform(curl);
    curl_easy_cleanup(curl);
    return response;
}

// ── Simple JSON parser (no deps) ─────────────────────────────────────────────
static std::string jsonGetString(const std::string& json, const std::string& key) {
    std::string search = "\"" + key + "\":\"";
    size_t pos = json.find(search);
    if (pos == std::string::npos) return "";
    pos += search.length();
    size_t end = json.find("\"", pos);
    return json.substr(pos, end - pos);
}

static int jsonGetInt(const std::string& json, const std::string& key) {
    std::string search = "\"" + key + "\":";
    size_t pos = json.find(search);
    if (pos == std::string::npos) return 0;
    pos += search.length();
    return std::stoi(json.substr(pos, 10));
}

// ── Lobby struct ─────────────────────────────────────────────────────────────
struct Lobby {
    std::string id;
    std::string name;
    std::string platform;
    std::string game;
    int players = 0;
    int maxPlayers = 8;
};

struct Stats {
    int online = 0;
    int lobbies = 0;
    bool serverOk = false;
};

// ── Parse lobbies from JSON array ────────────────────────────────────────────
static std::vector<Lobby> parseLobbies(const std::string& json) {
    std::vector<Lobby> result;
    size_t pos = 0;
    while ((pos = json.find("{", pos)) != std::string::npos) {
        size_t end = json.find("}", pos);
        if (end == std::string::npos) break;
        std::string obj = json.substr(pos, end - pos + 1);
        Lobby l;
        l.id       = jsonGetString(obj, "id");
        l.name     = jsonGetString(obj, "name");
        l.platform = jsonGetString(obj, "platform");
        l.game     = jsonGetString(obj, "game");
        l.maxPlayers = jsonGetInt(obj, "maxPlayers");
        if (!l.id.empty()) result.push_back(l);
        pos = end + 1;
    }
    return result;
}

// ── Lobby list GUI ────────────────────────────────────────────────────────────
class LobbyListGui : public tsl::Gui {
private:
    std::vector<Lobby> m_lobbies;
    Stats m_stats;
    bool m_loading = true;
    std::string m_platform = "switch";

public:
    LobbyListGui() {}

    tsl::elm::Element* createUI() override {
        auto frame = new tsl::elm::OverlayFrame("NM-Play", "NetworkMemories");

        auto list = new tsl::elm::List();

        if (m_loading) {
            auto item = new tsl::elm::ListItem("Chargement...");
            list->addItem(item);
        } else if (!m_stats.serverOk) {
            auto item = new tsl::elm::ListItem("Serveur NM inaccessible");
            item->setClickListener([](u64) { return false; });
            list->addItem(item);
        } else {
            // Stats header
            std::string header = std::to_string(m_stats.online) + " joueurs en ligne";
            auto statsItem = new tsl::elm::ListItem(header);
            list->addItem(statsItem);

            if (m_lobbies.empty()) {
                list->addItem(new tsl::elm::ListItem("Aucun lobby Switch actif"));
            } else {
                for (auto& lobby : m_lobbies) {
                    std::string label = lobby.name;
                    if (!lobby.game.empty()) label += " — " + lobby.game;
                    std::string sub = std::to_string(lobby.players) + "/" +
                                      std::to_string(lobby.maxPlayers) + " joueurs";
                    auto item = new tsl::elm::ListItem(label, sub);
                    list->addItem(item);
                }
            }
        }

        frame->setContent(list);
        return frame;
    }

    void update() override {
        if (m_loading) {
            // Check server
            std::string health = httpGet(NM_API_BASE + "/health");
            m_stats.serverOk = health.find("\"ok\"") != std::string::npos;

            if (m_stats.serverOk) {
                std::string statsJson = httpGet(NM_API_BASE + "/stats");
                m_stats.online  = jsonGetInt(statsJson, "online");
                m_stats.lobbies = jsonGetInt(statsJson, "lobbies");

                std::string lobbiesJson = httpGet(NM_API_BASE + "/lobbies?platform=" + m_platform);
                m_lobbies = parseLobbies(lobbiesJson);
            }
            m_loading = false;
            this->invalidate();
        }
    }

    bool handleInput(u64 keysDown, u64, const HidTouchState*, HidAnalogStickState, HidAnalogStickState) override {
        if (keysDown & HidNpadButton_B) {
            tsl::goBack();
            return true;
        }
        // R button = refresh
        if (keysDown & HidNpadButton_R) {
            m_loading = true;
            m_lobbies.clear();
            this->invalidate();
            return true;
        }
        return false;
    }
};

// ── Overlay entry point ───────────────────────────────────────────────────────
class NMPlayOverlay : public tsl::Overlay {
public:
    void initServices() override {
        curl_global_init(CURL_GLOBAL_ALL);
        socketInitializeDefault();
        nxlinkStdio();
    }

    void exitServices() override {
        curl_global_cleanup();
        socketExit();
    }

    std::unique_ptr<tsl::Gui> loadInitialGui() override {
        return initially<LobbyListGui>();
    }
};

int main(int argc, char** argv) {
    return tsl::loop<NMPlayOverlay>(argc, argv);
}