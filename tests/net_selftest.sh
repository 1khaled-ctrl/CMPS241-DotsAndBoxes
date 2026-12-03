#!/bin/sh
# Plays a full network game on ONE machine: the host and the guest are two processes talking through
# 127.0.0.1 (localhost). Each one reads its moves from a file instead of the keyboard.
#   sh tests/net_selftest.sh            normal run
#   sh tests/net_selftest.sh valgrind   both players run under Valgrind (memory errors and leaks)
#   sh tests/net_selftest.sh helgrind   both players run under Helgrind (data races and lock errors)

cd "$(dirname "$0")/.." || exit 1
RUN=""
if [ "$1" = "valgrind" ]; then
    RUN="valgrind --leak-check=full --error-exitcode=9"
elif [ "$1" = "helgrind" ]; then
    RUN="valgrind --tool=helgrind --error-exitcode=9"
fi

$RUN ./dotsandboxes < tests/net_moves_host.txt > tests/host_output.txt 2>&1 &
HOST=$!
sleep 1   # gives the host time to start listening (the guest also retries if it is too early)
$RUN ./dotsandboxes < tests/net_moves_guest.txt > tests/guest_output.txt 2>&1
GUEST_CODE=$?
wait $HOST
HOST_CODE=$?

echo "----- last lines of the host (Player A) -----"
tail -n 4 tests/host_output.txt
echo "----- last lines of the guest (Player B) -----"
tail -n 4 tests/guest_output.txt
grep -h "ERROR SUMMARY" tests/host_output.txt tests/guest_output.txt

if [ $HOST_CODE -eq 0 ] && [ $GUEST_CODE -eq 0 ]; then
    echo "PASS: the network game finished on both machines"
else
    echo "FAIL: host exit code $HOST_CODE, guest exit code $GUEST_CODE"
    exit 1
fi
