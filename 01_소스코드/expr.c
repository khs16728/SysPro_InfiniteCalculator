/*
 * expr.c - 입력 읽기, 토큰화(예외처리), 중위->후위 변환, 후위식 계산
 */
#include <stdlib.h>
#include "expr.h"

/* ================================================================== */
/*  1. 입력 : 한 줄을 문자 연결 리스트로 읽기                           */
/*     (시행착오: char buf[256] 을 쓰던 첫 버전은 긴 수식이 잘렸다)      */
/* ================================================================== */

int read_line(FILE *fp, CharList *line)
{
    int ch;
    CharNode *n;

    line->head = line->tail = NULL;
    line->len = 0;

    ch = getc(fp);
    if (ch == EOF)
        return 0;

    while (ch != EOF && ch != '\n') {
        if (ch != '\r') {                       /* 윈도우 줄바꿈(\r\n) 대비 */
            n = (CharNode *)xmalloc(sizeof(CharNode));
            n->c = (char)ch;
            n->next = NULL;
            if (line->tail != NULL) line->tail->next = n;
            else                    line->head = n;
            line->tail = n;
            line->len++;
        }
        ch = getc(fp);
    }
    return 1;
}

void charlist_free(CharList *line)
{
    CharNode *p = line->head, *nxt;
    while (p != NULL) {
        nxt = p->next;
        free(p);
        p = nxt;
    }
    line->head = line->tail = NULL;
    line->len = 0;
}

void charlist_print(const CharList *line, FILE *fp)
{
    const CharNode *p;
    for (p = line->head; p != NULL; p = p->next)
        fputc(p->c, fp);
}

/* ================================================================== */
/*  토큰 / 큐 / 스택 기본 연산                                          */
/* ================================================================== */

static Token *token_new(TokenType type, unsigned long pos)
{
    Token *t = (Token *)xmalloc(sizeof(Token));
    t->type = type;
    t->num = NULL;
    t->pos = pos;
    t->next = NULL;
    return t;
}

static void token_free(Token *t)
{
    if (t->num != NULL)
        bn_free(t->num);
    free(t);
}

static void enqueue(TokenQueue *q, Token *t)
{
    t->next = NULL;
    if (q->tail != NULL) q->tail->next = t;
    else                 q->head = t;
    q->tail = t;
}

static Token *dequeue(TokenQueue *q)
{
    Token *t = q->head;
    if (t != NULL) {
        q->head = t->next;
        if (q->head == NULL)
            q->tail = NULL;
        t->next = NULL;
    }
    return t;
}

static void push(TokenStack *s, Token *t)
{
    t->next = s->top;
    s->top = t;
}

static Token *pop(TokenStack *s)
{
    Token *t = s->top;
    if (t != NULL) {
        s->top = t->next;
        t->next = NULL;
    }
    return t;
}

void queue_free(TokenQueue *q)
{
    Token *t;
    while ((t = dequeue(q)) != NULL)
        token_free(t);
}

static void stack_free(TokenStack *s)
{
    Token *t;
    while ((t = pop(s)) != NULL)
        token_free(t);
}

void queue_print(const TokenQueue *q, FILE *fp)
{
    const Token *t;
    for (t = q->head; t != NULL; t = t->next) {
        switch (t->type) {
        case TK_NUM:    bn_print(t->num, fp); break;
        case TK_ADD:    fputc('+', fp); break;
        case TK_SUB:    fputc('-', fp); break;
        case TK_MUL:    fputc('*', fp); break;
        case TK_DIV:    fputc('/', fp); break;
        case TK_NEG:    fputc('~', fp); break;   /* 단항 마이너스 */
        case TK_LPAREN: fputc('(', fp); break;
        case TK_RPAREN: fputc(')', fp); break;
        }
        if (t->next != NULL)
            fputc(' ', fp);
    }
}

/* ================================================================== */
/*  2. 토큰화 + 문법 검사                                               */
/*                                                                      */
/*  상태 하나(expect_operand)로 거의 모든 예외를 잡는다.                */
/*    expect_operand = 1 : 지금은 "숫자, (, 단항 -" 가 와야 하는 자리   */
/*    expect_operand = 0 : 지금은 "+ - * / )" 가 와야 하는 자리         */
/* ================================================================== */

static int fail(CalcError *err, TokenQueue *out, unsigned long pos, const char *msg)
{
    err->code = 1;
    err->pos = pos;
    err->msg = msg;
    queue_free(out);
    return 0;
}

static int is_digit(char c) { return c >= '0' && c <= '9'; }

int tokenize(const CharList *line, TokenQueue *out, CalcError *err)
{
    const CharNode *p = line->head;
    unsigned long pos = 0, start;
    int expect_operand = 1, dots, digits;
    int unary_plus = 0;               /* 토큰을 만들지 않는 단항 + 를 봤는지 ("+" 한 글자 입력 대비) */
    TokenType prev = TK_LPAREN;       /* "직전 토큰" (처음엔 '(' 직후처럼 취급) */
    long depth = 0;
    Token *t;
    BigNum *num;

    out->head = out->tail = NULL;
    err->code = 0;

    while (p != NULL) {
        char c = p->c;

        if (c == ' ' || c == '\t') {          /* 공백은 무시 */
            p = p->next; pos++;
            continue;
        }

        /* ---------- 숫자: 자릿수를 바로 BigNum 리스트에 넣는다 ---------- */
        if (is_digit(c) || c == '.') {
            if (!expect_operand) {
                if (prev == TK_RPAREN)        /* (1+2)3  ->  (1+2)*3 */
                    enqueue(out, token_new(TK_MUL, pos));
                else
                    return fail(err, out, pos, "missing operator between numbers");
            }
            start = pos;
            num = bn_new();
            dots = digits = 0;
            while (p != NULL && (is_digit(p->c) || p->c == '.')) {
                if (p->c == '.') {
                    if (dots) {
                        bn_free(num);
                        return fail(err, out, pos, "malformed number (two decimal points)");
                    }
                    dots = 1;
                } else {
                    bn_push_back(num, p->c - '0');
                    digits++;
                    if (dots)
                        num->scale++;
                }
                p = p->next; pos++;
            }
            if (digits == 0) {                /* "." 하나만 있는 경우 */
                bn_free(num);
                return fail(err, out, start, "malformed number");
            }
            bn_normalize(num);
            t = token_new(TK_NUM, start);
            t->num = num;
            enqueue(out, t);
            prev = TK_NUM;
            expect_operand = 0;
            continue;
        }

        switch (c) {
        case '(':
            if (!expect_operand)              /* 2(3+2) -> 2*(3+2),  (1)(2) -> (1)*(2) */
                enqueue(out, token_new(TK_MUL, pos));
            enqueue(out, token_new(TK_LPAREN, pos));
            depth++;
            prev = TK_LPAREN;
            expect_operand = 1;
            break;

        case ')':
            /* 짝 검사를 먼저: ")" 하나만 들어오면 "빈 괄호"가 아니라 "짝 없는 )" */
            if (depth == 0)
                return fail(err, out, pos, "unmatched ')'");
            if (expect_operand)
                return fail(err, out, pos, prev == TK_LPAREN ? "empty parentheses"
                                                             : "missing operand before ')'");
            enqueue(out, token_new(TK_RPAREN, pos));
            depth--;
            prev = TK_RPAREN;
            break;

        case '+':
        case '-':
            if (expect_operand) {             /* 단항 부호: -3, 2*-3, (-1) */
                if (c == '-') {
                    enqueue(out, token_new(TK_NEG, pos));
                    prev = TK_NEG;
                } else {                      /* 단항 + 는 토큰 없이 무시 */
                    unary_plus = 1;
                }
            } else {
                enqueue(out, token_new(c == '+' ? TK_ADD : TK_SUB, pos));
                prev = (c == '+') ? TK_ADD : TK_SUB;
                expect_operand = 1;
            }
            break;

        case '*':
        case '/':
            if (expect_operand)
                return fail(err, out, pos, "missing operand before operator");
            enqueue(out, token_new(c == '*' ? TK_MUL : TK_DIV, pos));
            prev = (c == '*') ? TK_MUL : TK_DIV;
            expect_operand = 1;
            break;

        default:
            return fail(err, out, pos, "invalid character");
        }
        p = p->next; pos++;
    }

    if (out->head == NULL) {
        if (unary_plus)                       /* "+" 만 있는 줄: 빈 줄이 아니라 오류 */
            return fail(err, out, pos, "expression ends with an operator");
        return 1;                             /* 빈 줄: 오류는 아님 */
    }
    if (expect_operand)
        return fail(err, out, pos, "expression ends with an operator");
    if (depth > 0)
        return fail(err, out, pos, "unmatched '(' (missing ')')");
    return 1;
}

/* ================================================================== */
/*  3. 중위 -> 후위 (Shunting-yard, 연산자 스택)                        */
/*                                                                      */
/*  - 숫자는 바로 출력 큐로                                              */
/*  - 연산자는, 스택 top 의 우선순위가 "크거나 같으면" 먼저 꺼내 출력    */
/*    (같을 때도 꺼내야 5-3-1 이 (5-3)-1 로 계산된다 = 왼쪽 결합)       */
/*  - '(' 는 무조건 push, ')' 를 만나면 '(' 가 나올 때까지 pop          */
/*  - 단항 - 는 오른쪽 결합이라 아무것도 꺼내지 않고 push               */
/* ================================================================== */

static int precedence(TokenType t)
{
    switch (t) {
    case TK_NEG:            return 3;
    case TK_MUL: case TK_DIV: return 2;
    case TK_ADD: case TK_SUB: return 1;
    default:                return 0;
    }
}

void to_postfix(TokenQueue *infix, TokenQueue *postfix)
{
    TokenStack ops;
    Token *t;

    ops.top = NULL;
    postfix->head = postfix->tail = NULL;

    while ((t = dequeue(infix)) != NULL) {
        switch (t->type) {
        case TK_NUM:
            enqueue(postfix, t);
            break;
        case TK_LPAREN:
        case TK_NEG:
            push(&ops, t);
            break;
        case TK_RPAREN:
            while (ops.top != NULL && ops.top->type != TK_LPAREN)
                enqueue(postfix, pop(&ops));
            if (ops.top != NULL)
                token_free(pop(&ops));        /* '(' 버리기 */
            token_free(t);                    /* ')' 버리기 */
            break;
        default:                              /* + - * / */
            while (ops.top != NULL && ops.top->type != TK_LPAREN &&
                   precedence(ops.top->type) >= precedence(t->type))
                enqueue(postfix, pop(&ops));
            push(&ops, t);
            break;
        }
    }
    while (ops.top != NULL)
        enqueue(postfix, pop(&ops));
}

/* ================================================================== */
/*  4. 후위식 계산 (피연산자 스택)                                      */
/*     숫자 -> push,  연산자 -> 두 개 pop 해서 (두번째 op 첫번째) push   */
/* ================================================================== */

BigNum *evaluate(TokenQueue *postfix, unsigned long precision, CalcError *err)
{
    TokenStack st;
    Token *t, *a, *b;
    BigNum *r = NULL;

    st.top = NULL;
    err->code = 0;

    while ((t = dequeue(postfix)) != NULL) {
        if (t->type == TK_NUM) {
            push(&st, t);
            continue;
        }
        if (t->type == TK_NEG) {
            a = pop(&st);
            if (a == NULL) goto broken;
            a->num->sign = -a->num->sign;
            bn_normalize(a->num);             /* -0 -> 0 */
            push(&st, a);
            token_free(t);
            continue;
        }

        b = pop(&st);                         /* 먼저 꺼낸 것이 오른쪽 피연산자! */
        a = pop(&st);
        if (a == NULL || b == NULL) {
            if (b != NULL) token_free(b);
            goto broken;
        }
        switch (t->type) {
        case TK_ADD: r = bn_add(a->num, b->num); break;
        case TK_SUB: r = bn_sub(a->num, b->num); break;
        case TK_MUL: r = bn_mul(a->num, b->num); break;
        case TK_DIV:
            r = bn_div(a->num, b->num, precision);
            if (r == NULL) {
                err->code = 2;
                err->pos = t->pos;
                err->msg = "division by zero";
                token_free(a); token_free(b); token_free(t);
                stack_free(&st);
                queue_free(postfix);
                return NULL;
            }
            break;
        default: break;
        }
        bn_free(a->num);                      /* 결과를 a 토큰에 담아 재사용 */
        a->num = r;
        push(&st, a);
        token_free(b);
        token_free(t);
    }

    t = pop(&st);
    if (t == NULL || st.top != NULL) {
        if (t != NULL) token_free(t);
        goto broken_no_t;
    }
    r = t->num;
    t->num = NULL;
    token_free(t);
    return r;

broken:
    token_free(t);
broken_no_t:
    err->code = 3;
    err->pos = 0;
    err->msg = "internal error: malformed postfix expression";
    stack_free(&st);
    queue_free(postfix);
    return NULL;
}
