/*
 * mini_list.h - 시행착오 재현용 "작은" 자릿수 연결 리스트
 * (최종 버전 bignum.c 의 축소판. 버그를 보여주기 위해 일부러 단순하게 만들었다)
 */
#ifndef MINI_LIST_H
#define MINI_LIST_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Node {
    int d;
    struct Node *prev, *next;
} Node;

typedef struct {
    Node *head, *tail;
    int len;
    int scale;      /* 소수점 아래 자릿수 */
} List;

static void list_init(List *l) { l->head = l->tail = NULL; l->len = 0; l->scale = 0; }

static void push_front(List *l, int d)
{
    Node *n = (Node *)malloc(sizeof(Node));
    n->d = d; n->prev = NULL; n->next = l->head;
    if (l->head) l->head->prev = n; else l->tail = n;
    l->head = n; l->len++;
}

static void push_back(List *l, int d)
{
    Node *n = (Node *)malloc(sizeof(Node));
    n->d = d; n->next = NULL; n->prev = l->tail;
    if (l->tail) l->tail->next = n; else l->head = n;
    l->tail = n; l->len++;
}

/* "12.34" -> [1][2][3][4], scale 2 */
static void list_from(List *l, const char *s)
{
    int after = 0;
    list_init(l);
    for (; *s; s++) {
        if (*s == '.') { after = 1; continue; }
        push_back(l, *s - '0');
        if (after) l->scale++;
    }
}

static void list_print(const List *l)
{
    Node *p; int i = 0;
    for (p = l->head; p; p = p->next, i++) {
        if (l->scale > 0 && i == l->len - l->scale) putchar('.');
        putchar('0' + p->d);
    }
}

static void list_free(List *l)
{
    Node *p = l->head, *n;
    while (p) { n = p->next; free(p); p = n; }
    list_init(l);
}

#endif
