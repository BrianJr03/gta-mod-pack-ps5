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
grep -E "ERROR|WARNING|runtime error" /tmp/fake/err && fail=1; [ $fail = 0 ] && echo "panel: all ok"
