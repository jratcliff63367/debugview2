#pragma once

#include <stdint.h>

void *getFile(const char *fileName,uint32_t &len);
void  releaseFile(void *mem);

class NvFilePtr
{
public:
	static NvFilePtr *create(const void *data, uint32_t dlen);
	virtual uint32_t read(uint32_t len, void *dest) = 0;
	virtual void release(void) = 0;
	virtual ~NvFilePtr() {}
};
