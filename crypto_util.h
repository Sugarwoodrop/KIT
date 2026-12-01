#ifndef _CRYPTO_UTIL_H_
#define _CRYPTO_UTIL_H_

#include <stdint.h>
#include <stdio.h>

#define ARRAY_SIZE(a)	(sizeof(a) / sizeof((a)[0]))

#define CU_LOG_ERR(fmt, ...) \
	fprintf(stderr, "<%s> error: " fmt "\n", __FUNCTION__, ##__VA_ARGS__)

/* Все модули в лабах < 2^16, поэтому произведение двух вычетов
 * гарантированно влезает в uint64_t без переполнения. */
uint64_t cu_pow_mod(uint64_t a, uint64_t x, uint64_t m);
uint64_t cu_gcd(uint64_t a, uint64_t b);

/* Обобщённый Евклид: возвращает gcd(a, b), пишет x, y: a*x + b*y = gcd */
int64_t  cu_ext_gcd(int64_t  a,
                    int64_t  b,
                    int64_t *x,
                    int64_t *y);

/* 0 - успех, -1 - обратного нет (gcd(a, m) != 1) */
int      cu_inv_mod(uint64_t  a,
                    uint64_t  m,
                    uint64_t *inv);

int      cu_is_prime(uint64_t n);

/* Случайное число из [lo, hi] */
uint64_t cu_rand_range(uint64_t lo, uint64_t hi);

/* Случайное c из [2, m-1] с gcd(c, m) = 1 и обратное к нему d */
void     cu_gen_coprime_pair(uint64_t  m,
                             uint64_t *c,
                             uint64_t *d);

#endif /* _CRYPTO_UTIL_H_ */
