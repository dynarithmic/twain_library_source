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
#include "ctlresourcestring.h"
#include "cppfunc.h"
#include <errorcheck.h>
#include "ctldtwainhandle.h"

using namespace dynarithmic;
namespace stringutils = basicstringutils;

namespace
{
    std::pair<bool, int> GenericResourceLoader(CTL_TwainDLLHandle* pHandle, LPCTSTR sLangDLL, bool bClear)
    {
        const std::string sLangDLLString = stringconversion::Convert_NativePtr_To_Ansi(sLangDLL);
        // Add the resource to the registry.  This also tests to ensure resource file exists
        auto exists = pHandle->AddResourceToRegistry(sLangDLLString.c_str(), bClear);

        // Check if resource file exists
        if (!exists.first->second)
        {
            pHandle->RemoveResourceFromRegistry(sLangDLLString.c_str());
            return { false, DTWAIN_ERR_LANGRESOURCE_FILEOPEN };
        }
        std::pair<bool, int> bRet = LoadLanguageResourceA(sLangDLLString.c_str(), pHandle->GetResourceRegistry(), bClear);
        if (!bRet.first)
        {
            pHandle->RemoveResourceFromRegistry(sLangDLLString.c_str());
        }
        return bRet;
    }

    int SetJXLComponent(CTL_TwainDLLHandle* pHandle, const wchar_t* szPath)
    {
        auto& jxlLoader = CTL_StaticData::GetJPEGXLLoader();

        // Reject changes after JPEG XL has been loaded.
        if ( jxlLoader.IsLoaded() )
            return DTWAIN_ERR_JXL_ALREADYLOADED;

        auto& jxlPath = CTL_StaticData::GetComponentPath(DTWAIN_COMPONENT_JPEGXL);

        std::wstring sPath;
        if (szPath)
        {
            sPath = szPath;
        }

        std::filesystem::path directory(sPath);

        // An empty path is valid and means default Windows DLL search.
        if (!directory.empty())
        {
            if (!directory.is_absolute())
            {
                return DTWAIN_ERR_INVALID_PATH;
            }

            try
            {
                if (!std::filesystem::is_directory(directory))
                {
                    return DTWAIN_ERR_INVALID_PATH;
                }
            }
            catch (std::exception& ex)
            {
                auto what = ex.what();
                OutputDebugStringA(what);
            }
        }

        // Save the directory for the JPEG XL loader.
        jxlPath = directory.wstring();
        return DTWAIN_NO_ERROR;
    }

    std::pair<bool, int> ReloadLanguageResource(CTL_TwainDLLHandle* pHandle, LPCTSTR language)
    {
        auto& resourceCache = CTL_StaticData::GetAllLanguagesResourceMap();

        // Preserve the existing cached resources, if any.
        std::string sLanguage = stringconversion::Convert_NativePtr_To_Ansi(language);
        auto oldResources = resourceCache.extract(sLanguage);

        // Load the resource file.
        std::pair<bool, int> bRet = { false, DTWAIN_ERR_LANGRESOURCENOTLOADED };
        try
        {
            bRet = GenericResourceLoader(pHandle, language, true);
        }
        catch (...)
        {}

        if (!bRet.first)
        {
            // Remove any partially loaded resources.
            resourceCache.erase(sLanguage);

            // Restore the previous resources, if any.
            resourceCache.insert(std::move(oldResources));
        }
        return bRet;
    }
}

namespace dynarithmic
{
    bool SetComponentPathImpl(LONG nComponent, LPCWSTR szPath)
    {
        LOG_FUNC_ENTRY_PARAMS((nComponent, szPath))
        auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        bool bRet = IsValidComponent(nComponent);
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] {return !bRet; }, DTWAIN_ERR_INVALID_PARAM, -1, FUNC_MACRO);
        LPCWSTR szPathToUse = szPath;
        if (!szPath)
            szPathToUse = {};
        std::wstring sPathToUse = szPathToUse;
        auto retValue = SetComponentPath(pHandle, nComponent, sPathToUse);
        pHandle->m_lLastError = retValue.second;
        LOG_FUNC_EXIT_PARAMS(retValue.first)
        CATCH_BLOCK(FALSE)
    }

    LONG GetResourceStringInternal(LONG resourceID, LPTSTR lpszBuffer, LONG nMaxLen)
    {
        auto actualResourceID = std::abs(resourceID);
        CTL_StringType sCopy;
        size_t nBytes = GetResourceStringA(static_cast<UINT>(actualResourceID), nullptr, DTWAIN_USERRES_MAXSIZE);
        if (nBytes == 0)
        {
            // Copy the error number to the buffer if we haven't been able to find the 
            // resource string
            sCopy = stringutils::ToString(resourceID);
            if (resourceID != DTWAIN_ERR_WIN32_ERROR)
                return CopyInfoToCString(sCopy, lpszBuffer, nMaxLen);
        }
        nBytes = DTWAIN_USERRES_MAXSIZE;
        resourceID = actualResourceID;

        size_t nAdditionalBytes = 0;
        auto& extraInfoMap = CTL_StaticData::GetExtraErrorInfoMap();
        std::string extraTemp;
        auto iter = extraInfoMap.find(resourceID);
        if (iter != extraInfoMap.end())
        {
            extraTemp = stringconversion::Convert_UTF16_To_UTF8(iter->second).first;
            nAdditionalBytes += extraTemp.size();
        }

        std::vector<char> szTemp(nBytes, 0);
        GetResourceStringA(static_cast<UINT>(resourceID), szTemp.data(), static_cast<LONG>(nBytes));
        if (nAdditionalBytes > 0)
        {
            while (!szTemp.empty() && szTemp.back() == 0)
                szTemp.pop_back();
            szTemp.push_back(' ');
            szTemp.push_back('-');
            szTemp.push_back(' ');
            szTemp.insert(szTemp.end(), extraTemp.begin(), extraTemp.end());
            szTemp.push_back(0);
        }
        #if _UNICODE
        // We need to convert the error string to UTF16 for wide buffer
        auto utf16String = stringconversion::Convert_UTF8_To_UTF16(szTemp.data()).first;
        if (!utf16String.empty())
            sCopy += utf16String;
        else
            sCopy += stringconversion::Convert_Ansi_To_Native(szTemp.data(), szTemp.size());
        #else
        sCopy += stringconversion::Convert_Ansi_To_Native(szTemp.data(), szTemp.size());
        #endif
        return CopyInfoToCString(sCopy, lpszBuffer, nMaxLen);
    }

    std::pair<bool, int> SetComponentPath(CTL_TwainDLLHandle* pHandle, int nComponent, const std::wstring& szPathToUse)
    {
        switch (nComponent)
        {
            case DTWAIN_COMPONENT_JPEGXL:
            {
                auto retValue = SetJXLComponent(pHandle, szPathToUse.c_str());
                return { retValue == DTWAIN_NO_ERROR, retValue };
            }
            break;
            case DTWAIN_COMPONENT_RESOURCES:
            {
                DTWAIN_SetResourcePathW(szPathToUse.c_str());
                return { true, DTWAIN_NO_ERROR };
            }
            break;
            case DTWAIN_COMPONENT_TRANSYMOCR:
            {
                CTL_StaticData::GetComponentPath(nComponent) = szPathToUse;
                return { true, DTWAIN_NO_ERROR };
            }
            break;
        }
        return { true, DTWAIN_NO_ERROR };
    }

    bool SetResourcePathImpl(LPCWSTR ResourcePath)
    {
        LOG_FUNC_ENTRY_PARAMS((ResourcePath))
        auto& resourceStr = CTL_StaticData::GetResourcePath();
        if (ResourcePath)
            resourceStr = ResourcePath;
        else
            resourceStr = {};
        if (!DTWAIN_IsInitialized())
            CTL_StaticData::GetPersistentResourcePath() = resourceStr;
        else
            CTL_StaticData::GetComponentPath(DTWAIN_COMPONENT_RESOURCES) = resourceStr;
        LOG_FUNC_EXIT_NONAME_PARAMS(TRUE)
        CATCH_BLOCK(false)
    }

    std::pair<int, std::wstring> GetComponentPathImpl(int nComponent)
    {
        bool bRet = IsValidComponent(nComponent);
        if (IsValidComponent(nComponent))
            return { DTWAIN_NO_ERROR, CTL_StaticData::GetComponentPath(nComponent) };
        return { DTWAIN_ERR_INVALID_PARAM, {} };
    }
}

extern "C"
{
    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_LoadCustomStringResources(LPCTSTR sLanguage)
    {
        LOG_FUNC_ENTRY_PARAMS((sLanguage))
        auto bRet = DTWAIN_LoadCustomStringResourcesEx(sLanguage, false);
        LOG_FUNC_EXIT_NONAME_PARAMS(bRet)
        CATCH_BLOCK(false)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_LoadCustomStringResourcesEx(LPCTSTR sLanguage, DTWAIN_BOOL bClear)
    {
        LOG_FUNC_ENTRY_PARAMS((sLanguage, bClear))
        auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] 
                { return (!sLanguage || basicstringutils::IsAllSpace(sLanguage)); }, 
                DTWAIN_ERR_BLANKNAMEDETECTED, false, FUNC_MACRO);

        // Make sure resource name is lower case
        CTL_StringType sLangNameNormalized = sLanguage;
        sLangNameNormalized = basicstringutils::LowerCase(sLangNameNormalized);

        std::pair<bool, int> bRet = { false, DTWAIN_ERR_LANGRESOURCENOTLOADED };
        if ( bClear )
        {
            // Reload resource or add new resource if not loaded
            bRet = ReloadLanguageResource(pHandle, sLangNameNormalized.c_str());
        }
        else
        {
            // Add new resource if already loaded.  If resource already loaded, do nothing
            bRet = GenericResourceLoader(pHandle, sLangNameNormalized.c_str(), false);
        }
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] {return !bRet.first; }, bRet.second, false, FUNC_MACRO);
        LOG_FUNC_EXIT_NONAME_PARAMS(bRet.first)
        CATCH_BLOCK(false)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_UnloadCustomStringResources(LPCTSTR sLanguage)
    {
        LOG_FUNC_ENTRY_PARAMS((sLanguage))
        auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] 
                { return (!sLanguage || basicstringutils::IsAllSpace(sLanguage)); }, 
                DTWAIN_ERR_BLANKNAMEDETECTED, false, FUNC_MACRO);

        // Make sure resource name is lower case
        std::string sLangNameNormalized = stringconversion::Convert_NativePtr_To_Ansi(sLanguage);
        sLangNameNormalized = basicstringutils::LowerCase(sLangNameNormalized);

        // Do not unload the current resource
        auto& currentinfo = CTL_StaticData::GetGeneralResourceInfo();
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] 
                { return (currentinfo.sResourceName == sLangNameNormalized) || currentinfo.bIsFromRC; }, 
                    DTWAIN_ERR_LANGRESOURCEINUSE, false, FUNC_MACRO);

        // See if resource exists
        auto& resourceCache = CTL_StaticData::GetAllLanguagesResourceMap();
        auto iter = resourceCache.find(sLangNameNormalized);
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] 
                { return iter == resourceCache.end(); }, 
                    DTWAIN_ERR_LANGRESOURCENOTLOADED, false, FUNC_MACRO);

        // Unload the resource
        resourceCache.extract(sLangNameNormalized);
        LOG_FUNC_EXIT_NONAME_PARAMS(TRUE)
        CATCH_BLOCK(false)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_LoadLanguageResource(LONG nLanguage)
    {
        LOG_FUNC_ENTRY_PARAMS((nLanguage))
        LPCTSTR pLanguage;
        VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        switch(nLanguage)
        {
            case DTWAIN_RES_ENGLISH:
                pLanguage = _T("english");
                break;
            case DTWAIN_RES_FRENCH:
                pLanguage = _T("french");
                break;
            case DTWAIN_RES_SPANISH:
                pLanguage = _T("spanish");
                break;
            case DTWAIN_RES_GERMAN:
                pLanguage = _T("german");
                break;
            case DTWAIN_RES_DUTCH:
                pLanguage = _T("dutch");
                break;
            case DTWAIN_RES_ITALIAN:
                pLanguage = _T("italian");
                break;
            default:
                LOG_FUNC_EXIT_NONAME_PARAMS(false)
        }

        // Add the resource to the registry.
        const DTWAIN_BOOL bRet = DTWAIN_LoadCustomStringResources(pLanguage);
        LOG_FUNC_EXIT_NONAME_PARAMS(bRet)
        CATCH_BLOCK(false)
    }

    LONG DLLENTRY_DEF  DTWAIN_GetCurrentCustomResourceName(LPTSTR lpszOut, LONG nMaxLen)
    {
        LOG_FUNC_ENTRY_PARAMS((lpszOut, nMaxLen))
        VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        auto actualString = stringconversion::Convert_Ansi_To_Native(CTL_StaticData::GetCurrentLanguageResourceKey());
        auto numChars = CopyInfoToCString(actualString, lpszOut, nMaxLen);
        LOG_FUNC_EXIT_NONAME_PARAMS(numChars)
        CATCH_BLOCK(0)
    }

    LONG DLLENTRY_DEF  DTWAIN_GetResourceString(LONG ResourceID, LPTSTR lpszBuffer, LONG nMaxLen)
    {
        LOG_FUNC_ENTRY_PARAMS((ResourceID, lpszBuffer, nMaxLen))
        #ifdef _UNICODE
        auto nTotalBytes = DTWAIN_GetResourceStringW(ResourceID, lpszBuffer, nMaxLen);
        #else
        auto nTotalBytes = DTWAIN_GetResourceStringA(ResourceID, lpszBuffer, nMaxLen);
        #endif
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((lpszBuffer))
        LOG_FUNC_EXIT_NONAME_PARAMS(nTotalBytes)
        CATCH_BLOCK(0)
    }

    LONG DLLENTRY_DEF  DTWAIN_GetErrorString(LONG lError, LPTSTR lpszBuffer, LONG nMaxLen)
    {
        LOG_FUNC_ENTRY_PARAMS((lError, lpszBuffer, nMaxLen))
        #ifdef _UNICODE
        auto nTotalBytes = DTWAIN_GetErrorStringW(lError, lpszBuffer, nMaxLen);
        #else
        auto nTotalBytes = DTWAIN_GetErrorStringA(lError, lpszBuffer, nMaxLen);
        #endif
//        auto nTotalBytes = GetResourceStringInternal(lError, lpszBuffer, nMaxLen);
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((lpszBuffer))
        LOG_FUNC_EXIT_NONAME_PARAMS(nTotalBytes)
        CATCH_BLOCK(0)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_SetResourcePath(LPCTSTR ResourcePath)
    {
        LOG_FUNC_ENTRY_PARAMS((ResourcePath))
        #ifdef _UNICODE
        auto bRet = DTWAIN_SetResourcePathW(ResourcePath);
        #else
        auto bRet = DTWAIN_SetResourcePathA(ResourcePath);
        #endif
        LOG_FUNC_EXIT_NONAME_PARAMS(TRUE)
        CATCH_BLOCK(false)
    }

    LONG DLLENTRY_DEF DTWAIN_GetConstantFromTwainName(LPCTSTR lpszBuffer)
    {
        LOG_FUNC_ENTRY_PARAMS((lpszBuffer))
        VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        auto badValue = std::numeric_limits<LONG>::min();
        auto retVal = CTL_StaticData::GetIDFromTwainName(stringconversion::Convert_NativePtr_To_Ansi(lpszBuffer));
        LOG_FUNC_EXIT_NONAME_PARAMS(retVal.first ? static_cast<LONG>(retVal.second) : badValue)
        CATCH_BLOCK(std::numeric_limits<LONG>::min())
    }

    LONG DLLENTRY_DEF DTWAIN_GetTwainNameFromConstant(LONG lConstantType, LONG lTwainConstant, LPTSTR lpszOut, LONG nSize)
    {
        LOG_FUNC_ENTRY_PARAMS((lConstantType, lTwainConstant, lpszOut, nSize))
        VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        auto ret = CTL_StaticData::GetTwainNameFromConstant(lConstantType, lTwainConstant);
        if (!ret.first)
        {
            LOG_FUNC_EXIT_DEREFERENCE_POINTERS((lpszOut))
            LOG_FUNC_EXIT_NONAME_PARAMS(DTWAIN_FAILURE1)
        }
        auto numChars = CopyInfoToCString(ret.second, lpszOut, nSize);
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((lpszOut))
        LOG_FUNC_EXIT_NONAME_PARAMS(numChars)
        CATCH_BLOCK(-1)
    }

    LONG DLLENTRY_DEF DTWAIN_GetTwainNameFromConstantEx(LONG lConstantType, LONG lTwainConstant, LPTSTR lpszOut, LONG nSize)
    {
        LOG_FUNC_ENTRY_PARAMS((lConstantType, lTwainConstant, lpszOut, nSize))
        VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        auto ret = CTL_StaticData::GetTwainNameFromConstant(lConstantType, lTwainConstant);
        auto numChars = CopyInfoToCString(ret.second, lpszOut, nSize);
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((lpszOut))
        LOG_FUNC_EXIT_NONAME_PARAMS(numChars)
        CATCH_BLOCK(0)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_SetComponentPath(LONG nComponent, LPCTSTR szPath)
    {
        LOG_FUNC_ENTRY_PARAMS((szPath))
        auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        #ifdef _UNICODE
        auto bRet = DTWAIN_SetComponentPathW(nComponent, szPath);
        #else
        auto bRet = DTWAIN_SetComponentPathA(nComponent, szPath);
        #endif
        LOG_FUNC_EXIT_PARAMS(bRet);
        CATCH_BLOCK(FALSE)
    }


    LONG DLLENTRY_DEF DTWAIN_GetComponentPath(LONG nComponent, LPTSTR lpszOut, LONG nMaxLen)
    {
        LOG_FUNC_ENTRY_PARAMS((lpszOut, nMaxLen))
        #ifdef _UNICODE
        auto numChars = DTWAIN_GetComponentPathW(nComponent, lpszOut, nMaxLen);
        #else
        auto numChars = DTWAIN_GetComponentPathA(nComponent, lpszOut, nMaxLen);
        #endif
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((lpszOut))
        LOG_FUNC_EXIT_NONAME_PARAMS(numChars)
        CATCH_BLOCK(-1)
    }


}