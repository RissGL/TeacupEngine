//
// Created by 30205 on 2026/12/4.
//

#ifndef TEACUPENGINE_ASSERT_H
#define TEACUPENGINE_ASSERT_H
#include <cstdio>
#include <cstdlib>

#include "../Log/Log.h"

namespace Teacup
{
    inline void ReportAssertionFailure(
        const char *expression,
        const char *file,
        int line)
    {
        TC_CORE_ERROR("Assertion Failed!\n"
                      "Expression: {0}\n"
                      "File: {1}\n"
                      "Line: {2}\n",
                      expression, file, line);

        __debugbreak();
    }

    inline void ReportAssertionFailureMSG(
        const char *expression,
        const char *file,
        int line,
        const char *msg)
    {
        TC_CORE_ERROR("Assertion Failed!\n"
                      "Expression: {0}\n"
                      "File: {1}\n"
                      "Line: {2}\n"
                      "MSG: {3}",
                      expression, file, line, msg);

        __debugbreak();
    }

}

#ifdef TC_DEBUG
#define TC_ASSERT(condition)\
    do{ if ((condition)) { Teacup::ReportAssertionFailure(#condition,__FILE__,__LINE__) ;} }while(0)
#define TC_ASSERT_MSG(condition,msg)\
    do{ if ((condition)) { Teacup::ReportAssertionFailureMSG(#condition,__FILE__,__LINE__,msg) ;} }while(0);
#define TC_ASSERT_MSG_ARG(condition, msg, ...) \
    do { \
        if (condition) { \
            Teacup::ReportAssertionFailureMSG( \
                #condition, __FILE__, __LINE__, \
                fmt::format(msg __VA_OPT__(,) __VA_ARGS__)); \
        } \
    } while (0);
#else
#define TC_ASSERT(condition) ((void)0)
#define TC_ASSERT_MSG(condition,msg) ((void)0)
#endif

#endif //TEACUPENGINE_ASSERT_H
