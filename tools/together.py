#!/usr/bin/env python3
"""Runs Leonida, VIModLoader, GTA Replay and Malice together in GTA VI on the PS5.

    python3 together.py              start them, in the right order. It adds one more each time the last run worked
    python3 together.py --upto all   go straight to: vimodloader, replay or all
    python3 together.py --resume     Leonida and VIModLoader run already: send only what comes after them
    python3 together.py --log        save the logs of all of them next to this script

Keep it in one folder with -vimodloader.elf, -mission-replay.elf and -malice.elf, and vimod.py there or in a folder beside
it. The "-" files are the changed ones; your normal files stay as they are. On the PS5 they are called -malice-together.elf
and so on, because Payload Manager ignores the "-" and would put -malice.elf in place of a normal malice.elf. Leonida and ps5debug-NG are the normal ones in Payload Manager's list.
Malice Menu is Bryce4643's: ask before you share -malice.elf.
"""
import argparse
import hashlib
import json
import socket
import sys
import time
import urllib.request
from pathlib import Path

HERE = Path(__file__).resolve().parent
FOUND = next((p for p in [HERE / "vimod.py", HERE.parent / "vimod.py", *sorted(HERE.parent.glob("*/vimod.py"))] if p.is_file()), None)
if not FOUND:
    sys.exit(f"vimod.py is not in {HERE} or a folder beside it. Put a copy next to this script.")
sys.path.insert(0, str(FOUND.parent))
import vimod
from vimod import Problem

STAGES = ["vimodloader", "replay", "all"]
FILES = {
    "-vimodloader.elf": "798b1d6a221e275b8824c99adfa239a89f01dd7a3e1569a9aaba979de4a3799e",
    "-mission-replay.elf": "9845ccb9a203f5fbd681c22dd54cda8af219b0215478b60ce470b5c1d22f4ff9",
    "-malice.elf": "83f1cd0079a9a9525f6c10452947aaa06a90c1ae0900ea5d0b1cf9fc5b18f0df",
}
DEBUG_PORT = 744


def on_ps5(name):
    return name.replace(".elf", "-together.elf")


LOGS = {"VIModLoader-log.txt": vimod.REMOTE + "/VIModLoader.log", "mission-replay-log.txt": "/data/mission-replay/replay.log",
        "malice-log.txt": "/data/malice_loader.log",
        "malice-code.bin": "/data/malice/crash-code.bin",
        "gta-shortcuts-log.txt": "/data/mod-shortcuts/loader.log",
        "gta-mod-pack-log.txt": "/data/gta-mod-pack/start.log"}
WAIT_GAME = 30 * 60


def yes(question):
    return input(question + " (y/n) ").strip().lower() in ("y", "yes")


def ours(stage):
    """The changed files this stage needs, looked at before anything is sent."""
    out = {}
    for name in list(FILES)[:STAGES.index(stage) + 1]:
        path = HERE / name
        if not path.is_file():
            raise Problem(f"{name} is not next to this script.")
        data = path.read_bytes()
        if hashlib.sha256(data).hexdigest() != FILES[name]:
            raise Problem(f"{name} is not the file this script was made for. Download it again.")
        out[name] = data
    return out


def ask_manager(ip, path):
    try:
        return json.loads(vimod.manager(ip, path))
    except (OSError, ValueError) as e:
        raise Problem(f"Payload Manager did not answer at {ip}:{vimod.MANAGER_PORT} ({e}). Open it on the PS5 and run this again.")


def in_list(items, word):
    """The normal payload called that in Payload Manager's list."""
    found = [i for i in items if word in i.get("filename", "").lower() and not i["filename"].startswith("-")
             and "openleonida" not in i["filename"].lower()]
    if not found:
        raise Problem(f"there is no {word} in Payload Manager's list. Add it there first.")
    if len(found) == 1:
        return found[0]
    print(f"Which {word}?")
    for n, i in enumerate(found, 1):
        print(f"  {n}. {i['filename']}")
    while True:
        answer = input("Number: ").strip()
        if answer.isdecimal() and 1 <= int(answer) <= len(found):
            return found[int(answer) - 1]


def start_listed(ip, item):
    try:
        vimod.manager(ip, "/loadpayload:" + vimod.urllib.parse.quote(item["slot"]), post=True)
    except OSError as e:
        raise Problem(f"{item['filename']} could not be started ({e}).")
    print("  started " + item["filename"])


def replay(ip):
    """What GTA Replay says about itself; None when it isn't running."""
    try:
        request = urllib.request.Request(f"http://{ip}:{vimod.REPLAY_PORT}/state", headers={"X-Mission-Replay": "1"})
        with vimod.LOCAL.open(request, timeout=5) as answer:
            return json.load(answer)
    except (OSError, ValueError):
        return None


def stop_replay(ip):
    """Ends one that is not in the game, so that a new one can start."""
    try:
        vimod.LOCAL.open(urllib.request.Request(f"http://{ip}:{vimod.REPLAY_PORT}/stop", data=b"", method="POST",
                                                headers={"X-Mission-Replay": "1"}), timeout=5).close()
    except OSError:
        pass
    for _ in range(10):
        time.sleep(1)
        if not replay(ip):
            return
    raise Problem("the GTA Replay that is running does not stop. Restart the PS5 and run this without --resume.")


def debugger(ip):
    try:
        socket.create_connection((ip, DEBUG_PORT), timeout=3).close()
        return True
    except OSError:
        return False


def wait_for_replay(ip):
    """Until it is in the game: then the save is loaded too."""
    end, last, quiet = time.monotonic() + WAIT_GAME, None, 0
    while time.monotonic() < end:
        now = replay(ip)
        quiet = 0 if now else quiet + 1
        if quiet > 20:
            raise Problem("GTA Replay stopped answering. Did the game or the PS5 go down?")
        if now and now.get("world"):
            return
        text = (now or {}).get("text")
        if text and text != last:
            print("  GTA Replay: " + text)
            last = text
        if text and text.startswith("Stopped:"):
            raise Problem("GTA Replay did not go in, so Malice was not sent.")
        time.sleep(3)
    raise Problem("the game was not in the world after 30 minutes. Restart the PS5 before you try again.")


def in_the_way(ip):
    """What Autoload starts already. Other versions of ours must not be in it."""
    config = ask_manager(ip, "/get_config")
    if not config.get("AUTOLOAD_ENABLED"):
        return
    entries = [e.strip() for e in str(config.get("AUTOLOAD_LIST", "")).split(",")]
    bad = [e for e in entries if any(w in e.lower() for w in ("vimod", "malice", "mission-replay", "openleonida"))]
    if bad:
        raise Problem("Take these out of Payload Manager's Autoload tab, restart the PS5, jailbreak it and run this again:\n  " + "\n  ".join(bad))


def running(ip):
    return {p.get("name", "").lower() for p in ask_manager(ip, "/processes_list").get("processes", [])}


def save_logs(ip):
    console = vimod.Console(ip)
    try:
        for name, path in LOGS.items():
            data = console.get(path)
            if data is not None:
                (HERE / name).write_bytes(data)
            print(f"  {name}: " + ("saved" if data is not None else "not there"))
    finally:
        console.close()


def started(ip):
    """GTA Replay answers within seconds, also without the game. If not, it ended by itself."""
    for _ in range(15):
        if replay(ip):
            return
        time.sleep(2)
    raise Problem("GTA Replay ended right after it started. Malice was not sent.")


def run(ip, stage, saved, resume=False):
    files = ours(stage)
    items = ask_manager(ip, "/list_payloads").get("items", [])
    in_the_way(ip)
    active = running(ip)
    old = replay(ip)
    if not resume and (old or "mission-replay.elf" in active):
        raise Problem("GTA Replay is running already. Restart the PS5, jailbreak it and run this again.")
    leonida = None if resume or any("leonida" in n for n in active) else in_list(items, "leonida")
    debug = None if stage != "all" or debugger(ip) else in_list(items, "ps5debug")

    for name in files:                           # Payload Manager ignores the "-": never replace a normal file
        there = ask_manager(ip, "/manage:check?filename=" + vimod.urllib.parse.quote(on_ps5(name))).get("existing")
        if there and there.get("filename") != on_ps5(name):
            raise Problem(f"Payload Manager would put {name} in place of your {there.get('filename')}. Nothing was sent.")

    names = ["Leonida", "VIModLoader", "GTA Replay", "Malice"][:STAGES.index(stage) + 2]
    print("\nThis run: " + ", ".join(names) + ".")
    print("These are test builds. The game can crash and the PS5 can shut down.")
    if resume:
        if not yes("Are Leonida and VIModLoader running since the last restart, and did you save by hand?"):
            print("Then run this without --resume, after a restart.")
            return
    elif not yes("Did you save, close GTA VI, and restart and jailbreak the PS5 since a mod loader last ran?"):
        print("Do that first, then run this again.")
        return

    if not resume:
        console = vimod.Console(ip)
        try:
            if console.get(vimod.MODE_FILE) != b"datos\n":
                vimod.set_mode(console, True)
        finally:
            console.close()
        print("starting")
        if leonida:
            start_listed(ip, leonida)
            time.sleep(8)
        else:
            print("  Leonida is running already")
        vimod.launch(ip, on_ps5("-vimodloader.elf"), files["-vimodloader.elf"])
        print("  started -vimodloader.elf")
        time.sleep(8)
    if resume and old and old.get("world"):
        print("  GTA Replay is in the game already")
    elif "-mission-replay.elf" in files:
        if resume and old:
            stop_replay(ip)
        vimod.launch(ip, on_ps5("-mission-replay.elf"), files["-mission-replay.elf"])
        print("  started -mission-replay.elf (it waits for the game)")
        started(ip)
    print("\nNow " + ("go back to" if resume else "open") + " GTA VI and load your save. Leave this running.")
    if stage != "vimodloader":
        wait_for_replay(ip)
        print("  GTA Replay is in the game")
    if stage == "all":
        time.sleep(10)
        if debug:
            start_listed(ip, debug)
        for _ in range(15):
            if debugger(ip):
                break
            time.sleep(2)
        else:
            raise Problem("ps5debug-NG does not answer, so Malice was not sent.")
        vimod.launch(ip, on_ps5("-malice.elf"), files["-malice.elf"])
        print("  started -malice.elf\n\nGo back to the game, not paused, and wait for \"Malice Menu is ready\".")

    print("\nPlay for a few minutes and open each menu:\n  VIModLoader: Kerosene, R1 + D-pad left")
    if stage != "vimodloader":
        print("  GTA Replay: L1 + R3")
    if stage == "all":
        print("  Malice: L3 + Square")
    if yes("Did all of it work?"):
        at = STAGES.index(stage)
        saved["together"] = STAGES[min(at + 1, len(STAGES) - 1)]
        vimod.save(saved)
        print("Good. " + (f"The next run adds {names_after(at)}. Restart the PS5 before it." if at < 2 else "That was all of them. Use this same command each time."))
    else:
        print(f"Logs help to find out why: {sys.argv[0]} --log (after a crash, jailbreak first)")


def names_after(at):
    return ["GTA Replay", "Malice"][at]


def main():
    ask = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ask.add_argument("ip", nargs="?", help="the PS5's address; vimod.py's is used when left out")
    ask.add_argument("--upto", choices=STAGES, help="how many of them to start")
    ask.add_argument("--log", action="store_true", help="save the logs")
    ask.add_argument("--resume", action="store_true", help="skip Leonida and VIModLoader: they run already")
    args = ask.parse_args()
    saved = vimod.load()
    ip = args.ip or saved.get("ip") or input("PS5 IP address: ").strip()
    try:
        vimod.ipaddress.IPv4Address(ip)
    except ValueError:
        raise Problem(f"{ip} is not an address like 192.168.1.50.")
    saved["ip"] = ip
    vimod.save(saved)
    if args.log:
        return save_logs(ip)
    stage = args.upto or saved.get("together", STAGES[0])
    stage = stage if stage in STAGES else STAGES[0]
    if args.resume and stage == STAGES[0]:
        raise Problem("--resume needs something to send after VIModLoader: add --upto replay.")
    run(ip, stage, saved, args.resume)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        sys.exit("\nStopped. Restart the PS5 before you run it again.")
    except (Problem, vimod.ftplib.Error, OSError, EOFError) as e:
        sys.exit(f"\n{e}")
