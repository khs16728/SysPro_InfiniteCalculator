/*
 * main.c - 무한 소수 계산기 (Infinite Calculator)
 *
 * 사용법
 *   ./calc < input                 표준입력(리다이렉션)으로 읽기   (과제 예시 방식)
 *   ./calc input                   파일 이름으로 읽기
 *   ./calc input result.txt        결과를 화면 + 파일에 저장
 *   옵션  -v     후위표기식(postfix)도 출력 (발표 시연용)
 *         -p N   결과를 소수점 아래 N 자리까지 표기, 그 아래는 버림 (기본 20)
 *
 * 입력 파일의 한 줄 = 수식 하나. 빈 줄은 건너뛴다.
 */
#include <stdlib.h>
#include <string.h>
#include "expr.h"

#define DEFAULT_PRECISION 20UL

/* 화면과 (있다면) 결과 파일 양쪽에 같은 내용을 쓰기 위한 도우미 */
static void out_str(FILE *f1, FILE *f2, const char *s)
{
    fputs(s, f1);
    if (f2 != NULL) fputs(s, f2);
}

static void print_error(FILE *f1, FILE *f2, const CalcError *err)
{
    unsigned long i;
    FILE *fs[2];
    int k;

    fs[0] = f1; fs[1] = f2;
    for (k = 0; k < 2; k++) {
        if (fs[k] == NULL) continue;
        /* "Input : " 가 8 글자이므로 그만큼 띄우고 ^ 로 위치 표시 */
        fputs("        ", fs[k]);
        for (i = 0; i < err->pos; i++) fputc(' ', fs[k]);
        fputs("^\n", fs[k]);
        fprintf(fs[k], "Result : Error - %s (position %lu)\n", err->msg, err->pos + 1);
    }
}

static void usage(const char *prog)
{
    fprintf(stderr, "usage: %s [-v] [-p digits] [input_file [output_file]]\n", prog);
}

int main(int argc, char *argv[])
{
    FILE *in = stdin, *out = NULL;
    const char *in_name = NULL, *out_name = NULL;
    unsigned long precision = DEFAULT_PRECISION;
    int verbose = 0, i, n_err = 0, n_ok = 0;
    CharList line;
    TokenQueue infix, postfix;
    CalcError err;
    BigNum *result;
    char *endp;

    /* ---------- 명령행 인자 처리 ---------- */
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-v") == 0) {
            verbose = 1;
        } else if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
            char *arg = argv[++i];
            if (arg[0] == '-') {
                usage(argv[0]);
                return EXIT_FAILURE;
            }
            precision = strtoul(arg, &endp, 10);
            /* endp == arg : 숫자가 하나도 없음 (예: -p "") */
            if (endp == arg || *endp != '\0' || precision > 1000) { usage(argv[0]); return EXIT_FAILURE; }
        } else if (argv[i][0] == '-' && argv[i][1] != '\0') {
            usage(argv[0]);
            return EXIT_FAILURE;
        } else if (in_name == NULL) {
            in_name = argv[i];
        } else if (out_name == NULL) {
            out_name = argv[i];
        } else {
            usage(argv[0]);
            return EXIT_FAILURE;
        }
    }

    /* 입력과 출력이 같은 파일이면 "w" 로 여는 순간 입력이 지워진다 */
    if (in_name != NULL && out_name != NULL && strcmp(in_name, out_name) == 0) {
        fprintf(stderr, "Error: input and output file are the same ('%s')\n", in_name);
        return EXIT_FAILURE;
    }
    if (in_name != NULL && (in = fopen(in_name, "r")) == NULL) {
        fprintf(stderr, "Error: cannot open input file '%s'\n", in_name);
        return EXIT_FAILURE;
    }
    if (out_name != NULL && (out = fopen(out_name, "w")) == NULL) {
        fprintf(stderr, "Error: cannot create output file '%s'\n", out_name);
        if (in != stdin) fclose(in);
        return EXIT_FAILURE;
    }

    out_str(stdout, out, "======= Welcome to infinite calculator! =======\n");
    out_str(stdout, out, "Enter the expression in infix notation.\n");

    /* ---------- 한 줄씩: 읽기 -> 토큰화 -> 후위변환 -> 계산 ---------- */
    while (read_line(in, &line)) {
        if (!tokenize(&line, &infix, &err)) {
            out_str(stdout, out, "Input : ");
            charlist_print(&line, stdout);
            if (out) charlist_print(&line, out);
            out_str(stdout, out, "\n");
            print_error(stdout, out, &err);
            charlist_free(&line);
            n_err++;
            continue;
        }
        if (infix.head == NULL) {             /* 빈 줄 */
            charlist_free(&line);
            continue;
        }

        out_str(stdout, out, "Input : ");
        charlist_print(&line, stdout);
        if (out) charlist_print(&line, out);
        out_str(stdout, out, "\n");
        charlist_free(&line);

        to_postfix(&infix, &postfix);
        if (verbose) {
            out_str(stdout, out, "Postfix: ");
            queue_print(&postfix, stdout);
            if (out) queue_print(&postfix, out);
            out_str(stdout, out, "\n");
        }

        result = evaluate(&postfix, precision, &err);
        if (result == NULL) {
            print_error(stdout, out, &err);
            n_err++;
            continue;
        }
        out_str(stdout, out, "Result : ");
        bn_print(result, stdout);
        if (out) bn_print(result, out);
        out_str(stdout, out, "\n");
        bn_free(result);
        n_ok++;
    }

    /* EOF 와 읽기 실패는 getc 가 똑같이 EOF 를 돌려주므로 따로 확인 (예: 디렉터리를 입력으로 준 경우) */
    if (ferror(in)) {
        fprintf(stderr, "Error: failed while reading input\n");
        n_err++;
    }

    if (verbose)
        fprintf(stdout, "-- %d computed, %d error(s)\n", n_ok, n_err);

    if (in != stdin) fclose(in);
    if (out != NULL) {
        fclose(out);
        fprintf(stdout, "(results saved to %s)\n", out_name);
    }
    return n_err == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
