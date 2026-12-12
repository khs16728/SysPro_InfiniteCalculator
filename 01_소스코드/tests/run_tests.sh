#!/bin/sh
# 회귀 테스트: 수식 파일을 계산해서 검증된 정답 파일과 한 글자씩 비교
#   all_cases.txt  -> expected.txt       기본 42개 (정상 29 + 오류 13)
#   edge_cases.txt -> edge_expected.txt  코드 리뷰에서 추가한 경계 사례
cd "$(dirname "$0")/.." || exit 1
fail=0
for pair in "all_cases.txt expected.txt" "edge_cases.txt edge_expected.txt"; do
    set -- $pair
    ./calc "tests/$1" > tests/_actual.txt
    if diff -u "tests/$2" tests/_actual.txt; then
        echo "PASS: $1 - $(grep -c '^Result' "tests/$2") cases all match"
    else
        echo "FAIL: $1 - output differs from $2 (see diff above)"
        fail=1
    fi
done
rm -f tests/_actual.txt
exit $fail
