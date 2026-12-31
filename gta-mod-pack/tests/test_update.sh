#!/bin/bash
# From one version to the other and back, with the real main.c.  Uses the pack's ports on this computer.
set -u; cd "$(dirname "$0")/.."; W=/tmp/e2e; rm -rf $W; mkdir -p $W; U=http://127.0.0.1:9895; fail=0; D=$W/log
build() { cc -std=gnu17 -D_GNU_SOURCE -g -Wall -Wextra -fsanitize=address,undefined -DPATIENCE=4 "-DLOG_DIR=\"$D\"" "-DVERSION=\"$1\"" ${3-} -o $W/$2 tests/host.c src/main.c src/panel.c src/order.c src/reset.c src/update.c src/added.c src/closed.c src/parts.S -lpthread; }
build 3.21 a & build 3.22 b & build 3.23 broken -DBROKEN & build 3.24 c & wait
python3 -I tests/loader.py & L=$!
get() { curl -s -m 5 $U/state | python3 -I -c "import json,sys; d=json.load(sys.stdin); print(*[d[k] for k in '$1'.split()],sep='|')" 2>/dev/null; }
post() { curl -s -m 60 -H 'X-GTA-Mod-Pack: 1' ${3:+-H "X-SHA256: $3"} --data-binary "${2-}" $U$1; }
is() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "BAD  $1: '$2' not '$3'"; fail=1; fi; }
on() { for i in $(seq 100); do [ "$(get version)" = "$1" ] && return; sleep .2; done; echo "BAD  never on $1"; fail=1; }
quit() { post /quit; sleep .5; }
sum() { sha256sum $W/$1 | cut -d' ' -f1; }
$W/a 2>>$W/err & on 3.21; is "first run" "$(get 'use before starter')" "3.21||3.21"
is "no header" "$(curl -s -o /dev/null -w '%{http_code}' --data-binary x $U/install)" 403
is "not the pack" "$(post /install @/bin/ls)" "This is not a file of GTA 6 Mod Manager 3.21 or newer. Nothing was changed."
is "the wrong sum" "$(post /install @$W/b 00$(sum b | cut -c3-))" "The file did not arrive whole. Nothing was changed. Try again."
is "the same one" "$(post /install @$W/a)" "This is the version that you have already."
is "nothing to go to" "$(post /back)$(post /switch)" "There is no other version to go to.This version runs already."
is "3.22 goes in" "$(post /install @$W/b "$(sum b)")$(get 'version use before')" "3.21|3.22|3.21"
post /by-itself 1; is "changes" "$(post /switch)" ""; on 3.22; sleep .5; is "on 3.22, nothing started" "$(get 'use before starter phase')" "3.22|3.21|3.21|idle"; is "one runs" "$(pgrep -fc "$W/(a|b|sent)")" 1
post /by-itself 0; quit; $W/a 2>>$W/err; on 3.22; is "the starter hands over" "$(get 'version starter')" "3.22|3.21"
$W/a 2>>$W/err; sleep 1; is "started again: still one" "$(get version)/$(pgrep -fc "$W/(a|b|sent)")" 3.22/1
is "a third" "$(post /install @$W/c)$(get 'use before')$(ls $D/versions | tr '\n' ' ')" "3.24|3.223.22.elf 3.24.elf "
is "stay" "$(post /back)$(get 'use before')" "3.22|3.24"
is "again" "$(post /back; post /switch)" ""; on 3.24; sleep .5
is "back" "$(post /back; post /switch)" ""; on 3.22; sleep .5; is "all there" "$(get 'use before')" "3.22|3.24"
is "a broken one" "$(post /install @$W/broken)$(post /switch)" ""; sleep 8; is "still on 3.22" "$(get 'version use before')" "3.22|3.22|3.23"; is "says so" "$(get says)" "Version 3.23 did not start, so you are on 3.22."
post /back; quit; $W/a 2>>$W/err & on 3.21; is "the starter goes on without it" "$(get 'version use before')" "3.21|3.21|3.23"
post /install @$W/b; quit; echo "3.22 $(($(date +%s)-50)) start" > $D/handover.txt; $W/a 2>>$W/err & on 3.21; is "it never came up last time" "$(get 'use before')" "3.21|3.22"
post /back; quit; $W/c 2>>$W/err & on 3.24; is "a newer file by hand wins" "$(get 'use before starter')" "3.24|3.22|3.24"
post /back; post /switch; on 3.22; sleep .5; is "back to the starter" "$(post /back; post /switch)" "Start GTA 6 Mod Manager again in Payload Manager to change to it."
$W/c 2>>$W/err & on 3.24; is "and it is" "$(get 'use before')" "3.24|3.22"
quit; rm $D/versions/*; printf 'starter=3.24\nuse=../x\nbefore=3.99\n' > $D/version.txt; $W/c 2>>$W/err & on 3.24; is "odd choice" "$(get use)" 3.24; is "its file is gone" "$(post /back)" "There is no other version to go to."
printf 'POST /install HTTP/1.1\r\nHost: 1.1.1.1\r\nX-GTA-Mod-Pack: 1\r\nContent-Length: 99999\r\n\r\nx' | timeout 1 nc -q0 127.0.0.1 9895 | tail -1; echo; is "broken off" "$(get version)" 3.24
quit; python3 -I -c "import socket,time; s=socket.socket(); s.bind(('127.0.0.1',17446)); s.listen(1); time.sleep(4)" & H=$!; sleep .5
$W/c 2>>$W/err & on 3.24; is "takes over from one that does not answer" "$(grep -c 'the one that runs does not answer' $D/reset.log)/$(grep -c "None of the pack's mods were running" $D/reset.log)" 1/1; wait $H
quit; kill $L; pkill -f "$W/(a|b|c|sent)"; grep -E "ERROR|runtime error" $W/err && fail=1; [ $fail = 0 ] && echo "update: all ok"
