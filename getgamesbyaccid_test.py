import os
import re
import json
import sys
import winreg
import urllib.request

def get_steam_path():
    for hive, sub, val in [
        (winreg.HKEY_CURRENT_USER, r"Software\Valve\Steam", "SteamPath"),
        (winreg.HKEY_LOCAL_MACHINE, r"Software\Valve\Steam", "InstallPath"),
    ]:
        try:
            with winreg.OpenKey(hive, sub) as k:
                p, _ = winreg.QueryValueEx(k, val)
                if p and os.path.isdir(p):
                    return p.replace("/", "\\")
        except:
            pass
    return None

def get_active_account_id():
    try:
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER, r"Software\Valve\Steam\ActiveProcess") as k:
            uid, _ = winreg.QueryValueEx(k, "ActiveUser")
            if uid and uid != 0:
                return uid
    except:
        pass
    return None

def find_localconfig(steam_path):
    account_id = get_active_account_id()
    userdata = os.path.join(steam_path, "userdata")
    if account_id:
        p = os.path.join(userdata, str(account_id), "config", "localconfig.vdf")
        if os.path.isfile(p):
            return p, account_id
    best = None
    best_mtime = 0
    best_id = None
    for entry in os.scandir(userdata):
        if not entry.is_dir():
            continue
        try:
            uid = int(entry.name)
        except ValueError:
            continue
        p = os.path.join(entry.path, "config", "localconfig.vdf")
        if os.path.isfile(p):
            mt = os.path.getmtime(p)
            if mt > best_mtime:
                best_mtime = mt
                best = p
                best_id = uid
    return best, best_id

def parse_games(lc_path):
    games = {}
    try:
        txt = open(lc_path, encoding="utf-8", errors="replace").read()
        in_apps = False
        cur = None
        for line in txt.splitlines():
            l = line.strip()
            if '"apps"' in l.lower():
                in_apps = True
            if not in_apps:
                continue
            m = re.match(r'"(\d+)"', l)
            if m:
                cur = int(m.group(1))
            if cur:
                for key in ("Playtime", "playtime", "PlaytimeForever"):
                    m2 = re.search(r'"' + key + r'"\s+"(\d+)"', l)
                    if m2:
                        if cur not in games:
                            games[cur] = {"appid": cur, "mins": 0, "name": ""}
                        games[cur]["mins"] = int(m2.group(1))
    except Exception as e:
        print(f"Parse error: {e}")
    return sorted(games.values(), key=lambda x: x["mins"], reverse=True)

def fetch_name(appid):
    try:
        url = f"https://store.steampowered.com/api/appdetails?appids={appid}&filters=basic"
        req = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"})
        with urllib.request.urlopen(req, timeout=5) as r:
            d = json.loads(r.read())
        info = d.get(str(appid), {})
        if info.get("success") and info.get("data"):
            return info["data"].get("name", "")
    except:
        pass
    return ""

def main():
    steam = get_steam_path()
    if not steam:
        print("Error: Steam not found")
        sys.exit(1)

    lc_path, account_id = find_localconfig(steam)
    if not lc_path:
        print("Error: localconfig.vdf not found")
        sys.exit(1)

    games = parse_games(lc_path)
    
    print(f"Account ID: {account_id}")
    print(f"Total games found: {len(games)}")
    print("-" * 60)
    
    for g in games:
        appid = g["appid"]
        hours = g["mins"] / 60
        name = fetch_name(appid) or f"Unknown Game ({appid})"
        print(f"[{appid}] {name} - {hours:.1f}h")

if __name__ == "__main__":
    main()