/* 5.6 Электронные деньги (схема Чаума: слепая подпись RSA + избыточность в номере) */
#include "crypto_util.h"

#include <stdlib.h>

/* Номер банкноты: старшие биты = фиксированный заголовок, младшие = случайный номер.
 * Без заголовка из двух настоящих банкнот перемножением делается третья (5.13). */
#define EMONEY_NUM_BITS		14
#define EMONEY_HEADER		0x2A
#define EMONEY_MAX_SPENT	64

typedef struct
{
	unsigned value;		/* номинал */
	uint64_t c;			/* секретный ключ банка для этого номинала */
	uint64_t d;			/* открытый */
} emoney_denom_t;

typedef struct
{
	uint64_t       n;					/* общий модуль N = P*Q */
	emoney_denom_t denoms[2];
	uint64_t       spent[EMONEY_MAX_SPENT];
	size_t         spent_cnt;
	long           buyer_account;
	long           shop_account;
} emoney_bank_t;

typedef struct
{
	uint64_t n;		/* номер */
	uint64_t s;		/* подпись банка */
	unsigned value;
} emoney_note_t;

static uint64_t emoney_rand_prime(uint64_t lo, uint64_t hi)
{
	uint64_t p;

	do
	{
		p = cu_rand_range(lo, hi);
	}
	while (!cu_is_prime(p));

	return p;
}

static void emoney_bank_init(emoney_bank_t *bank)
{
	static const unsigned values[] = { 100, 500 };
	uint64_t              p, q, phi;

	/* P, Q ~ 2^15 -> N ~ 2^30: произведение двух вычетов < 2^60, uint64_t хватает */
	do
	{
		p = emoney_rand_prime(20000, 32000);
		q = emoney_rand_prime(20000, 32000);
	}
	while (p == q);

	bank->n   = p * q;
	phi       = (p - 1) * (q - 1);

	/* Своя пара (c, d) на каждый номинал: иначе банкноту в 100 можно было бы
	 * предъявить как 500 - подпись одна и та же */
	for (size_t i = 0; i < ARRAY_SIZE(values); i++)
	{
		bank->denoms[i].value = values[i];
		cu_gen_coprime_pair(phi, &bank->denoms[i].c, &bank->denoms[i].d);
	}

	bank->spent_cnt     = 0;
	bank->buyer_account = 1000;
	bank->shop_account  = 0;

	printf("Bank: P=%llu Q=%llu N=%llu\n", (unsigned long long)p,
	       (unsigned long long)q, (unsigned long long)bank->n);
	for (size_t i = 0; i < ARRAY_SIZE(values); i++)
		printf("      %u: c=%llu (secret) d=%llu (public)\n", bank->denoms[i].value,
		       (unsigned long long)bank->denoms[i].c, (unsigned long long)bank->denoms[i].d);
}

static const emoney_denom_t *emoney_find_denom(const emoney_bank_t *bank, unsigned value)
{
	for (size_t i = 0; i < ARRAY_SIZE(bank->denoms); i++)
	{
		if (bank->denoms[i].value == value)
			return &bank->denoms[i];
	}

	return NULL;
}

/* Банк: списывает деньги и слепо подписывает u, не видя номера n */
static int emoney_bank_blind_sign(emoney_bank_t *bank,
                                  unsigned       value,
                                  uint64_t       u,
                                  uint64_t      *s_blind)
{
	const emoney_denom_t *den = emoney_find_denom(bank, value);

	if (NULL == den)
	{
		CU_LOG_ERR("unknown denomination %u", value);
		return -1;
	}

	if (bank->buyer_account < (long)value)
	{
		CU_LOG_ERR("not enough money: %ld < %u", bank->buyer_account, value);
		return -1;
	}

	bank->buyer_account -= value;
	*s_blind = cu_pow_mod(u, den->c, bank->n);
	return 0;
}

/* Покупатель: генерирует номер, ослепляет, получает подпись, снимает ослепление */
static int emoney_withdraw(emoney_bank_t *bank,
                           unsigned       value,
                           emoney_note_t *note)
{
	const emoney_denom_t *den = emoney_find_denom(bank, value);
	uint64_t              r, r_inv, u, s_blind;

	if (NULL == den)
		return -1;

	note->value = value;
	note->n     = ((uint64_t)EMONEY_HEADER << EMONEY_NUM_BITS)
	            | cu_rand_range(1, (1u << EMONEY_NUM_BITS) - 1);

	do
	{
		r = cu_rand_range(2, bank->n - 1);
	}
	while (cu_inv_mod(r, bank->n, &r_inv) != 0);

	u = note->n * cu_pow_mod(r, den->d, bank->n) % bank->n;		/* (5.10) */

	if (emoney_bank_blind_sign(bank, value, u, &s_blind) != 0)
		return -1;

	note->s = s_blind * r_inv % bank->n;						/* (5.12) */

	printf("Buyer: n=%llu r=%llu -> u=%llu sent to bank; s^=%llu -> s=%llu\n",
	       (unsigned long long)note->n, (unsigned long long)r, (unsigned long long)u,
	       (unsigned long long)s_blind, (unsigned long long)note->s);
	return 0;
}

/* Банк при предъявлении магазином: заголовок, подпись, повторное использование */
static int emoney_deposit(emoney_bank_t       *bank,
                          const emoney_note_t *note)
{
	const emoney_denom_t *den = emoney_find_denom(bank, note->value);

	if (NULL == den)
		return -1;

	if ((note->n >> EMONEY_NUM_BITS) != EMONEY_HEADER)
	{
		printf("  bank: REJECT (%llu, %llu) - no header\n",
		       (unsigned long long)note->n, (unsigned long long)note->s);
		return -1;
	}

	if (cu_pow_mod(note->s, den->d, bank->n) != note->n % bank->n)
	{
		printf("  bank: REJECT (%llu, %llu) - bad signature\n",
		       (unsigned long long)note->n, (unsigned long long)note->s);
		return -1;
	}

	for (size_t i = 0; i < bank->spent_cnt; i++)
	{
		if (bank->spent[i] == note->n)
		{
			printf("  bank: REJECT (%llu, %llu) - already spent\n",
			       (unsigned long long)note->n, (unsigned long long)note->s);
			return -1;
		}
	}

	if (bank->spent_cnt >= EMONEY_MAX_SPENT)
	{
		CU_LOG_ERR("spent list is full");
		return -1;
	}

	bank->spent[bank->spent_cnt++] = note->n;
	bank->shop_account += note->value;
	printf("  bank: ACCEPT (%llu, %llu) +%u to shop\n", (unsigned long long)note->n,
	       (unsigned long long)note->s, note->value);
	return 0;
}

int main(void)
{
	emoney_bank_t bank;
	emoney_note_t a, b, forged;

	emoney_bank_init(&bank);

	if (emoney_withdraw(&bank, 100, &a) != 0 || emoney_withdraw(&bank, 500, &b) != 0)
		return 1;

	printf("Shop presents notes:\n");
	emoney_deposit(&bank, &a);
	emoney_deposit(&bank, &b);

	printf("Double spending:\n");
	emoney_deposit(&bank, &a);

	/* Мультипликативная атака: подпись верна, но заголовок разрушен */
	printf("Forged note n3 = n1*n2, s3 = s1*s1' (both 100):\n");
	{
		emoney_note_t c;

		if (emoney_withdraw(&bank, 100, &c) != 0)
			return 1;
		forged.value = 100;
		forged.n     = a.n * c.n % bank.n;
		forged.s     = a.s * c.s % bank.n;
		emoney_deposit(&bank, &forged);
		emoney_deposit(&bank, &c);
	}

	printf("Accounts: buyer=%ld shop=%ld\n", bank.buyer_account, bank.shop_account);
	return 0;
}
