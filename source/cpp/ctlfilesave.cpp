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
#include "ctlfilesave.h"
#include "cppfunc.h"
#include "ctldtwainhandle.h"
#include "ctlstaticdata.h"
#include "ctltwaindllhandle.h"

namespace dynarithmic
{
    std::wstring PromptForFileName(CTL_TwainDLLHandle* pHandle, CTL_TwainFileFormatEnum nFileAcquireType)
    {
        std::wstring szFilter;
        LPCWSTR szExt = nullptr;

        auto& filesaveMap = CTL_StaticData::GetFileSaveMap();
        const auto it = filesaveMap.find(nFileAcquireType);
        if (it != filesaveMap.end())
        {
            szFilter = it->second.GetTotalFilter();
            szExt = it->second.GetExtension().c_str();
        }
        else
        {
            std::wostringstream strm;
            strm << nFileAcquireType << L" format";
            szFilter = strm.str();
            szFilter.append(L"*\0\0", 3);
            szExt = L".";
        }
#ifdef _WIN32
        wchar_t szFile[1024] = {};
        // prompt for filename
        OPENFILENAMEW ofn = {};
        OPENFILENAMEW* pOfn = &ofn;

        if (pHandle->m_pofn)
            pOfn = pHandle->m_pofn.get();
        szFile[0] = 0;
        pOfn->lStructSize = sizeof(OPENFILENAMEW);
        const auto sTitle = pHandle->m_CustomPlacement.sTitle;
        auto sTitleAnsi = sTitle;
        std::wstring sActualTitle;
        if (pOfn == &ofn)
        {
            pOfn->hwndOwner = nullptr;
            pOfn->lpstrFilter = szFilter.data();
            pOfn->lpstrFile = szFile;
            pOfn->nMaxFile = sizeof szFile - 5;
            pOfn->Flags = OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY |
                OFN_NOREADONLYRETURN | OFN_EXPLORER;
            if (pHandle->m_CustomPlacement.nOptions != 0)
            {
                pOfn->lpfnHook = pHandle->m_pSaveAsDlgProc;
                pOfn->Flags |= OFN_ENABLEHOOK;
                pOfn->lCustData = reinterpret_cast<LPARAM>(&pHandle->m_CustomPlacement);
                if (!sTitleAnsi.empty())
                {
                    sActualTitle = sTitleAnsi;
                    pOfn->lpstrTitle = sActualTitle.c_str();
                }
            }
        }

        if (!GetSaveFileNameW(pOfn))
        {
            return {};                    // user canceled dialog
        }

        // supply default extension - GetOpenFileName doesn't seem to do it!
        int nExt = pOfn->nFileExtension;
        std::wstring szOutFile = szFile;
        if (nExt && !szFile[nExt])
        {
            // no extension
            szOutFile += szExt;
        }
        return szOutFile;
#else
        return {};
#endif
    }
}

using namespace dynarithmic;

extern "C"
{
    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_SetFileSavePos(HWND hWndParent, LPCTSTR szTitle, LONG xPos, LONG yPos, LONG nFlags)
    {
        LOG_FUNC_ENTRY_PARAMS((hWndParent, szTitle, xPos, yPos, nFlags))
        // See if DLL Handle exists
        auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        if (nFlags & DTWAIN_DLG_CLEAR_PARAMS)
            pHandle->m_CustomPlacement.nOptions = 0;
        else
        {
            pHandle->m_CustomPlacement.xpos = xPos;
            pHandle->m_CustomPlacement.ypos = yPos;
            pHandle->m_CustomPlacement.nOptions = nFlags;
            pHandle->m_CustomPlacement.hWndParent = hWndParent;
            if (szTitle)
                pHandle->m_CustomPlacement.sTitle = stringconversion::Convert_NativePtr_To_Wide(szTitle);
            else
                pHandle->m_CustomPlacement.sTitle.clear();
        }
        LOG_FUNC_EXIT_NONAME_PARAMS(true)
        CATCH_BLOCK(false)
    }


    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_SetCustomFileSave(OPENFILENAMEW* lpOpenFileName)
    {
        LOG_FUNC_ENTRY_PARAMS((lpOpenFileName))
        // See if DLL Handle exists
        auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);

        pHandle->m_pofn = std::make_unique<OPENFILENAMEW>();
        memcpy(pHandle->m_pofn.get(), lpOpenFileName, sizeof(OPENFILENAMEW));
        LOG_FUNC_EXIT_NONAME_PARAMS(true)
        CATCH_BLOCK(false)
    }
}



