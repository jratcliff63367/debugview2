// This code contains NVIDIA Confidential Information and is disclosed to you
// under a form of NVIDIA software license agreement provided separately to you.
//
// Notice
// NVIDIA Corporation and its licensors retain all intellectual property and
// proprietary rights in and to this software and related documentation and
// any modifications thereto. Any use, reproduction, disclosure, or
// distribution of this software and related documentation without an express
// license agreement from NVIDIA Corporation is strictly prohibited.
//
// ALL NVIDIA DESIGN SPECIFICATIONS, CODE ARE PROVIDED "AS IS.". NVIDIA MAKES
// NO WARRANTIES, EXPRESSED, IMPLIED, STATUTORY, OR OTHERWISE WITH RESPECT TO
// THE MATERIALS, AND EXPRESSLY DISCLAIMS ALL IMPLIED WARRANTIES OF NONINFRINGEMENT,
// MERCHANTABILITY, AND FITNESS FOR A PARTICULAR PURPOSE.
//
// Information and code furnished is believed to be accurate and reliable.
// However, NVIDIA Corporation assumes no responsibility for the consequences of use of such
// information or for any infringement of patents or other rights of third parties that may
// result from its use. No license is granted by implication or otherwise under any patent
// or patent rights of NVIDIA Corporation. Details are subject to change without notice.
// This code supersedes and replaces all information previously supplied.
// NVIDIA Corporation products are not authorized for use as critical
// components in life support devices or systems without express written approval of
// NVIDIA Corporation.
//
// Copyright (c) 2008-2013 NVIDIA Corporation. All rights reserved.

#include "KeyValueIni.h"
#include "StringHelper.h"
#include "InParser.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <vector>

using namespace keyvalueini;

namespace KEY_VALUE_INI
{
#ifdef PLATFORM_WINDOWS
#pragma warning(disable:4996) // Disabling stupid .NET deprecated warning.
#endif

#define DEFAULT_BUFFER_SIZE 1000000
#define DEFAULT_GROW_SIZE   2000000


		class KV_FILE_INTERFACE 
		{
		public:
			KV_FILE_INTERFACE(const char *fname, const char *spec, void *mem, size_t len)
			{
				mMyAlloc = false;
				mRead = true; // default is read access.
				mFph = 0;
				mData = (char *)mem;
				mLen = len;
				mLoc = 0;

				if (spec && STRING_HELPER::striCompare(spec, "wmem") == 0)
				{
					mRead = false;
					if (mem == 0 || len == 0)
					{
						mData = (char *)malloc(DEFAULT_BUFFER_SIZE);
						mLen = DEFAULT_BUFFER_SIZE;
						mMyAlloc = true;
					}
				}

				if (mData == 0)
				{
					mFph = fopen(fname, spec);
				}

				strncpy(mName, fname, 512);
			}

			~KV_FILE_INTERFACE(void)
			{
				if (mMyAlloc)
				{
					free(mData);
				}
				if (mFph)
				{
					fclose(mFph);
				}
			}

			size_t read(char *data, size_t size)
			{
				size_t ret = 0;
				if ((mLoc + size) <= mLen)
				{
					memcpy(data, &mData[mLoc], size);
					mLoc += size;
					ret = 1;
				}
				return ret;
			}

			size_t write(const char *data, size_t size)
			{
				size_t ret = 0;

				if ((mLoc + size) >= mLen && mMyAlloc) // grow it
				{
					size_t newLen = mLen + DEFAULT_GROW_SIZE;
					if (size > newLen) newLen = size + DEFAULT_GROW_SIZE;

					char *tdata = (char *)malloc(newLen);
					memcpy(tdata, mData, mLoc);
					free(mData);
					mData = tdata;
					mLen = newLen;
				}

				if ((mLoc + size) <= mLen)
				{
					memcpy(&mData[mLoc], data, size);
					mLoc += size;
					ret = 1;
				}
				return ret;
			}

			size_t read(void *buffer, size_t size, size_t count)
			{
				size_t ret = 0;
				if (mFph)
				{
					ret = fread(buffer, size, count, mFph);
				}
				else
				{
					char *data = (char *)buffer;
					for (size_t i = 0; i < count; i++)
					{
						if ((mLoc + size) <= mLen)
						{
							read(data, size);
							data += size;
							ret++;
						}
						else
						{
							break;
						}
					}
				}
				return ret;
			}

			size_t write(const void *buffer, size_t size, size_t count)
			{
				size_t ret = 0;

				if (mFph)
				{
					ret = fwrite(buffer, size, count, mFph);
				}
				else
				{
					const char *data = (const char *)buffer;

					for (size_t i = 0; i < count; i++)
					{
						if (write(data, size))
						{
							data += size;
							ret++;
						}
						else
						{
							break;
						}
					}
				}
				return ret;
			}

			size_t writeString(const char *str)
			{
				size_t ret = 0;
				if (str)
				{
					size_t len = strlen(str);
					ret = write(str, len, 1);
				}
				return ret;
			}


			size_t  flush(void)
			{
				size_t ret = 0;
				if (mFph)
				{
					ret = fflush(mFph);
				}
				return ret;
			}


			size_t seek(size_t loc, size_t mode)
			{
				size_t ret = 0;
				if (mFph)
				{
					ret = fseek(mFph, (long)loc, int(mode));
				}
				else
				{
					if (mode == SEEK_SET)
					{
						if (loc <= mLen)
						{
							mLoc = loc;
							ret = 1;
						}
					}
					else if (mode == SEEK_END)
					{
						mLoc = mLen;
					}
					else
					{
						assert(0);
					}
				}
				return ret;
			}

			size_t tell(void)
			{
				size_t ret = 0;
				if (mFph)
				{
					ret = ftell(mFph);
				}
				else
				{
					ret = mLoc;
				}
				return ret;
			}

			size_t myputc(char c)
			{
				size_t ret = 0;
				if (mFph)
				{
					ret = fputc(c, mFph);
				}
				else
				{
					ret = write(&c, 1);
				}
				return ret;
			}

			size_t eof(void)
			{
				size_t ret = 0;
				if (mFph)
				{
					ret = feof(mFph);
				}
				else
				{
					if (mLoc >= mLen)
						ret = 1;
				}
				return ret;
			}

			size_t  error(void)
			{
				size_t ret = 0;
				if (mFph)
				{
					ret = ferror(mFph);
				}
				return ret;
			}


			FILE  *mFph;
			char  *mData;
			size_t    mLen;
			size_t    mLoc;
			bool   mRead;
			char   mName[512];
			bool   mMyAlloc;

		};


		KV_FILE_INTERFACE * kvfi_fopen(const char *fname, const char *spec, void *mem = 0, size_t len = 0)
		{
			KV_FILE_INTERFACE *ret = 0;

			ret = new KV_FILE_INTERFACE(fname, spec, mem, len);

			if (mem == 0 && ret->mData == 0)
			{
				if (ret->mFph == 0)
				{
					delete ret;
					ret = 0;
				}
			}

			return ret;
		}

		void       kvfi_fclose(KV_FILE_INTERFACE *file)
		{
			delete file;
		}

		size_t        kvfi_fread(void *buffer, size_t size, size_t count, KV_FILE_INTERFACE *fph)
		{
			size_t ret = 0;
			if (fph)
			{
				ret = fph->read(buffer, size, count);
			}
			return ret;
		}

		size_t        kvfi_fwrite(const void *buffer, size_t size, size_t count, KV_FILE_INTERFACE *fph)
		{
			size_t ret = 0;
			if (fph)
			{
				ret = fph->write(buffer, size, count);
			}
			return ret;
		}

		size_t        kvfi_fprintf(KV_FILE_INTERFACE *fph, const char *fmt, ...)
		{
			size_t ret = 0;

			char buffer[16384];
			va_list arg;
			va_start(arg, fmt);
			buffer[4095] = 0;
			STRING_HELPER::stringFormatV(buffer, 2047, fmt, arg);
			va_end(arg);

			if (fph)
			{
				ret = fph->writeString(buffer);
			}

			return ret;
		}


		size_t        kvfi_fflush(KV_FILE_INTERFACE *fph)
		{
			size_t ret = 0;
			if (fph)
			{
				ret = fph->flush();
			}
			return ret;
		}


		size_t        kvfi_fseek(KV_FILE_INTERFACE *fph, size_t loc, size_t mode)
		{
			size_t ret = 0;
			if (fph)
			{
				ret = fph->seek(loc, mode);
			}
			return ret;
		}

		size_t        kvfi_ftell(KV_FILE_INTERFACE *fph)
		{
			size_t ret = 0;
			if (fph)
			{
				ret = fph->tell();
			}
			return ret;
		}

		size_t        kvfi_fputc(char c, KV_FILE_INTERFACE *fph)
		{
			size_t ret = 0;
			if (fph)
			{
				ret = fph->myputc(c);
			}
			return ret;
		}

		size_t        kvfi_fputs(const char *str, KV_FILE_INTERFACE *fph)
		{
			size_t ret = 0;
			if (fph)
			{
				ret = fph->writeString(str);
			}
			return ret;
		}

		size_t        kvfi_feof(KV_FILE_INTERFACE *fph)
		{
			size_t ret = 0;
			if (fph)
			{
				ret = fph->eof();
			}
			return ret;
		}

		size_t        kvfi_ferror(KV_FILE_INTERFACE *fph)
		{
			size_t ret = 0;
			if (fph)
			{
				ret = fph->error();
			}
			return ret;
		}

		void *     kvfi_getMemBuffer(KV_FILE_INTERFACE *fph, size_t &outputLength)
		{
			outputLength = 0;
			void * ret = 0;
			if (fph)
			{
				ret = fph->mData;
				outputLength = fph->mLoc;
			}
			return ret;
		}



		class KeyValue
		{
		public:
			KeyValue(const char *key, const char *value, uint32_t lineno)
			{
				mKey = key;
				mValue = value;
				mLineNo = lineno;
			}

			const char * getKey(void) const { return mKey; };

			const char * getValue(void) const 
			{ 
				return mValue; 
			};

			uint32_t getLineNo(void) const { return mLineNo; };

			void save(KV_FILE_INTERFACE *fph) const
			{
				kvfi_fprintf(fph, "%-30s = %s\n", mKey, mValue);
			}

			void setValue(const char *value)
			{
				mValue = value;
			}

		private:
			uint32_t mLineNo;
			const char *mKey;
			const char *mValue;
		};

		typedef std::vector< KeyValue > KeyValueVector;

		class KeyValueDefine
		{
		public:
			// Applies any pre-processor define modifications to this value before we return it to the caller
			// 'missingDefine' set to true if the source had a pre-processor define spec but it was not found.
			virtual const char *getDefineValueChange(const char *value,bool &missingDefine) = 0;
		};

		class KeyValueSectionImpl : public KeyValueSection
		{
		public:
			KeyValueSectionImpl(const char *section,
								uint32_t lineno,
								KeyValueOverride *callback,
								KeyValueDefine *defineCallback) :
								mCallback(callback)
								, mKeyValueDefine(defineCallback)
			{
				mSection = section;
				mLineNo = lineno;
			}

			virtual uint32_t getKeyCount(void) const override
			{
				return uint32_t(mKeys.size());
			};

			virtual const char * getSectionName(void) const override
			{
				return mSection;
			};

			virtual uint32_t getLineNo(void) const override
			{
				return mLineNo;
			};

			virtual const char * locateValue(const char *key, uint32_t &lineno) const override
			{
				const char *ret = 0;

				if (mCallback)
				{
					ret = mCallback->getOverrideKeyValue(mSection, key);
					if (ret)
						return ret;
				}

				for (uint32_t i = 0; i < mKeys.size(); i++)
				{
					const KeyValue &v = mKeys[i];
					if ( STRING_HELPER::striCompare(key, v.getKey()) == 0)
					{
						ret = v.getValue();
						lineno = v.getLineNo();
						bool missingDefine;
						ret = mKeyValueDefine->getDefineValueChange(ret,missingDefine);
						break;
					}
				}
				return ret;
			}

			virtual const char *getKey(uint32_t index, uint32_t &lineno) const override
			{
				const char * ret = 0;
				if (index < mKeys.size())
				{
					const KeyValue &v = mKeys[index];
					ret = v.getKey();
					lineno = v.getLineNo();
				}
				return ret;
			}

			virtual const char *getValue(uint32_t index, uint32_t &lineno) const override
			{
				const char * ret = 0;
				if (index < mKeys.size())
				{
					const KeyValue &v = mKeys[index];
					ret = v.getValue();
					lineno = v.getLineNo();
					bool missingDefine;
					ret = mKeyValueDefine->getDefineValueChange(ret, missingDefine);
				}
				return ret;
			}

			virtual void addKeyValue(const char *key, const char *value, uint32_t lineno) override
			{
				bool ret = false;

				for (uint32_t i = 0; i < mKeys.size(); i++)
				{
					KeyValue &kv = mKeys[i];
					if (strcmp(kv.getKey(), key) == 0)
					{
						kv.setValue(value);
						ret = true;
						break;
					}
				}

				if (!ret)
				{
					KeyValue kv(key, value, lineno);
					mKeys.push_back(kv);
					ret = true;
				}
			}

			void save(KV_FILE_INTERFACE *fph) const
			{
				if (strcmp(mSection, "@HEADER") == 0)
				{
				}
				else
				{
					kvfi_fprintf(fph, "\n");
					kvfi_fprintf(fph, "\n");
					kvfi_fprintf(fph, "[%s]\n", mSection);
				}
				for (uint32_t i = 0; i < mKeys.size(); i++)
				{
					mKeys[i].save(fph);
				}
			}


			virtual void reset(void) override
			{
				mKeys.clear();
			}

			virtual void release(void) override
			{
				delete this;
			}

			virtual void setOverrideKeyValue(KeyValueOverride *callback)
			{
				mCallback = callback;
			}


		private:
			uint32_t            mLineNo;
			const char          *mSection;
			KeyValueVector      mKeys;
			KeyValueOverride    *mCallback;
			KeyValueDefine      *mKeyValueDefine;
		};

		class DefineSpec
		{
		public:
			DefineSpec(void)
			{

			}
			DefineSpec(const char *d, const char *v) : mDefine(d), mValue(v)
			{

			}
			const char  *mDefine;
			const char  *mValue;
		};

		typedef std::vector< KeyValueSectionImpl *> KeyValueSectionVector;
		typedef std::vector< DefineSpec > DefineSpecVector;

		class KeyValueIniImpl : public KeyValueIni, public IN_PARSER::InPlaceParserInterface, public KeyValueDefine
		{
		public:


			typedef std::vector< IN_PARSER::InPlaceParser * > InParserArray;

			KeyValueIniImpl(const char *fname, const void *mem, uint32_t len, KeyValueOverride *callback, KeyValueResource *resourceCallback) : mCallback(callback), mResourceCallback(resourceCallback)
			{
				mSkipSection = false;
				mCurrentSection = 0;
				mData.SetCommentSymbol('#');
				mData.SetCommentSymbol('!');
				mData.SetCommentSymbol(';');
				mData.SetHard('=');
				KeyValueSectionImpl *kvs = new KeyValueSectionImpl("@HEADER", 0, mCallback, this);
				mSections.push_back(kvs);
				if (mem)
				{
					char *data = (char *)malloc(len + 1);
					memcpy(data, mem, len);
					data[len] = 0;
					mData.SetSourceData(data, len);
					mData.setMyAlloc(true);
					mData.Parse(this);
				}
				else if (fname)
				{
					mData.SetFile(fname);
					mData.Parse(this);
				}
			}

			virtual ~KeyValueIniImpl(void)
			{
				reset();
			}

			// Applies any pre-processor define modifications tot his value before we return it to the caller
			virtual const char *getDefineValueChange(const char *ret,bool &missingDefine)
			{
				missingDefine = false;
				if (ret == nullptr)
				{
					return ret;
				}

				const char *quote = strchr(ret, 34);
				const char *paren = strchr(ret, '(');
				if (quote && paren)
				{
					// Skip if it contains both a quote symbol and an open paren for the patch printf statements
				}
				else
				{
					const char *percent = strchr(ret, '%');
					if (percent)
					{
						static char convert[2048];
						const char *src = ret;
						char *dst = convert;
						char *estop = &convert[2046];
						while (*src && dst < estop)
						{
							if (*src == '%')
							{
								src++;
								char replacement[2048];
								char *rdst = replacement;
								char *eos = &replacement[2046];
								while (*src && *src != '%' && rdst < eos)
								{
									*rdst++ = *src++;
								}
								*rdst = 0;
								if (*src == '%')
								{
									src++;
								}
								const char *scan = getDefineValue(replacement);
								if (scan)
								{
									while (*scan && dst < estop)
									{
										*dst++ = *scan++;
									}
								}
								else
								{
									printf("Failed to location pre-processor define '%s'\n", replacement);
									missingDefine = true;
								}
							}
							else
							{
								*dst++ = *src++;
							}
						}
						*dst = 0;
						ret = convert;
					}
				}
				return ret;
			}


			virtual void reset(void) override
			{
				KeyValueSectionVector::iterator i;
				for (i = mSections.begin(); i != mSections.end(); ++i)
				{
					KeyValueSectionImpl *kvs = (*i);
					if (kvs)
					{
						kvs->release();
					}
				}
				mSections.clear();
				mCurrentSection = 0;
				for (uint32_t j = 0; j < mOverrides.size(); j++)
				{
					IN_PARSER::InPlaceParser *ip = mOverrides[j];
					delete ip;
				}
				mOverrides.clear();
			}

			virtual uint32_t getSectionCount(void) const override
			{
				return uint32_t(mSections.size());
			}

			void addDefine(const char *defineName, const char *defineState)
			{
				bool found = false;
				for (uint32_t i = 0; i < mDefines.size(); i++)
				{
					DefineSpec &d = mDefines[i];
					if (strcmp(d.mDefine, defineName) == 0)
					{
						d.mValue = defineState;
						found = true;
						break;
					}
				}
				if (!found)
				{
					DefineSpec d;
					d.mDefine = defineName;
					d.mValue = defineState;
					mDefines.push_back(d);
				}
			}

			const char *getDefineValue(const char *defineName)
			{
				const char *ret = nullptr;

				if (mCallback)
				{
					const char *ov = mCallback->getOverrideDefine(defineName);
					if (ov)
					{
						return ov;
					}
				}
				for (uint32_t i = 0; i < mDefines.size(); i++)
				{
					DefineSpec &d = mDefines[i];
					if (strcmp(d.mDefine, defineName) == 0)
					{
						ret = d.mValue;
						break;
					}
				}
				return ret;
			}

			bool getDefineState(const char *defineName)
			{
				bool ret = false;

				if (mCallback)
				{
					const char *ov = mCallback->getOverrideDefine(defineName);
					if (ov)
					{
						bool isTrueFalse;
						ret = STRING_HELPER::isTrue(ov, isTrueFalse);
						return ret;
					}
				}

				for (uint32_t i = 0; i < mDefines.size(); i++)
				{
					DefineSpec &d = mDefines[i];
					if (strcmp(d.mDefine, defineName) == 0)
					{
						bool isTrueFalse;
						ret = STRING_HELPER::isTrue(d.mValue, isTrueFalse);
						break;
					}
				}

				return ret;
			}

			int32_t ParseLine(uint32_t lineno, uint32_t argc, const char **argv)  // return TRUE to continue parsing, return FALSE to abort parsing process
			{
				if (argc)
				{
					const char *key = argv[0];
					if ( strcmp(key, "@define") == 0)
					{
						if (argc == 3 && !mSkipSection )
						{
							const char *_key = argv[1];
							const char *_value = argv[2];
							if (mCallback)
							{
								const char *ov = mCallback->getOverrideDefine(_key);
								if (ov)
								{
									_value = ov;
								}
							}
							addDefine(_key, _value);
						}
					}
					else if (strcmp(key, "@if") == 0)
					{
						if (argc == 2 )
						{
							const char *define = argv[1];
							mSkipSection = !getDefineState(define);
						}
					}
					else if (strcmp(key, "@endif") == 0 )
					{
						mSkipSection = false;
					}
					else if (strcmp(key, "@else") == 0)
					{
						mSkipSection = !mSkipSection;
					}
					else if (strcmp(key, "@copy_template") == 0)
					{
						if (argc == 3 && mResourceCallback)
						{
							const char *sourceFile = argv[1];
							const char *destFile = argv[2];
							char sfile[512];
							bool missingDefine1=false;
							bool missingDefine2 = false;
							strncpy(sfile, getDefineValueChange(sourceFile,missingDefine1), 512);
							destFile = getDefineValueChange(destFile,missingDefine2);
							if (missingDefine1 || missingDefine2)
							{
								printf("Skipping @copy_template command, define value not found.\n");
							}
							else
							{
								mResourceCallback->copyTemplateFile(sfile, destFile);
							}
						}
					}
					else if (strcmp(key, "@include") == 0)
					{
						if (argc == 2 && mResourceCallback )
						{
							const char *includeName = argv[1];
							bool missingDefine;
							includeName = getDefineValueChange(includeName,missingDefine);
							if (missingDefine)
							{
								printf("Missing define for @include file '%s'; skipping.\n", includeName);
							}
							else
							{
								if (*includeName == '&')
								{
									includeName++;
									const char *cppResource = mResourceCallback->getIniResourceCPP(includeName);
									if (cppResource)
									{
										uint32_t len = uint32_t(strlen(cppResource));
										overrideINI(includeName,cppResource, len);
									}
								}
								else
								{
									uint32_t resourceLen;
									const void *includeData = mResourceCallback->getIniResource(includeName, resourceLen);
									if (includeData)
									{
										overrideINI(includeName, includeData, resourceLen);
										mResourceCallback->releaseIniResource(includeData);
									}
								}
							}
						}
					}
					else if (key[0] == '[' && !mSkipSection)
					{
						key++;
						char *scan = (char *)key;
						while (*scan)
						{
							if (*scan == ']')
							{
								*scan = 0;
								break;
							}
							scan++;
						}
						mCurrentSection = -1;
						for (uint32_t i = 0; i < mSections.size(); i++)
						{
							KeyValueSection &kvs = *mSections[i];
							if (STRING_HELPER::striCompare(kvs.getSectionName(), key) == 0)
							{
								mCurrentSection = (int32_t)i;
								break;
							}
						}
						//...
						if (mCurrentSection < 0)
						{
							mCurrentSection = int32_t(mSections.size());
							KeyValueSectionImpl *kvs = new KeyValueSectionImpl(key, lineno, mCallback, this);
							mSections.push_back(kvs);
						}
					}
					else if (!mSkipSection)
					{
						const char *_key = argv[0];
						const char *_value = "";
						if (argc >= 2)
						{
							_value = argv[1];
							if (strcmp(_value, "=") == 0 && argc >= 3)
							{
								_value = argv[2];
							}
						}
						mSections[mCurrentSection]->addKeyValue(_key, _value, lineno);
					}
				}
				return 0;
			}

			virtual KeyValueSection * locateSection(const char *section, uint32_t &keys, uint32_t &lineno) const override
			{
				KeyValueSection *ret = 0;
				for (uint32_t i = 0; i < mSections.size(); i++)
				{
					KeyValueSection *s = mSections[i];
					if (STRING_HELPER::striCompare(section, s->getSectionName()) == 0)
					{
						ret = s;
						lineno = s->getLineNo();
						keys = s->getKeyCount();
						break;
					}
				}
				return ret;
			}

			virtual const KeyValueSection * getSection(uint32_t index, uint32_t &keys, uint32_t &lineno) const override
			{
				const KeyValueSection *ret = 0;
				if (index < mSections.size())
				{
					const KeyValueSection &s = *mSections[index];
					ret = &s;
					lineno = s.getLineNo();
					keys = s.getKeyCount();
				}
				return ret;
			}

			virtual bool save(const char *fname) const override
			{
				bool ret = false;
				KV_FILE_INTERFACE *fph = kvfi_fopen(fname, "wb");
				if (fph)
				{
					for (uint32_t i = 0; i < mSections.size(); i++)
					{
						mSections[i]->save(fph);
					}
					kvfi_fclose(fph);
					ret = true;
				}
				return ret;
			}

			virtual void * saveMem(uint32_t &len) const override
			{
				void *ret = 0;
				KV_FILE_INTERFACE *fph = kvfi_fopen("mem", "wmem");
				if (fph)
				{
					for (uint32_t i = 0; i < mSections.size(); i++)
					{
						mSections[i]->save(fph);
					}

					size_t tmpLen;
					void *temp = kvfi_getMemBuffer(fph, tmpLen);
					len = (uint32_t)tmpLen;
					if (temp)
					{
						ret = malloc(len);
						memcpy(ret, temp, len);
					}

					kvfi_fclose(fph);
				}
				return ret;
			}

			virtual void releaseSaveMem(void *mem) override
			{
				free(mem);
			}


			virtual KeyValueSection  *createKeyValueSection(const char *section_name, bool reset) override  // creates, or locates and existing section for editing.  If reset it true, will erase previous contents of the section.
			{
				KeyValueSectionImpl *ret = 0;

				for (uint32_t i = 0; i < mSections.size(); i++)
				{
					KeyValueSectionImpl *kvs = mSections[i];
					if (strcmp(kvs->getSectionName(), section_name) == 0)
					{
						ret = kvs;
						if (reset)
						{
							ret->reset();
						}
						break;
					}
				}
				if (ret == 0)
				{
					ret = new KeyValueSectionImpl(section_name, 0, mCallback, this);
					mSections.push_back(ret);
				}

				return static_cast<KeyValueSection *>(ret);
			}

			virtual void release(void) override
			{
				delete this;
			}

			virtual void overrideINI(const char *fname, const void *mem, uint32_t len)
			{
				IN_PARSER::InPlaceParser *ipp = new IN_PARSER::InPlaceParser;
				mOverrides.push_back(ipp);
				ipp->SetCommentSymbol('#');
				ipp->SetCommentSymbol('!');
				ipp->SetCommentSymbol(';');
				ipp->SetHard('=');
				if (mem)
				{
					char *data = (char *)malloc(len+1);
					memcpy(data, mem, len);
					data[len] = 0;
					ipp->SetSourceData(data, len);
					ipp->setMyAlloc(true);
					ipp->Parse(this);
				}
				else if (fname)
				{
					ipp->SetFile(fname);
					ipp->Parse(this);
				}
			}

			virtual bool getKeyValueState(const char *sectionName, const char *key) final
			{
				bool ret = false;

				const char *value = getKeyValue(sectionName, key);
				if (value)
				{
					bool isTrueFalse;
					ret = STRING_HELPER::isTrue(value, isTrueFalse);
				}

				return ret;
			}

			virtual const char *getKeyValue(const char *sectionName, const char *key) final
			{
				const char *ret = nullptr;

				if (mCallback)
				{
					ret = mCallback->getOverrideKeyValue(sectionName, key);
					if (ret)
						return ret;
				}

				uint32_t keys;
				uint32_t lineno;
				const KeyValueSection *s = locateSection(sectionName, keys, lineno);
				if (s)
				{
					ret = s->locateValue(key, lineno);
				}


				return ret;
			}

			virtual void setOverrideKeyValue(KeyValueOverride *callback)
			{
				mCallback = callback;
				for (uint32_t i = 0; i < mSections.size(); i++)
				{
					KeyValueSection *s = mSections[i];
					s->setOverrideKeyValue(callback);
				}
			}

			// if a pre-processor define is set; return it's value
			virtual const char *getDefineValue(const char *defineName) const final override
			{
				const char *ret = nullptr;

				for (uint32_t i = 0; i < mDefines.size(); ++i)
				{
					const DefineSpec &d = mDefines[i];
					if (strcmp(defineName, d.mDefine) == 0)
					{
						ret = d.mValue;
					}
				}

				return ret;
			}

			// replaces an existing key/value pair; relative to the section passed.
			virtual void setKeyValue(const char *sectionName, const char *keyName, const char *valueName)
			{
				char scratch[4096];
				STRING_HELPER::stringFormat(scratch,4095, "[%s]\n%s=%c%s%c\n", sectionName, keyName, 34, valueName, 34);
				uint32_t slen = (uint32_t)strlen(scratch);
				overrideINI("override", scratch, slen);
			}

			// set a pre-processor define value
			virtual void setDefineValue(const char *defineName, const char *defineValue) final override
			{
				// If the user accidentally left the '@' symbol; we skip past it because it's not part of the define strnig
				if (*defineName == '@')
				{
					defineName++;
				}
				bool found = false;
				for (uint32_t i = 0; i < mDefines.size(); ++i)
				{
					DefineSpec &d = mDefines[i];
					if (strcmp(defineName, d.mDefine) == 0)
					{
						d.mValue = defineValue;
						found = true;
					}
				}
				if (!found)
				{
					DefineSpec d(defineName, defineValue);
					mDefines.push_back(d);
				}
			}

			virtual bool getKeyValue(const char *sectionName, const char *key, bool &v) final
			{
				bool ret = false;

				const char *value = getKeyValue(sectionName, key);
				if (value)
				{
					bool isTrueFalse;
					bool _v = STRING_HELPER::isTrue(value, isTrueFalse);
					if (isTrueFalse)
					{
						v = _v;
						ret = true;
					}
				}
				return ret;
			}

			virtual bool getKeyValue(const char *sectionName, const char *key, uint32_t &v) final
			{
				bool ret = false;

				const char *value = getKeyValue(sectionName, key);
				if (value)
				{
					v = uint32_t(atoi(value));
					ret = true;
				}
				return ret;
			}

			virtual bool getKeyValue(const char *sectionName, const char *key, int32_t &v) final
			{
				bool ret = false;

				const char *value = getKeyValue(sectionName, key);
				if (value)
				{
					v = atoi(value);
					ret = true;
				}
				return ret;
			}

			virtual bool getKeyValue(const char *sectionName, const char *key, const char *&v) final
			{
				bool ret = false;

				const char *value = getKeyValue(sectionName, key);
				if (value)
				{
					v = value;
					ret = true;
				}
				return ret;
			}

			virtual bool getKeyValue(const char *sectionName, const char *key, float &v) final
			{
				bool ret = false;

				const char *value = getKeyValue(sectionName, key);
				if (value)
				{
					v = float(atof(value));
					ret = true;
				}
				return ret;
			}

			virtual bool getKeyValue(const char *sectionName, const char *key, double &v) final
			{
				bool ret = false;

				const char *value = getKeyValue(sectionName, key);
				if (value)
				{
					v = atof(value);
					ret = true;
				}
				return ret;
			}



		private:
			KeyValueOverride            *mCallback;
			KeyValueResource            *mResourceCallback;
			int32_t                     mCurrentSection;
			KeyValueSectionVector       mSections;
			IN_PARSER::InPlaceParser       mData;
			InParserArray               mOverrides;
			DefineSpecVector            mDefines;
			bool                        mSkipSection;
		};
}

using namespace KEY_VALUE_INI;

namespace keyvalueini
{
		KeyValueIni *KeyValueIni::gInstance = nullptr;

		KeyValueIni * KeyValueIni::create(const char *fname, const void *data, uint32_t dlen, KeyValueOverride *callback,KeyValueResource *resourceCallback)
		{
			KeyValueIniImpl *ret = new KeyValueIniImpl(fname, data, dlen, callback,resourceCallback);
			return static_cast<KeyValueIni *>(ret);
		}

} // end of nvidia namespace
