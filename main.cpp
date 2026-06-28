#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <gdiplus.h>
#include <urlmon.h>
#include <shlobj.h>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <fstream>
#include <sstream>
#include <thread>
#include <mutex>
#include <algorithm>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "urlmon.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "shell32.lib")

#define COLOR_BG            RGB(19, 18, 18)     
#define COLOR_INPUT_BG      RGB(33, 32, 32)     
#define COLOR_BORDER        RGB(0, 0, 0)        
#define COLOR_TEXT          RGB(200, 200, 200)  
#define COLOR_ACCENT        RGB(181, 198, 117)  
#define COLOR_ROW_HIGHLIGHT RGB(41, 40, 40)     
#define COLOR_ACTIVE_BG     RGB(25, 36, 25)     
#define COLOR_RED           RGB(211, 47, 47)    

#define IDC_LISTVIEW        1002
#define IDC_SEARCH          1003
#define IDC_BTN_START_FARM  1004
#define IDC_BTN_STOP_FARM   1005
#define IDC_REFRESH         1006
#define IDC_STATUS          1007
#define IDC_TAB_LIB         1008
#define IDC_TAB_FARM        1009
#define IDC_TAB_SETTINGS    1010
#define IDC_BTN_START_SMART 1011
#define IDC_BTN_SET_LIMIT   1012
#define IDC_BTN_CLEAR_LIMIT 1013
#define IDC_BTN_SAVE_SETTINGS 1014
#define IDC_BTN_HIDE_TRAY   1015
#define IDC_LIMIT_EDIT      1016
#define IDC_SMART_EDIT      1017
#define IDC_CHK_STARTUP     1018
#define IDC_CHK_AUTOFARM    1019
#define IDC_CHK_AUTOSMART   1020
#define IDC_CHK_STARTTRAY   1021
#define IDC_CHK_AUTOPRIVATE 1022

#define WM_ICON_DOWNLOADED  (WM_USER + 1)
#define WM_SYNC_COMPLETE    (WM_USER + 2)
#define WM_TRAYICON         (WM_USER + 10)
#define IDI_TRAYICON        1

struct GameInfo {
    unsigned int appid;
    std::string name;
    int playtime_mins;
    bool is_farming;
    bool is_running;
};

struct CallbackMsg {
    int user;
    int id;
    void* param;
    int size;
};

HWND hwndMain = NULL;
HWND hwndTabLib = NULL;
HWND hwndTabFarm = NULL;
HWND hwndTabSettings = NULL;
HWND hwndBtnRefresh = NULL;
HWND hwndList = NULL;
HWND hwndSearch = NULL;
HWND hwndBtnStartFarm = NULL;
HWND hwndBtnStartSmart = NULL;
HWND hwndBtnStopFarm = NULL;
HWND hwndStatus = NULL;
HWND hwndSelectedGameLabel = NULL;
HWND hwndLimitLabel = NULL;
HWND hwndLimitEdit = NULL;
HWND hwndBtnSetLimit = NULL;
HWND hwndBtnClearLimit = NULL;
HWND hwndChkStartup = NULL;
HWND hwndChkAutoFarm = NULL;
HWND hwndChkAutoSmart = NULL;
HWND hwndChkStartTray = NULL;
HWND hwndChkAutoPrivate = NULL;
HWND hwndLabelSmartTarget = NULL;
HWND hwndSmartTargetEdit = NULL;
HWND hwndBtnSaveSettings = NULL;
HWND hwndBtnHideTray = NULL;

std::vector<GameInfo> g_games;
std::vector<GameInfo> g_filtered_games;
std::set<unsigned int> g_farm_list;
std::map<unsigned int, HANDLE> g_running_processes;
std::wstring g_temp_icons_dir = L"";
std::wstring g_temp_cache_file = L"";
std::wstring g_temp_config_file = L"";
std::wstring g_temp_limits_file = L"";
std::wstring g_temp_settings_file = L"";
std::map<std::string, std::string> g_name_cache;
std::wstring g_subtitle_var = L"";

std::map<unsigned int, double> g_playtime_limits; 
bool g_is_farming_active = false;
bool g_is_smart_farming_active = false;
bool g_auto_start_farming = false;
bool g_auto_start_smart = false;
bool g_start_in_tray = false;
double g_smart_target_hours = 1000.0;
bool g_auto_private = true;
int g_current_tab = 0; 
unsigned int g_selected_appid = 0;
std::string g_selected_game_name = "";

std::map<unsigned int, Gdiplus::Image*> g_image_cache;
std::mutex g_image_cache_mutex;
std::set<unsigned int> g_downloading_icons;
NOTIFYICONDATAW g_nid = {0};

HMODULE g_hSteamClient = NULL;
void* g_client_ptr = NULL;
int g_pipe = 0;
int g_user = 0;
void* g_apps_ptr = NULL;
unsigned long long g_steam_id = 0;
bool g_is_connected = false;
std::wstring g_steam_path = L"";

typedef void* (*CreateInterfaceProto)(const char* version, int* returnCode);
typedef int (*CreateSteamPipeProto)(void* self);
typedef int (*ConnectToGlobalUserProto)(void* self, int pipe);
typedef void* (*GetISteamUserProto)(void* self, int user, int pipe, const char* version);
typedef void* (*GetISteamAppsProto)(void* self, int user, int pipe, const char* version);
typedef int (*GetAppDataProto)(void* self, unsigned int appid, const char* key, char* value, int valueLength);
typedef bool (*BGetCallbackProto)(int pipe, CallbackMsg* msg, int* ignored);
typedef void (*FreeLastCallbackProto)(int pipe);
typedef void (*ReleaseUserProto)(void* self, int pipe, int user);
typedef bool (*ReleaseSteamPipeProto)(void* self, int pipe);

std::wstring utf8_to_wstring(const std::string& str) {
    if (str.empty()) return L"";
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
    std::wstring wstrTo(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstrTo[0], size_needed);
    return wstrTo;
}

std::string wstring_to_utf8(const std::wstring& wstr) {
    if (wstr.empty()) return "";
    int size_needed = WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), NULL, 0, NULL, NULL);
    std::string strTo(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), &strTo[0], size_needed, NULL, NULL);
    return strTo;
}

bool FileExists(const std::wstring& path) {
    DWORD dwAttrib = GetFileAttributesW(path.c_str());
    return (dwAttrib != INVALID_FILE_ATTRIBUTES && !(dwAttrib & FILE_ATTRIBUTE_DIRECTORY));
}

COLORREF get_avatar_color(unsigned int appid) {
    COLORREF colors[] = {
        RGB(43, 118, 185), RGB(42, 161, 152), RGB(133, 153, 0), RGB(181, 137, 0),
        RGB(203, 75, 22),  RGB(220, 50, 47),  RGB(211, 54, 130), RGB(108, 113, 196),
        RGB(169, 82, 242), RGB(0, 168, 107)
    };
    return colors[appid % 10];
}

std::wstring get_initials(const std::string& name) {
    if (name.empty()) return L"?";
    std::wstring wname = utf8_to_wstring(name);
    std::vector<std::wstring> words;
    std::wstring cur = L"";
    for (wchar_t c : wname) {
        if (iswspace(c) || c == L'-' || c == L':' || c == L'_') {
            if (!cur.empty()) {
                words.push_back(cur);
                cur = L"";
            }
        } else if (iswalnum(c)) {
            cur += c;
        }
    }
    if (!cur.empty()) words.push_back(cur);

    if (words.empty()) return wname.substr(0, std::min((size_t)2, wname.size()));
    if (words.size() == 1) return words[0].substr(0, std::min((size_t)2, words[0].size()));
    
    wchar_t res[3] = { words[0][0], words[1][0], 0 };
    res[0] = towupper(res[0]);
    res[1] = towupper(res[1]);
    return std::wstring(res);
}

unsigned int get_active_account_id() {
    HKEY hKey;
    unsigned int active_user = 0;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam\\ActiveProcess", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        DWORD size = sizeof(active_user);
        RegQueryValueExW(hKey, L"ActiveUser", NULL, NULL, (LPBYTE)&active_user, &size);
        RegCloseKey(hKey);
    }
    return active_user;
}

std::map<unsigned int, int> parse_vdf_playtimes(const std::wstring& path) {
    std::map<unsigned int, int> playtimes;
    // Open as text (not binary) so getline handles \r\n correctly on Windows
    std::ifstream file(wstring_to_utf8(path));
    if (!file.is_open()) return playtimes;

    std::string line;
    bool in_apps = false;
    int apps_brace_depth = 0; // tracks depth inside "apps" { ... }
    unsigned int current_appid = 0;

    while (std::getline(file, line)) {
        // Strip carriage returns that may survive on Windows
        if (!line.empty() && line.back() == '\r') line.pop_back();

        size_t comment = line.find("//");
        if (comment != std::string::npos) line = line.substr(0, comment);

        std::string l = line;
        l.erase(std::remove_if(l.begin(), l.end(), ::isspace), l.end());
        if (l.empty()) continue;

        if (!in_apps) {
            // Look for the "apps" section header (case-insensitive enough)
            std::string l_lower = l;
            std::transform(l_lower.begin(), l_lower.end(), l_lower.begin(), ::tolower);
            if (l_lower.find("\"apps\"") != std::string::npos) {
                in_apps = true;
                apps_brace_depth = 0;
            }
            continue;
        }

        // Track braces so we know when the "apps" block ends
        for (char c : l) {
            if (c == '{') apps_brace_depth++;
            else if (c == '}') {
                apps_brace_depth--;
                if (apps_brace_depth < 0) {
                    // We've closed past the opening brace of "apps" — stop
                    return playtimes;
                }
            }
        }

        // Inside "apps": a line with only a numeric quoted key is an appid
        size_t first_quote = line.find('"');
        size_t second_quote = (first_quote != std::string::npos) ? line.find('"', first_quote + 1) : std::string::npos;
        if (first_quote != std::string::npos && second_quote != std::string::npos) {
            std::string key = line.substr(first_quote + 1, second_quote - first_quote - 1);
            if (!key.empty() && std::all_of(key.begin(), key.end(), ::isdigit)) {
                // Check if there's a second value on the same line (key-value pair) or just a key (new block)
                size_t third_quote = line.find('"', second_quote + 1);
                if (third_quote == std::string::npos) {
                    // Only one quoted token — this is an appid block opener
                    current_appid = std::stoul(key);
                    continue;
                }
            }
        }

        if (current_appid != 0) {
            // Try each known playtime key name
            static const char* playtime_keys[] = { "\"Playtime\"", "\"playtime\"", "\"PlaytimeForever\"" };
            for (const char* pkey : playtime_keys) {
                size_t p_pos = line.find(pkey);
                if (p_pos == std::string::npos) continue;
                // Skip past the key string to find the value (next quoted string)
                size_t after_key = p_pos + strlen(pkey);
                size_t val_start = line.find('"', after_key);
                if (val_start == std::string::npos) continue;
                size_t val_end = line.find('"', val_start + 1);
                if (val_end == std::string::npos) continue;
                std::string val = line.substr(val_start + 1, val_end - val_start - 1);
                try {
                    playtimes[current_appid] = std::stoi(val);
                } catch (...) {}
                break;
            }
        }
    }
    return playtimes;
}

std::wstring locate_localconfig(const std::wstring& steam_path, unsigned int account_id) {
    if (account_id != 0) {
        std::wstring p = steam_path + L"\\userdata\\" + std::to_wstring(account_id) + L"\\config\\localconfig.vdf";
        if (FileExists(p)) return p;
    }
    
    std::wstring userdata_path = steam_path + L"\\userdata";
    std::wstring pattern = userdata_path + L"\\*";
    WIN32_FIND_DATAW ffd;
    HANDLE hFind = FindFirstFileW(pattern.c_str(), &ffd);
    std::wstring best_path = L"";
    ULONGLONG max_mtime = 0;

    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                wchar_t* end;
                unsigned long id = wcstoul(ffd.cFileName, &end, 10);
                if (*end == 0 && id != 0) {
                    std::wstring p = userdata_path + L"\\" + ffd.cFileName + L"\\config\\localconfig.vdf";
                    if (FileExists(p)) {
                        ULARGE_INTEGER ull;
                        ull.LowPart = ffd.ftLastWriteTime.dwLowDateTime;
                        ull.HighPart = ffd.ftLastWriteTime.dwHighDateTime;
                        if (ull.QuadPart > max_mtime) {
                            max_mtime = ull.QuadPart;
                            best_path = p;
                        }
                    }
                }
            }
        } while (FindNextFileW(hFind, &ffd) != 0);
        FindClose(hFind);
    }
    return best_path;
}

void run_headless_emulation(unsigned int appid) {
    HKEY hKey;
    std::wstring steam_path = L"";
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        wchar_t path[MAX_PATH];
        DWORD size = sizeof(path);
        if (RegQueryValueExW(hKey, L"SteamPath", NULL, NULL, (LPBYTE)path, &size) == ERROR_SUCCESS) {
            steam_path = path;
        }
        RegCloseKey(hKey);
    }
    if (steam_path.empty()) {
        if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"Software\\Valve\\Steam", 0, KEY_READ | KEY_WOW64_32KEY, &hKey) == ERROR_SUCCESS) {
            wchar_t path[MAX_PATH];
            DWORD size = sizeof(path);
            if (RegQueryValueExW(hKey, L"InstallPath", NULL, NULL, (LPBYTE)path, &size) == ERROR_SUCCESS) {
                steam_path = path;
            }
            RegCloseKey(hKey);
        }
    }
    if (steam_path.empty()) return;
    std::replace(steam_path.begin(), steam_path.end(), L'/', L'\\');

    SetDllDirectoryW(steam_path.c_str());
    SetEnvironmentVariableW(L"SteamAppId", std::to_wstring(appid).c_str());

    std::wstring dll_path = steam_path + L"\\steamclient64.dll";
    HMODULE hSteamClient = LoadLibraryW(dll_path.c_str());
    if (!hSteamClient) return;

    CreateInterfaceProto CreateInterface = (CreateInterfaceProto)GetProcAddress(hSteamClient, "CreateInterface");
    if (!CreateInterface) { FreeLibrary(hSteamClient); return; }

    void* client_ptr = CreateInterface("SteamClient018", NULL);
    if (!client_ptr) { FreeLibrary(hSteamClient); return; }

    void** vtable = *(void***)client_ptr;
    CreateSteamPipeProto CreateSteamPipe = (CreateSteamPipeProto)vtable[0];
    ConnectToGlobalUserProto ConnectToGlobalUser = (ConnectToGlobalUserProto)vtable[2];

    int pipe = CreateSteamPipe(client_ptr);
    if (pipe == 0) { FreeLibrary(hSteamClient); return; }

    int user = ConnectToGlobalUser(client_ptr, pipe);
    if (user == 0) {
        ReleaseSteamPipeProto ReleaseSteamPipe = (ReleaseSteamPipeProto)vtable[1];
        ReleaseSteamPipe(client_ptr, pipe);
        FreeLibrary(hSteamClient);
        return;
    }

    CallbackMsg msg;
    int ignored = 0;
    BGetCallbackProto BGetCallback = (BGetCallbackProto)GetProcAddress(hSteamClient, "Steam_BGetCallback");
    FreeLastCallbackProto FreeLastCallback = (FreeLastCallbackProto)GetProcAddress(hSteamClient, "Steam_FreeLastCallback");

    if (BGetCallback && FreeLastCallback) {
        while (true) {
            while (BGetCallback(pipe, &msg, &ignored)) {
                FreeLastCallback(pipe);
            }
            Sleep(100);
        }
    }

    ReleaseUserProto ReleaseUser = (ReleaseUserProto)vtable[4];
    ReleaseUser(client_ptr, pipe, user);
    ReleaseSteamPipeProto ReleaseSteamPipe = (ReleaseSteamPipeProto)vtable[1];
    ReleaseSteamPipe(client_ptr, pipe);
    FreeLibrary(hSteamClient);
}

void load_config() {
    g_farm_list.clear();
    std::ifstream file(wstring_to_utf8(g_temp_config_file));
    if (file.is_open()) {
        std::string line;
        while (std::getline(file, line)) {
            if (line.empty()) continue;
            try { g_farm_list.insert(std::stoul(line)); } catch (...) {}
        }
    }
}

void save_config() {
    std::ofstream file(wstring_to_utf8(g_temp_config_file));
    if (file.is_open()) {
        for (unsigned int appid : g_farm_list) file << appid << "\n";
    }
}

void load_limits() {
    g_playtime_limits.clear();
    std::ifstream file(wstring_to_utf8(g_temp_limits_file));
    if (file.is_open()) {
        std::string line;
        while (std::getline(file, line)) {
            std::stringstream ss(line);
            std::string appid_str, limit_str;
            if (std::getline(ss, appid_str, '|') && std::getline(ss, limit_str)) {
                try { g_playtime_limits[std::stoul(appid_str)] = std::stod(limit_str); } catch (...) {}
            }
        }
    }
}

void save_limits() {
    std::ofstream file(wstring_to_utf8(g_temp_limits_file));
    if (file.is_open()) {
        for (auto const& pair : g_playtime_limits) file << pair.first << "|" << pair.second << "\n";
    }
}

void load_settings() {
    std::ifstream file(wstring_to_utf8(g_temp_settings_file));
    if (file.is_open()) {
        std::string line;
        while (std::getline(file, line)) {
            size_t eq = line.find('=');
            if (eq != std::string::npos) {
                std::string key = line.substr(0, eq);
                std::string val = line.substr(eq + 1);
                if (key == "auto_start_farming") g_auto_start_farming = (val == "1");
                else if (key == "auto_start_smart") g_auto_start_smart = (val == "1");
                else if (key == "start_in_tray") g_start_in_tray = (val == "1");
                else if (key == "auto_private") g_auto_private = (val == "1");
                else if (key == "smart_target_hours") {
                    try { g_smart_target_hours = std::stod(val); } catch (...) {}
                }
            }
        }
    }
}

void save_settings() {
    std::ofstream file(wstring_to_utf8(g_temp_settings_file));
    if (file.is_open()) {
        file << "auto_start_farming=" << (g_auto_start_farming ? "1" : "0") << "\n";
        file << "auto_start_smart=" << (g_auto_start_smart ? "1" : "0") << "\n";
        file << "start_in_tray=" << (g_start_in_tray ? "1" : "0") << "\n";
        file << "auto_private=" << (g_auto_private ? "1" : "0") << "\n";
        file << "smart_target_hours=" << g_smart_target_hours << "\n";
    }
}

void SetStartup(bool enable) {
    HKEY hKey;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_WRITE, &hKey) == ERROR_SUCCESS) {
        if (enable) {
            wchar_t exe_path[MAX_PATH];
            GetModuleFileNameW(NULL, exe_path, MAX_PATH);
            std::wstring path = L"\"" + std::wstring(exe_path) + L"\" --startup";
            RegSetValueExW(hKey, L"SteamPlaytimeManager", 0, REG_SZ, (BYTE*)path.c_str(), (path.size() + 1) * sizeof(wchar_t));
        } else {
            RegDeleteValueW(hKey, L"SteamPlaytimeManager");
        }
        RegCloseKey(hKey);
    }
}

bool GetStartupState() {
    HKEY hKey;
    bool enabled = false;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        if (RegQueryValueExW(hKey, L"SteamPlaytimeManager", NULL, NULL, NULL, NULL) == ERROR_SUCCESS) enabled = true;
        RegCloseKey(hKey);
    }
    return enabled;
}

void load_cache() {
    g_games.clear();
    std::ifstream file(wstring_to_utf8(g_temp_cache_file), std::ios::binary);
    if (file.is_open()) {
        std::string line;
        while (std::getline(file, line)) {
            std::stringstream ss(line);
            std::string appid_str, playtime_str, name;
            if (std::getline(ss, appid_str, '|') && std::getline(ss, playtime_str, '|') && std::getline(ss, name)) {
                try {
                    GameInfo info;
                    info.appid = std::stoul(appid_str);
                    info.playtime_mins = std::stoi(playtime_str);
                    info.name = name;
                    info.is_farming = (g_farm_list.find(info.appid) != g_farm_list.end());
                    info.is_running = false;
                    g_games.push_back(info);
                    g_name_cache[appid_str] = name;
                } catch (...) {}
            }
        }
    }
}

void save_cache() {
    std::ofstream file(wstring_to_utf8(g_temp_cache_file), std::ios::binary);
    if (file.is_open()) {
        for (const auto& g : g_games) file << g.appid << "|" << g.playtime_mins << "|" << g.name << "\n";
    }
}

void load_name_cache_from_disk() {
    std::ifstream file("playtime_manager_cache.json");
    if (!file.is_open()) return;
    std::string line;
    while (std::getline(file, line)) {
        size_t colon = line.find(':');
        if (colon != std::string::npos) {
            size_t k_start = line.find('"');
            size_t k_end = line.find('"', k_start + 1);
            if (k_start != std::string::npos && k_end != std::string::npos && k_end < colon) {
                std::string appid = line.substr(k_start + 1, k_end - k_start - 1);
                size_t v_start = line.find('"', colon);
                size_t v_end = line.find('"', v_start + 1);
                if (v_start != std::string::npos && v_end != std::string::npos) {
                    g_name_cache[appid] = line.substr(v_start + 1, v_end - v_start - 1);
                }
            }
        }
    }
}

void save_name_cache_to_disk() {
    std::ofstream file("playtime_manager_cache.json");
    if (file.is_open()) {
        file << "{\n";
        bool first = true;
        for (auto const& pair : g_name_cache) {
            if (!first) file << ",\n";
            first = false;
            file << "  \"" << pair.first << "\": \"" << pair.second << "\"";
        }
        file << "\n}\n";
    }
}

bool connect_steam() {
    try {
        HKEY hKey;
        g_steam_path = L"";
        if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Valve\\Steam", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
            wchar_t path[MAX_PATH];
            DWORD size = sizeof(path);
            if (RegQueryValueExW(hKey, L"SteamPath", NULL, NULL, (LPBYTE)path, &size) == ERROR_SUCCESS) g_steam_path = path;
            RegCloseKey(hKey);
        }
        if (g_steam_path.empty()) {
            if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"Software\\Valve\\Steam", 0, KEY_READ | KEY_WOW64_32KEY, &hKey) == ERROR_SUCCESS) {
                wchar_t path[MAX_PATH];
                DWORD size = sizeof(path);
                if (RegQueryValueExW(hKey, L"InstallPath", NULL, NULL, (LPBYTE)path, &size) == ERROR_SUCCESS) g_steam_path = path;
                RegCloseKey(hKey);
            }
        }
        if (g_steam_path.empty()) return false;
        std::replace(g_steam_path.begin(), g_steam_path.end(), L'/', L'\\');

        SetDllDirectoryW(g_steam_path.c_str());
        std::wstring dll_path = g_steam_path + L"\\steamclient64.dll";
        g_hSteamClient = LoadLibraryW(dll_path.c_str());
        if (!g_hSteamClient) return false;

        CreateInterfaceProto CreateInterface = (CreateInterfaceProto)GetProcAddress(g_hSteamClient, "CreateInterface");
        if (!CreateInterface) { FreeLibrary(g_hSteamClient); g_hSteamClient = NULL; return false; }

        g_client_ptr = CreateInterface("SteamClient018", NULL);
        if (!g_client_ptr) { FreeLibrary(g_hSteamClient); g_hSteamClient = NULL; return false; }

        void** vtable = *(void***)g_client_ptr;
        CreateSteamPipeProto CreateSteamPipe = (CreateSteamPipeProto)vtable[0];
        ConnectToGlobalUserProto ConnectToGlobalUser = (ConnectToGlobalUserProto)vtable[2];
        GetISteamUserProto GetISteamUser = (GetISteamUserProto)vtable[5];
        GetISteamAppsProto GetISteamApps = (GetISteamAppsProto)vtable[15];

        g_pipe = CreateSteamPipe(g_client_ptr);
        if (g_pipe == 0) { FreeLibrary(g_hSteamClient); g_hSteamClient = NULL; return false; }

        g_user = ConnectToGlobalUser(g_client_ptr, g_pipe);
        if (g_user == 0) {
            ReleaseSteamPipeProto ReleaseSteamPipe = (ReleaseSteamPipeProto)vtable[1];
            ReleaseSteamPipe(g_client_ptr, g_pipe);
            g_pipe = 0; FreeLibrary(g_hSteamClient); g_hSteamClient = NULL; return false;
        }

        void* user_ptr = GetISteamUser(g_client_ptr, g_user, g_pipe, "SteamUser012");
        g_apps_ptr = GetISteamApps(g_client_ptr, g_user, g_pipe, "STEAMAPPS_INTERFACE_VERSION001");

        if (user_ptr) {
            void** user_vtable = *(void***)user_ptr;
            typedef void (*GetSteamIdProto)(void* self, unsigned long long* steamId);
            GetSteamIdProto GetSteamId = (GetSteamIdProto)user_vtable[2];
            GetSteamId(user_ptr, &g_steam_id);
        }
        g_is_connected = true;
        return true;
    } catch (...) { return false; }
}

void disconnect_steam() {
    if (g_client_ptr && g_is_connected) {
        void** vtable = *(void***)g_client_ptr;
        if (g_user != 0) { ReleaseUserProto ReleaseUser = (ReleaseUserProto)vtable[4]; ReleaseUser(g_client_ptr, g_pipe, g_user); }
        if (g_pipe != 0) { ReleaseSteamPipeProto ReleaseSteamPipe = (ReleaseSteamPipeProto)vtable[1]; ReleaseSteamPipe(g_client_ptr, g_pipe); }
    }
    if (g_hSteamClient) FreeLibrary(g_hSteamClient);
}

std::string get_steam_game_name(unsigned int appid) {
    if (!g_apps_ptr) return "";
    void** vtable = *(void***)g_apps_ptr;
    GetAppDataProto GetAppData = (GetAppDataProto)vtable[0];
    char buf[1024] = {0};
    int res = GetAppData(g_apps_ptr, appid, "name", buf, 1024);
    return res > 0 ? std::string(buf) : "";
}

void ShowTrayIcon(HWND hwnd, bool show) {
    g_nid.cbSize = sizeof(NOTIFYICONDATAW);
    g_nid.hWnd = hwnd;
    g_nid.uID = IDI_TRAYICON;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = WM_TRAYICON;
    HICON hIcon = (HICON)LoadImageW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(1), IMAGE_ICON, 16, 16, 0);
    if (!hIcon) hIcon = LoadIconW(NULL, IDI_APPLICATION);
    g_nid.hIcon = hIcon;
    wcscpy_s(g_nid.szTip, L"Steam Playtime Manager");
    if (show) Shell_NotifyIconW(NIM_ADD, &g_nid);
    else Shell_NotifyIconW(NIM_DELETE, &g_nid);
}

void download_icon_async(unsigned int appid) {
    {
        std::lock_guard<std::mutex> lock(g_image_cache_mutex);
        if (g_downloading_icons.find(appid) != g_downloading_icons.end()) return;
        g_downloading_icons.insert(appid);
    }
    std::wstring local_path = g_temp_icons_dir + L"\\" + std::to_wstring(appid) + L".png";
    std::wstring url = L"https://shared.cloudflare.steamstatic.com/store_item_assets/steam/apps/" + std::to_wstring(appid) + L"/logo.png";
    std::thread([=]() {
        HRESULT hr = URLDownloadToFileW(NULL, url.c_str(), local_path.c_str(), 0, NULL);
        {
            std::lock_guard<std::mutex> lock(g_image_cache_mutex);
            g_downloading_icons.erase(appid);
        }
        if (SUCCEEDED(hr)) {
            std::ifstream f(wstring_to_utf8(local_path), std::ios::binary);
            char magic[8];
            if (f.read(magic, 8) && memcmp(magic, "\x89PNG\r\n\x1a\n", 8) == 0) PostMessageW(hwndMain, WM_ICON_DOWNLOADED, appid, 0);
            else { f.close(); DeleteFileW(local_path.c_str()); }
        }
    }).detach();
}

Gdiplus::Image* get_cached_image(unsigned int appid) {
    {
        std::lock_guard<std::mutex> lock(g_image_cache_mutex);
        auto it = g_image_cache.find(appid);
        if (it != g_image_cache.end()) return it->second;
    }
    std::wstring steam_logo_path = g_steam_path + L"\\appcache\\librarycache\\" + std::to_wstring(appid) + L"\\logo.png";
    if (FileExists(steam_logo_path)) {
        Gdiplus::Image* img = Gdiplus::Image::FromFile(steam_logo_path.c_str());
        if (img && img->GetLastStatus() == Gdiplus::Ok) {
            std::lock_guard<std::mutex> lock(g_image_cache_mutex);
            g_image_cache[appid] = img;
            return img;
        }
        if (img) delete img;
    }
    std::wstring temp_path = g_temp_icons_dir + L"\\" + std::to_wstring(appid) + L".png";
    if (FileExists(temp_path)) {
        Gdiplus::Image* img = Gdiplus::Image::FromFile(temp_path.c_str());
        if (img && img->GetLastStatus() == Gdiplus::Ok) {
            std::lock_guard<std::mutex> lock(g_image_cache_mutex);
            g_image_cache[appid] = img;
            return img;
        }
        if (img) delete img;
    }
    download_icon_async(appid);
    return NULL;
}

void start_emulation(unsigned int appid, const std::string& name) {
    if (g_running_processes.find(appid) != g_running_processes.end()) return;
    auto it_lim = g_playtime_limits.find(appid);
    if (it_lim != g_playtime_limits.end()) {
        double current_hours = 0;
        for (const auto& g : g_games) {
            if (g.appid == appid) { current_hours = g.playtime_mins / 60.0; break; }
        }
        if (current_hours >= it_lim->second) return; 
    }
    wchar_t exe_path[MAX_PATH];
    GetModuleFileNameW(NULL, exe_path, MAX_PATH);
    std::wstring cmd = L"\"" + std::wstring(exe_path) + L"\" --emulate " + std::to_wstring(appid);
    STARTUPINFOW si = { sizeof(si) };
    PROCESS_INFORMATION pi;
    if (CreateProcessW(NULL, (LPWSTR)cmd.c_str(), NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        g_running_processes[appid] = pi.hProcess;
        CloseHandle(pi.hThread);
        for (auto& g : g_games) { if (g.appid == appid) g.is_running = true; }
    }
}

void stop_emulation(unsigned int appid) {
    auto it = g_running_processes.find(appid);
    if (it != g_running_processes.end()) {
        TerminateProcess(it->second, 0);
        CloseHandle(it->second);
        g_running_processes.erase(it);
        for (auto& g : g_games) { if (g.appid == appid) g.is_running = false; }
    }
}

void run_smart_farming_rotation() {
    if (!g_is_smart_farming_active) return;
    std::vector<unsigned int> appids_to_stop;
    for (auto const& pair : g_running_processes) {
        unsigned int appid = pair.first;
        double current_hours = 0;
        for (const auto& g : g_games) { if (g.appid == appid) { current_hours = g.playtime_mins / 60.0; break; } }
        double limit = g_smart_target_hours;
        auto it_lim = g_playtime_limits.find(appid);
        if (it_lim != g_playtime_limits.end()) limit = it_lim->second;
        if (current_hours >= limit) appids_to_stop.push_back(appid);
    }
    for (unsigned int appid : appids_to_stop) stop_emulation(appid);

    int running_count = (int)g_running_processes.size();
    if (running_count >= 30) return;

    struct Candidate { unsigned int appid; std::string name; double current_hours; };
    std::vector<Candidate> candidates;

    for (const auto& g : g_games) {
        if (g_running_processes.find(g.appid) != g_running_processes.end()) continue;
        double current_hours = g.playtime_mins / 60.0;
        double limit = g_smart_target_hours;
        auto it_lim = g_playtime_limits.find(g.appid);
        if (it_lim != g_playtime_limits.end()) limit = it_lim->second;
        if (current_hours < limit) { Candidate c; c.appid = g.appid; c.name = g.name; c.current_hours = current_hours; candidates.push_back(c); }
    }
    std::sort(candidates.begin(), candidates.end(), [](const Candidate& a, const Candidate& b) { return a.current_hours < b.current_hours; });
    int to_start = 30 - running_count;
    for (int i = 0; i < to_start && i < (int)candidates.size(); ++i) start_emulation(candidates[i].appid, candidates[i].name);
}

void filter_games() {
    g_filtered_games.clear();
    int tab = g_current_tab;
    wchar_t wsearch[256] = {0};
    GetWindowTextW(hwndSearch, wsearch, 256);
    std::string search = wstring_to_utf8(wsearch);
    std::transform(search.begin(), search.end(), search.begin(), ::tolower);

    for (auto& g : g_games) {
        g.is_farming = (g_farm_list.find(g.appid) != g_farm_list.end());
        g.is_running = (g_running_processes.find(g.appid) != g_running_processes.end());
        if (tab == 1 && !g.is_farming) continue;
        if (!search.empty()) {
            std::string name_lower = g.name;
            std::transform(name_lower.begin(), name_lower.end(), name_lower.begin(), ::tolower);
            if (name_lower.find(search) == std::string::npos && std::to_string(g.appid).find(search) == std::string::npos) continue;
        }
        g_filtered_games.push_back(g);
    }
    ListView_SetItemCount(hwndList, (int)g_filtered_games.size());
    InvalidateRect(hwndList, NULL, TRUE);
}

void update_summary() {
    double total_hrs = 0;
    for (const auto& g : g_games) total_hrs += g.playtime_mins / 60.0;
    wchar_t buf[256];
    swprintf_s(buf, L"Games: %zu | Playtime: %.1f hrs | Selected: %zu/30 | Emulating: %zu", g_games.size(), total_hrs, g_farm_list.size(), g_running_processes.size());
    SetWindowTextW(hwndStatus, buf);
    if (g_farm_list.empty()) EnableWindow(hwndBtnStartFarm, FALSE);
    else EnableWindow(hwndBtnStartFarm, !g_is_farming_active && !g_is_smart_farming_active);
    EnableWindow(hwndBtnStartSmart, !g_is_farming_active && !g_is_smart_farming_active);
    EnableWindow(hwndBtnStopFarm, g_is_farming_active || g_is_smart_farming_active);
    InvalidateRect(hwndBtnStartFarm, NULL, TRUE);
    InvalidateRect(hwndBtnStartSmart, NULL, TRUE);
    InvalidateRect(hwndBtnStopFarm, NULL, TRUE);
}

void update_tab_visibility() {
    int show_lib = (g_current_tab == 0) ? SW_SHOW : SW_HIDE;
    int show_farm = (g_current_tab == 1) ? SW_SHOW : SW_HIDE;
    int show_settings = (g_current_tab == 2) ? SW_SHOW : SW_HIDE;
    ShowWindow(hwndSearch, show_lib); ShowWindow(hwndBtnRefresh, show_lib); ShowWindow(hwndSelectedGameLabel, show_lib);
    ShowWindow(hwndLimitLabel, show_lib); ShowWindow(hwndLimitEdit, show_lib); ShowWindow(hwndBtnSetLimit, show_lib); ShowWindow(hwndBtnClearLimit, show_lib);
    ShowWindow(hwndBtnStartFarm, show_farm); ShowWindow(hwndBtnStartSmart, show_farm); ShowWindow(hwndBtnStopFarm, show_farm);
    ShowWindow(hwndChkStartup, show_settings); ShowWindow(hwndChkAutoFarm, show_settings); ShowWindow(hwndChkAutoSmart, show_settings);
    ShowWindow(hwndChkStartTray, show_settings); ShowWindow(hwndChkAutoPrivate, show_settings); ShowWindow(hwndLabelSmartTarget, show_settings);
    ShowWindow(hwndSmartTargetEdit, show_settings); ShowWindow(hwndBtnSaveSettings, show_settings); ShowWindow(hwndBtnHideTray, show_settings);
    ShowWindow(hwndList, (g_current_tab == 2) ? SW_HIDE : SW_SHOW);
    InvalidateRect(hwndTabLib, NULL, TRUE); InvalidateRect(hwndTabFarm, NULL, TRUE); InvalidateRect(hwndTabSettings, NULL, TRUE);
}

void run_sync_thread() {
    std::thread([]() {
        int retries = 10;
        while (retries > 0) {
            if (connect_steam()) break;
            if (g_steam_path.empty()) break;
            retries--; Sleep(1000);
        }
        if (g_steam_path.empty()) { PostMessageW(hwndMain, WM_SYNC_COMPLETE, 0, 0); return; }

        unsigned int active_id = get_active_account_id();
        std::wstring vdf_path = locate_localconfig(g_steam_path, active_id);
        if (vdf_path.empty()) { PostMessageW(hwndMain, WM_SYNC_COMPLETE, 0, 0); return; }

        auto playtimes = parse_vdf_playtimes(vdf_path);
        std::vector<GameInfo> new_games;
        bool cache_updated = false;

        for (const auto& pair : playtimes) {
            unsigned int appid = pair.first;
            int playtime = pair.second;
            std::string appid_str = std::to_string(appid);
            std::string name = g_name_cache[appid_str];
            if (name.empty() || name.rfind("Unknown Game (", 0) == 0) {
                if (g_is_connected) {
                    name = get_steam_game_name(appid);
                    if (!name.empty()) { g_name_cache[appid_str] = name; cache_updated = true; }
                }
                if (name.empty()) name = "Unknown Game (" + appid_str + ")";
            }
            GameInfo g; g.appid = appid; g.name = name; g.playtime_mins = playtime;
            g.is_farming = (g_farm_list.find(appid) != g_farm_list.end());
            g.is_running = (g_running_processes.find(appid) != g_running_processes.end());
            new_games.push_back(g);
        }
        if (cache_updated) save_name_cache_to_disk();
        std::sort(new_games.begin(), new_games.end(), [](const GameInfo& a, const GameInfo& b) { return a.playtime_mins > b.playtime_mins; });
        g_games = new_games; save_cache();
        PostMessageW(hwndMain, WM_SYNC_COMPLETE, 1, 0);
    }).detach();
}

void toggle_emulation(unsigned int appid, const std::string& name) {
    if (g_running_processes.find(appid) != g_running_processes.end()) stop_emulation(appid);
    else start_emulation(appid, name);
    filter_games(); update_summary();
}

void toggle_farm_status(unsigned int appid) {
    auto it = g_farm_list.find(appid);
    if (it != g_farm_list.end()) g_farm_list.erase(it);
    else {
        if (g_farm_list.size() >= 30) { MessageBoxW(hwndMain, L"You can only select up to 30 games to emulate simultaneously.", L"Limit Reached", MB_OK | MB_ICONWARNING); return; }
        g_farm_list.insert(appid);
    }
    save_config(); filter_games(); update_summary();
}

void start_auto_farming() {
    if (g_farm_list.empty()) return;
    if (!g_is_connected) { MessageBoxW(hwndMain, L"Steam Client is not running. Please start Steam first.", L"Error", MB_OK | MB_ICONERROR); return; }
    g_is_farming_active = true; SetWindowTextW(hwndBtnStartFarm, L"FARMING...");
    for (unsigned int appid : g_farm_list) {
        std::string name = "";
        for (const auto& g : g_games) { if (g.appid == appid) name = g.name; }
        start_emulation(appid, name);
    }
    filter_games(); update_summary();
}

void stop_auto_farming() {
    g_is_farming_active = false; SetWindowTextW(hwndBtnStartFarm, L"START AUTO-FARMING");
    for (unsigned int appid : g_farm_list) stop_emulation(appid);
    filter_games(); update_summary();
}

void start_smart_farming() {
    if (!g_is_connected) { MessageBoxW(hwndMain, L"Steam Client is not running. Please start Steam first.", L"Error", MB_OK | MB_ICONERROR); return; }
    g_is_smart_farming_active = true; SetWindowTextW(hwndBtnStartSmart, L"SMART FARMING...");
    run_smart_farming_rotation(); filter_games(); update_summary();
}

void stop_smart_farming() {
    g_is_smart_farming_active = false; SetWindowTextW(hwndBtnStartSmart, L"START SMART FARM");
    std::vector<unsigned int> appids_to_stop;
    for (auto const& pair : g_running_processes) appids_to_stop.push_back(pair.first);
    for (unsigned int appid : appids_to_stop) stop_emulation(appid);
    filter_games(); update_summary();
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            hwndMain = hwnd;
            BOOL useDark = TRUE; DwmSetWindowAttribute(hwnd, 20, &useDark, sizeof(useDark)); 
            HFONT hFont = CreateFontW(14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Courier New");

            hwndTabLib = CreateWindowExW(0, L"BUTTON", L"LIBRARY", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 15, 15, 110, 26, hwnd, (HMENU)IDC_TAB_LIB, GetModuleHandle(NULL), NULL);
            hwndTabFarm = CreateWindowExW(0, L"BUTTON", L"AUTO-FARM", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 130, 15, 110, 26, hwnd, (HMENU)IDC_TAB_FARM, GetModuleHandle(NULL), NULL);
            hwndTabSettings = CreateWindowExW(0, L"BUTTON", L"SETTINGS", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 245, 15, 110, 26, hwnd, (HMENU)IDC_TAB_SETTINGS, GetModuleHandle(NULL), NULL);
            hwndSearch = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_BORDER, 15, 50, 450, 26, hwnd, (HMENU)IDC_SEARCH, GetModuleHandle(NULL), NULL);
            SendMessageW(hwndSearch, WM_SETFONT, (WPARAM)hFont, TRUE); SendMessageW(hwndSearch, EM_SETCUEBANNER, FALSE, (LPARAM)L"Search games by name or AppID...");

            hwndBtnRefresh = CreateWindowExW(0, L"BUTTON", L"REFRESH", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 475, 50, 110, 26, hwnd, (HMENU)IDC_REFRESH, GetModuleHandle(NULL), NULL);
            hwndList = CreateWindowExW(0, WC_LISTVIEWW, L"", WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_OWNERDATA | LVS_SINGLESEL | LVS_NOCOLUMNHEADER, 15, 90, 570, 310, hwnd, (HMENU)IDC_LISTVIEW, GetModuleHandle(NULL), NULL);
            SendMessageW(hwndList, WM_SETFONT, (WPARAM)hFont, TRUE);
            ListView_SetExtendedListViewStyle(hwndList, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
            ListView_SetBkColor(hwndList, COLOR_BG); ListView_SetTextBkColor(hwndList, COLOR_BG); ListView_SetTextColor(hwndList, COLOR_TEXT);
            SetWindowTheme(hwndList, L"Explorer", NULL);

            HIMAGELIST hImgList = ImageList_Create(36, 36, ILC_COLOR32, 1, 1); ListView_SetImageList(hwndList, hImgList, LVSIL_SMALL);

            LVCOLUMNW col; col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
            col.cx = 220; col.pszText = (LPWSTR)L"GAME NAME"; ListView_InsertColumn(hwndList, 0, &col);
            col.cx = 170; col.pszText = (LPWSTR)L"PLAYTIME"; ListView_InsertColumn(hwndList, 1, &col);
            col.cx = 85; col.pszText = (LPWSTR)L"AUTO-FARM"; ListView_InsertColumn(hwndList, 2, &col);
            col.cx = 70; col.pszText = (LPWSTR)L"STATUS"; ListView_InsertColumn(hwndList, 3, &col);

            hwndSelectedGameLabel = CreateWindowExW(0, L"STATIC", L"No game selected", WS_CHILD | WS_VISIBLE | SS_LEFT, 15, 410, 570, 20, hwnd, NULL, GetModuleHandle(NULL), NULL); SendMessageW(hwndSelectedGameLabel, WM_SETFONT, (WPARAM)hFont, TRUE);
            hwndLimitLabel = CreateWindowExW(0, L"STATIC", L"Playtime Limit (hours):", WS_CHILD | WS_VISIBLE | SS_LEFT, 15, 437, 200, 20, hwnd, NULL, GetModuleHandle(NULL), NULL); SendMessageW(hwndLimitLabel, WM_SETFONT, (WPARAM)hFont, TRUE);
            hwndLimitEdit = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | WS_BORDER, 220, 435, 80, 22, hwnd, (HMENU)IDC_LIMIT_EDIT, GetModuleHandle(NULL), NULL); SendMessageW(hwndLimitEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
            hwndBtnSetLimit = CreateWindowExW(0, L"BUTTON", L"SET LIMIT", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 310, 435, 110, 22, hwnd, (HMENU)IDC_BTN_SET_LIMIT, GetModuleHandle(NULL), NULL);
            hwndBtnClearLimit = CreateWindowExW(0, L"BUTTON", L"CLEAR LIMIT", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 430, 435, 110, 22, hwnd, (HMENU)IDC_BTN_CLEAR_LIMIT, GetModuleHandle(NULL), NULL);

            hwndBtnStartFarm = CreateWindowExW(0, L"BUTTON", L"START AUTO-FARMING", WS_CHILD | BS_OWNERDRAW, 15, 50, 210, 26, hwnd, (HMENU)IDC_BTN_START_FARM, GetModuleHandle(NULL), NULL);
            hwndBtnStartSmart = CreateWindowExW(0, L"BUTTON", L"START SMART FARM", WS_CHILD | BS_OWNERDRAW, 235, 50, 210, 26, hwnd, (HMENU)IDC_BTN_START_SMART, GetModuleHandle(NULL), NULL);
            hwndBtnStopFarm = CreateWindowExW(0, L"BUTTON", L"STOP", WS_CHILD | BS_OWNERDRAW, 455, 50, 130, 26, hwnd, (HMENU)IDC_BTN_STOP_FARM, GetModuleHandle(NULL), NULL);

            hwndChkStartup = CreateWindowExW(0, L"BUTTON", L"Startup on Windows logon", WS_CHILD | BS_AUTOCHECKBOX, 30, 100, 400, 22, hwnd, (HMENU)IDC_CHK_STARTUP, GetModuleHandle(NULL), NULL); SendMessageW(hwndChkStartup, WM_SETFONT, (WPARAM)hFont, TRUE); if (GetStartupState()) SendMessageW(hwndChkStartup, BM_SETCHECK, BST_CHECKED, 0);
            hwndChkAutoFarm = CreateWindowExW(0, L"BUTTON", L"Auto start auto-farming on launch", WS_CHILD | BS_AUTOCHECKBOX, 30, 135, 400, 22, hwnd, (HMENU)IDC_CHK_AUTOFARM, GetModuleHandle(NULL), NULL); SendMessageW(hwndChkAutoFarm, WM_SETFONT, (WPARAM)hFont, TRUE); if (g_auto_start_farming) SendMessageW(hwndChkAutoFarm, BM_SETCHECK, BST_CHECKED, 0);
            hwndChkAutoSmart = CreateWindowExW(0, L"BUTTON", L"Auto start smart auto-farming on launch", WS_CHILD | BS_AUTOCHECKBOX, 30, 170, 400, 22, hwnd, (HMENU)IDC_CHK_AUTOSMART, GetModuleHandle(NULL), NULL); SendMessageW(hwndChkAutoSmart, WM_SETFONT, (WPARAM)hFont, TRUE); if (g_auto_start_smart) SendMessageW(hwndChkAutoSmart, BM_SETCHECK, BST_CHECKED, 0);
            hwndChkStartTray = CreateWindowExW(0, L"BUTTON", L"Start in system tray", WS_CHILD | BS_AUTOCHECKBOX, 30, 205, 400, 22, hwnd, (HMENU)IDC_CHK_STARTTRAY, GetModuleHandle(NULL), NULL); SendMessageW(hwndChkStartTray, WM_SETFONT, (WPARAM)hFont, TRUE); if (g_start_in_tray) SendMessageW(hwndChkStartTray, BM_SETCHECK, BST_CHECKED, 0);
            hwndChkAutoPrivate = CreateWindowExW(0, L"STATIC", L"Tip: Go 'Invisible' in Steam to farm privately.", WS_CHILD | SS_LEFT, 30, 240, 450, 22, hwnd, NULL, GetModuleHandle(NULL), NULL); SendMessageW(hwndChkAutoPrivate, WM_SETFONT, (WPARAM)hFont, TRUE);

            hwndLabelSmartTarget = CreateWindowExW(0, L"STATIC", L"Smart Autofarm Target (hours):", WS_CHILD | SS_LEFT, 30, 277, 260, 20, hwnd, NULL, GetModuleHandle(NULL), NULL); SendMessageW(hwndLabelSmartTarget, WM_SETFONT, (WPARAM)hFont, TRUE);
            hwndSmartTargetEdit = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | ES_AUTOHSCROLL | WS_BORDER, 295, 275, 80, 22, hwnd, (HMENU)IDC_SMART_EDIT, GetModuleHandle(NULL), NULL); SendMessageW(hwndSmartTargetEdit, WM_SETFONT, (WPARAM)hFont, TRUE);
            wchar_t smart_buf[64]; swprintf_s(smart_buf, L"%.1f", g_smart_target_hours); SetWindowTextW(hwndSmartTargetEdit, smart_buf);

            hwndBtnSaveSettings = CreateWindowExW(0, L"BUTTON", L"SAVE SETTINGS", WS_CHILD | BS_OWNERDRAW, 30, 315, 160, 26, hwnd, (HMENU)IDC_BTN_SAVE_SETTINGS, GetModuleHandle(NULL), NULL);
            hwndBtnHideTray = CreateWindowExW(0, L"BUTTON", L"HIDE IN SYSTEM TRAY", WS_CHILD | BS_OWNERDRAW, 200, 315, 200, 26, hwnd, (HMENU)IDC_BTN_HIDE_TRAY, GetModuleHandle(NULL), NULL);
            hwndStatus = CreateWindowExW(0, L"STATIC", L"Loading cache list...", WS_CHILD | WS_VISIBLE | SS_LEFT, 15, 475, 570, 20, hwnd, (HMENU)IDC_STATUS, GetModuleHandle(NULL), NULL);
            HFONT hStatusFont = CreateFontW(14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Courier New");
            SendMessageW(hwndStatus, WM_SETFONT, (WPARAM)hStatusFont, TRUE);

            SetTimer(hwnd, 1, 1000, NULL);
            break;
        }
        case WM_TIMER: {
            static int second_counter = 0; second_counter++;
            std::vector<unsigned int> exited;
            for (auto const& pair : g_running_processes) {
                DWORD code = 0;
                if (GetExitCodeProcess(pair.second, &code) && code != STILL_ACTIVE) { exited.push_back(pair.first); CloseHandle(pair.second); }
            }
            if (!exited.empty()) {
                for (unsigned int appid : exited) {
                    g_running_processes.erase(appid);
                    for (auto& g : g_games) { if (g.appid == appid) g.is_running = false; }
                }
                filter_games(); update_summary();
            }
            if (second_counter >= 60) {
                second_counter = 0; bool updated = false;
                for (auto const& pair : g_running_processes) {
                    unsigned int appid = pair.first;
                    for (auto& g : g_games) {
                        if (g.appid == appid) {
                            g.playtime_mins += 1; updated = true;
                            double current_hours = g.playtime_mins / 60.0; bool stop_game = false;
                            auto it_lim = g_playtime_limits.find(appid);
                            if (it_lim != g_playtime_limits.end() && current_hours >= it_lim->second) stop_game = true;
                            if (g_is_smart_farming_active) {
                                double smart_limit = g_smart_target_hours;
                                if (it_lim != g_playtime_limits.end()) smart_limit = it_lim->second;
                                if (current_hours >= smart_limit) stop_game = true;
                            }
                            if (stop_game) { stop_emulation(appid); if (g_is_smart_farming_active) run_smart_farming_rotation(); }
                        }
                    }
                }
                if (g_is_smart_farming_active) run_smart_farming_rotation();
                if (updated) { filter_games(); update_summary(); }
            }
            break;
        }
        case WM_DRAWITEM: {
            DRAWITEMSTRUCT* pDIS = (DRAWITEMSTRUCT*)lParam; HDC hdc = pDIS->hDC; RECT rect = pDIS->rcItem; UINT state = pDIS->itemState;
            COLORREF bg_color = COLOR_INPUT_BG; COLORREF fg_color = COLOR_TEXT;
            bool is_disabled = (state & ODS_DISABLED), is_selected = (state & ODS_SELECTED);
            
            if (pDIS->CtlID == IDC_TAB_LIB && g_current_tab == 0) { bg_color = COLOR_ACCENT; fg_color = RGB(0, 0, 0); }
            else if (pDIS->CtlID == IDC_TAB_FARM && g_current_tab == 1) { bg_color = COLOR_ACCENT; fg_color = RGB(0, 0, 0); }
            else if (pDIS->CtlID == IDC_TAB_SETTINGS && g_current_tab == 2) { bg_color = COLOR_ACCENT; fg_color = RGB(0, 0, 0); }
            else if (pDIS->CtlID == IDC_BTN_START_FARM) {
                if (is_disabled) { bg_color = COLOR_INPUT_BG; fg_color = RGB(80, 80, 80); }
                else if (g_is_farming_active) { bg_color = COLOR_ACTIVE_BG; fg_color = COLOR_ACCENT; }
                else { bg_color = COLOR_ACCENT; fg_color = RGB(0, 0, 0); }
            } else if (pDIS->CtlID == IDC_BTN_START_SMART) {
                if (is_disabled) { bg_color = COLOR_INPUT_BG; fg_color = RGB(80, 80, 80); }
                else if (g_is_smart_farming_active) { bg_color = COLOR_ACTIVE_BG; fg_color = COLOR_ACCENT; }
                else { bg_color = COLOR_ACCENT; fg_color = RGB(0, 0, 0); }
            } else if (pDIS->CtlID == IDC_BTN_STOP_FARM) {
                if (is_disabled) { bg_color = COLOR_INPUT_BG; fg_color = RGB(80, 80, 80); }
                else { bg_color = COLOR_RED; fg_color = RGB(255, 255, 255); }
            } else if (pDIS->CtlID == IDC_REFRESH || pDIS->CtlID == IDC_BTN_SET_LIMIT || pDIS->CtlID == IDC_BTN_CLEAR_LIMIT || pDIS->CtlID == IDC_BTN_SAVE_SETTINGS || pDIS->CtlID == IDC_BTN_HIDE_TRAY) {
                bg_color = COLOR_INPUT_BG; fg_color = COLOR_TEXT; if (is_selected) bg_color = COLOR_ROW_HIGHLIGHT;
            }
            HBRUSH hBrush = CreateSolidBrush(bg_color); FillRect(hdc, &rect, hBrush); DeleteObject(hBrush);
            HPEN hPen = CreatePen(PS_SOLID, 1, COLOR_BORDER); HGDIOBJ oldPen = SelectObject(hdc, hPen); HGDIOBJ oldBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));
            Rectangle(hdc, rect.left, rect.top, rect.right, rect.bottom); SelectObject(hdc, oldPen); SelectObject(hdc, oldBrush); DeleteObject(hPen);
            
            wchar_t text[256] = {0}; GetWindowTextW(pDIS->hwndItem, text, 256);
            SetTextColor(hdc, fg_color); SetBkMode(hdc, TRANSPARENT);
            HFONT hFont = CreateFontW(13, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Courier New");
            HGDIOBJ oldFont = SelectObject(hdc, hFont); DrawTextW(hdc, text, -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            SelectObject(hdc, oldFont); DeleteObject(hFont);
            return TRUE;
        }
        case WM_CTLCOLORSTATIC: {
            HDC hdc = (HDC)wParam; HWND hwndStatic = (HWND)lParam;
            if (hwndStatic == hwndStatus) { SetTextColor(hdc, COLOR_ACCENT); SetBkColor(hdc, COLOR_BG); return (LRESULT)CreateSolidBrush(COLOR_BG); }
            if (hwndStatic == hwndSelectedGameLabel || hwndStatic == hwndLimitLabel || hwndStatic == hwndLabelSmartTarget || hwndStatic == hwndChkStartup || hwndStatic == hwndChkAutoFarm || hwndStatic == hwndChkAutoSmart || hwndStatic == hwndChkStartTray || hwndStatic == hwndChkAutoPrivate) {
                SetTextColor(hdc, COLOR_TEXT); SetBkColor(hdc, COLOR_BG); return (LRESULT)CreateSolidBrush(COLOR_BG);
            }
            break;
        }
        case WM_CTLCOLOREDIT: { HDC hdc = (HDC)wParam; SetTextColor(hdc, COLOR_TEXT); SetBkColor(hdc, COLOR_INPUT_BG); return (LRESULT)CreateSolidBrush(COLOR_INPUT_BG); }
        case WM_COMMAND: {
            int controlId = LOWORD(wParam); int notification = HIWORD(wParam);
            if (controlId == IDC_SEARCH && notification == EN_CHANGE) filter_games();
            else if (controlId == IDC_REFRESH) run_sync_thread();
            else if (controlId == IDC_BTN_START_FARM) start_auto_farming();
            else if (controlId == IDC_BTN_START_SMART) start_smart_farming();
            else if (controlId == IDC_BTN_STOP_FARM) { if (g_is_farming_active) stop_auto_farming(); if (g_is_smart_farming_active) stop_smart_farming(); }
            else if (controlId == IDC_TAB_LIB) { g_current_tab = 0; update_tab_visibility(); filter_games(); }
            else if (controlId == IDC_TAB_FARM) { g_current_tab = 1; update_tab_visibility(); filter_games(); }
            else if (controlId == IDC_TAB_SETTINGS) { g_current_tab = 2; update_tab_visibility(); }
            else if (controlId == IDC_BTN_SET_LIMIT) {
                if (g_selected_appid != 0) {
                    wchar_t txt[128]; GetWindowTextW(hwndLimitEdit, txt, 128);
                    try {
                        double limit = std::stod(txt); g_playtime_limits[g_selected_appid] = limit; save_limits();
                        double current_hours = 0;
                        for (const auto& g : g_games) { if (g.appid == g_selected_appid) { current_hours = g.playtime_mins / 60.0; break; } }
                        if (current_hours >= limit) stop_emulation(g_selected_appid);
                        filter_games(); update_summary();
                    } catch (...) {}
                }
            } else if (controlId == IDC_BTN_CLEAR_LIMIT) {
                if (g_selected_appid != 0) { g_playtime_limits.erase(g_selected_appid); save_limits(); SetWindowTextW(hwndLimitEdit, L""); filter_games(); update_summary(); }
            } else if (controlId == IDC_BTN_SAVE_SETTINGS) {
                g_auto_start_farming = (SendMessageW(hwndChkAutoFarm, BM_GETCHECK, 0, 0) == BST_CHECKED);
                g_auto_start_smart = (SendMessageW(hwndChkAutoSmart, BM_GETCHECK, 0, 0) == BST_CHECKED);
                g_start_in_tray = (SendMessageW(hwndChkStartTray, BM_GETCHECK, 0, 0) == BST_CHECKED);
                wchar_t val_buf[128]; GetWindowTextW(hwndSmartTargetEdit, val_buf, 128);
                try { g_smart_target_hours = std::stod(val_buf); } catch (...) {}
                SetStartup(SendMessageW(hwndChkStartup, BM_GETCHECK, 0, 0) == BST_CHECKED); save_settings();
                MessageBoxW(hwnd, L"Settings saved successfully.", L"Success", MB_OK | MB_ICONINFORMATION);
            } else if (controlId == IDC_BTN_HIDE_TRAY) { ShowWindow(hwnd, SW_HIDE); ShowTrayIcon(hwnd, true); }
            break;
        }
        case WM_NOTIFY: {
            LPNMHDR lpnmhdr = (LPNMHDR)lParam;
            if (lpnmhdr->idFrom == IDC_LISTVIEW && lpnmhdr->code == LVN_ITEMCHANGED) {
                LPNMLISTVIEW pnmv = (LPNMLISTVIEW)lParam;
                if ((pnmv->uChanged & LVIF_STATE) && (pnmv->uNewState & LVIS_SELECTED)) {
                    int index = pnmv->iItem;
                    if (index >= 0 && index < (int)g_filtered_games.size()) {
                        g_selected_appid = g_filtered_games[index].appid; g_selected_game_name = g_filtered_games[index].name;
                        wchar_t buf[256]; swprintf_s(buf, L"Game: %s (AppID: %u)", utf8_to_wstring(g_selected_game_name).c_str(), g_selected_appid); SetWindowTextW(hwndSelectedGameLabel, buf);
                        auto it = g_playtime_limits.find(g_selected_appid);
                        if (it != g_playtime_limits.end()) { swprintf_s(buf, L"%.1f", it->second); SetWindowTextW(hwndLimitEdit, buf); }
                        else SetWindowTextW(hwndLimitEdit, L"");
                    }
                }
            }
            if (lpnmhdr->idFrom == IDC_LISTVIEW && lpnmhdr->code == LVN_GETDISPINFO) {
                NMLVDISPINFO* plvdi = (NMLVDISPINFO*)lParam; int index = plvdi->item.iItem; int subItem = plvdi->item.iSubItem;
                if (index >= 0 && index < (int)g_filtered_games.size()) {
                    GameInfo& game = g_filtered_games[index]; get_cached_image(game.appid);
                    if (plvdi->item.mask & LVIF_TEXT) {
                        if (subItem == 0) wcsncpy_s(plvdi->item.pszText, plvdi->item.cchTextMax, utf8_to_wstring(game.name).c_str(), _TRUNCATE);
                        else if (subItem == 1) {
                            double hrs = game.playtime_mins / 60.0; wchar_t buf[64];
                            auto it_lim = g_playtime_limits.find(game.appid);
                            if (it_lim != g_playtime_limits.end()) swprintf_s(buf, L"%.1f / %.1f hrs", hrs, it_lim->second);
                            else swprintf_s(buf, L"%.1f hrs", hrs);
                            wcsncpy_s(plvdi->item.pszText, plvdi->item.cchTextMax, buf, _TRUNCATE);
                        }
                        else if (subItem == 2) wcsncpy_s(plvdi->item.pszText, plvdi->item.cchTextMax, game.is_farming ? L"[✓ FARMING]" : L"[+ FARM]", _TRUNCATE);
                        else if (subItem == 3) wcsncpy_s(plvdi->item.pszText, plvdi->item.cchTextMax, game.is_running ? L"[ RUNNING ]" : L"[ EMULATE ]", _TRUNCATE);
                    }
                }
                break;
            }
            if (lpnmhdr->idFrom == IDC_LISTVIEW && (lpnmhdr->code == NM_CLICK || lpnmhdr->code == NM_DBLCLK)) {
                LPNMITEMACTIVATE lpnmia = (LPNMITEMACTIVATE)lParam; int index = lpnmia->iItem; int subItem = lpnmia->iSubItem;
                if (index >= 0 && index < (int)g_filtered_games.size()) {
                    GameInfo& game = g_filtered_games[index];
                    if (lpnmhdr->code == NM_CLICK) {
                        if (subItem == 2) toggle_farm_status(game.appid);
                        else if (subItem == 3) toggle_emulation(game.appid, game.name);
                    } else if (lpnmhdr->code == NM_DBLCLK) toggle_emulation(game.appid, game.name);
                }
            }
            if (lpnmhdr->idFrom == IDC_LISTVIEW && lpnmhdr->code == NM_CUSTOMDRAW) {
                LPNMLVCUSTOMDRAW lplvcd = (LPNMLVCUSTOMDRAW)lParam;
                switch (lplvcd->nmcd.dwDrawStage) {
                    case CDDS_PREPAINT: return CDRF_NOTIFYITEMDRAW;
                    case CDDS_ITEMPREPAINT: return CDRF_NOTIFYSUBITEMDRAW;
                    case CDDS_SUBITEM | CDDS_ITEMPREPAINT: {
                        int itemIndex = (int)lplvcd->nmcd.dwItemSpec; int subItemIndex = lplvcd->iSubItem; HDC hdc = lplvcd->nmcd.hdc; RECT rect;
                        ListView_GetSubItemRect(lpnmhdr->hwndFrom, itemIndex, subItemIndex, LVIR_BOUNDS, &rect);
                        GameInfo& game = g_filtered_games[itemIndex]; COLORREF bg_color = COLOR_INPUT_BG; COLORREF fg_color = COLOR_TEXT;
                        if (game.is_running) bg_color = COLOR_ACTIVE_BG;
                        if (ListView_GetItemState(lpnmhdr->hwndFrom, itemIndex, LVIS_SELECTED) & LVIS_SELECTED) bg_color = COLOR_ROW_HIGHLIGHT;
                        HBRUSH hBrush = CreateSolidBrush(bg_color); FillRect(hdc, &rect, hBrush); DeleteObject(hBrush);

                        if (subItemIndex == 0) {
                            int av_x = rect.left + 8, av_y = rect.top + 4, av_size = 32;
                            Gdiplus::Image* img = get_cached_image(game.appid);
                            if (img) {
                                Gdiplus::Graphics graphics(hdc); int img_w = img->GetWidth(), img_h = img->GetHeight(); float aspect = (float)img_w / (float)img_h;
                                int draw_w = av_size, draw_h = av_size, draw_x = av_x, draw_y = av_y;
                                if (aspect > 1.0f) { draw_h = (int)((float)av_size / aspect); draw_y = av_y + (av_size - draw_h) / 2; }
                                else { draw_w = (int)((float)av_size * aspect); draw_x = av_x + (av_size - draw_w) / 2; }
                                graphics.DrawImage(img, draw_x, draw_y, draw_w, draw_h);
                            } else {
                                HBRUSH hCircleBrush = CreateSolidBrush(get_avatar_color(game.appid)); HGDIOBJ oldBrush = SelectObject(hdc, hCircleBrush);
                                HPEN hPen = CreatePen(PS_SOLID, 1, COLOR_BORDER); HGDIOBJ oldPen = SelectObject(hdc, hPen);
                                Ellipse(hdc, av_x, av_y, av_x + av_size, av_y + av_size);
                                SelectObject(hdc, oldBrush); SelectObject(hdc, oldPen); DeleteObject(hCircleBrush); DeleteObject(hPen);
                                std::wstring initials = get_initials(game.name); SetTextColor(hdc, RGB(255, 255, 255)); SetBkMode(hdc, TRANSPARENT);
                                HFONT font = CreateFontW(12, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Courier New");
                                HGDIOBJ oldFont = SelectObject(hdc, font); RECT textRect = { av_x, av_y, av_x + av_size, av_y + av_size };
                                DrawTextW(hdc, initials.c_str(), -1, &textRect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                                SelectObject(hdc, oldFont); DeleteObject(font);
                            }
                            RECT nameRect = rect; nameRect.left += 48; SetTextColor(hdc, RGB(255, 255, 255)); SetBkMode(hdc, TRANSPARENT);
                            HFONT font = CreateFontW(14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
                            HGDIOBJ oldFont = SelectObject(hdc, font); DrawTextW(hdc, utf8_to_wstring(game.name).c_str(), -1, &nameRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                            SelectObject(hdc, oldFont); DeleteObject(font);
                        } else if (subItemIndex == 1) {
                            double hrs = game.playtime_mins / 60.0; wchar_t buf[128];
                            auto it_lim = g_playtime_limits.find(game.appid);
                            if (it_lim != g_playtime_limits.end()) swprintf_s(buf, L"%.1f / %.1f hrs", hrs, it_lim->second);
                            else swprintf_s(buf, L"%.1f hrs", hrs);
                            SetTextColor(hdc, COLOR_ACCENT); SetBkMode(hdc, TRANSPARENT);
                            HFONT font = CreateFontW(14, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Courier New");
                            HGDIOBJ oldFont = SelectObject(hdc, font); RECT textRect = rect; textRect.right -= 10;
                            DrawTextW(hdc, buf, -1, &textRect, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
                            SelectObject(hdc, oldFont); DeleteObject(font);
                        } else if (subItemIndex == 2) {
                            SetTextColor(hdc, game.is_farming ? COLOR_ACCENT : COLOR_TEXT); SetBkMode(hdc, TRANSPARENT);
                            HFONT font = CreateFontW(13, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Courier New");
                            HGDIOBJ oldFont = SelectObject(hdc, font); DrawTextW(hdc, game.is_farming ? L"[✓ FARMING]" : L"[+ ADD FARM]", -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                            SelectObject(hdc, oldFont); DeleteObject(font);
                        } else if (subItemIndex == 3) {
                            COLORREF col = COLOR_TEXT; if (game.is_running || (game.is_farming && g_is_farming_active)) col = COLOR_ACCENT;
                            SetTextColor(hdc, col); SetBkMode(hdc, TRANSPARENT);
                            HFONT font = CreateFontW(13, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Courier New");
                            HGDIOBJ oldFont = SelectObject(hdc, font); DrawTextW(hdc, game.is_running ? L"[ RUNNING ]" : L"[ EMULATE ]", -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                            SelectObject(hdc, oldFont); DeleteObject(font);
                        }
                        return CDRF_SKIPDEFAULT;
                    }
                }
            }
            break;
        }
        case WM_ICON_DOWNLOADED: {
            unsigned int appid = (unsigned int)wParam;
            for (size_t i = 0; i < g_filtered_games.size(); i++) {
                if (g_filtered_games[i].appid == appid) { ListView_RedrawItems(hwndList, i, i); break; }
            }
            break;
        }
        case WM_SYNC_COMPLETE: {
            int success = (int)wParam;
            if (success) {
                g_is_connected = true;
                g_subtitle_var = L"Connected (Account ID: " + std::to_wstring(get_active_account_id()) + L")";
            } else {
                g_subtitle_var = L"Steam Client Offline. Displaying last cached playtimes.";
            }
            SetWindowTextW(hwndStatus, L"Library updated.");
            filter_games(); update_summary();
            
            static bool initial_auto_start = true;
            if (initial_auto_start) {
                initial_auto_start = false;
                if (g_auto_start_farming) start_auto_farming();
                else if (g_auto_start_smart) start_smart_farming();
            }
            break;
        }
        case WM_SYSCOMMAND: { if ((wParam & 0xFFF0) == SC_MINIMIZE) { ShowWindow(hwnd, SW_HIDE); ShowTrayIcon(hwnd, true); return 0; } break; }
        case WM_TRAYICON: {
            if (lParam == WM_LBUTTONDBLCLK) { ShowWindow(hwnd, SW_SHOW); ShowWindow(hwnd, SW_RESTORE); SetForegroundWindow(hwnd); ShowTrayIcon(hwnd, false); }
            else if (lParam == WM_RBUTTONUP) {
                POINT curPoint; GetCursorPos(&curPoint); HMENU hMenu = CreatePopupMenu();
                InsertMenuW(hMenu, 0, MF_BYPOSITION | MF_STRING, 2001, L"Restore"); InsertMenuW(hMenu, 1, MF_BYPOSITION | MF_STRING, 2002, L"Exit");
                SetForegroundWindow(hwnd); int id = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_NONOTIFY, curPoint.x, curPoint.y, 0, hwnd, NULL); DestroyMenu(hMenu);
                if (id == 2001) { ShowWindow(hwnd, SW_SHOW); ShowWindow(hwnd, SW_RESTORE); SetForegroundWindow(hwnd); ShowTrayIcon(hwnd, false); }
                else if (id == 2002) DestroyWindow(hwnd);
            }
            break;
        }
        case WM_CLOSE: { if (g_start_in_tray) { ShowWindow(hwnd, SW_HIDE); ShowTrayIcon(hwnd, true); return 0; } break; }
        case WM_DESTROY: {
            ShowTrayIcon(hwnd, false);
            for (auto const& pair : g_running_processes) { TerminateProcess(pair.second, 0); CloseHandle(pair.second); }
            g_running_processes.clear();
            for (auto const& pair : g_image_cache) delete pair.second;
            disconnect_steam(); PostQuitMessage(0); break;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int APIENTRY wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine, int nCmdShow) {
    int argc = 0; LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argc >= 3 && std::wstring(argv[1]) == L"--emulate") {
        try { unsigned int appid = std::stoul(argv[2]); run_headless_emulation(appid); } catch (...) {}
        LocalFree(argv); return 0;
    }
    bool startup_mode = false; if (argc >= 2 && std::wstring(argv[1]) == L"--startup") startup_mode = true;
    LocalFree(argv);

    Gdiplus::GdiplusStartupInput gdiplusStartupInput; ULONG_PTR gdiplusToken; Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);
    InitCommonControls();

    wchar_t appdata_path[MAX_PATH];
    if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, 0, appdata_path))) {
        std::wstring base_path = std::wstring(appdata_path) + L"\\SteamPlaytimeManager";
        CreateDirectoryW(base_path.c_str(), NULL);
        g_temp_icons_dir = base_path + L"\\icons"; CreateDirectoryW(g_temp_icons_dir.c_str(), NULL);
        g_temp_cache_file = base_path + L"\\games.txt"; g_temp_config_file = base_path + L"\\config.txt";
        g_temp_limits_file = base_path + L"\\limits.txt"; g_temp_settings_file = base_path + L"\\settings.txt";
    } else {
        wchar_t temp_path[MAX_PATH]; GetTempPathW(MAX_PATH, temp_path);
        g_temp_icons_dir = std::wstring(temp_path) + L"steam_playtime_manager_icons"; CreateDirectoryW(g_temp_icons_dir.c_str(), NULL);
        g_temp_cache_file = std::wstring(temp_path) + L"steam_playtime_manager_games.txt"; g_temp_config_file = std::wstring(temp_path) + L"steam_playtime_manager_config.txt";
        g_temp_limits_file = std::wstring(temp_path) + L"steam_playtime_manager_limits.txt"; g_temp_settings_file = std::wstring(temp_path) + L"steam_playtime_manager_settings.txt";
    }

    load_config(); load_limits(); load_settings(); load_name_cache_from_disk(); load_cache();

    WNDCLASSEXW wcex; wcex.cbSize = sizeof(WNDCLASSEXW); wcex.style = CS_HREDRAW | CS_VREDRAW; wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0; wcex.cbWndExtra = 0; wcex.hInstance = hInstance; wcex.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(1));
    wcex.hCursor = LoadCursorW(NULL, IDC_ARROW); wcex.hbrBackground = CreateSolidBrush(COLOR_BG); wcex.lpszMenuName = NULL; wcex.lpszClassName = L"SteamPlaytimeManagerClass";
    wcex.hIconSm = (HICON)LoadImageW(hInstance, MAKEINTRESOURCEW(1), IMAGE_ICON, 16, 16, 0); RegisterClassExW(&wcex);

    HWND hwnd = CreateWindowExW(0, L"SteamPlaytimeManagerClass", L"Steam Playtime Manager", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, CW_USEDEFAULT, CW_USEDEFAULT, 615, 545, NULL, NULL, hInstance, NULL);
    if (!hwnd) { Gdiplus::GdiplusShutdown(gdiplusToken); return FALSE; }

    update_tab_visibility(); filter_games(); update_summary();
    if (startup_mode && g_start_in_tray) ShowTrayIcon(hwnd, true);
    else { ShowWindow(hwnd, nCmdShow); UpdateWindow(hwnd); }

    run_sync_thread();
    MSG msg; while (GetMessageW(&msg, NULL, 0, 0)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    Gdiplus::GdiplusShutdown(gdiplusToken); return (int)msg.wParam;
}