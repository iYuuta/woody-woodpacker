#include <woody.h>

uint16_t rd16(uint8_t *p, bool en) {
	return en ? (uint16_t)(p[0] << 8 | p[1]) 
		  : (uint16_t)(p[1] << 8 | p[0]);
}

uint32_t rd32(uint8_t *p, bool en) {
	return en ? (((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16)
		   | ((uint32_t)p[2] << 8)  | (uint32_t)p[3])
		  : (((uint32_t)p[3] << 24) | ((uint32_t)p[2] << 16)
		   | ((uint32_t)p[1] << 8)  | (uint32_t)p[0]);
}

uint64_t rd64(uint8_t *p, bool en) {
	return en ? ((uint64_t)rd32(p, en) << 32) | rd32(p + 4, en)
		  : ((uint64_t)rd32(p + 4, en) << 32) | rd32(p, en);
}

