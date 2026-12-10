/*
 * 시행착오 8 : 곱셈이 너무 느리다 (최적화)
 *
 * 첫 버전(naive) : 손 곱셈을 그대로 흉내냄
 *   b 의 각 자리 d 마다  "a x d" 부분곱 리스트를 새로 만들고 -> 0 을 i 개 붙이고
 *   -> 누적값과 bn_add (새 리스트 생성 + 소수점 정렬용 복사 2번) -> 이전 누적값 free
 *   => 자리 하나마다 malloc/free 가 수천 번. n 자리 x n 자리면 O(n^2) 개의 노드를 "여러 번" 만든다.
 *
 * 최종 버전(in-place) : 결과 길이 len(a)+len(b) 리스트를 한 번만 만들고
 *   그 위에서 직접 자리값을 누적 (bignum.c bn_mul)
 *   => malloc 은 결과 자릿수만큼만.  연산 횟수는 같은 O(n^2) 이지만 상수가 훨씬 작다.
 *
 * 빌드:  gcc -ansi -O2 -I../01_소스코드 t8_mul_speed.c ../01_소스코드/bignum.c -o t8_mul_speed
 */
#include <stdlib.h>
#include <time.h>
#include "bignum.h"

static BigNum *random_num(unsigned long n)
{
    BigNum *x = bn_new();
    unsigned long i;
    bn_push_back(x, 1 + rand() % 9);
    for (i = 1; i < n; i++)
        bn_push_back(x, rand() % 10);
    return x;
}

static BigNum *mul_naive(const BigNum *a, const BigNum *b)
{
    BigNum *acc = bn_new(), *part, *next;
    DigitNode *pa, *pb;
    unsigned long shift = 0, i;
    int carry, t;

    bn_push_back(acc, 0);
    for (pb = b->tail; pb != NULL; pb = pb->prev, shift++) {
        part = bn_new();
        carry = 0;
        for (pa = a->tail; pa != NULL; pa = pa->prev) {
            t = pa->digit * pb->digit + carry;
            bn_push_front(part, t % 10);
            carry = t / 10;
        }
        if (carry) bn_push_front(part, carry);
        for (i = 0; i < shift; i++) bn_push_back(part, 0);
        next = bn_add(acc, part);
        bn_free(acc);
        bn_free(part);
        acc = next;
    }
    return acc;
}

static int same(const BigNum *x, const BigNum *y)
{
    DigitNode *p = x->head, *q = y->head;
    if (x->len != y->len) return 0;
    for (; p; p = p->next, q = q->next)
        if (p->digit != q->digit) return 0;
    return 1;
}

int main(void)
{
    unsigned long sizes[] = {250, 500, 1000, 2000, 4000};
    int k;
    srand(2026);
    printf("자릿수(n x n) | naive(초) | in-place(초) | 배속 | 결과 일치\n");
    for (k = 0; k < 5; k++) {
        BigNum *a = random_num(sizes[k]), *b = random_num(sizes[k]), *r1, *r2;
        clock_t t0, t1, t2;
        t0 = clock(); r1 = mul_naive(a, b);
        t1 = clock(); r2 = bn_mul(a, b);
        t2 = clock();
        printf("%13lu | %9.3f | %12.3f | %4.0fx | %s\n", sizes[k],
               (double)(t1 - t0) / CLOCKS_PER_SEC, (double)(t2 - t1) / CLOCKS_PER_SEC,
               (double)(t1 - t0) / (double)((t2 - t1) ? (t2 - t1) : 1),
               same(r1, r2) ? "O" : "X");
        bn_free(a); bn_free(b); bn_free(r1); bn_free(r2);
    }
    return 0;
}
