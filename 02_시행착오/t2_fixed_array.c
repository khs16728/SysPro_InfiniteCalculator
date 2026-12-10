/*
 * 시행착오 2 : "배열을 넉넉하게 잡으면 되지 않나?"  (char buf[64])
 *
 * 증상 : 입력이 64글자를 넘으면 뒷부분이 잘려서 엉뚱한 식을 계산한다.
 *        (gets 를 썼다면 잘리는 대신 버퍼 오버플로 -> 프로그램이 죽거나 보안 취약점)
 * 원인 : 배열 크기는 컴파일할 때 정해진다. "길이 제한이 없어야 한다"는 요건 위반.
 *        크기를 100만으로 늘려도 "100만 + 1" 글자는 여전히 못 받는다.
 * 해결 : 한 글자 읽을 때마다 malloc 으로 노드를 하나씩 붙이는 연결 리스트.
 *        -> 최종 코드 expr.c 의 read_line()
 */
#include <stdio.h>
#include <string.h>

#define BUF_SIZE 64

int main(void)
{
    char buf[BUF_SIZE];
    if (fgets(buf, sizeof buf, stdin) == NULL)
        return 1;
    buf[strcspn(buf, "\n")] = '\0';
    printf("읽은 길이 : %lu 글자 (버퍼 %d)\n", (unsigned long)strlen(buf), BUF_SIZE);
    printf("읽은 내용 : %s\n", buf);
    return 0;
}
