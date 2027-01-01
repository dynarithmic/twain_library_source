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
#include "ctltempdir.h"
using namespace dynarithmic;
namespace stringutils = basicstringutils;

namespace
{
    bool IsWritableTempDirectory(const std::wstring& path)
    {
        wchar_t tempFile[MAX_PATH] = {};

        if (GetTempFileNameW(path.c_str(),
                L"DTW",
                0,
                tempFile) == 0)
            return false;

        return DeleteFileW(tempFile) != FALSE;
    }

    std::optional<std::string> ConvertToLosslessANSI(
        const std::wstring& str)
    {
        if (str.empty() ||
            str.size() > static_cast<size_t>(
                (std::numeric_limits<int>::max)()))
            return std::nullopt;

        const UINT codePage = GetACP();
        const bool isUTF8 = (codePage == CP_UTF8);

        const DWORD flags = isUTF8 ? WC_ERR_INVALID_CHARS: WC_NO_BEST_FIT_CHARS;

        BOOL usedDefaultChar = FALSE;

        LPBOOL pUsedDefaultChar = isUTF8 ? nullptr: &usedDefaultChar;

        const int inputLen = static_cast<int>(str.size());

        const int len = WideCharToMultiByte(codePage,flags,str.data(),inputLen,nullptr,
                                        0,nullptr,pUsedDefaultChar);

        if (len <= 0 || usedDefaultChar)
            return std::nullopt;

        std::string result(len, '\0');

        usedDefaultChar = FALSE;

        const int converted = WideCharToMultiByte(codePage,flags,
                                        str.data(),
                                        inputLen,
                                        result.data(),
                                        len,
                                        nullptr,
                                        pUsedDefaultChar);

        if (converted != len || usedDefaultChar)
            return std::nullopt;

        // Verify that the conversion is reversible.
        const int wideLen = MultiByteToWideChar(
            codePage, 0, result.data(), len, nullptr, 0);

        if (wideLen <= 0)
            return std::nullopt;

        std::wstring roundTrip(wideLen, L'\0');

        if (MultiByteToWideChar(
                codePage, 0, result.data(), len,
                roundTrip.data(), wideLen) != wideLen ||
            roundTrip != str)
            return std::nullopt;

        return result;
    }

    std::pair<bool, LONG> IsValidTwainTempDirectory(const std::wstring& directory, const std::wstring& sampleFileName)
    {
        namespace fs = std::filesystem;

        if (directory.empty())
            return { false, DTWAIN_ERR_INVALID_DIRECTORY };

        std::error_code ec;

        const fs::path dir(directory);

        if (!dir.is_absolute())
            return { false, DTWAIN_ERR_INVALID_DIRECTORY };

        if (!fs::is_directory(dir, ec) || ec)
            return { false, DTWAIN_ERR_INVALID_DIRECTORY };

        const auto fullPath =
            (dir / sampleFileName).make_preferred().wstring();

        const auto ansiPath = ConvertToLosslessANSI(fullPath);

        // Path cannot be represented in ANSI without data loss.
        if (!ansiPath)
            return { false, DTWAIN_ERR_DIRECTORY_NOT_ANSI };

        // TW_STR255 includes space for the terminating NULL.
        if (ansiPath->size() >= sizeof(TW_STR255))
            return { false, DTWAIN_ERR_DIRECTORY_EXCEEDS_LENGTH };

        // Directory must be writable.
        if (!IsWritableTempDirectory(directory))
            return { false, DTWAIN_ERR_DIRECTORY_NOT_WRITEABLE };

        return { true, DTWAIN_NO_ERROR };
    }

    std::wstring GetShortPath(const std::wstring& path)
    {
        if (path.empty())
            return {};

        const DWORD len = GetShortPathNameW(path.c_str(), nullptr, 0);

        if (len == 0)
            return {};

        std::wstring result(len, L'\0');

        const DWORD copied = GetShortPathNameW(path.c_str(), result.data(), len);

        if (copied == 0 || copied >= len)
            return {};

        result.resize(copied);
        return result;
    }
}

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
        return pHandle->m_sTempFilePath;
    }

    std::pair<bool, std::vector<TwainTransferPathInfo>> GetTwainFileTransferTempPath(CTL_TwainDLLHandle* pHandle, 
                                                             const std::wstring& sampleFileName,
                                                             const std::wstring& configuredFileTransferPath)
    {
        namespace fs = std::filesystem;

        const auto isValid = [&sampleFileName](const std::wstring& path)
            {
                return IsValidTwainTempDirectory(path, sampleFileName);
            };

        // Get the current DTWAIN temporary directory.
        const std::wstring dtwainTempPath = GetDTWAINTempFilePath(pHandle);

        std::vector<TwainTransferPathInfo> vAttemptedDirectories;
        vAttemptedDirectories.push_back({ dtwainTempPath, DTWAIN_NO_ERROR });

        // Priority 1: Current DTWAIN temporary directory.
        auto retTest = isValid(dtwainTempPath);
        if (retTest.first)
            return { true, vAttemptedDirectories };
        vAttemptedDirectories.back().errorCode = retTest.second;

        // Priority 2: Short pathname of DTWAIN temp directory.
        const std::wstring shortDTWAINPath = GetShortPath(dtwainTempPath);
        if (shortDTWAINPath != dtwainTempPath)
        {
            vAttemptedDirectories.push_back({ shortDTWAINPath, DTWAIN_NO_ERROR });
            retTest = isValid(shortDTWAINPath);
            if (retTest.first)
                return { true, vAttemptedDirectories };
            vAttemptedDirectories.back().errorCode = retTest.second;
        }

        // Get the default Windows temporary directory.
        std::error_code ec;

        const auto systemTemp = fs::temp_directory_path(ec);

        if (!ec)
        {
            const std::wstring systemTempPath = systemTemp.wstring();
            // Priority 3: Windows temporary directory.
            if (systemTempPath != dtwainTempPath)
            {
                vAttemptedDirectories.push_back({ systemTempPath, DTWAIN_NO_ERROR });
                retTest = isValid(systemTempPath);
                if (retTest.first)
                    return { true, vAttemptedDirectories };
                vAttemptedDirectories.back().errorCode = retTest.second;
            }

            // Priority 4: Short pathname of Windows temp directory.
            const std::wstring shortSystemPath = GetShortPath(systemTempPath);

            if (shortSystemPath != systemTempPath && shortSystemPath != dtwainTempPath &&
                shortSystemPath != shortDTWAINPath)
            {
                vAttemptedDirectories.push_back({ shortSystemPath, DTWAIN_NO_ERROR });
                retTest = isValid(shortSystemPath);
                if (retTest.first)
                    return { true, vAttemptedDirectories };
                vAttemptedDirectories.back().errorCode = retTest.second;
            }
        }
        // Priority 5: Explicitly configured file-transfer directory.
        vAttemptedDirectories.push_back({ configuredFileTransferPath, DTWAIN_NO_ERROR });
        retTest = isValid(configuredFileTransferPath);
        if (retTest.first)
        {
            return { true, vAttemptedDirectories };
        }
        vAttemptedDirectories.back().errorCode = retTest.second;

        // No suitable directory was found.
        return { false, vAttemptedDirectories };
    }

    bool SetTempFileDirectoryImpl(LPCTSTR szFilePath, LONG CreationFlags)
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
            std::wstring sFilePathW = szFilePath;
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
}

extern "C"
{
    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_SetTempFileDirectoryEx(LPCTSTR szFilePath, LONG CreationFlags)
    {
        LOG_FUNC_ENTRY_PARAMS((szFilePath, CreationFlags))
        #ifdef _UNICODE
            auto bRet = DTWAIN_SetTempFileDirectoryExW(szFilePath, CreationFlags);
        #else
            auto bRet = DTWAIN_SetTempFileDirectoryExA(szFilePath, CreationFlags);
        #endif
        LOG_FUNC_EXIT_NONAME_PARAMS(bRet)
        CATCH_BLOCK(false)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_SetTempFileDirectory(LPCTSTR szFilePath)
    {
        LOG_FUNC_ENTRY_PARAMS((szFilePath))
        #ifdef _UNICODE
        const DTWAIN_BOOL bRetval = DTWAIN_SetTempFileDirectoryW(szFilePath);
        #else
        const DTWAIN_BOOL bRetval = DTWAIN_SetTempFileDirectoryA(szFilePath);
        #endif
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