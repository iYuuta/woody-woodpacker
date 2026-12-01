#include <woody.h>

void encipher(uint32_t v[2], uint32_t key[4]) {
	uint32_t i;
	uint32_t v0=v[0], v1=v[1], sum=0;
	for (i=0; i < XTEA_ROUNDS; i++) {
		v0 += (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum + key[sum & 3]);
		sum += XTEA_DELTA;
		v1 += (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum + key[(sum>>11) & 3]);
	}
	v[0]=v0; v[1]=v1;
}

void decipher(uint32_t v[2], uint32_t key[4]) {
	uint32_t i;
	uint32_t v0=v[0], v1=v[1], sum=XTEA_DELTA*XTEA_ROUNDS;
	for (i=0; i < XTEA_ROUNDS; i++) {
		v1 -= (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum + key[(sum>>11) & 3]);
		sum -= XTEA_DELTA;
		v0 -= (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum + key[sum & 3]);
	}
	v[0]=v0; v[1]=v1;
}

