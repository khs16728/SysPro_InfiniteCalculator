/*
 * 시행착오 5 : 연산자 우선순위 두 번 틀리기
 *
 * (a) 처음엔 왼쪽부터 순서대로 계산 -> 3+4*2 = 14 (정답 11)
 *     해결: 스택으로 중위식을 후위식으로 바꾼다 (Shunting-yard)
 *
 * (b) 후위식 변환에서 "스택 top 이 '더 크면' pop" 으로 구현
 *     -> 5-3-1 이  5 3 1 - -  (= 5-(3-1) = 3)  이 되어버림 (정답 1)
 *     해결: "크거나 같으면 pop"  (같은 우선순위는 왼쪽부터 = 왼쪽 결합)
 *     -> expr.c to_postfix() 의  >=
 *
 * 이 파일은 한 자리 정수만 다루는 장난감 계산기로 세 방식을 비교한다.
 */
#include <stdio.h>
#include <string.h>

static int prec(char c) { return (c == '*' || c == '/') ? 2 : (c == '+' || c == '-') ? 1 : 0; }

static int apply(int a, char op, int b)
{
    switch (op) { case '+': return a + b; case '-': return a - b;
                  case '*': return a * b; default: return a / b; }
}

/* (a) 왼쪽부터 순서대로 */
static int left_to_right(const char *s)
{
    int acc = s[0] - '0', i;
    for (i = 1; s[i]; i += 2)
        acc = apply(acc, s[i], s[i + 1] - '0');
    return acc;
}

/* 후위 변환 + 계산. strict = 1 이면 '>' (버그), 0 이면 '>=' (정답) */
static int shunting(const char *s, int strict, char *postfix)
{
    char ops[64]; int top = -1, k = 0, i;
    int st[64], sp = -1, a, b;
    for (i = 0; s[i]; i++) {
        if (s[i] >= '0' && s[i] <= '9') { postfix[k++] = s[i]; continue; }
        while (top >= 0 && (strict ? prec(ops[top]) > prec(s[i])
                                   : prec(ops[top]) >= prec(s[i])))
            postfix[k++] = ops[top--];
        ops[++top] = s[i];
    }
    while (top >= 0) postfix[k++] = ops[top--];
    postfix[k] = '\0';
    for (i = 0; postfix[i]; i++) {
        if (postfix[i] >= '0' && postfix[i] <= '9') { st[++sp] = postfix[i] - '0'; continue; }
        b = st[sp--]; a = st[sp--];
        st[++sp] = apply(a, postfix[i], b);
    }
    return st[0];
}

static void demo(const char *e, int answer)
{
    char p1[64], p2[64];
    int r1 = shunting(e, 1, p1), r2 = shunting(e, 0, p2);
    printf("%-9s 정답 %3d | 왼->오 %3d | 후위('>') %-7s=%3d | 후위('>=') %-7s=%3d\n",
           e, answer, left_to_right(e), p1, r1, p2, r2);
}

int main(void)
{
    demo("3+4*2", 11);
    demo("5-3-1", 1);
    demo("8/4/2", 1);
    demo("2*3-4*1", 2);
    demo("9-2+1", 8);
    return 0;
}
