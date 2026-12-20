#pragma once
#include "../Core/Libs.hpp"

namespace Engine3DRadSpace::Native::Platform
{
	/// <summary>
	/// Check for the presence of the "wine_get_version" function in the "ntdll.dll" library.
	/// </summary>
	/// <returns>True if running under a Wine envoirement</returns>
	E3DRSP_NATIVE_EXPORT bool IsWine();
	/// <summary>
	/// Returns true if the executable is running under Windows or Wine.
	/// </summary>
	/// <returns>True if running under Windows or Wine</returns>
	E3DRSP_NATIVE_EXPORT bool IsWindows();
	/// <summary>
	/// Returns true if the executable is running under Linux.
	/// </summary>
	/// <returns>True if running under Linux</returns>
	E3DRSP_NATIVE_EXPORT bool IsLinux();
	/// <summary>
	/// Returns true if the executable is running under MacOS.
	/// </summary>
	/// <returns>True if running under MacOS</returns>
	E3DRSP_NATIVE_EXPORT bool IsMacOS();
	/// <summary>
	/// Returns true if the executable is running under Android.
	/// </summary>
	/// <returns>True if running under Android</returns>
	E3DRSP_NATIVE_EXPORT bool IsAndroid();
	/// <summary>
	/// Returns true if the executable is running under iOS.
	/// </summary>
	/// <returns>True if running under iOS</returns>
	E3DRSP_NATIVE_EXPORT bool IsIOS();
	/// <summary>
	/// Returns true if the executable is running under Web.
	/// </summary>
	/// <returns>True if running under Web</returns>
	E3DRSP_NATIVE_EXPORT bool IsWeb();
}