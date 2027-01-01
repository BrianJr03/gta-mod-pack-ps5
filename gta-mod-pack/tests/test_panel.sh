#!/bin/bash
# The page's requests, against tests/fake_ps5.c.  $1: the program
set -u; rm -rf /tmp/fake; mkdir -p /tmp/fake
U=http://127.0.0.1:9895; fail=0
start() { "$@" > /tmp/fake/out 2>>/tmp/fake/err & P=$!; for i in $(seq 25); do curl -s -m 1 $U/state >/dev/null && return; sleep .1; done; echo "BAD  did not start"; exit 1; }
post() { curl -s -m 5 -H 'X-GTA-Mod-Pack: 1' --data-binary "${2-}" $U$1; }
get() { curl -s -m 5 $U/state | python3 -I -c "import json,sys; d=json.load(sys.stdin); print(($1))"; }
is() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "BAD  $1: '$2' not '$3'"; fail=1; fi; }
until_phase() { for i in $(seq 60); do [ "$(get "d['phase']")" = "$1" ] && return; sleep .2; done; echo "BAD  never $1"; fail=1; }
start "$1"
is "nothing starts by itself" "$(get "d['phase'],len(d['on'])")" "('idle', 8)"
is "no header" "$(curl -s -o /dev/null -w '%{http_code}' -d x $U/start)" 403
is "other name" "$(curl -s -o /dev/null -w '%{http_code}' -H 'Host: evil.example:9895' $U/state)" 403
is "ViceTuner not listed" "$(get "d['unlisted']")" "['tuner']"
is "the look at first" "$(get "d['layout'],d['theme']")" "('start', 'teal')"
no="That look is not known."; is "unknown looks refused" "$(post /look 'nope teal'; post /look 'launcher pink'; post /look launcher; post /look ''; post /look 'launcher teal '; get "d['layout']")" "$no$no$no$no${no}start"
is "the themes" "$(for t in neon blue ember; do post /look "start $t"; get "d['theme']"; done | tr '\n' ' ')" "neon blue ember "
is "the look" "$(post /look 'launcher teal'; get "d['layout'],d['theme']")" "('launcher', 'teal')"
post /on sliders,malice,nonsense; is "debug follows Malice" "$(get "d['on']")" "['sliders', 'malice', 'debug']"
post /profile $'A "b" <i>|\xc3\xa9\nreplay,malice'; is "profile" "$(get "[{'n': p['n'], 'on': p['on']} for p in d['profiles']]")" "[{'n': 'A \"b\" <i> é', 'on': ['replay', 'malice', 'debug']}]"
for i in 1 2 3 4 5 6 7; do post /profile "p$i"$'\nreplay'; done
is "the order is put right" "$(post /on $'leonida,vimod\nvimod,x7,sliders,nonsense'; get "d['order']==['tuner','leonida','vimod','replay','game','debug','malice','shortcuts','sliders'],d['on']")" "(True, ['vimod', 'leonida'])"
is "not to be added" "$(post /add local/pack)$(post /add nothing)" "This one can't be added.It is not in Payload Manager's list any more."
is "added" "$(post /add local/my-mod)$(post /add local/my-mod)" "It is in the list already."
is "its place" "$(post /on $'x0\nx0,tuner,sliders,x0'; get "d['order'][0],d['order'].count('x0'),d['profiles'][0]['order'][-1]")" "('x0', 1, 'x0')"
is "another order" "$(post /on $'x0,replay\nmalice,vimod,game,replay,x0,malice,tuner,debug'; get "','.join(d['order'])")" "vimod,game,replay,x0,debug,malice,shortcuts,sliders,tuner,leonida"
post /on $'x0\ntuner,leonida,vimod,replay,game,malice,shortcuts,sliders,x0'
is "a port" "$(post /port "x0 8097"; post /port "x0 99999"; post /port "x9 1"; get "d['added'][0]['port']")" "A port is a number from 1 to 65535.There is no such mod.8097"
is "removed" "$(post /remove x3; post /remove tuner; post /remove x0; get "len(d['order']),d['on'],d['added']")" "There is no such mod.There is no such mod.(9, [], [])"
is "nine are too many" "$(post /profile $'p9\nreplay')" "There are 8 profiles already. Delete one first."
post /drop p3; is "deleted" "$(get "len(d['profiles'])")" 7
is "long name" "$(post /profile "$(head -c 90 /dev/zero | tr '\0' x)"$'\nreplay')" "That name can't be used."
post /on ""; is "none on" "$(post /start)" "No mods are switched on."
post /on replay,sliders,shortcuts,vimod,malice,leonida,tuner
is "start" "$(post /start)" ""; is "second start refused" "$(post /start)" "The mods are being started already, or they run."
sleep 2; is "waits for the game" "$(get "d['mods']['game'],d['mods']['replay'],d['mods']['tuner']")" "('starting', 'starting', 'off')"
is "stop while it waits" "$(post /stop)" ""; until_phase idle; is "all off" "$(get "set(d['mods'].values())")" "{'off'}"
is "sent once each" "$(sort /tmp/fake/out | uniq -c | tr -s ' \n' ' ')" " 1 load leonida 1 page 1 start 0 1 start 1 "
post /start; sleep 1.5; touch /tmp/fake/game; until_phase running; is "all run" "$(get "sorted(set(d['mods'].values())),d['says']")" "(['off', 'runs'], '')"
is "not while the game is open" "$(post /stop)" "GTA VI is open. Save by hand, close the game, then stop the mods."
is "no quit while they run" "$(post /quit)" "not now"
sleep 4; rm /tmp/fake/game; until_phase left; is "told of the closed game" "$(get "'Malice Menu ended' in d['says']")" True
post /stop; until_phase idle
touch /tmp/fake/malice-fails /tmp/fake/game; is "game open first" "$(post /start; sleep 1; get "d['phase'],'GTA VI is open' in d['says']")" "('idle', True)"
rm /tmp/fake/game; post /start; sleep 1; touch /tmp/fake/game; until_phase running; is "one failed" "$(get "d['mods']['malice'],d['mods']['sliders'],d['says'][:28]")" "('failed', 'runs', 'Not loaded this time: Malice')"
rm /tmp/fake/game /tmp/fake/malice-fails; post /stop; until_phase idle
told() { grep -c "$1" /tmp/fake/notified; }
is "no word of it before" "$(told 'by themselves\. To')" 0
post /by-itself 1; post /by-itself 1; is "told once when switched on" "$(told 'start by themselves')/$(told '^http://192.0.2.7:9895$')" 1/1
is "not on the page" "$(get "'themselves' in d['says']")" False
post /by-itself 0; is "nothing when switched off" "$(told 'start by themselves')" 1; post /by-itself 1; rm /tmp/fake/notified; post /on leonida; post /look 'launcher ember'; post /quit; wait $P; is "gives way" $? 0
start "$1"; until_phase running; is "by itself, last choices" "$(get "d['ran'],len(d['profiles'])")" "(['leonida'], 7)"
is "the look is kept" "$(get "d['layout'],d['theme']")/$(grep -c '^layout=launcher$' /tmp/fake/log/settings.txt)/$(grep -c '^theme=ember$' /tmp/fake/log/settings.txt)" "('launcher', 'ember')/1/1"
is "told at the start" "$(told 'start by themselves')/$(told '^http://192.0.2.7:9895$')" 1/1
printf 'POST /on HTTP/1.1\r\nHost: 1.1.1.1\r\nX-GTA-Mod-Pack: 1\r\nContent-Length: 99999999\r\n\r\nx' | timeout 1 nc 127.0.0.1 9895; head -c 20000 /dev/urandom | timeout 1 nc 127.0.0.1 9895 >/dev/null 2>&1; is "still there" "$(get "d['on']")" "['leonida']"
kill $P; wait $P 2>/dev/null; post /x >/dev/null
printf 'on=\nby_itself=2\nprofile=|x\nprofile=\nzzz\nlayout=launcherx\ntheme=../x\n' > /tmp/fake/log/settings.txt; LEFT=1 start "$1"; is "odd settings, mods left" "$(get "d['on'],d['profiles'],d['phase'],d['layout'],d['theme']")" "([], [], 'left', 'start', 'teal')"
is "no start then" "$(post /start)" "The mods are being started already, or they run."; post /stop; until_phase idle; kill $P; wait $P 2>/dev/null
rm -f /tmp/fake/log/settings.txt; start "$1"; post /on leonida
loads() { grep -c "load leonida" /tmp/fake/out; }
post /start; until_phase running; post /stop; until_phase idle
is "Stop leaves Leonida" "$(loads)/$(grep -c 'stopped 145' /tmp/fake/out)" 1/0
post /start; until_phase running; is "and Start goes on with it" "$(loads)/$(grep -c 'Leonida is running already' /tmp/fake/log/start.log)" 1/1
is "Reset" "$(post /reset)" ""; until_phase idle; is "ends Leonida too" "$(grep -c 'stopped 145' /tmp/fake/out)/$(get "d['says']")" "1/The mods are stopped. You can start them again."
post /start; until_phase running; is "Start loads it again" "$(loads)/$(grep -c 'Leonida is running already' /tmp/fake/log/start.log)" 2/0
post /on vimod; post /reset; until_phase idle; is "Reset leaves it when it is switched off" "$(grep -c 'stopped 145' /tmp/fake/out)/$(grep -c 'left running: Leonida' /tmp/fake/log/start.log)" 1/1
kill $P; wait $P 2>/dev/null
rm /tmp/fake/log/start.log; HAND_LEONIDA=1 start "$1"; post /on leonida; post /reset; until_phase idle
is "or when the list does not have it" "$(grep -c 'stopped 145' /tmp/fake/out)/$(grep -c 'left running: Leonida' /tmp/fake/log/start.log)" 0/1
post /start; until_phase running; is "and Start goes on with it" "$(grep -c 'Leonida is running already' /tmp/fake/log/start.log)" 1
kill $P; wait $P 2>/dev/null
# VI.QSSR, added at the top: started once per PS5 session, whatever Stop, Reset or a new pack does
rm -f /tmp/fake/log/settings.txt /tmp/fake/log/start.log /tmp/fake/log/added.txt; QSSR=1 start "$1"
post /add local/VI.QSSR; post /add local/my-mod
post /on $'x0,x1,leonida\nx0,tuner,leonida,x1,vimod,replay,game,debug,malice,shortcuts,sliders'
sends() { grep -c "load local/VI.QSSR" /tmp/fake/out; }
said() { grep -c "$1" /tmp/fake/log/start.log; }
post /start; until_phase running; is "VI.QSSR is sent first" "$(sends)/$(grep -m1 '^load' /tmp/fake/out)" "1/load local/VI.QSSR"
post /stop; until_phase idle; is "Stop leaves VI.QSSR, ends the other added mod" "$(grep -c 'stopped 88' /tmp/fake/out)/$(grep -c 'stopped 77' /tmp/fake/out)/$(said 'left running: an added mod that is started once per PS5 session: VI.QSSR.elf')" 0/1/1
post /start; until_phase running; is "Start doesn't send it again" "$(sends)/$(said 'VI.QSSR runs already')/$(grep -c 'load local/my-mod' /tmp/fake/out)" 1/1/2
is "Reset" "$(post /reset)" ""; until_phase idle; is "Reset leaves VI.QSSR" "$(grep -c 'stopped 88' /tmp/fake/out)/$(grep -c 'stopped 145' /tmp/fake/out)/$(said 'left running: VI.QSSR (88)')/$(get "d['says']")" "0/1/1/The mods are stopped. You can start them again."
post /start; until_phase running; is "nor Start after Reset" "$(sends)/$(said 'VI.QSSR runs already')" 1/1
post /stop; until_phase idle; kill $P; wait $P 2>/dev/null
QSSR=1 QSSR_RUNS=1 start "$1"; post /start; until_phase running
is "a new pack sees it by its lock" "$(sends)/$(said 'VI.QSSR runs already')/$(get "d['mods']['x0']")" 0/1/runs
kill $P; wait $P 2>/dev/null
BOOT=2 QSSR=1 start "$1"; post /start; until_phase running; is "after a restart of the PS5 it is sent again" "$(sends)" 1
kill $P; wait $P 2>/dev/null
# "Stop the mods when GTA VI closes" (#32): after GONE_AFTER seconds without the game, the same as Reset
until_long() { for i in $(seq 150); do [ "$(get "d['phase']")" = "$1" ] && return; sleep .2; done; echo "BAD  never $1"; fail=1; }
cycle() { touch /tmp/fake/game; until_phase running; sleep 4.5; rm -f /tmp/fake/game; }
rm -f /tmp/fake/log/settings.txt /tmp/fake/log/start.log /tmp/fake/log/added.txt /tmp/fake/notified; : > /tmp/fake/out; start "$1"
is "off at first" "$(get "d['stop_on_close']")" False
post /on replay,sliders,shortcuts,vimod,malice,leonida,tuner
post /start; sleep 1.5; cycle; until_phase left; sleep 13; is "off: nothing is stopped" "$(get "d['phase']")/$(grep -c 'stopped 145' /tmp/fake/out)" left/0
post /stop; until_phase idle; rm -f /tmp/fake/notified
is "switched on" "$(post /stop-on-close 1; get "d['stop_on_close']")/$(grep -c '^stop_on_close=1$' /tmp/fake/log/settings.txt)" True/1
post /start; sleep 1.5; cycle; sleep 1; is "not at once" "$(get "d['phase']!='idle'")/$(grep -c 'stopped 145' /tmp/fake/out)" True/0
until_long idle; is "stopped by themselves, as Reset does" "$(grep -c 'stopped 145' /tmp/fake/out)/$(said 'GTA VI is gone: stopping the mods by themselves')/$(get "d['says']")" "1/1/The mods are stopped. You can start them again."
is "no word of Malice when they stop anyway" "$(told 'Malice Menu ended')" 0
post /start; sleep 1.5; cycle; sleep 4; touch /tmp/fake/game; sleep 12
is "opened again in time: a relaunch, nothing stopped" "$(get "d['phase']")/$(grep -c 'stopped 145' /tmp/fake/out)/$(told 'Malice Menu ended')" left/1/1
rm /tmp/fake/game; until_long idle; is "then closed for good" "$(grep -c 'stopped 145' /tmp/fake/out)/$(said 'GTA VI is gone')" 2/1
post /by-itself 1; post /start; sleep 1.5; cycle; until_long idle; sleep 7
is "with Start by itself: no new start" "$(get "d['phase']")/$(said 'GTA VI is gone')/$(grep -c 'load leonida' /tmp/fake/out)" idle/1/3
post /by-itself 0; kill $P; wait $P 2>/dev/null
printf 'on=leonida\nby_itself=0\n' > /tmp/fake/log/settings.txt; start "$1"; is "old settings: off" "$(get "d['stop_on_close'],d['on']")" "(False, ['leonida'])"
kill $P; wait $P 2>/dev/null
# with the added mods: VI.QSSR stays unless switched on too
rm -f /tmp/fake/log/settings.txt /tmp/fake/log/start.log /tmp/fake/log/added.txt; : > /tmp/fake/out; QSSR=1 start "$1"
post /add local/VI.QSSR; post /add local/my-mod; post /stop-on-close 1
post /on $'x0,x1,leonida\nx0,tuner,leonida,x1,vimod,replay,game,debug,malice,shortcuts,sliders'
is "a switch for each added mod, as Reset has it" "$(post /also-stop 'x1 1')$(post /also-stop 'x7 1')$(post /also-stop x0)$(get "[(a['stays'],a['also']) for a in d['added']]")" "There is no such mod.There is no such mod.[(True, False), (False, True)]"
post /start; until_phase running; cycle; until_long idle
is "VI.QSSR left running" "$(grep -c 'stopped 88' /tmp/fake/out)/$(grep -c 'stopped 77' /tmp/fake/out)/$(grep -c 'stopped 145' /tmp/fake/out)" 0/1/1
is "switched on too" "$(post /also-stop 'x0 1'; get "d['added'][0]['also']")/$(grep -c '^stops_on_close=x0,x1$' /tmp/fake/log/settings.txt)" True/1
post /start; until_phase running; cycle; until_long idle
is "VI.QSSR stopped too" "$(grep -c 'stopped 88' /tmp/fake/out)/$(said 'stopped VI.QSSR (88)')" 1/1
post /start; until_phase running; is "and sent again at the next Start" "$(sends)/$(get "d['mods']['x0']")" 2/runs
touch /tmp/fake/reopen; cycle; until_long left
is "opened again while they stop" "$(get "d['says']")" "GTA VI was opened again before all the mods were stopped. When you close it, the rest stop by themselves."
sleep 4.5; rm /tmp/fake/game; until_long idle; is "and stopped when it closes" "$(grep -c 'stopped 88' /tmp/fake/out)/$(said 'GTA VI is gone')" 2/2
mine() { grep -c 'stopped 77' /tmp/fake/out; }
post /also-stop 'x1 0'; n=$(mine); post /start; until_phase running; cycle; until_long idle
is "another added mod switched off: left running" "$(($(mine)-n))/$(said 'left running: an added mod, as chosen: payload.elf (77)')" 0/1
is "Reset still ends it" "$(post /reset; until_phase idle; echo $(($(mine)-n)))" 1
kill $P; wait $P 2>/dev/null
sed -i '/^stops_on_close=/d' /tmp/fake/log/settings.txt; QSSR=1 QSSR_RUNS=1 start "$1"
is "settings from before the switches: as Reset has it" "$(get "[a['also'] for a in d['added']]")" "[False, True]"
post /also-stop 'x0 1'; post /start; until_phase running; cycle; until_long idle
is "started by hand: known by its texts" "$(said 'stopped VI.QSSR (88)')/$(get "d['says']")" "1/The mods are stopped. You can start them again."
kill $P; wait $P 2>/dev/null
QSSR=1 QSSR_RUNS=1 QSSR_HARD=1 start "$1"; post /start; until_phase running; cycle; until_long idle
is "one that can't be stopped" "$(get "d['says']")" "The mods are stopped. You can start them again.
Not closed: VI.QSSR. The next Start keeps using what still runs."
is "only the mods, never the game" "$(grep -cvE '^stopped (77|88|145)$' <(grep '^stopped' /tmp/fake/out))" 0
kill $P; wait $P 2>/dev/null
grep -E "ERROR|WARNING|runtime error" /tmp/fake/err && fail=1; [ $fail = 0 ] && echo "panel: all ok"
