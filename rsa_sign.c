/* 4.7 Подпись RSA (h(m) = m). Использование: ./rsa_sign <m> */
#include "crypto_util.h"

#include <stdlib.h>

typedef struct
{
	uint64_t n;
	uint64_t d;	/* открытый: проверка */
	uint64_t c;	/* секретный: подпись */
} rsa_sign_key_t;

static uint64_t rsa_sign_rand_prime(uint64_t lo, uint64_t hi)
{
	uint64_t p;

	do
	{
		p = cu_rand_range(lo, hi);
	}
	while (!cu_is_prime(p));

	return p;
}

static void rsa_sign_keygen(rsa_sign_key_t *k)
{
	uint64_t p, q, phi;

	/* P, Q ~ 2^8, чтобы N ~ 2^16 и произведения в uint64_t не переполнялись */
	do
	{
		p = rsa_sign_rand_prime(150, 250);
		q = rsa_sign_rand_prime(150, 250);
	}
	while (p == q);

	k->n = p * q;
	phi  = (p - 1) * (q - 1);
	cu_gen_coprime_pair(phi, &k->c, &k->d);

	printf("keygen: P=%llu Q=%llu N=%llu phi=%llu c=%llu d=%llu\n",
	       (unsigned long long)p, (unsigned long long)q, (unsigned long long)k->n,
	       (unsigned long long)phi, (unsigned long long)k->c, (unsigned long long)k->d);
}

static uint64_t rsa_sign_make(const rsa_sign_key_t *k, uint64_t h)
{
	return cu_pow_mod(h, k->c, k->n);
}

static int rsa_sign_verify(uint64_t n,
                           uint64_t d,
                           uint64_t h,
                           uint64_t s)
{
	return cu_pow_mod(s, d, n) == h % n;
}

int main(int argc, char **argv)
{
	rsa_sign_key_t key;
	uint64_t       m = argc > 1 ? strtoull(argv[1], NULL, 10) : 12345;
	uint64_t       s;

	rsa_sign_keygen(&key);
	if (m >= key.n)
	{
		CU_LOG_ERR("m=%llu must be < N=%llu", (unsigned long long)m, (unsigned long long)key.n);
		return 1;
	}

	s = rsa_sign_make(&key, m);
	printf("signed <%llu, %llu>: %s\n", (unsigned long long)m, (unsigned long long)s,
	       rsa_sign_verify(key.n, key.d, m, s) ? "valid" : "INVALID");
	printf("tampered <%llu, %llu>: %s\n", (unsigned long long)m + 1, (unsigned long long)s,
	       rsa_sign_verify(key.n, key.d, m + 1, s) ? "valid" : "INVALID");

	/* Контрольный пример из книги - должен быть подлинным */
	printf("book <500, 46514>, N=52891, d=3: %s\n",
	       rsa_sign_verify(52891, 3, 500, 46514) ? "valid" : "INVALID");

	return 0;
}
