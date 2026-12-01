#include "crypto_util.h"

#include <stdlib.h>
#include <time.h>

uint64_t cu_pow_mod(uint64_t a, uint64_t x, uint64_t m)
{
	uint64_t res = 1;

	a %= m;
	/* Справа налево по битам x: на каждом шаге a = a^(2^i) */
	while (x > 0)
	{
		if (x & 1)
			res = res * a % m;
		a = a * a % m;
		x >>= 1;
	}

	return res % m;
}

uint64_t cu_gcd(uint64_t a, uint64_t b)
{
	while (b != 0)
	{
		uint64_t t = a % b;

		a = b;
		b = t;
	}

	return a;
}

int64_t cu_ext_gcd(int64_t  a,
                   int64_t  b,
                   int64_t *x,
                   int64_t *y)
{
	/* Строки U = (u0, u1, u2), V = (v0, v1, v2) как в книге:
	 * инвариант u0 = a*u1 + b*u2, v0 = a*v1 + b*v2 */
	int64_t u0 = a, u1 = 1, u2 = 0;
	int64_t v0 = b, v1 = 0, v2 = 1;

	while (v0 != 0)
	{
		int64_t q  = u0 / v0;
		int64_t t0 = u0 % v0;
		int64_t t1 = u1 - q * v1;
		int64_t t2 = u2 - q * v2;

		u0 = v0; u1 = v1; u2 = v2;
		v0 = t0; v1 = t1; v2 = t2;
	}

	*x = u1;
	*y = u2;
	return u0;
}

int cu_inv_mod(uint64_t  a,
               uint64_t  m,
               uint64_t *inv)
{
	int64_t x;
	int64_t y;

	if (cu_ext_gcd((int64_t)(a % m), (int64_t)m, &x, &y) != 1)
		return -1;

	/* x может быть отрицательным - приводим в [0, m) */
	x %= (int64_t)m;
	if (x < 0)
		x += (int64_t)m;

	*inv = (uint64_t)x;
	return 0;
}

int cu_is_prime(uint64_t n)
{
	if (n < 2)
		return 0;

	for (uint64_t i = 2; i * i <= n; i++)
	{
		if (n % i == 0)
			return 0;
	}

	return 1;
}

uint64_t cu_rand_range(uint64_t lo, uint64_t hi)
{
	static int seeded = 0;
	uint64_t   r;

	if (!seeded)
	{
		srand((unsigned)time(NULL));
		seeded = 1;
	}

	/* На Windows RAND_MAX = 32767, склеиваем несколько вызовов.
	 * Для лабы ок, для реальной крипты нужен CSPRNG (getrandom / BCryptGenRandom). */
	r = ((uint64_t)(rand() & 0x7fff) << 30)
	  | ((uint64_t)(rand() & 0x7fff) << 15)
	  |  (uint64_t)(rand() & 0x7fff);

	return lo + r % (hi - lo + 1);
}

void cu_gen_coprime_pair(uint64_t  m,
                         uint64_t *c,
                         uint64_t *d)
{
	do
	{
		*c = cu_rand_range(2, m - 1);
	}
	while (cu_inv_mod(*c, m, d) != 0 || *d == *c);
}
