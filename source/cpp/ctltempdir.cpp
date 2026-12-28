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
#include <string>

#include "cppfunc.h"
#include "errorcheck.h"
#include "ctlfileutils.h"
#include "ctlwindowsimpl.h"
#include "ctlstringutilsx.h"
#include "ctldtwainhandle.h"
#include "ctltwaindllpath.h"
#include "dtwstrfn.h"

using namespace dynarithmic;
namespace stringutils = basicstringutils;

namespace dynarithmic
{
    std::wstring GetDTWAINTempFilePath(CTL_TwainDLLHandle* pHandle)
    {
        if (!pHandle)
            return {};
        if (pHandle->m_sTempFilePath.empty())
        {
            const auto tempPath = fileutils::temp_directory_path();
            if (tempPath.empty())
            {
                std::string msg = GetResourceStringFromMap(IDS_LOGMSG_ERRORTEXT) + ": " + GetResourceStringFromMap(IDS_LOGMSG_TEMPFILENOTEXISTTEXT);
                LogWriterUtils::WriteLogInfoIndentedA(msg);
            }
            else
                pHandle->m_sTempFilePath = tempPath;
        }
        std::wstring msg = L"Temp path is " + pHandle->m_sTempFilePath;
        LogWriterUtils::WriteLogInfoIndentedW(msg);
        return pHandle->m_sTempFilePath;
    }
}

extern "C"
{
    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_SetTempFileDirectoryEx(LPCTSTR szFilePath, LONG CreationFlags)
    {
        LOG_FUNC_ENTRY_PARAMS((szFilePath, CreationFlags))
        auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        if (CreationFlags == 0)
        {
            const filesys::path p(szFilePath);

            if (exists(p))
            {
                if (is_directory(p))
                {
                    #ifdef _UNICODE
                    auto retVal = p.generic_wstring();
                    #else
                    auto retVal = stringconversion::Convert_UTF8_To_UTF16(p.generic_string()).first;
                    #endif
                    pHandle->m_sTempFilePath = retVal;
                    LOG_FUNC_EXIT_NONAME_PARAMS(true)
                }
                else
                    DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [] { return false; }, DTWAIN_ERR_FILEOPEN, false, FUNC_MACRO);
            }
        }
        else
        if (CreationFlags & DTWAIN_TEMPDIR_CREATEDIRECTORY)
        {
            #ifdef _UNICODE
            sFilePathW = szFilePath;
            #else
                const auto [sFilePathW, converted] =
                    stringconversion::Convert_UTF8_To_UTF16(szFilePath);
            #endif

            bool bLogMessages = (CTL_StaticData::GetLogFilterFlags()) ? true : false;
            auto sTemp = WindowsAPIImplW::RemoveBackslashFromDirectory(sFilePathW);
            auto dirCreated = fileutils::create_directory(sTemp.c_str());
            if (!dirCreated.first)
            {
                if (bLogMessages)
                {
                    wchar_t szErrMsg[DTWAIN_USERRES_MAXSIZE];
                    DTWAIN_GetResourceStringW(-DTWAIN_ERR_CREATE_DIRECTORY, szErrMsg, DTWAIN_USERRES_MAXSIZE);
                    std::wstring sMessage = szErrMsg + std::wstring(L": ") + stringutils::QuoteString(dirCreated.second);
                    LogWriterUtils::WriteLogInfoIndentedW(sMessage);
                }
                DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return false; }, DTWAIN_ERR_CREATE_DIRECTORY, false, FUNC_MACRO);
            }
            pHandle->m_sTempFilePath = WindowsAPIImplW::AddBackslashToDirectory(sTemp);
            LOG_FUNC_EXIT_NONAME_PARAMS(true)
        }
        LOG_FUNC_EXIT_NONAME_PARAMS(false)
        CATCH_BLOCK(false)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_SetTempFileDirectory(LPCTSTR szFilePath)
    {
        LOG_FUNC_ENTRY_PARAMS((szFilePath))
        const DTWAIN_BOOL bRetval = DTWAIN_SetTempFileDirectoryEx(szFilePath, 0);
        LOG_FUNC_EXIT_NONAME_PARAMS(bRetval)
        CATCH_BLOCK(false)
    }

    LONG DLLENTRY_DEF DTWAIN_GetTempFileDirectory(LPTSTR szFilePath, LONG nMaxLen)
    {
        LOG_FUNC_ENTRY_PARAMS((szFilePath, nMaxLen))
        auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        #ifdef _UNICODE
        const LONG nRealLen = CopyInfoToCString(GetDTWAINTempFilePath(pHandle), szFilePath, nMaxLen);
        #else
        auto str8 = stringconversion::Convert_UTF16_To_UTF8(GetDTWAINTempFilePath(pHandle)).first;
        const LONG nRealLen = CopyInfoToCString(str8, szFilePath, nMaxLen);
        #endif
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((szFilePath))
        LOG_FUNC_EXIT_NONAME_PARAMS(nRealLen)
        CATCH_BLOCK(DTWAIN_FAILURE1)
    }
}