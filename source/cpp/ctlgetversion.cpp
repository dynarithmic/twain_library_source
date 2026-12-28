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
#include "dtwainc.h"
#include "dtwainx.h"
#include "ctlstringutils.h"
#include "ctlstringutilsx.h"
#include "cppfunc.h"
#include "dtwinverex.h"
#include "ctlgetversion.h"
#include "ctldtwainhandle.h"
#include "ctltwaindllpath.h"
#include "ctlstaticdata.h"
#include "ctltwaindllhandle.h"
#include "ctlconstexprutils.h"
#include "ctlverinfoutils.h"

using namespace dynarithmic;
namespace stringutils = basicstringutils;

namespace
{
    CTL_StringType GetDTWAINDLLVersionInfoStr()
    {
        return _T(DTWAIN_SHORT_VERSION);
    }

    DTWAIN_BOOL DTWAIN_GetVersionInternal(LPLONG lMajor, LPLONG lMinor, LPLONG lVersionType, LPLONG lPatch, LPLONG lBuildNumber = nullptr)
    {
        LOG_FUNC_ENTRY_PARAMS((lMajor, lMinor, lVersionType, lBuildNumber))
            constexpr LONG nDistr = DTWAIN_OPENSOURCE_VERSION;
        static constexpr auto modRet = GetDTWAINDLLVersionInfo();
        if (lMajor)
            *lMajor = modRet[0];
        if (lMinor)
            *lMinor = modRet[1];
        if (lPatch)
            *lPatch = modRet[2];
        if (lVersionType)
            *lVersionType = nDistr | GetDTWAINVersionType();
        if (lBuildNumber)
            *lBuildNumber = modRet[3];
        LOG_FUNC_EXIT_NONAME_PARAMS(true)
            CATCH_BLOCK(false)
    }
}

namespace dynarithmic
{
    CTL_StringType GetVersionString()
    {
        auto& verString = CTL_StaticData::GetVersionString();
        if (!verString.empty())
            return verString;

        constexpr LONG lVersionType = DTWAIN_OPENSOURCE_VERSION | GetDTWAINVersionType();
        CTL_StringType s;
        const TCHAR* sBits = _T("[32-bit]");
        if (lVersionType & DTWAIN_64BIT_VERSION)
            sBits = _T("[64-bit]");

        s += CTL_StringType(_T(" ")) + _T(DTWAIN_VCRUNTIME_CHARSET);

        if (lVersionType & DTWAIN_DEVELOP_VERSION)
            s += _T(" [Debug]");
        else
            s += _T(" [Release]");

        s += _T(DTWAIN_BUILD_LOGGINGNAME);
        s += _T(DTWAIN_VCRUNTIME_BUILDNAME);
        s += _T(' ');
        s += sBits;

        auto appName = CTL_StaticData::GetApplicationName();
        CTL_StringType& sOut = verString;
        auto embeddedResource = CTL_StaticData::IsTwainInfoEmbedded();
        sOut += _T("Dynarithmic TWAIN Library, Version ");
        sOut += _T(DTWAIN_VERINFO_FILEVERSION);
        sOut += _T(' ') + s + _T('\n');
        #ifdef _UNICODE
        std::wstring wResPath = CTL_StaticData::GetResourcePath();
            sOut += L"Shared Library path : " + GetDTWAINDLLPath();
        #else
            const auto [wResPath, converted2] =
                stringconversion::Convert_UTF16_To_UTF8(CTL_StaticData::GetResourcePath());
            const auto [utf8Path, converted] =
                stringconversion::Convert_UTF16_To_UTF8(GetDTWAINDLLPath());
            sOut += "Shared Library path : ";
            sOut += converted ? utf8Path : "<UTF-16 conversion failed>";
        #endif
        if (!embeddedResource)
        {
            sOut += _T("\nUsing Resource file (twaininfo.txt) version: ");
            sOut += _T(DTWAIN_TEXTRESOURCE_FILEVERSION);
            sOut += _T("\nResource file path: ") + wResPath;
        }
        else
        {
            sOut += _T("\nUsing embedded TWAIN constants and information");
        }
        auto strResourceName = 
            stringconversion::Convert_Ansi_To_Native(CTL_StaticData::GetGeneralResourceInfo().sResourceName);
        sOut += _T("\nText Resource Language: ") + strResourceName;
        if (CTL_StaticData::GetGeneralResourceInfo().bIsFromRC)
            sOut += _T(" (Text resources are directly from DTWAIN DLL and not from a text resource file)");
        sOut += _T("\nApplication Name: ") + appName;
        return sOut;
    }
}

extern "C"
{
    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_GetVersion(LPLONG lMajor, LPLONG lMinor, LPLONG lVersionType)
    {
        LOG_FUNC_ENTRY_PARAMS((lMajor, lMinor, lVersionType))
        const bool bRetVal = DTWAIN_GetVersionInternal(lMajor, lMinor, lVersionType, nullptr) ? true : false;
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((lMajor, lMinor, lVersionType))
        LOG_FUNC_EXIT_NONAME_PARAMS(bRetVal)
        CATCH_BLOCK(false)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_GetVersionEx(LPLONG lMajor, LPLONG lMinor, LPLONG lVersionType, LPLONG lPatchLevel)
    {
        LOG_FUNC_ENTRY_PARAMS((lMajor,lMinor,lVersionType, lPatchLevel))
        const bool bRetVal = DTWAIN_GetVersionInternal(lMajor, lMinor, lVersionType, lPatchLevel)?true:false;
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((lMajor, lMinor, lVersionType, lPatchLevel))
        LOG_FUNC_EXIT_NONAME_PARAMS(bRetVal)
        CATCH_BLOCK(false)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_GetVersionEx2(LPLONG lMajor, LPLONG lMinor, LPLONG lVersionType, LPLONG lPatchLevel, 
                                                  LPLONG lBuildNumber)
    {
        LOG_FUNC_ENTRY_PARAMS((lMajor, lMinor, lVersionType, lPatchLevel, lBuildNumber))
        const bool bRetVal = DTWAIN_GetVersionInternal(lMajor, lMinor, lVersionType, lPatchLevel, lBuildNumber) ? true : false;
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((lMajor, lMinor, lVersionType, lPatchLevel, lBuildNumber))
        LOG_FUNC_EXIT_NONAME_PARAMS(bRetVal)
        CATCH_BLOCK(false)
    }

    // Check the match type.  If version must be < than the passed-in values, return TRUE if version is <
    // If version must be equal to the passed-in values, return TRUE if version is equal
    // If version must be greater to the passed-in values, return TRUE if version is greater
    // Build number is ignored if passed-in build number is 0.
    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_CheckDLLVersion(LONG lMajor, LONG lMinor, LONG lPatchLevel, LONG lBuildNumber,
                                                    LONG MatchType)
    {
        LOG_FUNC_ENTRY_PARAMS((lMajor, lMinor, lPatchLevel, lBuildNumber, MatchType))
        VersionNumbersSmall info;
        bool bMatchOk = false;
    
        auto versionVals = GetDTWAINDLLVersionInfo();

        if (lBuildNumber == 0)
            versionVals[3] = 0;

        std::array<int, 4> userVals = { lMajor, lMinor, lPatchLevel, lBuildNumber };

        int compareResults = -1;
        if (versionVals > userVals)
            compareResults = 1;
        else
        if (versionVals == userVals)
            compareResults = 0;

        switch ( MatchType )
        {
            case DTWAIN_CHECKDLLVERLESS:
                bMatchOk = (compareResults == -1);
            break;
            case DTWAIN_CHECKDLLVEREQUAL:
                bMatchOk = (compareResults == 0);
            break;
            case DTWAIN_CHECKDLLVERGREATER:
                bMatchOk = (compareResults == 1);
            break;
            case DTWAIN_CHECKDLLVERLESSEQ:
                bMatchOk = (compareResults == -1 || compareResults == 0);
            break;
            case DTWAIN_CHECKDLLVERGREATEREQ:
                bMatchOk = (compareResults == 1 || compareResults == 0);
            break;
            default:
                bMatchOk = (compareResults == 0);
            break;
        }
        LOG_FUNC_EXIT_NONAME_PARAMS(bMatchOk)
        CATCH_BLOCK(false)
    }


    LONG DLLENTRY_DEF DTWAIN_GetVersionString(LPTSTR lpszVer, LONG nLength)
    {
        LOG_FUNC_ENTRY_PARAMS((lpszVer, nLength))
        const LONG RetVal = CopyInfoToCString(GetVersionString(), lpszVer, nLength);
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((lpszVer))
        LOG_FUNC_EXIT_NONAME_PARAMS(RetVal)
        CATCH_BLOCK(-1)
    }

    LONG DLLENTRY_DEF DTWAIN_GetLibraryPath(LPTSTR lpszVer, LONG nLength)
    {
        LOG_FUNC_ENTRY_PARAMS((lpszVer, nLength))
    #ifdef _UNICODE
        const LONG RetVal = CopyInfoToCString(GetDTWAINDLLPath(), lpszVer, nLength);
    #else
        const auto [utf8Path, converted] =
            stringconversion::Convert_UTF16_To_UTF8(GetDTWAINDLLPath());
        const LONG RetVal = CopyInfoToCString(utf8Path, lpszVer, nLength);
    #endif
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((lpszVer))
        LOG_FUNC_EXIT_NONAME_PARAMS(RetVal)
        CATCH_BLOCK(-1)
    }

    LONG DLLENTRY_DEF DTWAIN_GetShortVersionString(LPTSTR lpszVer, LONG nLength)
    {
        LOG_FUNC_ENTRY_PARAMS((lpszVer, nLength))
        const LONG RetVal = CopyInfoToCString(GetDTWAINDLLVersionInfoStr(), lpszVer, nLength);
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((lpszVer))
        LOG_FUNC_EXIT_NONAME_PARAMS(RetVal)
        CATCH_BLOCK(-1)
    }

    LONG DLLENTRY_DEF DTWAIN_GetVersionInfo(LPTSTR lpszVer, LONG nLength)
    {
        LOG_FUNC_ENTRY_PARAMS((lpszVer, nLength))
        const LONG RetVal = CopyInfoToCString(GetVersionInfo(), lpszVer, nLength);
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((lpszVer))
        LOG_FUNC_EXIT_NONAME_PARAMS(RetVal)
        CATCH_BLOCK(-1)
    }

    LONG DLLENTRY_DEF DTWAIN_GetVersionCopyright(LPTSTR lpszVer, LONG nLength)
    {
        LOG_FUNC_ENTRY_PARAMS((lpszVer, nLength))
        const LONG RetVal = static_cast<LONG>(GetResourceString(IDS_DTWAIN_APPTITLE, lpszVer, nLength));
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((lpszVer))
        LOG_FUNC_EXIT_NONAME_PARAMS(RetVal)
        CATCH_BLOCK(-1)
    }

    LONG DLLENTRY_DEF DTWAIN_GetWindowsVersionInfo(LPTSTR lpszBuffer, LONG nMaxLen)
    {
        LOG_FUNC_ENTRY_PARAMS((lpszBuffer, nMaxLen))
        LONG RetVal = 0;
        auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE | DTWAIN_TEST_NOTHROW);
        if (pHandle)
        {
            if (pHandle->m_sWindowsVersionInfo.empty())
            {
                RetVal = CopyInfoToCString(GetWinVersion(), lpszBuffer, nMaxLen);
                if (lpszBuffer)
                    pHandle->m_sWindowsVersionInfo = lpszBuffer;
            }
            else
                RetVal = CopyInfoToCString(pHandle->m_sWindowsVersionInfo, lpszBuffer, nMaxLen);
        }
        else
            RetVal = CopyInfoToCString(GetWinVersion(), lpszBuffer, nMaxLen);
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((lpszBuffer))
        LOG_FUNC_EXIT_NONAME_PARAMS(RetVal)
        CATCH_BLOCK(-1)
    }
    }