/*
**  test_scan.c - differential test of s_scan_num() and s_scan_addr() of skshow.c (X.04-02, $SCAN_FAO) against the code they
**  replaced, copied verbatim:
**
**	number	errno = 0; strtoll(str, &endp, 0); errno || *endp -> SKSHOW$_IVNUM; then the range check of the qualifier -> SKSHOW$_RANGE
**	address	inet_pton(AF_INET, ...) > 0, else inet_pton(AF_INET6, ...) > 0		(/LIA, /RIA)
**
**  skshow.c is included whole, with main() renamed, so that its static routines are reachable.
**
**  (a) legitimate values (C base 0: decimal, octal "010", hexadecimal "0x10") give the identical outcome and value; (b) hostile ones are refused cleanly, nothing is written on a refusal;
**  (c) random strings from the alphabet of the field.  What the old code took as a number and the new one refuses is counted as
**  "intended" (listed with -v).  Tests are free to use printf.
*/
#define	main	skshow_main
#include	"../skshow.c"
#undef	main

static int	s_fail, s_same, s_both_no, s_intended, s_total, s_verbose;

#define	FAIL(...)	do { printf("FAIL: " __VA_ARGS__); printf("\n"); s_fail++; } while (0)
#define	NOTE(...)	do { s_intended++; if ( s_verbose ) { printf("intended: " __VA_ARGS__); printf("\n"); } } while (0)

static char *s_exact (const char *a_s, size_t a_len)
{
char *l_p = malloc(a_len ? a_len : 1);

	if ( a_len )
		memcpy(l_p, a_s, a_len);
	return	l_p;
}

/* outcome classes of a numeric qualifier: 0 - IVNUM, 1 - RANGE, 2 - taken */
static int s_old_num (const char *a_nul, long long a_lo, long long a_hi, long long *a_val)
{
char		*l_endp;
long long	l_num;

	errno = 0;
	l_num = strtoll(a_nul, &l_endp, 0);

	if ( errno || !l_endp || *l_endp )
		return	0;
	if ( (l_num < a_lo) || (l_num > a_hi) )
		return	1;
	*a_val = l_num;
	return	2;
}

static int s_new_num (const char *a_txt, size_t a_len, long long a_lo, long long a_hi, long long *a_val)
{
long long	l_num = 0x5555;
char		*l_e = s_exact(a_txt, a_len);
size_t		l_pos = 99999;
int		l_sts = s_scan_num(l_e, a_len, &l_num, &l_pos);

	free(l_e);
	if ( !(1 & l_sts) )
		{
		if ( l_num != 0x5555 )		FAIL("num \"%.40s\": written on a refusal", a_txt);
		if ( l_pos > a_len )		FAIL("num \"%.40s\": position beyond the input", a_txt);
		return	0;
		}
	if ( (l_num < a_lo) || (l_num > a_hi) )
		return	1;
	*a_val = l_num;
	return	2;
}

static int s_legit_num (const char *a)
{
const char *p = a;

	if ( !*p )
		return	0;
	if ( (p[0] == '0') && ((p[1] == 'x') || (p[1] == 'X')) )
		{
		if ( !p[2] )	return 0;
		for ( p += 2; *p; p++ )
			if ( !isxdigit((unsigned char) *p) )	return 0;
		}
	else if ( (p[0] == '0') && p[1] )
		{
		for ( p++; *p; p++ )
			if ( (*p < '0') || (*p > '7') )		return 0;
		}
	else	for ( ; *p; p++ )
			if ( (*p < '0') || (*p > '9') )		return 0;
	return	strlen(a) <= 18;
}

static void s_num (const char *a_s, size_t a_len, long long a_lo, long long a_hi)
{
char	l_nul [1100];
long long l_ov = 0, l_nv = 0;
int	l_oc, l_nc;

	memcpy(l_nul, a_s, a_len); l_nul[a_len] = 0;
	if ( strlen(l_nul) != a_len )
		return;
	s_total++;
	l_oc = s_old_num(l_nul, a_lo, a_hi, &l_ov);
	l_nc = s_new_num(a_s, a_len, a_lo, a_hi, &l_nv);

	if ( s_legit_num(l_nul) )		/* a legitimate value: the class and the value are identical (IVNUM only for what overflows 63 bits) */
		{
		if ( (l_oc == l_nc) && ((l_nc != 2) || (l_ov == l_nv)) )	s_same++;
		else								FAIL("num legitimate \"%.40s\": old class %d (%lld), new class %d (%lld)", l_nul, l_oc, l_ov, l_nc, l_nv);
		return;
		}
	if ( (l_oc == 2) && (l_nc == 2) )
		{
		if ( l_ov == l_nv )	s_same++;
		else			FAIL("num \"%.40s\": old %lld new %lld", l_nul, l_ov, l_nv);
		}
	else if ( l_nc == 2 )		FAIL("num \"%.40s\": old class %d, new takes %lld", l_nul, l_oc, l_nv);
	else if ( l_oc == 2 )		NOTE("num old took \"%.40s\" as %lld, new refuses it (class %d)", l_nul, l_ov, l_nc);
	else				s_both_no++;	/* IVNUM or RANGE on both sides, the message may differ */
}

static void s_addr (const char *a_s, size_t a_len)
{
char	l_nul [1100];
uint8_t	l_oa [16], l_na [16], l_blank [16];
int	l_of = 0, l_nf = -1, l_ook, l_nok;
char	*l_e;

	memcpy(l_nul, a_s, a_len); l_nul[a_len] = 0;
	if ( strlen(l_nul) != a_len )
		return;
	l_e = s_exact(a_s, a_len);
	memset(l_blank, 0x77, 16); memcpy(l_na, l_blank, 16);
	s_total++;

	if ( 0 < inet_pton(AF_INET, l_nul, l_oa) )		{ l_ook = 1; l_of = AF_INET; }
	else if ( 0 < inet_pton(AF_INET6, l_nul, l_oa) )	{ l_ook = 1; l_of = AF_INET6; }
	else							l_ook = 0;
	l_nok = 1 & s_scan_addr(l_e, a_len, l_na, &l_nf);

	if ( !l_nok && (l_nf != -1 || memcmp(l_na, l_blank, 16)) )	FAIL("addr \"%.40s\": written on a refusal", l_nul);
	if ( l_ook && l_nok && l_of == l_nf && !memcmp(l_oa, l_na, l_of == AF_INET ? 4 : 16) )	s_same++;
	else if ( !l_ook && !l_nok )								s_both_no++;
	else if ( l_ook )	FAIL("addr \"%.40s\": a literal for inet_pton(), not for the new code", l_nul);
	else			FAIL("addr \"%.40s\": not a literal for inet_pton(), taken by the new code", l_nul);
	free(l_e);
}

static unsigned s_seed = 777;
static unsigned s_rnd (void)	{ s_seed = s_seed * 1103515245u + 12345u; return (s_seed >> 16) & 0x7fff; }

int main (int a_argc, char **a_argv)
{
char	l_b [1200];
int	l_n;
static const struct { long long lo, hi; } l_r [] = { {0, 0x7FFFFFFF}, {0, 86400}, {1, 65535} };

	(void) a_argv;
	s_verbose = a_argc > 1;

	for ( int r = 0; r < 3; r++ )
		{
		static const char *l_all[] = { "0", "1", "5", "9", "10", "80", "443", "1000", "86400", "86401", "65535", "65536", "2147483647", "2147483648", "4294967295", "4294967296",
			"9223372036854775807", "9223372036854775808", "-9223372036854775808", "-9223372036854775809", "18446744073709551615", "18446744073709551616", "99999999999999999999999",
			"-1", "-0", "+0", "+5", "-5", "--5", "5-", "00", "000", "0x0", "0x00", "017", "0377", "0xA", "030071", "0X1F", "0x1", "0xa", "0xA", "0xff", "0x50", "0x1bb", "0xFFFF", "0x10000", "0x7fffffff", "0x80000000", "0xffffffff",
			"0x7fffffffffffffff", "0x8000000000000000", "0xffffffffffffffff", "0x10000000000000000", "0X1f", "-0x5", "+0x5", "0x", "0X", "0xg", "0x 5", "0x-5", "0x+5",
			"010", "08", "09", "0778", "007", "0777", "0000000005", "", " ", " 5", "5 ", "5x", "x5", "abc", "5.0", "5e1", "1,2", "(5)", "\t5", "5\n", "0b1", "1_0", "\xd9\xa3", NULL };
		for ( int i = 0; l_all[i]; i++ ) s_num(l_all[i], strlen(l_all[i]), l_r[r].lo, l_r[r].hi);
		s_num("5\0" "7", 3, l_r[r].lo, l_r[r].hi);
		for ( int v = 0; v <= 90000; v += (v > 1000 ? 7 : 1) ) { l_n = snprintf(l_b, sizeof(l_b), "%d", v); s_num(l_b, l_n, l_r[r].lo, l_r[r].hi);
									 l_n = snprintf(l_b, sizeof(l_b), "0x%x", v); s_num(l_b, l_n, l_r[r].lo, l_r[r].hi);
									 l_n = snprintf(l_b, sizeof(l_b), "-%d", v); s_num(l_b, l_n, l_r[r].lo, l_r[r].hi);
									 l_n = snprintf(l_b, sizeof(l_b), "0%o", v); s_num(l_b, l_n, l_r[r].lo, l_r[r].hi);
									 l_n = snprintf(l_b, sizeof(l_b), "0X%X", v); s_num(l_b, l_n, l_r[r].lo, l_r[r].hi); }
		memset(l_b, '1', 500); s_num(l_b, 500, l_r[r].lo, l_r[r].hi);
		memset(l_b, '0', 500); s_num(l_b, 500, l_r[r].lo, l_r[r].hi);
		l_b[0] = '0'; l_b[1] = 'x'; s_num(l_b, 500, l_r[r].lo, l_r[r].hi);
		}

	{
	static const char *l_all[] = { "0.0.0.0", "1.2.3.4", "10.0.0.1", "127.0.0.1", "192.168.1.1", "255.255.255.255", "224.0.0.251", "::", "::1", "2606:4700:4700::1111", "2001:db8::1",
		"fe80::1", "FE80::1", "2001:0db8:0000:0000:0000:0000:0000:0001", "::ffff:1.2.3.4", "::1.2.3.4", "64:ff9b::192.0.2.33", "1:2:3:4:5:6:7:8", "1:2:3:4:5:6:1.2.3.4", "1::", "::8",
		"ffff:ffff:ffff:ffff:ffff:ffff:ffff:ffff", "1.2.3", "1.2.3.4.5", "256.1.1.1", "01.2.3.4", "1.2.3.4 ", " 1.2.3.4", "1.2.3.4\n", "-1.1.1.1", "0x1.1.1.1", "1..1.1", "", ".", ":", ":::",
		"1::2::3", "12345::1", "1:2:3:4:5:6:7", "1:2:3:4:5:6:7:8:9", "::g", "fe80::1%eth0", "[::1]", "1.2.3.4:80", "localhost", "example.org", "2130706433", "::1.2.3", "::ffff:01.2.3.4", NULL };
	for ( int i = 0; l_all[i]; i++ ) s_addr(l_all[i], strlen(l_all[i]));
	s_addr("1.2.3.4", 5);
	s_addr("::1", 2);
	memset(l_b, 'a', 500); s_addr(l_b, 500);
	memset(l_b, ':', 500); s_addr(l_b, 500);
	}

	{
	static const char l_an[] = "0123456789abcdefxX +-.\t_";
	static const char l_ah[] = "0123456789abcdefABCDEF::::..%[]xg-";
	for ( int it = 0; it < 400000; it++ )
		{
		int l = 1 + s_rnd() % 12;
		for ( int i = 0; i < l; i++ ) l_b[i] = l_an[s_rnd() % (sizeof(l_an) - 1)];
		s_num(l_b, l, l_r[it % 3].lo, l_r[it % 3].hi);
		l = 1 + s_rnd() % 24;
		for ( int i = 0; i < l; i++ ) l_b[i] = l_ah[s_rnd() % (sizeof(l_ah) - 1)];
		s_addr(l_b, l);
		}
	}

	printf("test_scan: %d cases, %d identical, %d refused by both, %d intended differences, %d FAILURES\n", s_total, s_same, s_both_no, s_intended, s_fail);
	return	s_fail ? 1 : 0;
}
