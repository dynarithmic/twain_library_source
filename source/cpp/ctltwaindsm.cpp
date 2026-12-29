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
#include <algorithm>
#include "cppfunc.h"
#include "ctldtwainhandle.h"
#include "ctlstaticdata.h"
#include "ctlstringutils.h"
#include "ctlstringutilsx.h"
#include "ctltwainmanager.h"
#include "ctlwindowsimpl.h"
#include "errorcheck.h"
#include "ctltwaindsm.h"

#include "dtwstrfn.h"
using namespace dynarithmic;

namespace
{
    std::wstring CheckSearchOrderString(std::wstring str)
    {
        static std::set<wchar_t> setValidChars = {L'C', L'W', L'O', L'U', L'S'};
        std::set<wchar_t> setDuplicates;
        std::wstring strOut;
        basicstringutils::MakeUpperCase(str);
        std::copy_if(str.begin(), str.end(), std::back_inserter(strOut), [&](wchar_t ch)
            {
                bool isValidChar = false;
                if (!setDuplicates.count(ch))
                    isValidChar = setValidChars.count(ch);
                setDuplicates.insert(ch);
                return isValidChar;
            });
        return strOut;
    }
}

namespace dynarithmic
{
    bool SetDSMSearchOrderExImpl(LPCWSTR SearchOrderStr, LPCWSTR UserDirectory)
    {
        if (!SearchOrderStr)
            return false;
        std::wstring SearchOrder = SearchOrderStr;

        auto strValidString = CheckSearchOrderString(SearchOrder);
        auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE | DTWAIN_TEST_NOTHROW);
        if (!pHandle)
        {
            if (!strValidString.empty())
                CTL_StaticData::GetStartupDSMSearchOrder() = strValidString;
            if (UserDirectory && !basicstringutils::IsAllSpace(UserDirectory))
            {
                std::wstring userDir = WindowsAPIImplW::AddBackslashToDirectory(UserDirectory);
                CTL_StaticData::GetStartupDSMSearchOrderDir() = userDir;
            }
            else
                CTL_StaticData::GetStartupDSMSearchOrderDir() = {};
            return true;
        }
        else
        {
            if (!strValidString.empty())
            {
                std::wstring userDir;
                if (UserDirectory && !basicstringutils::IsAllSpace(UserDirectory))
                {
                    userDir = WindowsAPIImplW::AddBackslashToDirectory(UserDirectory);
                }

                pHandle->m_TwainDSMSearchOrderStr = strValidString;
                pHandle->m_TwainDSMUserDirectory = userDir;
                pHandle->m_TwainDSMSearchOrder = -1;
                CTL_StaticData::GetStartupDSMSearchOrder() =  strValidString;
                CTL_StaticData::GetStartupDSMSearchOrderDir() = userDir;
                return true;
            }
        }
        return false;
    }

    long GetDSMSearchOrderExImpl(LPWSTR SearchOrderStr, LPWSTR UserDirectory)
    {
        CopyInfoToCString(CTL_StaticData::GetStartupDSMSearchOrder(), SearchOrderStr, 6);
        LONG nSize = static_cast<LONG>(CTL_StaticData::GetStartupDSMSearchOrderDir().size() + 1);
        LONG retSize = CopyInfoToCString(CTL_StaticData::GetStartupDSMSearchOrderDir(), UserDirectory, nSize);
        return retSize;
    }

    std::wstring GetActiveDSMPathImpl()
    {
        return CTL_TwainAppMgr::GetDSMPath();
    }
}
extern "C"
{
    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_SetTwainDSM(LONG DSMType)
    {
        LOG_FUNC_ENTRY_PARAMS((DSMType))
        auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        BOOL sessionEnabled = pHandle->m_bSessionAllocated;
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return sessionEnabled; }, 
                                                  DTWAIN_ERR_ACTIVE_TWAINSESSION, false, FUNC_MACRO);
        #ifndef _WIN64
        pHandle->m_SessionStruct.m_bFallbackDSMToLegacy = false;
        if ( DSMType == DTWAIN_TWAINDSM_LEGACY || DSMType == DTWAIN_TWAINDSM_LATESTVERSION)
        {
            pHandle->m_SessionStruct.nSessionType = DSMType;
            pHandle->m_SessionStruct.DSMName = WIDEN(TWAINDLLVERSION_1);
        }
        else
        if ( DSMType == DTWAIN_TWAINDSM_VERSION2 || DSMType == DTWAIN_TWAINDSM_VERSION2FALLBACK)
        {
            pHandle->m_SessionStruct.nSessionType = DTWAIN_TWAINDSM_VERSION2;
            pHandle->m_SessionStruct.DSMName = WIDEN(TWAINDLLVERSION_2);
            if (DSMType == DTWAIN_TWAINDSM_VERSION2FALLBACK)
                pHandle->m_SessionStruct.m_bFallbackDSMToLegacy = true;
        }
        #else
        pHandle->m_SessionStruct.nSessionType = DTWAIN_TWAINDSM_VERSION2;
        pHandle->m_SessionStruct.DSMName = TWAINDLLVERSION_2;
        #endif
        LOG_FUNC_EXIT_NONAME_PARAMS(true)
        CATCH_BLOCK(false)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_SetDSMSearchOrder(LONG SearchOrder)
    {
        LOG_FUNC_ENTRY_PARAMS((SearchOrder))
        auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        pHandle->m_TwainDSMSearchOrder = SearchOrder;
        LOG_FUNC_EXIT_NONAME_PARAMS(true)
        CATCH_BLOCK(false)
    }

    LONG DLLENTRY_DEF DTWAIN_GetDSMSearchOrder(VOID_PROTOTYPE)
    {
        LOG_FUNC_ENTRY_PARAMS(())
        auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE | DTWAIN_TEST_NOTHROW);
        const LONG SearchOrder = pHandle->m_TwainDSMSearchOrder;
        LOG_FUNC_EXIT_NONAME_PARAMS(SearchOrder)
        CATCH_BLOCK(0)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_SetDSMSearchOrderEx(LPCTSTR SearchOrder, LPCTSTR UserDirectory)
    {
        LOG_FUNC_ENTRY_PARAMS((SearchOrder, UserDirectory))
        if (!SearchOrder)
            LOG_FUNC_EXIT_NONAME_PARAMS(FALSE)

        #ifdef _UNICODE
        bool bRetVal = SetDSMSearchOrderExImpl(SearchOrder, UserDirectory);
        #else
        bool bRetVal = SetDSMSearchOrderExImpl(stringconversion::Convert_Ansi_To_Wide(SearchOrder).c_str(), 
                                               UserDirectory?stringconversion::Convert_Ansi_To_Wide(UserDirectory).c_str():nullptr);
        #endif
        LOG_FUNC_EXIT_NONAME_PARAMS(bRetVal)
        CATCH_BLOCK(false)
    }

    LONG DLLENTRY_DEF DTWAIN_GetDSMSearchOrderEx(LPTSTR SearchOrder, LPTSTR UserDirectory)
    {
        LOG_FUNC_ENTRY_PARAMS((SearchOrder, UserDirectory))

#ifdef _UNICODE
            long retSize = GetDSMSearchOrderExImpl(SearchOrder, UserDirectory);
#else
            long retSize = DTWAIN_GetDSMSearchOrderExA(SearchOrder, UserDirectory);
#endif            
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((SearchOrder, UserDirectory))
        LOG_FUNC_EXIT_NONAME_PARAMS(retSize)
        CATCH_BLOCK(DTWAIN_FAILURE1)
    }

    LONG DLLENTRY_DEF DTWAIN_GetDSMFullName(LONG DSMType, LPTSTR szDLLName, LONG nMaxLen, LPLONG pWhichSearch)
    {
        LOG_FUNC_ENTRY_PARAMS((DSMType, szDLLName, nMaxLen, pWhichSearch))
        std::wstring sName;
        if ( DSMType == DTWAIN_TWAINDSM_LEGACY )
            sName = WIDEN(TWAINDLLVERSION_1);
        else
            sName = WIDEN(TWAINDLLVERSION_2);

        std::wstring sPath;
        std::wstring* strToSet = &sPath;
        auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE | DTWAIN_TEST_NOTHROW);
        if (pHandle)
        {
            if (DSMType == DTWAIN_TWAINDSM_LEGACY &&
                pHandle->m_bSessionAllocated &&
                pHandle->m_SessionStruct.nSessionType == DSMType)
            {
                strToSet = &pHandle->m_strTWAINPath;
            }
            else
            if (IsTwainDSM2(DSMType) && 
                IsTwainDSM2(pHandle->m_SessionStruct.nSessionType) &&
                pHandle->m_bSessionAllocated)
            {
                strToSet = &pHandle->m_strTWAINPath2;
            }
        
            if ( pWhichSearch )
                *pWhichSearch = pHandle->m_nTwainPathLocation;
        }
        if ( strToSet->empty() )
            *strToSet = CTL_TwainAppMgr::GetTwainDirFullName(sName.c_str(), pWhichSearch);

        const size_t nBytes = strToSet->length();
        if ( nBytes == 0)
            LOG_FUNC_EXIT_NONAME_PARAMS(0)
        LONG nTotalBytes;
        if ( !szDLLName )
        {
            nTotalBytes = static_cast<LONG>(strToSet->length() + 1);
            LOG_FUNC_EXIT_NONAME_PARAMS(nTotalBytes)
        }

        std::wstring sDLLName = *strToSet;
        #ifdef _UNICODE
        nTotalBytes = CopyInfoToCString(sDLLName, szDLLName, nMaxLen);
        #else
        auto sTemp = stringconversion::Convert_Wide_To_Ansi(sDLLName);
        nTotalBytes = CopyInfoToCString(sTemp, szDLLName, nMaxLen);
        #endif
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((szDLLName, pWhichSearch))
        LOG_FUNC_EXIT_NONAME_PARAMS(nTotalBytes)
        CATCH_BLOCK(0)
    }

    LONG DLLENTRY_DEF DTWAIN_GetActiveDSMPath(LPTSTR szDLLName, LONG nMaxLen)
    {
        LOG_FUNC_ENTRY_PARAMS((szDLLName, nMaxLen))
        VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        #ifdef _UNICODE
            auto retVal = DTWAIN_GetActiveDSMPathW(szDLLName, nMaxLen);
        #else
            auto retVal = DTWAIN_GetActiveDSMPathA(szDLLName, nMaxLen);
        #endif
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((szDLLName))
        LOG_FUNC_EXIT_NONAME_PARAMS(retVal)
        CATCH_BLOCK(-1)
    }

    LONG DLLENTRY_DEF DTWAIN_GetActiveDSMVersionInfo(LPTSTR szDLLInfo, LONG nMaxLen)
    {
        LOG_FUNC_ENTRY_PARAMS((szDLLInfo, nMaxLen))
        VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        auto retVal = CopyInfoToCString(CTL_TwainAppMgr::GetDSMVersionInfo(), szDLLInfo, nMaxLen);
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((szDLLInfo))
        LOG_FUNC_EXIT_NONAME_PARAMS(retVal)
        CATCH_BLOCK(-1)
    }
}