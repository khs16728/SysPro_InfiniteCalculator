# 시행착오 재현 프로그램 빌드:  make  /  하나만: make t3_carry_bug && ./t3_carry_bug
CC = gcc
CFLAGS = -ansi -O2
SRC = ../01_소스코드
ALL = t1_builtin_types t2_fixed_array t3_carry_bug t4_align_bug t5_precedence_bug t6_sign_bug t7_memory_leak t8_mul_speed

all: $(ALL)

t8_mul_speed: t8_mul_speed.c $(SRC)/bignum.c
	$(CC) $(CFLAGS) -I$(SRC) -o $@ t8_mul_speed.c $(SRC)/bignum.c

clean:
	rm -f $(ALL)
