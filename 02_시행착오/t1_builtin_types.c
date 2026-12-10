/*
 * 시행착오 1 : "그냥 double 쓰면 되지 않나?"
 *
 * 증상 : 과제 예시를 double / long 으로 계산하면 답이 틀린다.
 * 원인 : double 은 유효숫자 약 15~17자리(64비트 = 부호1 + 지수11 + 가수52).
 *        long 은 64비트 정수라 약 9.2 x 10^18 을 넘으면 오버플로.
 *        또 0.1 은 2진수로 정확히 표현이 안 된다(무한소수).
 * 결론 : 기본 자료형으로는 "무한 수"를 다룰 수 없다 -> 숫자를 직접 저장해야 한다.
 */
#include <stdio.h>
#include <limits.h>

int main(void)
{
    double a = 233423541354.143543524352;
    double b = 2342314123413.34523453;
    double c = 321341241.12341234;
    long big = LONG_MAX;

    printf("[1] 과제 예시를 double 로 계산\n");
    printf("    double : %.12f\n", a + b - c);
    printf("    정답   : 2575416323526.365365714352\n\n");

    printf("[2] 0.1 + 0.2 == 0.3 ?\n");
    printf("    %.20f\n", 0.1 + 0.2);
    printf("    결과: %s\n\n", (0.1 + 0.2 == 0.3) ? "같다" : "다르다 (!)");

    printf("[3] long 의 한계\n");
    printf("    LONG_MAX     = %ld\n", big);
    printf("    LONG_MAX + 1 = %ld   (오버플로: 음수가 됨)\n\n", (long)((unsigned long)big + 1UL));

    printf("[4] 20자리 정수를 double 에 넣으면\n");
    printf("    12345678901234567890 -> %.0f\n", 12345678901234567890.0);
    return 0;
}
