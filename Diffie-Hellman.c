/* 2.20 Диффи-Хеллман */
#include "crypto_util.h"

#define DH_P	30803
#define DH_G	2

int main(void)
{
	uint64_t q = (DH_P - 1) / 2;
	uint64_t xa, xb, ya, yb, zab, zba;

	/* Требование книги: p = 2q + 1, q простое, g^q mod p != 1 -
	 * тогда g порождает все 1..p-1 и ключ нельзя загнать в маленькую подгруппу */
	if (!cu_is_prime(DH_P) || !cu_is_prime(q) || cu_pow_mod(DH_G, q, DH_P) == 1)
	{
		CU_LOG_ERR("bad parameters p=%d g=%d", DH_P, DH_G);
		return 1;
	}

	xa = cu_rand_range(2, DH_P - 2);
	xb = cu_rand_range(2, DH_P - 2);

	ya = cu_pow_mod(DH_G, xa, DH_P);
	yb = cu_pow_mod(DH_G, xb, DH_P);

	zab = cu_pow_mod(yb, xa, DH_P);
	zba = cu_pow_mod(ya, xb, DH_P);

	printf("p = %d, g = %d\n", DH_P, DH_G);
	printf("A: X_A = %llu (secret), Y_A = %llu (public)\n",
	       (unsigned long long)xa, (unsigned long long)ya);
	printf("B: X_B = %llu (secret), Y_B = %llu (public)\n",
	       (unsigned long long)xb, (unsigned long long)yb);
	printf("Z_AB = Y_B^X_A = %llu\n", (unsigned long long)zab);
	printf("Z_BA = Y_A^X_B = %llu\n", (unsigned long long)zba);
	printf(zab == zba ? "OK: keys match\n" : "FAIL: keys differ\n");

	return zab == zba ? 0 : 1;
}
