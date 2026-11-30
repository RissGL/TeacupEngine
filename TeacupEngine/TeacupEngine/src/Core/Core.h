#pragma once

#ifdef  TC_PLATFORM_WINDOWS
#ifdef TC_BUILD_DLL
#define TC_API __declspec(dllexport)
#else
#define TC_API __declspec(dllimport)
#endif // TC_BUILD_DLL
#endif //  TC_PLATFORM_WINDOWS
