/* 2.21 Шифр Шамира. Использование: ./shamir "текст" */
#include "crypto_util.h"

#include <string.h>

#define SHAMIR_P	30803

typedef struct
{
	uint64_t c;
	uint64_t d;
} shamir_key_t;

static uint64_t shamir_transfer(const shamir_key_t *a,
                                const shamir_key_t *b,
                                uint64_t            m,
                                int                 verbose)
{
	uint64_t x1 = cu_pow_mod(m,  a->c, SHAMIR_P);	/* A -> B */
	uint64_t x2 = cu_pow_mod(x1, b->c, SHAMIR_P);	/* B -> A */
	uint64_t x3 = cu_pow_mod(x2, a->d, SHAMIR_P);	/* A -> B */
	uint64_t x4 = cu_pow_mod(x3, b->d, SHAMIR_P);	/* B читает */

	if (verbose)
		printf("m=%-5llu x1=%-5llu x2=%-5llu x3=%-5llu x4=%-5llu\n",
		       (unsigned long long)m,  (unsigned long long)x1,
		       (unsigned long long)x2, (unsigned long long)x3,
		       (unsigned long long)x4);

	return x4;
}

int main(int argc, char **argv)
{
	const char   *msg = argc > 1 ? argv[1] : "Hello, Shamir!";
	size_t        len = strlen(msg);
	shamir_key_t  ka;
	shamir_key_t  kb;
	char          out[1024];

	if (len >= sizeof(out))
	{
		CU_LOG_ERR("message too long (%zu)", len);
		return 1;
	}

	/* c*d = 1 mod (p-1): тогда (m^c)^d = m по малой теореме Ферма */
	cu_gen_coprime_pair(SHAMIR_P - 1, &ka.c, &ka.d);
	cu_gen_coprime_pair(SHAMIR_P - 1, &kb.c, &kb.d);

	printf("p = %d\n", SHAMIR_P);
	printf("A: c_A = %llu, d_A = %llu\n", (unsigned long long)ka.c, (unsigned long long)ka.d);
	printf("B: c_B = %llu, d_B = %llu\n", (unsigned long long)kb.c, (unsigned long long)kb.d);

	/* Каждый байт < p, поэтому шифруем побайтно как отдельные сообщения */
	for (size_t i = 0; i < len; i++)
		out[i] = (char)shamir_transfer(&ka, &kb, (unsigned char)msg[i], 1);
	out[len] = '\0';

	printf("sent:     \"%s\"\nreceived: \"%s\"\n", msg, out);
	return strcmp(msg, out) == 0 ? 0 : 1;
}
