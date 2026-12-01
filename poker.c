/* 5.3 Ментальный покер: 2 игрока, 3 карты */
#include "crypto_util.h"

#define POKER_P		30803
#define POKER_CARDS	3

static const char *const poker_names[POKER_CARDS] = { "alpha", "beta", "gamma" };

static void poker_shuffle(uint64_t *v, int n)
{
	/* Фишер-Йетс: без перемешивания Боб со временем выучит порядок
	 * и всегда будет знать карту Алисы */
	for (int i = n - 1; i > 0; i--)
	{
		int      j = (int)cu_rand_range(0, (uint64_t)i);
		uint64_t t = v[i];

		v[i] = v[j];
		v[j] = t;
	}
}

static int poker_card_of(const uint64_t *codes, uint64_t val)
{
	for (int i = 0; i < POKER_CARDS; i++)
	{
		if (codes[i] == val)
			return i;
	}

	return -1;
}

int main(void)
{
	uint64_t codes[POKER_CARDS] = { 0 };	/* alpha^, beta^, gamma^ - открыты */
	uint64_t u[POKER_CARDS];
	uint64_t v[POKER_CARDS - 1];
	uint64_t ca, da, cb, db;
	uint64_t pick_a, w, z, rest_a;
	int      bi, ai, alice_card, bob_card;

	/* Предварительный этап */
	for (int i = 0; i < POKER_CARDS; i++)
	{
		do
		{
			codes[i] = cu_rand_range(2, POKER_P - 1);
		}
		while (poker_card_of(codes, codes[i]) != i);	/* все коды различны */
	}
	cu_gen_coprime_pair(POKER_P - 1, &ca, &da);
	cu_gen_coprime_pair(POKER_P - 1, &cb, &db);

	printf("p=%d  codes: alpha=%llu beta=%llu gamma=%llu\n", POKER_P,
	       (unsigned long long)codes[0], (unsigned long long)codes[1],
	       (unsigned long long)codes[2]);
	printf("A: c=%llu d=%llu   B: c=%llu d=%llu\n",
	       (unsigned long long)ca, (unsigned long long)da,
	       (unsigned long long)cb, (unsigned long long)db);

	/* Шаг 1: Алиса шифрует все коды своим c_A и перемешивает */
	for (int i = 0; i < POKER_CARDS; i++)
		u[i] = cu_pow_mod(codes[i], ca, POKER_P);
	poker_shuffle(u, POKER_CARDS);
	printf("[Eve] A->B: %llu %llu %llu\n", (unsigned long long)u[0],
	       (unsigned long long)u[1], (unsigned long long)u[2]);

	/* Шаг 2: Боб выбирает карту для Алисы */
	bi     = (int)cu_rand_range(0, POKER_CARDS - 1);
	pick_a = u[bi];
	printf("[Eve] B->A: %llu\n", (unsigned long long)pick_a);
	alice_card = poker_card_of(codes, cu_pow_mod(pick_a, da, POKER_P));

	/* Шаг 3: Боб шифрует оставшиеся два своим c_B, перемешивает */
	for (int i = 0, n = 0; i < POKER_CARDS; i++)
	{
		if (i != bi)
			v[n++] = cu_pow_mod(u[i], cb, POKER_P);
	}
	poker_shuffle(v, POKER_CARDS - 1);
	printf("[Eve] B->A: %llu %llu\n", (unsigned long long)v[0], (unsigned long long)v[1]);

	/* Шаг 4: Алиса снимает свой слой с одного числа - это карта Боба */
	ai     = (int)cu_rand_range(0, 1);
	w      = cu_pow_mod(v[ai], da, POKER_P);
	rest_a = v[1 - ai];
	printf("[Eve] A->B: %llu\n", (unsigned long long)w);
	z        = cu_pow_mod(w, db, POKER_P);
	bob_card = poker_card_of(codes, z);

	printf("Alice: %s, Bob: %s, prikup (encrypted by both): %llu\n",
	       alice_card >= 0 ? poker_names[alice_card] : "?",
	       bob_card   >= 0 ? poker_names[bob_card]   : "?",
	       (unsigned long long)rest_a);

	if (alice_card < 0 || bob_card < 0 || alice_card == bob_card)
	{
		CU_LOG_ERR("protocol failed");
		return 1;
	}

	return 0;
}
