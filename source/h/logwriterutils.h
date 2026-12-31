/*
    This file is part of the Dynarithmic TWAIN Library (DTWAIN).
    Copyright (c) 2002-2027 Dynarithmic Software.

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.

    FOR ANY PART OF THE COVERED WORK IN WHICH THE COPYRIGHT IS OWNED BY
    DYNARITHMIC SOFTWARE. DYNARITHMIC SOFTWARE DISCLAIMS THE WARRANTY OF NON INFRINGEMENT
    OF THIRD PARTY RIGHTS.
 */
/*********************************************************************/

#ifndef LOGWRITERUTILS_H
#define LOGWRITERUTILS_H

#include "ctlstringdefs.h"
#include "dtwain_standard_defs.h"

#define LOG_INDENT_CONSOLE 0
#define LOG_NO_INDENT   1
#define LOG_INDENT_IN   2
#define LOG_INDENT_OUT  3
#define LOG_INDENT_USELAST 4
#define LOG_INDENT_USELAST_NOFUNCTION 5

namespace dynarithmic
{
    struct LogWriterUtils
    {
        static constexpr int maxOutput = 256;
        static void  WriteLogInfo(CTL_StringViewType s, bool bFlush = false);
        static void  WriteLogInfoA(std::string_view s, bool bFlush = false);
        static void  WriteLogInfoExA(uint32_t filterFlags, std::string_view s, bool bFlush = false);
        static void  WriteLogInfoW(std::wstring_view s, bool bFlush = false);
        static void  WriteLogInfoIndentedA(std::string_view s);
        static void  WriteLogInfoIndentedW(std::wstring_view s);
        static void  WriteLogInfoIndented(CTL_StringViewType s);
        static void  WriteMultiLineInfo(CTL_StringViewType s, const CTL_StringType::traits_type::char_type* pszDelim);
        static void  WriteMultiLineInfoA(std::string_view s, const char *pszDelim);
        static void  WriteMultiLineInfoW(std::wstring_view s, const wchar_t* pszDelim);
        static void  WriteMultiLineInfoIndented(CTL_StringViewType s, const CTL_StringType::traits_type::char_type* pszDelim);
        static void  WriteMultiLineInfoIndentedA(std::string_view s, const char* pszDelim);
        static void  WriteMultiLineInfoIndentedW(std::wstring_view s, const wchar_t* pszDelim);
        static void  LogDTWAINErrorToMsgBox(int nError, LPCWSTR pFunc, std::wstring_view s);

        private:
            static void MultiLineWriter(std::string_view s, const char* pszDelim, int nWhich);
    };

    class CTL_TwainDLLHandle;
    void OutputDTWAINError(const CTL_TwainDLLHandle *pHandle, LPCSTR pFunc=nullptr);
    void OutputDTWAINErrorA(const CTL_TwainDLLHandle *pHandle, LPCSTR pFunc=nullptr);
    void OutputDTWAINErrorW(const CTL_TwainDLLHandle *pHandle, LPCWSTR pFunc=nullptr);
}
#endif

