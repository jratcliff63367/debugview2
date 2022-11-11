#include "NvRenderDebug.h"
#include <stdio.h>
#include <stdlib.h>

static void *gExtensionsProc = NULL;


#ifdef _MSC_VER

#include <windows.h>

namespace RENDER_DEBUG
{


RENDER_DEBUG::RenderDebug *createRenderDebug(RenderDebug::Desc &desc)
{
	RENDER_DEBUG::RenderDebug *ret = NULL;
	UINT errorMode = 0;
	errorMode = SEM_FAILCRITICALERRORS;
	UINT oldErrorMode = SetErrorMode(errorMode);
	HMODULE module = LoadLibraryA(desc.dllName);
	SetErrorMode(oldErrorMode);
	if ( module )
	{
		void *proc = GetProcAddress(module,"createRenderDebugExport");
		if ( proc )
		{
			gExtensionsProc = GetProcAddress(module, "createExtensionExport");
			typedef void * (__cdecl * NX_GetToolkit)(const RenderDebug::Desc &desc);
			ret = (RenderDebug *)((NX_GetToolkit)proc)(desc);
		}
		else
		{
			desc.errorCode = "Unable to located the 'createRenderDebug' export symbol";
		}
	}
	else
	{
		desc.errorCode = "LoadLibrary failed; could not load the requested RenderDebug DLL; are you sure you have the correct file name?";
	}
	return ret;
}


}; // end of namespace

#else

//
// Assume Unix of some sort
//

#include <dlfcn.h>

namespace RENDER_DEBUG
{

RENDER_DEBUG::RenderDebug *createRenderDebug(RenderDebug::Desc &desc)
{
	RENDER_DEBUG::RenderDebug *ret = NULL;
	// NOTE: RTLD_DEEPBIND is necessary to prevent an infinite indirect recursion
	//       when createRenderDebugExport calls createRenderDebug (also defined in the lib).
	void *module = dlopen(desc.dllName, RTLD_NOW | RTLD_DEEPBIND);
	if ( module )
	{
		void *proc = dlsym(module, "createRenderDebugExport");
		if ( proc )
		{
			gExtensionsProc = dlsym(module, "createExtensionExport");
			typedef void * (*NX_GetToolkit)(const RenderDebug::Desc &desc);
			ret = (RenderDebug *)((NX_GetToolkit)proc)(desc);
		}
		else
		{
			desc.errorCode = "Unable to locate the 'createRenderDebug' export symbol";
		}
	}
	else
	{
		desc.errorCode = "dlopen failed; could not load the requested RenderDebug library; are you sure you have the correct file name?";
	}
	return ret;
}

} // end of namespace

#endif

namespace RENDER_DEBUG
{


RENDER_DEBUG::RenderDebugExtension *createExtension(const char *extensionName, uint32_t extensionVersion)
{
	RENDER_DEBUG::RenderDebugExtension *ret = NULL;

	if (gExtensionsProc)
	{
#ifdef _MSC_VER
		typedef void * (__cdecl * NX_GetExtension)(const char *extensionName, uint32_t extensionVersion);
		ret = (RENDER_DEBUG::RenderDebugExtension *)((NX_GetExtension)gExtensionsProc)(extensionName,extensionVersion);
#else
		typedef void * (*NX_GetExtension)(const char *extensionName, uint32_t extensionVersion);
		ret = (RENDER_DEBUG::RenderDebugExtension *)((NX_GetExtension)gExtensionsProc)(extensionName,extensionVersion);
#endif
	}

	return ret;
}

}