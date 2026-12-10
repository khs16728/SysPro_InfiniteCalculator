/*
 * 시행착오 3 : 999 + 1 = 000 ?
 *
 * 증상 : 999+1 이 000, 5+5 가 0 으로 나온다. 대부분의 테스트(1+2, 12+34)는 통과해서 늦게 발견.
 * 원인 : 일의 자리부터 더하며 carry 를 넘기는데, 루프가 끝난 뒤 "마지막 carry" 를 버렸다.
 * 해결 : 루프 뒤에  if (carry) push_front(r, carry);   -> bignum.c add_aligned()
 * 교훈 : 경계값(9로만 된 수, 자릿수가 늘어나는 경우)을 꼭 테스트하자.
 */
#include "mini_list.h"

/* 길이가 같은 두 정수 리스트를 더한다 */
static void add(const List *a, const List *b, List *r, int fixed)
{
    Node *p = a->tail, *q = b->tail;
    int carry = 0, s;
    list_init(r);
    while (p) {
        s = p->d + q->d + carry;
        push_front(r, s % 10);
        carry = s / 10;
        p = p->prev; q = q->prev;
    }
    if (fixed && carry)          /* <- 버그 버전에는 이 줄이 없었다 */
        push_front(r, carry);
}

static void demo(const char *x, const char *y)
{
    List a, b, r1, r2;
    list_from(&a, x); list_from(&b, y);
    add(&a, &b, &r1, 0);
    add(&a, &b, &r2, 1);
    printf("%s + %s  =>  버그: ", x, y); list_print(&r1);
    printf("   수정: "); list_print(&r2); putchar('\n');
    list_free(&a); list_free(&b); list_free(&r1); list_free(&r2);
}

int main(void)
{
    demo("12", "34");
    demo("999", "001");
    demo("5", "5");
    demo("9999999999", "0000000001");
    return 0;
}
