#!/bin/bash
rm -rf /tmp/fake; mkdir -p /tmp/fake; "$1" >/tmp/fake/out 2>/tmp/fake/err & P=$!; sleep 1
NODE_PATH=$(npm root -g) timeout 50 node "$(dirname "$0")/test_page.cjs"; kill $P; cat /tmp/fake/err
