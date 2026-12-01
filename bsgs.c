/* 3.3 Шаг младенца, шаг великана. Использование: ./bsgs a p y  (по умолчанию 3.3б) */
#include "crypto_util.h"

#include <math.h>
#include <stdlib.h>

typedef struct
{
	uint64_t val;	/* a^j * y mod p */
	uint64_t j;
} bsgs_entry_t;

static int bsgs_cmp(const void *l, const void *r)
{
	const bsgs_entry_t *a = l;
	const bsgs_entry_t *b = r;

	return (a->val > b->val) - (a->val < b->val);
}

/* 0 - найден x: a^x mod p = y, -1 - решения нет */
static int bsgs_solve(uint64_t  a,
                      uint64_t  p,
                      uint64_t  y,
                      uint64_t *x)
{
	uint64_t      m = (uint64_t)ceil(sqrt((double)p));
	uint64_t      k = m;	/* m*k >= p - условие (3.3) */
	uint64_t      cur;
	uint64_t      am;
	bsgs_entry_t *baby;
	int           rc = -1;

	baby = malloc(m * sizeof(*baby));
	if (NULL == baby)
	{
		CU_LOG_ERR("no memory for %llu entries", (unsigned long long)m);
		return -1;
	}

	/* Ряд (3.4): y, ay, a^2 y, ..., a^(m-1) y */
	cur = y % p;
	for (uint64_t j = 0; j < m; j++)
	{
		baby[j].val = cur;
		baby[j].j   = j;
		cur = cur * a % p;
	}

	/* Сортировка + бинпоиск - именно это даёт O(sqrt(p) log p), а не O(p) */
	qsort(baby, m, sizeof(*baby), bsgs_cmp);

	/* Ряд (3.5): a^m, a^2m, ..., a^km */
	am  = cu_pow_mod(a, m, p);
	cur = am;
	for (uint64_t i = 1; i <= k; i++)
	{
		bsgs_entry_t  key = { .val = cur };
		bsgs_entry_t *hit = bsearch(&key, baby, m, sizeof(*baby), bsgs_cmp);

		if (NULL != hit)
		{
			*x = i * m - hit->j;	/* (3.7) */
			rc = 0;
			break;
		}
		cur = cur * am % p;
	}

	free(baby);
	return rc;
}

int main(int argc, char **argv)
{
	uint64_t a = 2, p = 30323, y = 21740;
	uint64_t x;

	if (argc == 4)
	{
		a = strtoull(argv[1], NULL, 10);
		p = strtoull(argv[2], NULL, 10);
		y = strtoull(argv[3], NULL, 10);
	}

	if (bsgs_solve(a, p, y, &x) != 0)
	{
		printf("%llu^x mod %llu = %llu: no solution\n",
		       (unsigned long long)a, (unsigned long long)p, (unsigned long long)y);
		return 1;
	}

	printf("%llu^x mod %llu = %llu  =>  x = %llu (check: %llu)\n",
	       (unsigned long long)a, (unsigned long long)p, (unsigned long long)y,
	       (unsigned long long)x, (unsigned long long)cu_pow_mod(a, x, p));
	return 0;
}
