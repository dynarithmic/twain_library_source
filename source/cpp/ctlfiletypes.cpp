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
#include "ctlstringutilsx.h"
#include "ctldtwainhandle.h"
#include "ctlstaticdata.h"
#include "ctltwaindllhandle.h"
#include "ctlarray.h"
#include "errorcheck.h"
#include "iohandler_jpegxl.h"
using namespace dynarithmic;

namespace
{
    DTWAIN_ARRAY GetFileTypes(CTL_TwainDLLHandle* pHandle, int nType)
    {
        constexpr std::array<std::wstring_view, 3> sNames = { L"", L"-Single", L"-Multi" };
        DTWAIN_ARRAY aFileTypes = CreateArrayFromFactory(pHandle, DTWAIN_ARRAYLONG, 0).second;
        if (aFileTypes)
        {
            auto& availableFileTypes = CTL_StaticData::GetAvailableFileFormatsMap();
            auto& factory = pHandle->m_ArrayFactory;
            for (auto& pr : availableFileTypes)
            {
                auto val = pr.first;
                bool isSuffix = basicstringutils::EndsWith<std::wstring>(pr.second.m_formatName, sNames[nType].data());
                if (isSuffix)
                    factory->add_to_back(aFileTypes, &val, 1);
            }
        }
        return aFileTypes;
    }

    std::wstring GetFileTypeExtensionsInternal(int nType)
    {
        const auto& availableFileTypes = CTL_StaticData::GetAvailableFileFormatsMap();
        const auto iter = availableFileTypes.find(nType);
        if (iter != availableFileTypes.end())
            return basicstringutils::Join<std::wstring>(iter->second.m_vExtensions, L"|");
        return {};
    }

    std::wstring GetFileTypeNameInternal(int nType)
    {
        const auto& availableFileTypes = CTL_StaticData::GetAvailableFileFormatsMap();
        const auto iter = availableFileTypes.find(nType);
        if (iter != availableFileTypes.end())
            return iter->second.m_formatName;
        return{};
    }

    template <typename Fn>
    LONG GetFileTypeInfo(Fn infoFn, int nType, LPCWSTR lpszName, LONG nMaxLen)
    {
        LONG realLen = -1;
        std::string str = infoFn(nType);
        if (!str.empty())
        {
            const CTL_StringType str2 = stringconversion::Convert_Ansi_To_Native(str, str.size());
            realLen = CopyInfoToCString(str2, lpszName, nMaxLen);
        }
        return realLen;
    }
}
extern "C"
{
    LONG DLLENTRY_DEF DTWAIN_GetFileTypeName(LONG nType, LPTSTR lpszName, LONG nMaxLen)
    {
        LOG_FUNC_ENTRY_PARAMS((nType, lpszName, nMaxLen))
        VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        auto sTypeName = stringconversion::Convert_Wide_To_Native(GetFileTypeNameInternal(nType));
        auto nRetVal = CopyInfoToCString(sTypeName, lpszName, nMaxLen);
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((lpszName))
        LOG_FUNC_EXIT_NONAME_PARAMS(nRetVal)
        CATCH_BLOCK(-1)
    }

    LONG DLLENTRY_DEF DTWAIN_GetFileTypeExtensions(LONG nType, LPTSTR lpszName, LONG nMaxLen)
    {
        LOG_FUNC_ENTRY_PARAMS((nType, lpszName, nMaxLen))
        VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        auto sTypeName = stringconversion::Convert_Wide_To_Native(GetFileTypeExtensionsInternal(nType));
        auto nRetVal = CopyInfoToCString(sTypeName, lpszName, nMaxLen);
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((lpszName))
        LOG_FUNC_EXIT_NONAME_PARAMS(nRetVal)
        CATCH_BLOCK(-1)
    }

    DTWAIN_ARRAY DLLENTRY_DEF DTWAIN_EnumSupportedFileTypes(VOID_PROTOTYPE)
    {
        LOG_FUNC_ENTRY_PARAMS(())
        auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        LOG_FUNC_EXIT_NONAME_PARAMS(GetFileTypes(pHandle, 0))
        CATCH_BLOCK(nullptr)
    }

    DTWAIN_ARRAY DLLENTRY_DEF DTWAIN_EnumSupportedMultiPageFileTypes(VOID_PROTOTYPE)
    {
        LOG_FUNC_ENTRY_PARAMS(())
        auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        LOG_FUNC_EXIT_NONAME_PARAMS(GetFileTypes(pHandle, 2))
        CATCH_BLOCK(nullptr)
    }

    DTWAIN_ARRAY DLLENTRY_DEF DTWAIN_EnumSupportedSinglePageFileTypes(VOID_PROTOTYPE)
    {
        LOG_FUNC_ENTRY_PARAMS(())
        auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        LOG_FUNC_EXIT_NONAME_PARAMS(GetFileTypes(pHandle, 1))
        CATCH_BLOCK(nullptr)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_IsFileTypeSupported(LONG fileType)
    {
        LOG_FUNC_ENTRY_PARAMS((fileType))
        auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        BOOL bRet = FALSE;
        LONG nError = DTWAIN_NO_ERROR;
        switch (fileType)
        {
            case DTWAIN_JPEGXL:
            {
                CTL_JPegXLIOHandler ioHandler{};
                bRet = ioHandler.IsJxlAvailable();
                if (!bRet)
                    nError = DTWAIN_ERR_JXL_NOTAVAILABLE;
            }
            break;
            case DTWAIN_TEXT:
            case DTWAIN_TEXTMULTI:
            {
                bRet = !pHandle->m_OCRInterfaceArray.empty();
                if (!bRet)
                    nError = DTWAIN_ERR_OCR_NOTACTIVE;
            }
            break;
            default:
            {
                auto& availableFileTypes = CTL_StaticData::GetAvailableFileFormatsMap();
                auto iter = availableFileTypes.find(fileType);
                bRet = (iter != availableFileTypes.end());
                if (!bRet)
                    nError = DTWAIN_ERR_FILE_FORMAT;
            }
        }
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return nError != DTWAIN_NO_ERROR; }, nError, FALSE, FUNC_MACRO);
        LOG_FUNC_EXIT_NONAME_PARAMS(bRet)
        CATCH_BLOCK(FALSE)
    }
}
