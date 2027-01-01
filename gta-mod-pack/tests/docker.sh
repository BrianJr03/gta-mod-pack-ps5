#!/bin/bash
# Runs the fake-PS5 tests in Linux, which src/parts.S needs (ELF sections). Needs Docker.
#   tests/docker.sh          build the page and the fake PS5, run every test, print pass/FAIL/skip
#   tests/docker.sh serve    run the fake PS5 on port 9895 in a container named fakeps5, to try by hand
set -e
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
docker info >/dev/null 2>&1 || { echo "Docker is not running. Start Docker Desktop first."; exit 1; }
docker build -q -t gta-fakeps5 -f "$here/Dockerfile" "$here" >/dev/null

build='mkdir -p /tmp/fake
bash web/build.sh /opt/node || { echo "FAIL  page build"; exit 1; }
cc -std=gnu17 -D_GNU_SOURCE -g -Wall -Wextra -fsanitize=address,undefined "-DLOG_DIR=\"/tmp/fake/log\"" -o /tmp/fake_ps5 tests/fake_ps5.c src/panel.c src/order.c src/reset.c src/update.c src/added.c src/closed.c src/parts.S -lpthread || { echo "FAIL  fake PS5 build"; exit 1; }'

if [ "$1" = serve ]; then
	docker rm -f fakeps5 >/dev/null 2>&1 || true
	docker run -d --name fakeps5 -p 9895:9895 -v "$repo":/w gta-fakeps5 bash -c "$build
/tmp/fake_ps5" >/dev/null
	echo "TV: http://localhost:9895  Laptop: http://$(ipconfig getifaddr en0 2>/dev/null || echo '<this computer'"'"'s IP>'):9895"
	echo "Open the game: docker exec fakeps5 touch /tmp/fake/game   Close it: docker exec fakeps5 rm /tmp/fake/game"
	echo "Stop: docker rm -f fakeps5"
	exit
fi

docker rm -f fakeps5 >/dev/null 2>&1 || true
docker run --rm --ipc=host -v "$repo":/w gta-fakeps5 bash -c "$build"'
fail=0
t(){ n=$1; shift; out=$("$@" 2>&1)
	if echo "$out" | grep -q "all ok" && ! echo "$out" | grep -qE "BAD|ERR|AssertionError|runtime error|AddressSanitizer"; then echo "pass  $n"
	else echo "FAIL  $n"; echo "$out" | tail -25; fail=1; fi; }
t test_panel bash tests/test_panel.sh /tmp/fake_ps5
t page bash tests/page.sh /tmp/fake_ps5
t test_added node tests/test_added.cjs /tmp/fake_ps5
t test_pages node tests/test_pages.cjs /tmp/fake_ps5
t test_stopped node tests/test_stopped.cjs /tmp/fake_ps5
t test_launcher node tests/test_launcher.cjs /tmp/fake_ps5
t test_missing node tests/test_missing.cjs /tmp/fake_ps5
t test_qssr node tests/test_qssr.cjs /tmp/fake_ps5
t test_update bash tests/test_update.sh
t test_switch node tests/test_switch.cjs
t test_sources node tests/test_sources.cjs
cc -std=gnu17 -g -Wall -Wextra -fsanitize=address,undefined -o /tmp/test_closed tests/test_closed.c src/closed.c && t test_closed /tmp/test_closed
if [ -f gta-mod-pack.elf ]; then cc -std=gnu17 -g -Wall -Wextra -fsanitize=address,undefined -o /tmp/test_reset tests/test_reset.c src/reset.c && t test_reset /tmp/test_reset .
else echo "skip  test_reset (needs gta-mod-pack.elf, built with the SDK)"; fi
t test_es5 node tests/test_es5.cjs
echo "skip  test_lost (needs a computer build of GTA Reset)"
exit $fail'
