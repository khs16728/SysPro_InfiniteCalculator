/*
 * 시행착오 7 : 결과는 맞는데 메모리가 샌다
 *
 * 증상 : 출력은 정상. 그런데 valgrind(리눅스) / leaks(맥) 로 검사하면 누수.
 *        수식이 수천 개인 파일을 돌리면 메모리 사용량이 계속 늘어난다.
 * 원인 : 후위식 계산에서 a+b 의 결과 r 을 새로 만들고, 다 쓴 a, b 를 free 하지 않았다.
 *        또 덧셈 내부에서 소수점 정렬용으로 만든 "복사본" 도 해제하지 않았다.
 * 해결 : "malloc 한 사람이 free 를 책임진다" 규칙을 정하고 함수마다 주석으로 명시.
 *        bn_add() 는 복사본 x, y 를 반드시 bn_free, evaluate() 는 a, b 토큰을 free.
 *
 * 실행 :  ./t7_memory_leak leak   (누수 버전)
 *         ./t7_memory_leak        (수정 버전)
 *   맥   : leaks --atExit -- ./t7_memory_leak leak
 *   리눅스: valgrind --leak-check=full ./t7_memory_leak leak
 */
#include "mini_list.h"

static List *add_new(const List *a, const List *b)
{
    List *r = (List *)malloc(sizeof(List));
    Node *p = a->tail, *q = b->tail;
    int carry = 0, s;
    list_init(r);
    while (p) {
        s = p->d + q->d + carry;
        push_front(r, s % 10);
        carry = s / 10;
        p = p->prev; q = q->prev;
    }
    if (carry) push_front(r, carry);
    return r;
}

int main(int argc, char *argv[])
{
    int leak = (argc > 1 && strcmp(argv[1], "leak") == 0);
    List *acc = (List *)malloc(sizeof(List)), *one = (List *)malloc(sizeof(List)), *tmp;
    int i;

    list_from(acc, "0000");
    list_from(one, "0001");
    for (i = 0; i < 1000; i++) {            /* 1 을 1000 번 더하기 */
        tmp = add_new(acc, one);
        while (tmp->len < 4) push_front(tmp, 0);
        if (!leak) { list_free(acc); free(acc); }   /* <- 버그 버전엔 이 줄이 없었다 */
        acc = tmp;
    }
    printf("결과: "); list_print(acc); printf("  (%s 버전)\n", leak ? "누수" : "수정");
    list_free(acc); free(acc);
    list_free(one); free(one);
    return 0;
}
