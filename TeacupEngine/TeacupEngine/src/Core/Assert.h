//
// Created by 30205 on 2026/12/4.
//

#ifndef TEACUPENGINE_ASSERT_H
#define TEACUPENGINE_ASSERT_H
#include <cstdio>
#include <cstdlib>

#include "Log/Log.h"

namespace Teacup
{

    inline void ReportAssertionFailure(
    const char* expression,
    const char* file,
    int line)
    {
        TC_CORE_ERROR("Assertion Failed!\n"
            "Expression: %s\n"
            "File: %s\n"
            "Line: %d\n",
            expression, file, line);

        __debugbreak();
    }
}

#ifdef TC_DEBUG
#define TC_ASSERT(condition)\
    do{ if (!(condition)) { Teacup::ReportAssertionFailure(#condition,__FILE__,__LINE__) ;} }while(0)
#else
#define TC_ASSERT(condition) ((void)0)
#endif

#endif //TEACUPENGINE_ASSERT_H
