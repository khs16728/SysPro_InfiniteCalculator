/*
 * bignum.h - 길이 제한 없는 십진 소수(BigNum)
 *
 * 핵심 아이디어
 *   숫자 한 자리 = 연결 리스트 노드 하나.
 *   "123.45" 는  [1]<->[2]<->[3]<->[4]<->[5],  scale = 2  로 저장한다.
 *   즉 값 = (정수 12345) x 10^(-scale).  소수점은 "위치"가 아니라 "개수"로 기억한다.
 *
 *   head = 가장 큰 자리(맨 왼쪽), tail = 가장 작은 자리(맨 오른쪽).
 *   덧셈/곱셈은 tail 에서 head 쪽으로(prev 방향) 걸어가며 받아올림을 처리한다.
 */
#ifndef BIGNUM_H
#define BIGNUM_H

#include <stdio.h>

typedef struct DigitNode {
    int digit;                  /* 0 ~ 9 */
    struct DigitNode *prev;     /* 왼쪽(더 큰 자리) */
    struct DigitNode *next;     /* 오른쪽(더 작은 자리) */
} DigitNode;

typedef struct BigNum {
    int sign;                   /* +1 또는 -1 */
    unsigned long scale;        /* 소수점 아래 자릿수 */
    unsigned long len;          /* 전체 자릿수(노드 개수) */
    DigitNode *head;
    DigitNode *tail;
} BigNum;

/* 생성 / 해제 */
BigNum *bn_new(void);
void    bn_free(BigNum *x);
BigNum *bn_copy(const BigNum *x);
void   *xmalloc(unsigned long size);   /* 실패하면 메시지 출력 후 종료 */

/* 자릿수 조작 */
void bn_push_back(BigNum *x, int digit);   /* 오른쪽(작은 자리)에 붙이기 */
void bn_push_front(BigNum *x, int digit);  /* 왼쪽(큰 자리)에 붙이기 */
void bn_normalize(BigNum *x);              /* 불필요한 0 제거, -0 -> 0 */
int  bn_is_zero(const BigNum *x);

/* 사칙연산: 항상 "새" BigNum 을 돌려준다(입력은 바꾸지 않음) */
BigNum *bn_add(const BigNum *a, const BigNum *b);
BigNum *bn_sub(const BigNum *a, const BigNum *b);
BigNum *bn_mul(const BigNum *a, const BigNum *b);
/* b 가 0 이면 NULL 반환. 몫은 소수점 아래 precision 자리에서 버림(0 방향) */
BigNum *bn_div(const BigNum *a, const BigNum *b, unsigned long precision);

/* 출력 */
void bn_print(const BigNum *x, FILE *fp);

#endif
