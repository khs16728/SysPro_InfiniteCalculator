# 무한 소수 계산기 Makefile
#   make          빌드 (./calc 생성)
#   make run      과제 예시 input 으로 실행
#   make test     정답 비교 테스트 (tests/run_tests.sh)
#   make verify   무작위 수식 대량 검증 (python3 필요)
#   make memcheck valgrind 로 메모리 누수 검사 (Linux)
#   make clean    빌드 결과 삭제

CC      = gcc
CFLAGS  = -ansi -pedantic -Wall -Wextra -O2
TARGET  = calc
OBJS    = main.o expr.o bignum.o

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

main.o:   main.c expr.h bignum.h
expr.o:   expr.c expr.h bignum.h
bignum.o: bignum.c bignum.h

run: $(TARGET)
	./$(TARGET) < input

test: $(TARGET)
	sh tests/run_tests.sh

verify: $(TARGET)
	python3 tests/verify.py 2000

memcheck: $(TARGET)
	valgrind --leak-check=full --error-exitcode=1 ./$(TARGET) tests/all_cases.txt > /dev/null

clean:
	rm -f $(TARGET) $(OBJS) result.txt

.PHONY: run test verify memcheck clean
