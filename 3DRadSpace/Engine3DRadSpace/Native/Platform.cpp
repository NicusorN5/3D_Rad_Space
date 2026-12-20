#include "Platform.hpp"

bool Engine3DRadSpace::Native::Platform::IsWine()
{
	HMODULE ntdll = GetModuleHandleA("ntdll.dll");
	if (ntdll)
	{
		FARPROC wineGetVersion = GetProcAddress(ntdll, "wine_get_version");
		return wineGetVersion != nullptr;
	}
	return false;
}

bool Engine3DRadSpace::Native::Platform::IsWindows()
{
#ifdef _WIN32
	return true;
#else
	return false;
#endif
}

bool Engine3DRadSpace::Native::Platform::IsLinux()
{
#ifdef __linux__
	return true;
#else
	return false;
#endif
}

bool Engine3DRadSpace::Native::Platform::IsMacOS()
{
#ifdef __APPLE__
	return true;
#else
	return false;
#endif
}

bool Engine3DRadSpace::Native::Platform::IsAndroid()
{
#ifdef __ANDROID__
	return true;
#else
	return false;
#endif
}

bool Engine3DRadSpace::Native::Platform::IsIOS()
{
#ifdef __APPLE__
	// Check for iOS-specific macros
#if TARGET_OS_IPHONE || TARGET_IPHONE_SIMULATOR
	return true;
#else
	return false;
#endif
#else
	return false;
#endif
}

bool Engine3DRadSpace::Native::Platform::IsWeb()
{
#ifdef __EMSCRIPTEN__
	return true;
#else
	return false;
#endif
}