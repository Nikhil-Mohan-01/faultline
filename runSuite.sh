#!/usr/bin/env bash
# Usage: ./runSuite.sh          run every test
#        ./runSuite.sh day2     run one day's tests
# Feeds each .in file to ./faultline and compares stdout with the .out file.
cd "$(dirname "$0")" || exit 1
if [ ! -x ./faultline ]; then echo "Build first: make"; exit 1; fi
if [ ! -d "tests/$1" ]; then echo "No such folder: tests/$1"; exit 1; fi
pass=0; fail=0
actual=$(mktemp); trap 'rm -f "$actual"' EXIT
for input in $(find "tests/$1" -name '*.in' | sort); do
  expected="${input%.in}.out"
  ./faultline < "$input" > "$actual"
  status=$?
  if [ $status -eq 0 ] && diff --strip-trailing-cr "$expected" "$actual" > /dev/null; then
    pass=$((pass + 1)); echo "PASS  $input"
  else
    fail=$((fail + 1)); echo "FAIL  $input   (exit code $status)"
    echo "      < expected   > yours"
    diff --strip-trailing-cr "$expected" "$actual" | sed 's/^/      /' | head -20
  fi
done
echo; echo "$pass passed, $fail failed"
[ $fail -eq 0 ]
