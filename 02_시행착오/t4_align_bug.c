/*
 * 시행착오 4 : 1.5 + 2.25 = 4.0 ?
 *
 * 증상 : 정수끼리는 맞는데 소수 자릿수가 다르면 틀린다.
 * 원인 : 정수 덧셈처럼 "오른쪽 끝"을 맞춰서 더했다.
 *            1 5            1.50
 *          2 2 5    가 아니라   2.25   처럼 "소수점"을 맞춰야 한다.
 *        = 2 4 0
 * 해결 : scale 이 작은 쪽 뒤에 0 을 붙여 scale 을 같게 만든 후 더한다.
 *        -> bignum.c align()
 */
#include "mini_list.h"

static void add_any(List *a, List *b, List *r)
{
    Node *p, *q;
    int carry = 0, s;
    while (a->len < b->len) push_front(a, 0);
    while (b->len < a->len) push_front(b, 0);
    list_init(r);
    for (p = a->tail, q = b->tail; p; p = p->prev, q = q->prev) {
        s = p->d + q->d + carry;
        push_front(r, s % 10);
        carry = s / 10;
    }
    if (carry) push_front(r, carry);
}

int main(void)
{
    List a, b, r;

    /* 버그 버전: 오른쪽 끝 정렬, 소수점 위치는 '더 긴 쪽' 것을 사용 */
    list_from(&a, "1.5"); list_from(&b, "2.25");
    add_any(&a, &b, &r);
    r.scale = (a.scale > b.scale) ? a.scale : b.scale;
    printf("버그 : 1.5 + 2.25 = "); list_print(&r); printf("   (15+225=240 에 점만 찍음)\n");
    list_free(&a); list_free(&b); list_free(&r);

    /* 수정 버전: 소수점 정렬 */
    list_from(&a, "1.5"); list_from(&b, "2.25");
    while (a.scale < b.scale) { push_back(&a, 0); a.scale++; }
    while (b.scale < a.scale) { push_back(&b, 0); b.scale++; }
    add_any(&a, &b, &r);
    r.scale = a.scale;
    printf("수정 : 1.5 + 2.25 = "); list_print(&r); printf("   (1.50 + 2.25)\n");
    list_free(&a); list_free(&b); list_free(&r);
    return 0;
}
