// Implements a variety of general purpose string utility functions
#include "StringHelper.h"
#include "Platform.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <float.h>
#include <math.h>

#ifdef _MSC_VER
#pragma warning(disable:4996)
#endif

namespace STRING_HELPER
{


	static bool isDigit(char c)
	{
		return (c >= '0' && c <= '9') || c == '-' || c == '+' || c == '.';
	}

	static const char *skipDigits(const char *str)
	{
		while (*str)
		{
			if (isDigit(*str))
			{
				str++;
			}
			else
			{
				break;
			}
		}
		if (*str == 0)
		{
			str = nullptr;
		}
		return str;
	}

	static const char *skipNonDigits(const char *str)
	{
		if (str == nullptr)
		{
			return str;
		}
		while (*str == '&')
		{
			while (*str && *str != ';') str++;
			if (*str == ';') str++;
		}
		while (*str)
		{
			if (isDigit(*str))
			{
				break;
			}
			else
			{
				str++;
			}
		}
		if (*str == 0)
		{
			str = nullptr;
		}
		return str;
	}


int32_t stringFormatV(char* dst, size_t dstSize, const char* src, va_list arg)
{
	return ::vsnprintf(dst, dstSize, src, arg);
}

int32_t stringFormat(char* dst, size_t dstSize, const char* format, ...)
{
	va_list arg;
	va_start(arg, format);
	int32_t r = stringFormatV(dst, dstSize, format, arg);
	va_end(arg);
	return r;
}

static inline bool isWhitespace(char c)
{
	if (c == ' ' || c == 9 || c == 13 || c == 10 || c == ',' || c == '&' ) return true;
	return false;
}


const char * skipWhitespace(const char *str)
{
	while (*str && isWhitespace(*str)) str++;
	return str;
}


#define MAXNUM 32

static inline char toLower(char c)
{
	if (c >= 'A' && c <= 'Z') c += 32;
	return c;
}

uint32_t getHex(uint8_t c)
{
	uint32_t v = 0;
	c = toLower(c);
	if (c >= '0' && c <= '9')
		v = c - '0';
	else
	{
		if (c >= 'a' && c <= 'f')
		{
			v = 10 + c - 'a';
		}
	}
	return v;
}

uint8_t getHEX1(const char *foo, const char **endptr)
{
	uint32_t ret = 0;

	ret = (getHex(foo[0]) << 4) | getHex(foo[1]);

	if (endptr)
	{
		*endptr = foo + 2;
	}

	return (uint8_t)ret;
}


uint16_t getHEX2(const char *foo, const char **endptr)
{
	uint32_t ret = 0;

	ret = (getHex(foo[0]) << 12) | (getHex(foo[1]) << 8) | (getHex(foo[2]) << 4) | getHex(foo[3]);

	if (endptr)
	{
		*endptr = foo + 4;
	}

	return (uint16_t)ret;
}

uint32_t getHEX4(const char *foo, const char **endptr)
{
	uint32_t ret = 0;

	for (uint32_t i = 0; i < 8; i++)
	{
		ret = (ret << 4) | getHex(foo[i]);
	}

	if (endptr)
	{
		*endptr = foo + 8;
	}

	return ret;
}

uint32_t getHEX(const char *foo, const char **endptr)
{
	uint32_t ret = 0;

	while (*foo)
	{
		uint8_t c = toLower(*foo);
		uint32_t v = 0;
		if (c >= '0' && c <= '9')
			v = c - '0';
		else
		{
			if (c >= 'a' && c <= 'f')
			{
				v = 10 + c - 'a';
			}
			else
				break;
		}
		ret = (ret << 4) | v;
		foo++;
	}

	if (endptr) *endptr = foo;

	return ret;
}

uint32_t getUintValue(const char *str, const char **next)
{
	uint32_t ret = 0;

	if (str == nullptr || *str == 0)
	{
		return 0;
	}

	if (next) *next = nullptr;

	str = skipWhitespace(str);
	// skip hex crap..
	if (*str == '&')
	{
		while (*str && *str != ';') str++;
		if (*str == ';')
		{
			str++;
		}
		str = skipWhitespace(str);
	}

	char dest[MAXNUM];
	char *dst = dest;

	for (uint32_t i = 0; i < (MAXNUM - 1); i++)
	{
		char c = *str;
		if (c == 0 || isWhitespace(c))
		{
			if (next) *next = str;
			break;
		}
		*dst++ = toLower(c);
		str++;
	}

	*dst = 0;

	ret = (uint32_t)atoi(dest);

	return ret;
}

float	getFloatValue(const char *str, const char **next)
{
	float ret = 0;

	if (str == nullptr || *str == 0)
	{
		return 0;
	}

	if (next) *next = nullptr;

	str = skipWhitespace(str);
	// skip hex crap..
	if (*str == '&')
	{
		while (*str && *str != ';') str++;
		if (*str == ';')
		{
			str++;
		}
		str = skipWhitespace(str);
	}

	char dest[MAXNUM];
	char *dst = dest;
	const char *hex = 0;

	for (uint32_t i = 0; i < (MAXNUM - 1); i++)
	{
		char c = *str;
		if (c == 0 || isWhitespace(c))
		{
			if (next) *next = str;
			break;
		}
		else if (c == '$')
		{
			hex = str + 1;
		}
		*dst++ = toLower(c);
		str++;
	}

	*dst = 0;

	if (hex)
	{
		uint32_t iv = getHEX(hex, 0);
		float *v = (float *)&iv;
		ret = *v;
	}
	else if (dest[0] == 'f')
	{
		if (strcmp(dest, "fltmax") == 0 || strcmp(dest, "fmax") == 0)
		{
			ret = FLT_MAX;
		}
		else if (strcmp(dest, "fltmin") == 0 || strcmp(dest, "fmin") == 0)
		{
			ret = FLT_MIN;
		}
	}
	else if (dest[0] == 't') // t or 'true' is treated as the value '1'.
	{
		ret = 1;
	}
	else
	{
		ret = (float)atof(dest);
	}
	return ret;
}

bool	getVec3(const char *str, const char **next, float &x, float &y, float &z)
{
	bool ret = false;


	x = 0;
	y = 0;
	z = 0;
	str = skipNonDigits(str);
	if (str && isDigit(*str))
	{
		const char *mynext = nullptr;
		x = getFloatValue(str, &mynext);
		if (*mynext)
		{
			y = getFloatValue(mynext, &mynext);
			if (mynext)
			{
				z = getFloatValue(mynext, &mynext);
				ret = true; // only valid if we find all 3 digits
			}
		}
		if (next)
		{
			*next = mynext;
		}
	}
	return ret;
}

bool	getUint3(const char *str, const char **next,uint32_t &i1,uint32_t &i2,uint32_t &i3)
{
	bool ret = false;


	i1 = 0;
	i2 = 0;
	i3 = 0;
	str = skipNonDigits(str);
	if (str && isDigit(*str))
	{
		const char *mynext = nullptr;
		i1 = getUintValue(str, &mynext);
		if (*mynext)
		{
			i2 = getUintValue(mynext, &mynext);
			if (mynext)
			{
				i3 = getUintValue(mynext, &mynext);
				ret = true; // only valid if we find all 3 digits
			}
		}
		if (next)
		{
			*next = mynext;
		}
	}
	return ret;
}

bool	getUint1(const char *str, const char **next, uint32_t &i1)
{
	bool ret = false;


	i1 = 0;
	str = skipNonDigits(str);
	if (str && isDigit(*str))
	{
		ret = true;
		const char *mynext = nullptr;
		i1 = getUintValue(str, &mynext);
		if (next)
		{
			*next = mynext;
		}
	}
	return ret;
}


bool	getVec4(const char *str, const char **next, float &x, float &y, float &z,float &w)
{
	bool ret = false;

	x = 0;
	y = 0;
	z = 0;
	w = 0;
	str = skipNonDigits(str);
	if (str && isDigit(*str))
	{
		const char *mynext = nullptr;
		x = getFloatValue(str, &mynext);
		if (mynext && *mynext)
		{
			y = getFloatValue(mynext, &mynext);
			if (mynext)
			{
				z = getFloatValue(mynext, &mynext);
				if (mynext)
				{
					w = getFloatValue(mynext, &mynext);
					ret = true;
				}
			}
		}
		if (next)
		{
			*next = mynext;
		}
	}
	return ret;
}

uint32_t	getUint32Value(const char *str, const char **next)
{
	uint32_t ret = 0;
	*next = nullptr;

	str = skipNonDigits(str);
	if (str)
	{
		ret = atoi(str);
		str = skipDigits(str);
		if (str)
		{
			str = skipNonDigits(str);
		}
	}
	*next = str;

	return ret;
}

// Assumes false unless a positive integer encountered or a 't' or 'y' meaning 'true' or 'false is the first character
bool getBool(const char *v)
{
	bool ret = false;
	if (v && *v)
	{
		if (isDigit(*v))
		{
			int32_t iv = atoi(v);
			ret = iv == 0 ? false : true; // any non-zero integer value is treated as 'true'
		}
		else
		{
			// upper or lower case 't' means 'true' upper or lower case 'y' means 'yes'
			switch (*v)
			{
			case 't':
			case 'T':
			case 'y':
			case 'Y':
				ret = true;
				break;
			}
		}
	}
	return ret;
}

void		normalizeBackSlashes(char *fname)
{
	while (*fname)
	{
		if (*fname == '/')
		{
			*fname = '\\';
		}
		fname++;
	}
}

void		normalizeForwardSlashes(char *fname)
{
	while (*fname)
	{
		if (*fname == '\\')
		{
			*fname = '/';
		}
		fname++;
	}
}

// Normalize forward slashes for Linux and back slashes for Windows
void		normalizePatformPathSlashes(char *fname)
{
#ifdef PLATFORM_WINDOWS
	normalizeBackSlashes(fname);
#endif
#ifdef PLATFORM_LINUX
	normalizeForwardSlashes(fname);
#endif
}


static inline char upcase(char c)
{
	if (c >= 'a' && c <= 'z')
	{
		c -= 32;
	}
	return c;
}

const char *stristr(const char *sourceString, const char *subString)
{
	const char *ret = nullptr;

	char firstChar = upcase(*subString);
	while (*sourceString)
	{
		if (upcase(*sourceString) == firstChar)
		{
			const char *scan1 = subString+1;
			const char *scan2 = sourceString+1;
			while (*scan1 && *scan2 )
			{
				if (upcase(*scan1) != upcase(*scan2))
				{
					break;
				}
				scan1++;
				scan2++;
			}
			if (*scan1 == 0)
			{
				ret = sourceString;
				break;
			}
		}
		sourceString++;
	}

	return ret;
}

char *lastSlash(char *scan)
{
	char *ret = nullptr;

	while (*scan)
	{
		if (*scan == '/' || *scan == '\\')
		{
			ret = scan;
		}
		scan++;
	}

	return ret;
}

void lowerCase(char *str)
{
	while (*str)
	{
		if (*str >= 'A' && *str <= 'Z')
		{
			*str += 32;
		}
		str++;
	}
}

// Converts a floating point number into an ASCII string.  Strips out trailing zeros
// handles 'fltmax' and 'fltmin'.
const char *getFloatString(float v)
{
	#define MAX_FLOAT_BUFFER 16	// Reserve room for up to 16 float values as strings
	#define MAX_FLOAT_STRING 32	// maximum length of any particular float as an ASCII string
	static char buffer[MAX_FLOAT_BUFFER*MAX_FLOAT_STRING];
	static uint32_t bufferIndex = 0;

	char *dest = &buffer[bufferIndex*MAX_FLOAT_STRING];
	if (!isfinite(v))
	{
		stringFormat(dest, MAX_FLOAT_STRING, "%0.9f", v);
	}
	else if (v == FLT_MAX)
	{
		strcpy(dest, "fltmax");
	}
	else if (v == FLT_MIN)
	{
		strcpy(dest, "fltmin");
	}
	else if (v == 0.0f || v == -0.0f)
	{
		strcpy(dest, "0");
	}
	else if (v == 1.0f)
	{
		strcpy(dest, "1");
	}
	else if (v == -1.0f)
	{
		strcpy(dest, "-1");
	}
	else
	{
		stringFormat(dest, MAX_FLOAT_STRING, "%0.9f", v);
		const char *dot = strstr(dest, ".");
		if (dot)
		{
			uint32_t len = (uint32_t)strlen(dest);
			char *foo = &dest[len - 1];
			while (*foo == '0') foo--;
			if (*foo == '.')
				*foo = 0;
			else
				foo[1] = 0;
		}

	}
	bufferIndex++;
	if (bufferIndex >= MAX_FLOAT_BUFFER)
	{
		bufferIndex = 0;
	}
	return dest;
}

const char *getFloatStringTrunc(float v)
{
#define MAX_FLOAT_BUFFER 16	// Reserve room for up to 16 float values as strings
#define MAX_FLOAT_STRING 32	// maximum length of any particular float as an ASCII string
	static char buffer[MAX_FLOAT_BUFFER*MAX_FLOAT_STRING];
	static uint32_t bufferIndex = 0;

	char *dest = &buffer[bufferIndex*MAX_FLOAT_STRING];
	if (!isfinite(v))
	{
		stringFormat(dest, MAX_FLOAT_STRING, "%0.3f", v);
	}
	else if (v == FLT_MAX)
	{
		strcpy(dest, "fltmax");
	}
	else if (v == FLT_MIN)
	{
		strcpy(dest, "fltmin");
	}
	else if (v == 0.0f || v == -0.0f)
	{
		strcpy(dest, "0");
	}
	else if (v == 1.0f)
	{
		strcpy(dest, "1");
	}
	else if (v == -1.0f)
	{
		strcpy(dest, "-1");
	}
	else
	{
		v = v * 1000;
		if (v >= 0)
		{
			v += 0.5f;
		}
		else
		{
			v -= 0.5f;
		}
		int64_t iv = int64_t(v);
		v = float(iv) / 1000;
		stringFormat(dest, MAX_FLOAT_STRING, "%0.3f", v);
		const char *dot = strstr(dest, ".");
		if (dot)
		{
			uint32_t len = (uint32_t)strlen(dest);
			char *foo = &dest[len - 1];
			while (*foo == '0') foo--;
			if (*foo == '.')
				*foo = 0;
			else
				foo[1] = 0;
		}

	}
	bufferIndex++;
	if (bufferIndex >= MAX_FLOAT_BUFFER)
	{
		bufferIndex = 0;
	}
	return dest;
}

char *lastDot(char *scan)
{
	char *ret = nullptr;

	while (*scan)
	{
		if (*scan == '.')
		{
			ret = scan;
		}
		scan++;
	}
	return ret;
}

// Scan forward until the next slash character found, return null if no slash character encountered before EOS
const char *nextSlash(const char *scan)
{
	const char *ret = nullptr;

	while (*scan)
	{
		if (*scan == '/' || *scan == '\\' )
		{
			ret = scan;
			break;
		}
		scan++;
	}
	return ret;
}

int32_t striCompare(const char* str, const char* str1)
{
#ifdef PLATFORM_WINDOWS
	return (::_stricmp(str, str1));
#else
	return (::strcasecmp(str, str1));
#endif
}

bool strisame(const char *str1, const char *str2)
{
	return striCompare(str1, str2) == 0;
}

bool isTrue(const char *s, bool &isTrueFalse)
{
	bool ret = false;
	isTrueFalse = false;
	if (s)
	{
		if (strisame(s, "1") ||
			strisame(s, "t") ||
			strisame(s, "true") ||
			strisame(s, "y") ||
			strisame(s, "yes") ||
			strisame(s, "on"))
		{
			ret = true;
			isTrueFalse = true;
		}
		else if (strisame(s, "0") ||
			strisame(s, "f") ||
			strisame(s, "false") ||
			strisame(s, "n") ||
			strisame(s, "no") ||
			strisame(s, "off"))
		{
			isTrueFalse = true;
		}
	}
	return ret;
}


} // End of STRING_HELPER namespace

