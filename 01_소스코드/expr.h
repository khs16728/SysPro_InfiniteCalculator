/*
 * expr.h - 수식 처리: 입력(문자 연결 리스트) -> 토큰 -> 후위표기 -> 계산
 *
 *   "2(3+4)"  --tokenize-->  2 * ( 3 + 4 )      (암시적 곱셈 * 삽입)
 *             --to_postfix->  2 3 4 + *          (연산자 스택 사용)
 *             --evaluate--->  14                 (피연산자 스택 사용)
 */
#ifndef EXPR_H
#define EXPR_H

#include <stdio.h>
#include "bignum.h"

/* ---------- 입력 한 줄 = 문자 연결 리스트 (길이 제한 없음) ---------- */
typedef struct CharNode {
    char c;
    struct CharNode *next;
} CharNode;

typedef struct {
    CharNode *head;
    CharNode *tail;
    unsigned long len;
} CharList;

/* 한 줄을 읽는다. 더 읽을 것이 없으면(EOF) 0, 읽었으면 1 */
int  read_line(FILE *fp, CharList *line);
void charlist_free(CharList *line);
void charlist_print(const CharList *line, FILE *fp);

/* ---------- 토큰 ---------- */
typedef enum {
    TK_NUM,         /* 숫자                     */
    TK_ADD,         /* +                        */
    TK_SUB,         /* - (이항)                 */
    TK_MUL,         /* *                        */
    TK_DIV,         /* /                        */
    TK_NEG,         /* - (단항, 예: -3, 2*-3)   */
    TK_LPAREN,      /* (                        */
    TK_RPAREN       /* )                        */
} TokenType;

typedef struct Token {
    TokenType type;
    BigNum *num;            /* TK_NUM 일 때만 사용 (계산 중에는 분자) */
    BigNum *den;            /* 계산 중의 분모. NULL 이면 1 (나눗셈이 없었음) */
    unsigned long pos;      /* 입력에서의 위치(오류 표시용) */
    struct Token *next;     /* 큐/스택 연결 (같은 노드를 옮겨 다님) */
} Token;

/* 큐: 앞에서 꺼내고 뒤에 넣는다 (FIFO) */
typedef struct {
    Token *head;
    Token *tail;
} TokenQueue;

/* 스택: 위에 넣고 위에서 꺼낸다 (LIFO) */
typedef struct {
    Token *top;
} TokenStack;

/* ---------- 오류 ---------- */
typedef struct {
    int code;               /* 0 = 정상 */
    unsigned long pos;      /* 오류 위치 (0부터) */
    const char *msg;
} CalcError;

/* ---------- 3 단계 ---------- */
int     tokenize(const CharList *line, TokenQueue *out, CalcError *err);
void    to_postfix(TokenQueue *infix, TokenQueue *postfix);
BigNum *evaluate(TokenQueue *postfix, unsigned long precision, CalcError *err);

void queue_free(TokenQueue *q);
void queue_print(const TokenQueue *q, FILE *fp);

#endif
