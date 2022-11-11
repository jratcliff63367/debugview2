/*
 * Copyright 2009-2011 NVIDIA Corporation.  All rights reserved.
 *
 * NOTICE TO USER:
 *
 * This source code is subject to NVIDIA ownership rights under U.S. and
 * international Copyright laws.  Users and possessors of this source code
 * are hereby granted a nonexclusive, royalty-free license to use this code
 * in individual and commercial software.
 *
 * NVIDIA MAKES NO REPRESENTATION ABOUT THE SUITABILITY OF THIS SOURCE
 * CODE FOR ANY PURPOSE.  IT IS PROVIDED "AS IS" WITHOUT EXPRESS OR
 * IMPLIED WARRANTY OF ANY KIND.  NVIDIA DISCLAIMS ALL WARRANTIES WITH
 * REGARD TO THIS SOURCE CODE, INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY, NONINFRINGEMENT, AND FITNESS FOR A PARTICULAR PURPOSE.
 * IN NO EVENT SHALL NVIDIA BE LIABLE FOR ANY SPECIAL, INDIRECT, INCIDENTAL,
 * OR CONSEQUENTIAL DAMAGES, OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS
 * OF USE, DATA OR PROFITS,  WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE
 * OR OTHER TORTIOUS ACTION,  ARISING OUT OF OR IN CONNECTION WITH THE USE
 * OR PERFORMANCE OF THIS SOURCE CODE.
 *
 * U.S. Government End Users.   This source code is a "commercial item" as
 * that term is defined at  48 C.F.R. 2.101 (OCT 1995), consisting  of
 * "commercial computer  software"  and "commercial computer software
 * documentation" as such terms are  used in 48 C.F.R. 12.212 (SEPT 1995)
 * and is provided to the U.S. Government only as a commercial end item.
 * Consistent with 48 C.F.R.12.212 and 48 C.F.R. 227.7202-1 through
 * 227.7202-4 (JUNE 1995), all U.S. Government End Users acquire the
 * source code with only those rights set forth herein.
 *
 * Any use of this source code in individual and commercial software must
 * include, in the user documentation and internal comments to the code,
 * the above Disclaimer and U.S. Government End Users Notice.
 */

#ifndef KEY_VALUE_INI_H
#define KEY_VALUE_INI_H

#include <stdint.h>
#include <atomic>

namespace keyvalueini
{
        // avoid unreferenced parameter warning
        // preferred solution: omit the parameter's name from the declaration
        template <class T>
        inline void NV_UNUSED(T const&)
        {
        }

        // This abstract interface class is used to allow for overrides of the .INI file
        // Typically implemented as command line arguments to optionally replace settings
        // in the existing .INI file as it is being processed.
        class KeyValueOverride
        {
        public:
            virtual const char *getOverrideKeyValue(const char *section, const char *value) = 0;
            virtual const char *getOverrideDefine(const char *defineName) = 0;
        };

        // Call back interface to receive additional resources; used for @include  of other .INI files
        class KeyValueResource
        {
        public:
            virtual const char *  getIniResourceCPP(const char *resourceName) = 0;
            virtual const void*   getIniResource(const char *resourceName, uint32_t &resourceLen) = 0;
            virtual void          releaseIniResource(const void *mem) = 0;
            virtual bool copyTemplateFile(const char *sourceFile, const char *destFile) = 0;
        };

        class KeyValueSection
        {
        public:
            virtual uint32_t        getKeyCount(void) const = 0;
            virtual const char      *getValue(uint32_t index, uint32_t &lineno) const = 0;
            virtual const char      *getSectionName(void) const = 0;
            virtual uint32_t        getLineNo(void) const = 0;
            virtual const char      *locateValue(const char *key, uint32_t &lineno) const = 0;
            virtual const char      *getKey(uint32_t index, uint32_t &lineno) const = 0;
            virtual void            addKeyValue(const char *key, const char *value, uint32_t lineno) = 0;
            virtual void            reset(void) = 0;
            virtual void            release(void) = 0;
            virtual void setOverrideKeyValue(KeyValueOverride *callback) = 0;
        protected:
            virtual ~KeyValueSection(void)
            {

            }
        };



        class KeyValueIni
        {
        public:
            static KeyValueIni * create(const char *fname,
                const void *data,
                uint32_t dlen,
                KeyValueOverride *callback,
                KeyValueResource *resourceCallback);


            virtual void setOverrideKeyValue(KeyValueOverride *callback) = 0;

            // if a pre-processor define is set; return it's value
            virtual const char *getDefineValue(const char *defineName) const = 0;

            // set a pre-processor define value; note this *MUST* be persistent const-char pointers!!! The pointers, not the strings are stored!!!!
            virtual void setDefineValue(const char *defineName, const char *defineValue) = 0;

            // replaces an existing key/value pair; relative to the section passed.
            virtual void setKeyValue(const char *sectionName, const char *keyName, const char *valueName) = 0;

            // This method let's you parse additional .INI files which can optionally override the default values
            // already declared. You can only apply as many overrides as you want; in order of precedent
            virtual void overrideINI(const char *fname, const void *mem, uint32_t dlen) = 0;
            virtual uint32_t getSectionCount(void) const = 0;
            virtual KeyValueSection * locateSection(const char *section, uint32_t &keys, uint32_t &lineno) const = 0;
            virtual const KeyValueSection * getSection(uint32_t index, uint32_t &keys, uint32_t &lineno) const = 0;

            virtual KeyValueSection  *createKeyValueSection(const char *section_name, bool reset) = 0;  // creates, or locates and existing section for editing.  If reset it true, will erase previous contents of the section.

            virtual const char *getKeyValue(const char *sectionName, const char *key) = 0;
            virtual bool getKeyValueState(const char *sectionName, const char *key) = 0;

            // accessor methods for getting a key/value state or various data types; returns true if the key/value pair was found and assigned
            // false if it was not found; and the referenced variable is not modified
            virtual bool getKeyValue(const char *sectionName, const char *key, bool &v) = 0;
            virtual bool getKeyValue(const char *sectionName, const char *key,uint32_t &v) = 0;
            virtual bool getKeyValue(const char *sectionName, const char *key,int32_t &v) = 0;
            virtual bool getKeyValue(const char *sectionName, const char *key,const char *&v) = 0;
            virtual bool getKeyValue(const char *sectionName, const char *key,float &v) = 0;
            virtual bool getKeyValue(const char *sectionName, const char *key,double &v) = 0;

            virtual bool save(const char *fname) const = 0;
            virtual void * saveMem(uint32_t &len) const = 0;
            virtual void releaseSaveMem(void *mem) = 0;
            virtual void reset(void) = 0;
            virtual void release(void) = 0;
            
            static KeyValueIni&getInstance(void)
            {
                return *gInstance;
            }

            static void setInstance(KeyValueIni *instance)
            {
                gInstance = instance;
            }

        protected:
            virtual ~KeyValueIni(void)
            {

            }
            static KeyValueIni *gInstance;
        };

// This template manages a Keyvalue pair.  It can be overridden by values in an INI file, or use the default value provided if no INI setting 
// exists.  The value can also be mmodified after the fact, so it supports both read/write access and will not evaluate to a const value
// This has the same behavior in both debug and release configs
// The INI value is stored as an atomic for thread safe read/write operations. 
template <typename T>
class IniValue
{
public:
    IniValue(const char *section,const char *key,T defaultValue) : mValue(defaultValue)
    {
        T v;
        if (KeyValueIni::getInstance().getKeyValue(section, key, v)) // See if this is initialized via the INI file syste
        {
            mValue.store(v);
        }
    }
    inline T get(void) const
    {
        return mValue;
    }

    inline void set(T t)
    {
        mValue.store(t);
    }
private:
    std::atomic<T>   mValue;
};

// This defines a constant value that *can* (optionally) be overridden by an INI setting, but *only* in a non-release build.
// On a release build configuration this compiles to a const value so the compiler can perform the maximum level of
// optimization.  Since it is a const value you cannot modify the value; meaning there is a 'get' but no 'set' 
template <typename T,T defaultValue>
class ConstIniValue
{
public:
    ConstIniValue(const char *section, const char *key)
    {
        NV_UNUSED(section);
        NV_UNUSED(key);
#if !NV_RELEASE
        mValue = defaultValue;
        KeyValueIni::getInstance().getKeyValue(section, key, mValue);
#endif
    }
    inline T get(void) const
    {
#if NV_RELEASE
        return defaultValue;
#else
        return mValue;
#endif
    }
private:
#if !NV_RELEASE
    T   mValue;
#endif
};


} 

#endif // KEY_VALUE_INI_H
