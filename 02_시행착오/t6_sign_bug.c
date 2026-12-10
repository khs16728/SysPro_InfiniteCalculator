/*
 * 시행착오 6 : 3 - 5 = 8 ?  그리고 "-0"
 *
 * 증상 : 작은 수에서 큰 수를 빼면 이상한 값이 나온다.
 * 원인 : 자리마다 빌려오기(borrow)를 하는데 맨 앞자리에서 빌려올 곳이 없다.
 *        3-5 : 3-5 = -2 -> 10 빌려 8, borrow=1 이 남은 채로 끝남 -> "8"
 * 해결 : 먼저 크기를 비교해서 |큰 수| - |작은 수| 를 하고, 부호는 큰 수의 부호.
 *        -> bignum.c bn_add() 의 cmp_aligned()
 *
 * 덤 버그 : 1.5 - 1.5 를 계산하면 "-0" 또는 "0.0" 이 출력됐다.
 * 해결 : bn_normalize() 에서 끝의 0 제거 + 값이 0 이면 부호를 + 로.
 */
#include "mini_list.h"

static void sub_naive(const List *a, const List *b, List *r)
{
    Node *p = a->tail, *q = b->tail;
    int borrow = 0, d;
    list_init(r);
    while (p) {
        d = p->d - q->d - borrow;
        if (d < 0) { d += 10; borrow = 1; } else borrow = 0;
        push_front(r, d);
        p = p->prev; q = q->prev;
    }
    /* 버그: borrow 가 1 로 남아도 아무도 확인하지 않는다 */
}

static int cmp(const List *a, const List *b)
{
    Node *p = a->head, *q = b->head;
    for (; p; p = p->next, q = q->next)
        if (p->d != q->d) return p->d > q->d ? 1 : -1;
    return 0;
}

static void demo(const char *x, const char *y)
{
    List a, b, r;
    list_from(&a, x); list_from(&b, y);
    sub_naive(&a, &b, &r);
    printf("%s - %s  =>  버그: ", x, y); list_print(&r);
    list_free(&r);
    if (cmp(&a, &b) >= 0) { sub_naive(&a, &b, &r); printf("   수정: "); }
    else                  { sub_naive(&b, &a, &r); printf("   수정: -"); }
    list_print(&r); putchar('\n');
    list_free(&a); list_free(&b); list_free(&r);
}

int main(void)
{
    demo("7", "2");
    demo("3", "5");
    demo("100", "999");
    return 0;
}
