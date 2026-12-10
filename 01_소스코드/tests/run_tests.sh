#!/bin/sh
# 회귀 테스트: all_cases.txt 를 계산해서 expected.txt(검증된 정답)와 한 글자씩 비교
cd "$(dirname "$0")/.." || exit 1
./calc tests/all_cases.txt > tests/_actual.txt
if diff -u tests/expected.txt tests/_actual.txt; then
    echo "PASS: $(grep -c '^Result' tests/expected.txt) cases (normal + error) all match"
    rm -f tests/_actual.txt
    exit 0
else
    echo "FAIL: output differs from expected (see diff above)"
    exit 1
fi
