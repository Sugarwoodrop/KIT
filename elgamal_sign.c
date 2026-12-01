/* 4.8 Подпись Эль-Гамаля (h(m) = m). Использование: ./elgamal_sign <m> */
#include "crypto_util.h"

#include <stdlib.h>

#define EG_P	31259
#define EG_G	2

typedef struct
{
	uint64_t r;
	uint64_t s;
} eg_sig_t;

static void eg_sign_make(uint64_t  x,
                         uint64_t  h,
                         eg_sig_t *sig)
{
	uint64_t k, k_inv, u;

	/* k обязан быть новым для каждой подписи: две подписи с одним k
	 * дают систему из двух уравнений, из которой вычисляется x */
	cu_gen_coprime_pair(EG_P - 1, &k, &k_inv);

	sig->r = cu_pow_mod(EG_G, k, EG_P);
	/* u = (h - x*r) mod (p-1); + (p-1)*... чтобы не уйти в минус на беззнаковых */
	u      = (h % (EG_P - 1) + (EG_P - 1) - x * sig->r % (EG_P - 1)) % (EG_P - 1);
	sig->s = k_inv * u % (EG_P - 1);
}

static int eg_sign_verify(uint64_t        y,
                          uint64_t        h,
                          const eg_sig_t *sig)
{
	uint64_t lhs;

	if (sig->r == 0 || sig->r >= EG_P)
		return 0;

	lhs = cu_pow_mod(y, sig->r, EG_P) * cu_pow_mod(sig->r, sig->s, EG_P) % EG_P;
	return lhs == cu_pow_mod(EG_G, h, EG_P);
}

int main(int argc, char **argv)
{
	uint64_t m = argc > 1 ? strtoull(argv[1], NULL, 10) : 12345;
	uint64_t x = cu_rand_range(2, EG_P - 2);
	uint64_t y = cu_pow_mod(EG_G, x, EG_P);
	eg_sig_t sig;
	eg_sig_t book = { .r = 27665, .s = 26022 };

	printf("p=%d g=%d x=%llu (secret) y=%llu (public)\n", EG_P, EG_G,
	       (unsigned long long)x, (unsigned long long)y);

	eg_sign_make(x, m, &sig);
	printf("signed <%llu; %llu, %llu>: %s\n", (unsigned long long)m,
	       (unsigned long long)sig.r, (unsigned long long)sig.s,
	       eg_sign_verify(y, m, &sig) ? "valid" : "INVALID");
	printf("tampered m+1: %s\n", eg_sign_verify(y, m + 1, &sig) ? "valid" : "INVALID");

	printf("book <500; 27665, 26022>, y=16196: %s\n",
	       eg_sign_verify(16196, 500, &book) ? "valid" : "INVALID");

	return 0;
}
