#include "NvFile.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void *getFile(const char *fileName, uint32_t &len)
{
	void *ret = nullptr;
	len = 0;

	FILE *fph = fopen(fileName, "rb");
	if (fph)
	{
		fseek(fph, 0L, SEEK_END);
		size_t flen = ftell(fph);
		if (flen > 0)
		{
			fseek(fph, 0L, SEEK_SET);
			len = uint32_t(flen);
			ret = malloc(flen);
			if (fread(ret, 1, flen, fph) != flen)
			{
				printf("*** Warning: failed to read file '%s'\n", fileName);
			}
		}
		fclose(fph);
	}

	return ret;
}
void  releaseFile(void *mem)
{
	free(mem);
}

class NvFilePtrImpl : public NvFilePtr
{
public:
	NvFilePtrImpl(const void *mem, uint32_t len)
	{
		mData = (const uint8_t *)mem;
		mLen = len;
		mReadLoc = 0;
	}

	virtual uint32_t read(uint32_t len, void *dest) override final
	{
		uint32_t ret = 0;

		uint32_t available = mLen - mReadLoc;
		if (len > available)
		{
			len = available;
		}
		if (len)
		{
			memcpy(dest, &mData[mReadLoc], len);
			mReadLoc += len;
			ret = len;
		}

		return ret;
	}

	virtual void release(void) override final
	{
		delete this;
	}

	const uint8_t	*mData;
	uint32_t		mLen;
	uint32_t		mReadLoc;
};

NvFilePtr *NvFilePtr::create(const void *data, uint32_t dlen)
{
	auto ret = new NvFilePtrImpl(data, dlen);
	return static_cast<NvFilePtr *>(ret);
}


