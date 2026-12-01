/* Шифр Вернама (одноразовый блокнот).
 *   ./vernam keygen <key> <bytes>       - общий ключ, передаётся по защищённому каналу
 *   ./vernam alice  <msg> <key> <cipher> - Алиса шифрует
 *   ./vernam bob    <cipher> <key> <out> - Боб расшифровывает
 */
#define _CRT_RAND_S	/* rand_s на Windows */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VERNAM_LOG_ERR(fmt, ...) \
	fprintf(stderr, "<%s> error: " fmt "\n", __FUNCTION__, ##__VA_ARGS__)

/* Читает файл целиком; 0 - успех, -1 - ошибка. Буфер освобождает вызывающий */
static int vernam_read_file(const char     *path,
                            unsigned char **buf,
                            size_t         *len)
{
	FILE *f = fopen(path, "rb");
	long  sz;

	if (NULL == f)
	{
		VERNAM_LOG_ERR("cannot open %s", path);
		return -1;
	}

	if (fseek(f, 0, SEEK_END) != 0 || (sz = ftell(f)) < 0 || fseek(f, 0, SEEK_SET) != 0)
	{
		VERNAM_LOG_ERR("cannot get size of %s", path);
		fclose(f);
		return -1;
	}

	*buf = malloc(sz > 0 ? (size_t)sz : 1);
	if (NULL == *buf)
	{
		VERNAM_LOG_ERR("no memory for %ld bytes", sz);
		fclose(f);
		return -1;
	}

	if (fread(*buf, 1, (size_t)sz, f) != (size_t)sz)
	{
		VERNAM_LOG_ERR("short read from %s", path);
		free(*buf);
		fclose(f);
		return -1;
	}

	*len = (size_t)sz;
	fclose(f);
	return 0;
}

static int vernam_write_file(const char          *path,
                             const unsigned char *buf,
                             size_t               len)
{
	FILE *f = fopen(path, "wb");

	if (NULL == f)
	{
		VERNAM_LOG_ERR("cannot create %s", path);
		return -1;
	}

	if (fwrite(buf, 1, len, f) != len)
	{
		VERNAM_LOG_ERR("short write to %s", path);
		fclose(f);
		return -1;
	}

	fclose(f);
	return 0;
}

/* Стойкость Вернама держится только на равновероятном ключе (теорема 7.2),
 * поэтому rand() не годится - берём системный CSPRNG */
static int vernam_random_bytes(unsigned char *buf, size_t len)
{
#if defined(_WIN32)
	for (size_t i = 0; i < len; i++)
	{
		unsigned int v;

		if (rand_s(&v) != 0)
		{
			VERNAM_LOG_ERR("rand_s failed");
			return -1;
		}
		buf[i] = (unsigned char)v;
	}
	return 0;
#else
	FILE *f = fopen("/dev/urandom", "rb");

	if (NULL == f)
	{
		VERNAM_LOG_ERR("cannot open /dev/urandom");
		return -1;
	}

	if (fread(buf, 1, len, f) != len)
	{
		VERNAM_LOG_ERR("short read from /dev/urandom");
		fclose(f);
		return -1;
	}

	fclose(f);
	return 0;
#endif
}

static int vernam_keygen(const char *key_path, size_t len)
{
	unsigned char *key = malloc(len > 0 ? len : 1);
	int            rc;

	if (NULL == key)
	{
		VERNAM_LOG_ERR("no memory for %zu bytes", len);
		return -1;
	}

	rc = vernam_random_bytes(key, len);
	if (rc == 0)
		rc = vernam_write_file(key_path, key, len);
	if (rc == 0)
		printf("key: %zu random bytes -> %s\n", len, key_path);

	free(key);
	return rc;
}

/* e_i = m_i XOR k_i; расшифровка той же операцией, т.к. XOR сам себе обратен */
static int vernam_xor_files(const char *in_path,
                            const char *key_path,
                            const char *out_path)
{
	unsigned char *in  = NULL;
	unsigned char *key = NULL;
	size_t         in_len, key_len;
	int            rc  = -1;

	if (vernam_read_file(in_path, &in, &in_len) != 0)
		return -1;

	if (vernam_read_file(key_path, &key, &key_len) != 0)
		goto out_in;

	/* Короче ключ - пришлось бы его повторять, а это уже не Вернам и вскрывается */
	if (key_len < in_len)
	{
		VERNAM_LOG_ERR("key is %zu bytes, message is %zu - key must be at least as long",
		               key_len, in_len);
		goto out_key;
	}

	for (size_t i = 0; i < in_len; i++)
		in[i] ^= key[i];

	rc = vernam_write_file(out_path, in, in_len);
	if (rc == 0)
		printf("%s XOR %s -> %s (%zu bytes)\n", in_path, key_path, out_path, in_len);

out_key:
	free(key);
out_in:
	free(in);
	return rc;
}

static void vernam_usage(const char *prog)
{
	printf("usage:\n"
	       "  %s keygen <key> <bytes>\n"
	       "  %s alice  <msg> <key> <cipher>\n"
	       "  %s bob    <cipher> <key> <out>\n", prog, prog, prog);
}

int main(int argc, char **argv)
{
	if (argc == 4 && strcmp(argv[1], "keygen") == 0)
		return vernam_keygen(argv[2], strtoul(argv[3], NULL, 10)) == 0 ? 0 : 1;

	if (argc == 5 && (strcmp(argv[1], "alice") == 0 || strcmp(argv[1], "bob") == 0))
		return vernam_xor_files(argv[2], argv[3], argv[4]) == 0 ? 0 : 1;

	vernam_usage(argv[0]);
	return 1;
}
