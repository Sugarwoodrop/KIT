/* 2.23 Шифр RSA. Использование: ./rsa A|B <m> */
#include "crypto_util.h"

#include <stdlib.h>
#include <string.h>

typedef struct
{
	const char *name;
	uint64_t    p;
	uint64_t    q;
	uint64_t    n;
	uint64_t    phi;
	uint64_t    d;	/* открытый */
	uint64_t    c;	/* секретный */
} rsa_user_t;

static int rsa_user_init(rsa_user_t *u)
{
	u->n   = u->p * u->q;
	u->phi = (u->p - 1) * (u->q - 1);

	if (cu_inv_mod(u->d, u->phi, &u->c) != 0)
	{
		CU_LOG_ERR("d=%llu not coprime with phi=%llu",
		           (unsigned long long)u->d, (unsigned long long)u->phi);
		return -1;
	}

	return 0;
}

int main(int argc, char **argv)
{
	rsa_user_t users[] =
	{
		{ .name = "A", .p = 131, .q = 227, .d = 3 },
		{ .name = "B", .p = 113, .q = 281, .d = 3 },
	};
	rsa_user_t *dst = NULL;
	uint64_t    m, e, m2;

	for (size_t i = 0; i < ARRAY_SIZE(users); i++)
	{
		if (rsa_user_init(&users[i]) != 0)
			return 1;
		printf("%s: N=%llu phi=%llu d=%llu c=%llu\n", users[i].name,
		       (unsigned long long)users[i].n, (unsigned long long)users[i].phi,
		       (unsigned long long)users[i].d, (unsigned long long)users[i].c);
	}

	if (argc < 3)
	{
		printf("usage: %s A|B <m>\n", argv[0]);
		return 1;
	}

	for (size_t i = 0; i < ARRAY_SIZE(users); i++)
	{
		if (strcmp(argv[1], users[i].name) == 0)
			dst = &users[i];
	}

	if (NULL == dst)
	{
		CU_LOG_ERR("unknown user %s", argv[1]);
		return 1;
	}

	m = strtoull(argv[2], NULL, 10);
	if (m >= dst->n)
	{
		CU_LOG_ERR("m=%llu must be < N=%llu", (unsigned long long)m,
		           (unsigned long long)dst->n);
		return 1;
	}

	e  = cu_pow_mod(m, dst->d, dst->n);	/* шифрует любой - ключ открытый */
	m2 = cu_pow_mod(e, dst->c, dst->n);	/* расшифровать может только владелец c */

	printf("to %s: m=%llu -> e=%llu -> m'=%llu %s\n", dst->name,
	       (unsigned long long)m, (unsigned long long)e,
	       (unsigned long long)m2, m == m2 ? "OK" : "FAIL");

	return m == m2 ? 0 : 1;
}
