#!/usr/bin/env bash
# Requires disposable local services. Creates an SDK account and a QR server.
set -eu
cd "${1:?Pass the absolute output directory printed by build.sh}"
fail=0
run() {
    echo "Testing $*"
    if timeout 20 ./"$@"; then
        echo "PASS $*"
    else
        echo "FAIL $*"
        fail=1
    fi
}
./live qr >qr.log 2>&1 &
qr=$!
trap 'kill "$qr" 2>/dev/null || true; wait "$qr" 2>/dev/null || true' EXIT
run multi valid
run multi account
run multi stats
run live chat
run web peer
run web sake
run multi browser
for mode in "" socket; do
    timeout 21 ./pair gmtest 0 $mode &
    first=$!
    run pair gmtest 1 $mode
    if ! wait "$first"; then
        echo "FAIL pair 0 $mode"
        fail=1
    fi
done
run web auth
run web wrong-password
exit "$fail"
