/*
 * bignum.c - 연결 리스트 기반 무한 정밀도 십진 소수 연산
 *
 * 모든 연산은 "부호(sign) / 크기(digits) / 소수 자릿수(scale)" 를 따로 다룬다.
 *   1) 소수점 맞추기 : scale 이 작은 쪽 뒤에 0을 붙여 scale 을 같게 만든다.
 *   2) 자릿수 맞추기 : len 이 짧은 쪽 앞에 0을 붙여 길이를 같게 만든다.
 *   3) 그 다음은 초등학교 세로셈과 똑같다.
 */
#include <stdlib.h>
#include "bignum.h"

/* ------------------------------------------------------------------ */
/*  메모리 관리                                                         */
/* ------------------------------------------------------------------ */

void *xmalloc(unsigned long size)
{
    void *p = malloc(size);
    if (p == NULL) {
        fprintf(stderr, "Fatal: out of memory\n");
        exit(EXIT_FAILURE);
    }
    return p;
}

BigNum *bn_new(void)
{
    BigNum *x = (BigNum *)xmalloc(sizeof(BigNum));
    x->sign = 1;
    x->scale = 0;
    x->len = 0;
    x->head = NULL;
    x->tail = NULL;
    return x;
}

void bn_free(BigNum *x)
{
    DigitNode *cur, *nxt;
    if (x == NULL)
        return;
    cur = x->head;
    while (cur != NULL) {       /* 노드를 하나씩 따라가며 해제 */
        nxt = cur->next;
        free(cur);
        cur = nxt;
    }
    free(x);
}

static DigitNode *node_new(int digit)
{
    DigitNode *n = (DigitNode *)xmalloc(sizeof(DigitNode));
    n->digit = digit;
    n->prev = NULL;
    n->next = NULL;
    return n;
}

void bn_push_back(BigNum *x, int digit)
{
    DigitNode *n = node_new(digit);
    n->prev = x->tail;
    if (x->tail != NULL)
        x->tail->next = n;
    else
        x->head = n;
    x->tail = n;
    x->len++;
}

void bn_push_front(BigNum *x, int digit)
{
    DigitNode *n = node_new(digit);
    n->next = x->head;
    if (x->head != NULL)
        x->head->prev = n;
    else
        x->tail = n;
    x->head = n;
    x->len++;
}

static void pop_front(BigNum *x)
{
    DigitNode *n = x->head;
    x->head = n->next;
    if (x->head != NULL)
        x->head->prev = NULL;
    else
        x->tail = NULL;
    free(n);
    x->len--;
}

static void pop_back(BigNum *x)
{
    DigitNode *n = x->tail;
    x->tail = n->prev;
    if (x->tail != NULL)
        x->tail->next = NULL;
    else
        x->head = NULL;
    free(n);
    x->len--;
}

BigNum *bn_copy(const BigNum *x)
{
    BigNum *c = bn_new();
    DigitNode *p;
    for (p = x->head; p != NULL; p = p->next)
        bn_push_back(c, p->digit);
    c->sign = x->sign;
    c->scale = x->scale;
    return c;
}

/* ------------------------------------------------------------------ */
/*  정규화                                                              */
/*    00012.3400  ->  12.34                                             */
/*    -0.000      ->  0      (시행착오: "-0" 이 출력되던 버그 수정)     */
/* ------------------------------------------------------------------ */

void bn_normalize(BigNum *x)
{
    if (x->len == 0)               /* 빈 수는 0 으로 */
        bn_push_back(x, 0);

    /* 소수부 끝의 0 제거 */
    while (x->scale > 0 && x->tail->digit == 0) {
        pop_back(x);
        x->scale--;
    }
    /* 정수부 앞의 0 제거 (정수부는 최소 한 자리 남김: 0.5 의 0) */
    while (x->len > x->scale + 1 && x->head->digit == 0)
        pop_front(x);
    /* 정수부 자리가 모자라면(예: scale=3, len=2 -> .012) 앞에 0 채우기 */
    while (x->len < x->scale + 1)
        bn_push_front(x, 0);

    if (bn_is_zero(x))
        x->sign = 1;
}

int bn_is_zero(const BigNum *x)
{
    DigitNode *p;
    for (p = x->head; p != NULL; p = p->next)
        if (p->digit != 0)
            return 0;
    return 1;
}

/* ------------------------------------------------------------------ */
/*  자리 맞추기                                                         */
/* ------------------------------------------------------------------ */

/* 두 수의 소수 자릿수와 전체 길이를 같게 만든다 (값은 그대로) */
static void align(BigNum *x, BigNum *y)
{
    while (x->scale < y->scale) { bn_push_back(x, 0); x->scale++; }
    while (y->scale < x->scale) { bn_push_back(y, 0); y->scale++; }
    while (x->len < y->len) bn_push_front(x, 0);
    while (y->len < x->len) bn_push_front(y, 0);
}

/* 길이가 같은 두 수의 크기 비교: x>y 이면 1, 같으면 0, 작으면 -1 */
static int cmp_aligned(const BigNum *x, const BigNum *y)
{
    DigitNode *p = x->head, *q = y->head;
    while (p != NULL) {
        if (p->digit != q->digit)
            return (p->digit > q->digit) ? 1 : -1;
        p = p->next;
        q = q->next;
    }
    return 0;
}

/* r = |x| + |y|  (x, y 는 정렬된 상태) */
static void add_aligned(const BigNum *x, const BigNum *y, BigNum *r)
{
    DigitNode *p = x->tail, *q = y->tail;
    int carry = 0, s;
    while (p != NULL) {
        s = p->digit + q->digit + carry;
        bn_push_front(r, s % 10);
        carry = s / 10;
        p = p->prev;
        q = q->prev;
    }
    if (carry)                      /* 시행착오: 999+1 에서 마지막 받아올림을 잃어버렸던 곳 */
        bn_push_front(r, carry);
}

/* r = |x| - |y|  (단, |x| >= |y|) */
static void sub_aligned(const BigNum *x, const BigNum *y, BigNum *r)
{
    DigitNode *p = x->tail, *q = y->tail;
    int borrow = 0, d;
    while (p != NULL) {
        d = p->digit - q->digit - borrow;
        if (d < 0) { d += 10; borrow = 1; }
        else         borrow = 0;
        bn_push_front(r, d);
        p = p->prev;
        q = q->prev;
    }
}

/* ------------------------------------------------------------------ */
/*  덧셈 / 뺄셈                                                         */
/* ------------------------------------------------------------------ */

BigNum *bn_add(const BigNum *a, const BigNum *b)
{
    BigNum *x = bn_copy(a), *y = bn_copy(b), *r = bn_new();
    int c;

    align(x, y);
    r->scale = x->scale;

    if (x->sign == y->sign) {           /* (+)+(+), (-)+(-) : 크기를 더함 */
        add_aligned(x, y, r);
        r->sign = x->sign;
    } else {                            /* 부호가 다르면 큰 쪽에서 작은 쪽을 뺌 */
        c = cmp_aligned(x, y);
        if (c >= 0) { sub_aligned(x, y, r); r->sign = x->sign; }
        else        { sub_aligned(y, x, r); r->sign = y->sign; }
    }
    bn_free(x);
    bn_free(y);
    bn_normalize(r);
    return r;
}

BigNum *bn_sub(const BigNum *a, const BigNum *b)
{
    /* a - b = a + (-b) : 뺄셈을 덧셈으로 바꿔 코드 중복을 없앤다 */
    BigNum *nb = bn_copy(b), *r;
    nb->sign = -nb->sign;
    r = bn_add(a, nb);
    bn_free(nb);
    return r;
}

/* ------------------------------------------------------------------ */
/*  곱셈 : 세로셈을 "결과 리스트 위에서 바로" 누적                      */
/*                                                                      */
/*  결과 길이는 최대 len(a)+len(b).  미리 0 으로 채운 리스트를 만들고,  */
/*  b 의 i 번째 자리(오른쪽부터)를 곱할 때는 결과의 오른쪽에서 i 칸     */
/*  왼쪽으로 이동한 위치부터 더해 나간다.  새 노드를 만들지 않으므로    */
/*  "곱한 줄마다 새 리스트를 만들어 더하던" 첫 버전보다 훨씬 빠르다.   */
/* ------------------------------------------------------------------ */

BigNum *bn_mul(const BigNum *a, const BigNum *b)
{
    BigNum *r = bn_new();
    DigitNode *pa, *pb, *start, *cur;
    unsigned long i;
    int carry, t;

    for (i = 0; i < a->len + b->len; i++)
        bn_push_back(r, 0);

    start = r->tail;                          /* b 의 첫 자리 결과가 놓일 위치 */
    for (pb = b->tail; pb != NULL; pb = pb->prev) {
        carry = 0;
        cur = start;
        if (pb->digit != 0) {
            for (pa = a->tail; pa != NULL; pa = pa->prev) {
                t = cur->digit + pa->digit * pb->digit + carry;
                cur->digit = t % 10;
                carry = t / 10;
                cur = cur->prev;
            }
            while (carry) {                   /* 남은 받아올림을 계속 왼쪽으로 */
                t = cur->digit + carry;
                cur->digit = t % 10;
                carry = t / 10;
                cur = cur->prev;
            }
        }
        start = start->prev;                  /* 다음 자리는 한 칸 왼쪽부터 */
    }

    r->scale = a->scale + b->scale;           /* 1.2 x 3.45 -> 소수 1+2=3 자리 */
    r->sign = a->sign * b->sign;
    bn_normalize(r);
    return r;
}

/* ------------------------------------------------------------------ */
/*  나눗셈 (추가 점수) : 손으로 하는 긴 나눗셈                           */
/*                                                                      */
/*  a = A x 10^-sa,  b = B x 10^-sb  일 때                              */
/*  a / b 를 소수 P 자리까지 구하려면                                   */
/*      Q = floor( A x 10^(sb+P)  /  (B x 10^sa) )   그리고 scale = P   */
/*  => 소수 나눗셈을 "정수 나눗셈 한 번" 으로 바꿀 수 있다.             */
/* ------------------------------------------------------------------ */

/* 선행 0 이 없는 두 정수 비교 */
static int cmp_int(const BigNum *x, const BigNum *y)
{
    if (x->len != y->len)
        return (x->len > y->len) ? 1 : -1;
    return cmp_aligned(x, y);
}

/* x -= y  (정수, x >= y), 제자리 연산 */
static void sub_inplace(BigNum *x, const BigNum *y)
{
    DigitNode *p = x->tail, *q = y->tail;
    int borrow = 0, d;
    while (p != NULL) {
        d = p->digit - borrow - (q != NULL ? q->digit : 0);
        if (d < 0) { d += 10; borrow = 1; }
        else         borrow = 0;
        p->digit = d;
        p = p->prev;
        if (q != NULL)
            q = q->prev;
    }
    while (x->len > 1 && x->head->digit == 0)
        pop_front(x);
}

BigNum *bn_div(const BigNum *a, const BigNum *b, unsigned long precision)
{
    BigNum *num, *den, *rem, *q;
    DigitNode *p;
    unsigned long i;
    int qd;

    if (bn_is_zero(b))
        return NULL;                          /* 0 으로 나누기: 호출한 쪽에서 오류 처리 */

    num = bn_copy(a);  num->sign = 1;  num->scale = 0;
    den = bn_copy(b);  den->sign = 1;  den->scale = 0;
    for (i = 0; i < b->scale + precision; i++) bn_push_back(num, 0);
    for (i = 0; i < a->scale; i++)             bn_push_back(den, 0);
    bn_normalize(den);

    rem = bn_new();
    bn_push_back(rem, 0);
    q = bn_new();

    for (p = num->head; p != NULL; p = p->next) {
        /* rem = rem * 10 + 다음 자리 */
        if (rem->len == 1 && rem->head->digit == 0)
            rem->head->digit = p->digit;
        else
            bn_push_back(rem, p->digit);

        qd = 0;                               /* 몫의 한 자리 = 몇 번 뺄 수 있나 (0~9) */
        while (cmp_int(rem, den) >= 0) {
            sub_inplace(rem, den);
            qd++;
        }
        bn_push_back(q, qd);
    }

    q->scale = precision;
    q->sign = a->sign * b->sign;
    bn_normalize(q);

    bn_free(num);
    bn_free(den);
    bn_free(rem);
    return q;
}

/* ------------------------------------------------------------------ */
/*  출력                                                                */
/* ------------------------------------------------------------------ */

void bn_print(const BigNum *x, FILE *fp)
{
    DigitNode *p;
    unsigned long i = 0, int_len = x->len - x->scale;

    if (x->sign < 0 && !bn_is_zero(x))
        fputc('-', fp);
    for (p = x->head; p != NULL; p = p->next, i++) {
        if (i == int_len)
            fputc('.', fp);
        fputc('0' + p->digit, fp);
    }
}
