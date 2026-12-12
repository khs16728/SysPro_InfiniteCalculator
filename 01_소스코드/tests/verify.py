#!/usr/bin/env python3
"""
정확도 평가용 무작위 검증기 (과제 요건: "연산 결과의 정확도를 평가한다")

  python3 tests/verify.py [개수] [시드]

1) 무작위 수식(긴 소수, 괄호, 단항 -, 암시적 곱셈 2(3+4), 나눗셈)을 만든다.
2) 파이썬 Fraction(분수, 오차 0)으로 "정답"을 계산한다.
   - 계산 도중에는 자르지 않는다(나눗셈도 정확한 분수로).
   - 마지막 결과만 C 계산기와 같은 규칙으로 표기: 소수점 아래 20자리에서 0 방향으로 버림
3) ./calc 로 같은 수식을 계산해 한 글자라도 다르면 실패로 보고한다.

※ 파이썬은 '채점용 정답지'로만 쓴다. 계산기 자체는 100% C 로 구현.
"""
import random
import subprocess
import sys
import os
from fractions import Fraction

PREC = 20
HERE = os.path.dirname(os.path.abspath(__file__))
CALC = os.path.join(HERE, "..", "calc")


class DivZero(Exception):
    pass


def rand_number(rng):
    ip = str(rng.randint(0, 9)) if rng.random() < 0.2 else \
        str(rng.randint(1, 9)) + "".join(rng.choice("0123456789") for _ in range(rng.randint(0, 40)))
    if rng.random() < 0.6:
        fp = "".join(rng.choice("0123456789") for _ in range(rng.randint(1, 30)))
        return ip + "." + fp
    return ip


def exact_div(a, b):
    if b == 0:
        raise DivZero()
    return a / b


def trunc(v):
    """최종 결과를 소수점 아래 PREC 자리에서 0 방향으로 버림"""
    t = int(v * 10 ** PREC)  # int() 은 0 방향 버림
    return Fraction(t, 10 ** PREC)


def gen(rng, depth):
    """(수식 문자열, 값, 맨 바깥 형태) 반환"""
    if depth == 0 or rng.random() < 0.3:
        s = rand_number(rng)
        return s, Fraction(s), "num"
    kind = rng.random()
    if kind < 0.15:  # 괄호
        s, v, _ = gen(rng, depth - 1)
        return "(" + s + ")", v, "paren"
    if kind < 0.22:  # 단항 마이너스
        s, v, _ = gen(rng, depth - 1)
        return "-(" + s + ")", -v, "neg"
    op = rng.choice("+-*/" if rng.random() < 0.85 else "+-*")
    ls, lv, lkind = gen(rng, depth - 1)
    rs, rv, _ = gen(rng, depth - 1)
    # 우선순위 문제를 피하려고 피연산자를 괄호로 감싸되, 가끔은 암시적 곱셈 형태로
    if op == "*" and rng.random() < 0.3:
        # [검증기 시행착오] 처음엔 ls 를 무조건 그대로 붙였다.
        #   ls = "(p)+(q)" 이면 "(p)+(q)(r)" = p + q*r 인데 정답지는 (p+q)*r 로 계산 -> 가짜 오답 40건.
        #   틀린 건 계산기가 아니라 검증기였다. 숫자/괄호 형태일 때만 괄호 없이 붙인다.
        bare = lkind in ("num", "paren") and rng.random() < 0.5
        return "%s(%s)" % (ls if bare else "(" + ls + ")", rs), lv * rv, "imul"
    s = "(%s)%s(%s)" % (ls, op, rs)
    if op == "+":
        v = lv + rv
    elif op == "-":
        v = lv - rv
    elif op == "*":
        v = lv * rv
    else:
        v = exact_div(lv, rv)
    return s, v, "bin"


def fmt(v):
    """Fraction(분모가 10의 거듭제곱) -> 정규화된 십진 문자열"""
    neg = v < 0
    v = -v if neg else v
    den = v.denominator
    k = 0
    while 10 ** k % den:
        k += 1
    n = v.numerator * (10 ** k // den)
    s = str(n).rjust(k + 1, "0")
    ip, fp = (s[:-k], s[-k:]) if k else (s, "")
    fp = fp.rstrip("0")
    out = ip + ("." + fp if fp else "")
    return ("-" + out) if neg and out != "0" else out


def main():
    count = int(sys.argv[1]) if len(sys.argv) > 1 else 1000
    seed = int(sys.argv[2]) if len(sys.argv) > 2 else 2026
    rng = random.Random(seed)

    exprs, answers = [], []
    while len(exprs) < count:
        try:
            s, v, _ = gen(rng, rng.randint(1, 5))
        except DivZero:
            continue
        exprs.append(s)
        answers.append(fmt(trunc(v)))

    path = os.path.join(HERE, "_random_cases.txt")
    with open(path, "w") as f:
        f.write("\n".join(exprs) + "\n")
    out = subprocess.run([CALC, path], capture_output=True, text=True).stdout
    results = [ln[len("Result : "):] for ln in out.splitlines() if ln.startswith("Result : ")]

    fails = 0
    for i, (e, ans) in enumerate(zip(exprs, answers)):
        got = results[i] if i < len(results) else "<missing>"
        if got != ans:
            fails += 1
            if fails <= 5:
                print("MISMATCH #%d\n  expr: %s\n  want: %s\n  got : %s" % (i, e, ans, got))
    total_digits = sum(len(a) for a in answers)
    print("random expressions : %d" % count)
    print("answer digits      : %d (avg %.1f)" % (total_digits, total_digits / count))
    print("correct            : %d / %d  (%.2f%%)" % (count - fails, count, 100.0 * (count - fails) / count))
    os.remove(path)
    sys.exit(1 if fails else 0)


if __name__ == "__main__":
    main()
