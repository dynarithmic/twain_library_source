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
#include "cppfunc.h"
#include "ctltwainmanager.h"
#include "ctlstringutilsx.h"
#include "ctldtwainhandle.h"
#include "errorcheck.h"

#ifdef _MSC_VER
#pragma warning (disable:4702)
#endif

using namespace dynarithmic;

//////////////////// Source information functions /////////////////////////
extern "C"
{
    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_SetSaveFileName(DTWAIN_SOURCE Source, LPCTSTR fileName)
    {
        LOG_FUNC_ENTRY_PARAMS((Source, fileName))
        auto [pHandle, pSource] = VerifyHandles(Source);
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return !fileName; },
            DTWAIN_ERR_INVALID_PARAM, false, FUNC_MACRO);
        #ifdef _UNICODE
            std::wstring sFileName = fileName;
        #else
            const auto [sFileName, converted] =
                stringconversion::Convert_UTF8_To_UTF16(fileName);
        #endif
        pSource->GetAcquireFileStatusRef().SetActualFileName(sFileName);
        LOG_FUNC_EXIT_NONAME_PARAMS(true)
        CATCH_BLOCK_LOG_PARAMS(-1)
    }

    LONG DLLENTRY_DEF DTWAIN_GetSaveFileName(DTWAIN_SOURCE Source, LPTSTR fileName, LONG nMaxLen)
    {
        LOG_FUNC_ENTRY_PARAMS((Source, fileName, nMaxLen))
        auto [pHandle, pSource] = VerifyHandles(Source);
        auto sFileName = pSource->GetAcquireFileStatusRef().GetActualFileName();
        #ifdef _UNICODE
            const LONG nTotalBytes = CopyInfoToCString(sFileName, fileName, nMaxLen);
        #else
            const auto [sFileNameA, converted] = stringconversion::Convert_UTF16_To_UTF8(sFileName);
            const LONG nTotalBytes = CopyInfoToCString(sFileNameA, fileName, nMaxLen);
        #endif
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((fileName))
        LOG_FUNC_EXIT_NONAME_PARAMS(nTotalBytes)
        CATCH_BLOCK_LOG_PARAMS(-1)
    }

    LONG DLLENTRY_DEF DTWAIN_GetCurrentFileName(DTWAIN_SOURCE Source, LPTSTR szName, LONG MaxLen)
    {
        LOG_FUNC_ENTRY_PARAMS((Source, szName, MaxLen))
        auto [pHandle, pSource] = VerifyHandles(Source);
        auto sFileName = pSource->GetAcquireFileStatusRef().GetLastAcquiredFileName();
        #ifdef _UNICODE
            const LONG nTotalBytes = CopyInfoToCString(sFileName, szName, nMaxLen);
        #else
            const auto [sFileNameA, converted] = stringconversion::Convert_UTF16_To_UTF8(sFileName);
            const LONG nTotalBytes = CopyInfoToCString(sFileNameA, szName, MaxLen);
        #endif
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((szName))
        LOG_FUNC_EXIT_NONAME_PARAMS((LONG)nTotalBytes)
        CATCH_BLOCK_LOG_PARAMS(-1L)
    }
}
