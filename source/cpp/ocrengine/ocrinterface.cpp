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
#include "ctliface.h"
#include "transym_ocrinterface.h"
#include "tesseract_ocrinterface.h"
#include "errorcheck.h"
#include "ctlstringdefs.h"
#include "ctlstringutilsx.h"
#include "ctldtwainhandle.h"
#include "dtwainx.h"
#include "capconst.h"
#include "ctltwainlogging.h"

#ifdef _MSC_VER
#pragma warning (disable:4505)
#endif

using namespace dynarithmic;

namespace
{
    // OCR routines
    bool OCREngineExists(CTL_TwainDLLHandle* pHandle, OCREngine* pEngine)
    {
        auto iter = std::find_if(pHandle->m_OCRInterfaceArray.begin(),
            pHandle->m_OCRInterfaceArray.end(),
            [&](auto& curEngine) { return curEngine.get() == pEngine; });

        return iter != pHandle->m_OCRInterfaceArray.end();
    }

    bool OCRIsActive(const OCREngine* pEngine)
    {
        return pEngine->IsActivated();
    }

    LONG GetOCRTextSupport(OCREngine* pEngine, LONG fileType, LONG pixelType, LONG bitDepth);

    using OCRFactory = OCREnginePtr (*)(CTL_TwainDLLHandle*);

    struct OCREngineFactory
    {
        LPCWSTR name;
        OCRFactory create;
    };

    template <typename T>
    OCREnginePtr CreateOCREngine(CTL_TwainDLLHandle* h)
    {
        auto ptr = std::make_unique<T>(h);
        return std::move(ptr);
    }
}

namespace dynarithmic
{
    bool LoadOCRInterfaces(CTL_TwainDLLHandle *pHandle)
    {
        bool anyLogFlags = CTL_StaticData::GetLogFilterFlags() != 0;

        pHandle->m_OCRProdNameToEngine.clear();

        const std::array<OCREngineFactory, 2> OCRFactories =
        {{
            { L"Transym OCR",   &CreateOCREngine<TransymOCR> },
            { L"Tesseract OCR", &CreateOCREngine<TesseractOCR> }
        }};

        for (const auto& factory: OCRFactories)
        {
            try
            {
                auto pInterface = factory.create(pHandle);

                if (pInterface && pInterface->IsInitialized())
                {
                    pInterface->SetOCRVersionIdentity();
                    pHandle->m_OCRProdNameToEngine.insert({ pInterface->GetProductName(), pInterface.get() });
                    pHandle->m_OCRInterfaceArray.push_back(std::move(pInterface));
                }
                else
                {
                    std::wstring sMsg = GetResourceStringFromMapW(DTWAIN_ERR_OCR_LOADFAILURE) +  
                                        L" " + basicstringutils::QuoteString<std::wstring>(factory.name);
                    if (pInterface)
                    {
                        auto loadInfo = pInterface->GetLoadingInfo();
                        sMsg += L"\nError Number: " + std::to_wstring(loadInfo.m_lastError);
                        sMsg += L" (" + LogWin32ErrorW(loadInfo.m_lastError) + L")";
                        sMsg += L"\nFailing Function: " + loadInfo.m_failedFunction;
                    }
                    else
                    {
                        sMsg += L"\nError Number: Unknown";
                        sMsg += L"\nFailing Function: Unknown";
                    }
                    if (anyLogFlags)
                        LogWriterUtils::WriteMultiLineInfoIndentedW(sMsg,L"\n");
                    else
                        OutputDebugStringW(sMsg.c_str());
                }
            }
            catch (const DTWAINException& ex)
            {
                if (anyLogFlags)
                {
                    std::wstring sMsg = L"Could not load OCR Engine: ";
                    sMsg += factory.name;
                    LogWriterUtils::WriteLogInfoIndentedW(sMsg);
                }
            }
            catch (...)
            {
                if (CTL_StaticData::GetLogFilterFlags())
                {
                    CTL_StringType ocrError = _T("Could not load OCR engine");
                    LogWriterUtils::WriteLogInfoIndented(ocrError);
                }
            }
        }

        // Set first OCR engine to be the default engine
        if (!pHandle->m_OCRInterfaceArray.empty())
        {
            pHandle->m_pOCRDefaultEngine = pHandle->m_OCRInterfaceArray.begin()->get();
            return true;
        }
        return false;
    }

    std::pair<bool, int> UnloadOCRInterfaces(CTL_TwainDLLHandle* pHandle)
    {
        std::vector<std::string> failureNames;
        std::string currentName;
        for (auto& engine : pHandle->m_OCRInterfaceArray)
        {
            currentName = engine->GetProductName();
            try
            {
                engine.reset();
            }
            catch (...)
            {
                failureNames.push_back(currentName);
            }
        }
        pHandle->m_pOCRDefaultEngine = nullptr;
        pHandle->m_OCRProdNameToEngine.clear();
        pHandle->m_OCRInterfaceArray.clear();
        if (!failureNames.empty())
        {
            if (CTL_StaticData::GetLogFilterFlags())
            {
                std::string resError = GetResourceString_Internal(DTWAIN_ERR_OCR_SHUTDOWNFAILURE);
                std::string joinedNames = basicstringutils::Join<std::string>(failureNames, ", ");
                joinedNames = resError + ": " + joinedNames;
                LogWriterUtils::WriteLogInfoIndentedA(joinedNames);
            }
            return { false, DTWAIN_ERR_OCR_SHUTDOWNFAILURE };
        }
        return { true, DTWAIN_NO_ERROR };
    }

    OCRVerificationStatus VerifyOCRHandles(DTWAIN_OCRENGINE Engine /*=nullptr*/)
    {
        auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE | DTWAIN_TEST_NOTHROW);
        if (!pHandle)
            throw DTWAINException(DTWAIN_ERR_INVALID_DLLHANDLE);
        if (pHandle->m_OCRInterfaceArray.empty())
        {
            pHandle->m_lLastError = DTWAIN_ERR_OCR_NOTACTIVE;
            return { pHandle, nullptr, DTWAIN_ERR_OCR_NOTACTIVE };
        }
        if (!Engine)
            return { pHandle, nullptr, DTWAIN_NO_ERROR };

        const auto pEngine = reinterpret_cast<OCREngine*>(Engine);

        // check if Engine exists
        if (OCREngineExists(pHandle, pEngine))
            return { pHandle, pEngine, DTWAIN_NO_ERROR };
        return { pHandle, nullptr, DTWAIN_NO_ERROR };
    }

    OCRVerificationStatus VerifyOCRHandlesEx(DTWAIN_OCRENGINE Engine)
    {
        auto status = VerifyOCRHandles(Engine);
        if (!status.m_pHandle)
            throw DTWAINException(DTWAIN_ERR_INVALID_DLLHANDLE);
        if (status.m_pHandle->m_OCRInterfaceArray.empty())
        {
            status.m_pHandle->m_lLastError = DTWAIN_ERR_OCR_NOTACTIVE;
            return { status.m_pHandle, nullptr, DTWAIN_ERR_OCR_NOTACTIVE };
        }
        if (Engine)
            return { status.m_pHandle, status.m_pOCREngine, DTWAIN_NO_ERROR };
        status.m_pHandle->m_lLastError = DTWAIN_ERR_OCR_INVALIDENGINE;
        return { status.m_pHandle, nullptr, DTWAIN_ERR_OCR_INVALIDENGINE };
    }

    void OCRCapInfo::RegisterCapability(LONG capValueIn, LONG capDataTypeIn, LONG capOperationsIn, 
                                        const CapDataContainer& vContainerTypes, const LongDataContainer& dataContainer)
    {
        m_CapValue = capValueIn;
        m_CapDataType = capDataTypeIn;
        m_CapOperations = capOperationsIn;
        m_CapContainerType = vContainerTypes;
        m_longData.containerdata_array = dataContainer;
    }

    void OCRCapInfo::RegisterCapability(LONG capValueIn, LONG capDataTypeIn, LONG capOperationsIn, 
                                        const CapDataContainer& vContainerTypes, const StringDataContainer& dataContainer)
    {
        m_CapValue = capValueIn;
        m_CapDataType = capDataTypeIn;
        m_CapOperations = capOperationsIn;
        m_CapContainerType = vContainerTypes;
        m_stringData.containerdata_array = dataContainer;
    }
}

extern "C"
{
    HANDLE DLLENTRY_DEF DTWAIN_GetOCRText(DTWAIN_OCRENGINE Engine, LONG nPageNo, LPTSTR Data, LONG dSize, LPLONG pActualSize, LONG nFlags)
    {
        LOG_FUNC_ENTRY_PARAMS((Engine, nPageNo, Data, dSize, pActualSize, nFlags))
        auto [pHandle, pEngine, errorCode] = VerifyOCRHandlesEx(Engine);
        auto pEng = pEngine;

        // Check if OCR is active
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return !OCRIsActive(pEng); }, DTWAIN_ERR_OCR_NOTACTIVE, NULL, FUNC_MACRO);
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return !pEng->IsValidOCRPage(nPageNo); }, DTWAIN_ERR_OCR_INVALIDPAGENUM, NULL, FUNC_MACRO);

        const std::string sText = pEngine->GetOCRText(nPageNo);

        // Copy actual size data to parameter
        if (pActualSize)
            *pActualSize = static_cast<long>(sText.length());
        const int localActualSize = static_cast<int>(sText.length());

        // Return the handle if that is all user wants to do
        if (nFlags & DTWAINOCR_RETURNHANDLE)
        {
            HANDLE theHandle;
            const TW_MEMREF hMem = pHandle->m_TwainMemoryFunc->AllocateMemoryPtr(localActualSize*sizeof(TCHAR), &theHandle);
            memcpy(hMem, sText.c_str(), localActualSize*sizeof(TCHAR));
            pHandle->m_TwainMemoryFunc->UnlockMemory(theHandle);
            LOG_FUNC_EXIT_NONAME_PARAMS(theHandle)
        }
        else
        if (nFlags & DTWAINOCR_COPYDATA)
        {
            if (!Data)
            {
                // cache the info
                LOG_FUNC_EXIT_NONAME_PARAMS(HANDLE(1))
            }
            int nMinCopy;

            if (dSize == -1)
                nMinCopy = localActualSize;
            nMinCopy = (std::max)((std::min)(dSize, static_cast<LONG>(localActualSize)), static_cast<LONG>(0));
            auto str = stringconversion::Convert_Ansi_To_Native(sText, nMinCopy);
            memcpy(Data, str.data(), nMinCopy * sizeof(TCHAR));
            LOG_FUNC_EXIT_NONAME_PARAMS(HANDLE(1))
        }
        LOG_FUNC_EXIT_NONAME_PARAMS(NULL)
        CATCH_BLOCK(nullptr)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_GetOCRCapValues(DTWAIN_OCRENGINE Engine,LONG OCRCapValue,LONG GetType,LPDTWAIN_ARRAY CapValues)
    {
        LOG_FUNC_ENTRY_PARAMS((Engine, OCRCapValue, GetType, CapValues))
        auto [pHandle, pEngine, errorCode] = VerifyOCRHandlesEx(Engine);
        auto pEng = pEngine;
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return pEng == nullptr; }, errorCode, FALSE, FUNC_MACRO);
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return !CapValues; }, DTWAIN_ERR_INVALID_PARAM, false, FUNC_MACRO);
        if (pEngine->IsCapSupported(OCRCapValue))
        {
            const LONG nDataType = pEngine->GetCapDataType(OCRCapValue);
            if (nDataType == -1)
                LOG_FUNC_EXIT_NONAME_PARAMS(false)
            switch (nDataType)
            {
                case DTWAIN_ARRAYLONG:
                {
                    OCREngine::OCRLongArrayValues vals;
                    pEngine->GetCapValues(OCRCapValue, GetType, vals);
                    auto retVal = CreateArrayFromFactory(pHandle, DTWAIN_ARRAYLONG, static_cast<LONG>(vals.size()));
                    DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] {return !retVal.second; }, retVal.first, false, FUNC_MACRO);
                    auto theArray = retVal.second;
                    DTWAINArrayLowLevelPtr_RAII raii(pHandle, &theArray);
                    for (LONG i = 0; i < static_cast<LONG>(vals.size()); ++i)
                        DTWAIN_ArraySetAtLong(theArray, i, vals[i]);
                    MoveArray(pHandle, CapValues, &theArray);
                    LOG_FUNC_EXIT_NONAME_PARAMS(true)
                }
                break;
                case DTWAIN_ARRAYANSISTRING:
                {
                    OCREngine::OCRStringArrayValues vals;
                    pEngine->GetCapValues(OCRCapValue, GetType, vals);
                    auto retVal = CreateArrayFromFactory(pHandle, DTWAIN_ARRAYANSISTRING, static_cast<LONG>(vals.size()));
                    DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] {return !retVal.second; }, retVal.first, false, FUNC_MACRO);
                    auto theArray = retVal.second;
                    DTWAINArrayLowLevelPtr_RAII raii(pHandle, &theArray);

                    for (LONG i = 0; i < static_cast<LONG>(vals.size()); ++i)
                        DTWAIN_ArraySetAtANSIString(theArray, i, vals[i].c_str());
                    MoveArray(pHandle, CapValues, &theArray);
                    LOG_FUNC_EXIT_NONAME_PARAMS(true)
                }
                break;
            default: ;
            }
        }
        LOG_FUNC_EXIT_NONAME_PARAMS(false)
        CATCH_BLOCK(false)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_SetOCRCapValues(DTWAIN_OCRENGINE Engine, LONG OCRCapValue, LONG SetType, DTWAIN_ARRAY CapValues)
    {
        LOG_FUNC_ENTRY_PARAMS((Engine, OCRCapValue, SetType, CapValues))
        auto [pHandle, pEngine, errorCode] = VerifyOCRHandlesEx(Engine);
        auto pEng = pEngine;
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return pEng == nullptr; }, errorCode, FALSE, FUNC_MACRO);

        if (pEngine->IsCapSupported(OCRCapValue))
        {
            const LONG nDataType = pEngine->GetCapDataType(OCRCapValue);
            if (nDataType == -1)
                LOG_FUNC_EXIT_NONAME_PARAMS(false)
            switch (nDataType)
            {
                case DTWAIN_ARRAYLONG:
                {
                    OCREngine::OCRLongArrayValues vals;
                    auto& factory = pHandle->m_ArrayFactory;
                    const LONG nCount = static_cast<LONG>(factory->size(CapValues));
                    if (nCount < 1)
                        LOG_FUNC_EXIT_NONAME_PARAMS(false)
                    vals.resize(nCount);
                    auto ArrayStart = reinterpret_cast<LONG *>(factory->get_buffer(CapValues, 0));
                    std::copy_n(ArrayStart, nCount, vals.begin());
                    const BOOL bRet = pEngine->SetCapValues(OCRCapValue, SetType, vals);
                    LOG_FUNC_EXIT_NONAME_PARAMS(bRet)
                }
                break;

                case DTWAIN_ARRAYANSISTRING:
                {
                    OCREngine::OCRStringArrayValues vals;
                    auto& factory = pHandle->m_ArrayFactory;
                    const LONG nCount = static_cast<LONG>(factory->size(CapValues));
                    if (nCount < 1)
                        LOG_FUNC_EXIT_NONAME_PARAMS(false)
                    vals.resize(nCount);
                    for (LONG i = 0; i < nCount; ++i)
                    {
                        char buffer[1024];
                        DTWAIN_ArrayGetAtANSIString(CapValues, i, buffer);
                        vals[i] = buffer;
                    }
                    const BOOL bRet = pEngine->SetCapValues(OCRCapValue, SetType, vals);
                    LOG_FUNC_EXIT_NONAME_PARAMS(bRet)
                }
            default: ;
            }
        }
        LOG_FUNC_EXIT_NONAME_PARAMS(false)
        CATCH_BLOCK(false)
    }

    //////////////////// OCR information functions /////////////////////////
    LONG   DLLENTRY_DEF DTWAIN_GetOCRManufacturer(DTWAIN_OCRENGINE Engine,LPTSTR szMan,LONG nMaxLen)
    {
        LOG_FUNC_ENTRY_PARAMS((Engine, szMan, nMaxLen))
        auto [pHandle, pEngine, errorCode] = VerifyOCRHandlesEx(Engine);
        auto pEng = pEngine;
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return pEng == nullptr; }, errorCode, FALSE, FUNC_MACRO);
        const LONG Ret = GetOCRInfo(pEngine, &OCREngine::GetManufacturer, szMan, nMaxLen);
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((szMan))
        LOG_FUNC_EXIT_NONAME_PARAMS(Ret)
        CATCH_BLOCK(DTWAIN_FAILURE1)
    }

    LONG   DLLENTRY_DEF DTWAIN_GetOCRProductFamily(DTWAIN_OCRENGINE Engine,LPTSTR szProdFamily,LONG nMaxLen)
    {
        LOG_FUNC_ENTRY_PARAMS((Engine, szProdFamily, nMaxLen))
        auto [pHandle, pEngine, errorCode] = VerifyOCRHandlesEx(Engine);
        auto pEng = pEngine;
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return pEng == nullptr; }, errorCode, FALSE, FUNC_MACRO);
        const LONG Ret = GetOCRInfo(pEngine, &OCREngine::GetProductFamily, szProdFamily, nMaxLen);
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((szProdFamily))
        LOG_FUNC_EXIT_NONAME_PARAMS(Ret)
        CATCH_BLOCK(DTWAIN_FAILURE1)
    }

    LONG  DLLENTRY_DEF DTWAIN_GetOCRProductName(DTWAIN_OCRENGINE Engine,LPTSTR szProdName,LONG nMaxLen)
    {
        LOG_FUNC_ENTRY_PARAMS((Engine, szProdName, nMaxLen))
        auto [pHandle, pEngine, errorCode] = VerifyOCRHandlesEx(Engine);
        auto pEng = pEngine;
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return pEng == nullptr; }, errorCode, FALSE, FUNC_MACRO);
        const LONG Ret = GetOCRInfo(pEngine, &OCREngine::GetProductName, szProdName, nMaxLen);
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((szProdName))
        LOG_FUNC_EXIT_NONAME_PARAMS(Ret)
        CATCH_BLOCK(DTWAIN_FAILURE1)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_ExecuteOCR(DTWAIN_OCRENGINE Engine, LPCTSTR szFileName, LONG nStartPage, LONG nEndPage)
    {
        LOG_FUNC_ENTRY_PARAMS((Engine, szFileName, nStartPage, nEndPage))
        auto [pHandle, pEngine, errorCode] = VerifyOCRHandlesEx(Engine);
        auto pEng = pEngine;
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return pEng == nullptr; }, errorCode, FALSE, FUNC_MACRO);

        // Check if OCR is active
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return !OCRIsActive(pEng); }, DTWAIN_ERR_OCR_NOTACTIVE, false, FUNC_MACRO);

        if (nStartPage > nEndPage)
            LOG_FUNC_EXIT_NONAME_PARAMS(false)

        int stat;
        #ifdef _UNICODE
            const std::wstring sFileName = szFileName;
            const LONG nPages = pEngine->GetNumPagesInFile(sFileName, stat);
        #else
            const auto [sFileName, converted] =
                stringconversion::Convert_UTF8_To_UTF16(szFileName);
            const LONG nPages = pEngine->GetNumPagesInFile(sFileName, stat);
        #endif

        if (nPages < 0)
        {
            std::string s = pEngine->GetReturnCodeString(stat);
            LOG_FUNC_EXIT_NONAME_PARAMS(false)
        }
        if (nStartPage == -1)
        {
            nStartPage = 0;
            nEndPage = nPages - 1;
        }
        else
            DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return nStartPage >= nPages; },
            DTWAIN_ERR_OCR_INVALIDPAGENUM, false, FUNC_MACRO);

        const LONG minEndPage = (std::min)(nEndPage, nPages - 1);

        LONG curPage = nStartPage;
//        pEngine->ClearCharacterInfoMap();
        while (curPage <= minEndPage)
        {
            // Reset that everything is OK so far
            pEngine->SetOkErrorCode();
            pEngine->SetCurrentPageNumber(curPage);
            const LONG retCode = pEngine->StartOCR(sFileName);

            // Check for an error here
            if (!pEngine->IsReturnCodeOk(retCode))
            {
                // No good, we need to get out and report the error
                pEngine->SetLastError(retCode);
                DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [] { return 1; },
                    DTWAIN_ERR_OCR_RECOGNITIONERROR, false, FUNC_MACRO);
            }
            ++curPage;
        }
        LOG_FUNC_EXIT_NONAME_PARAMS(true)
        CATCH_BLOCK(false)
    }

    DTWAIN_OCRTEXTINFOHANDLE DLLENTRY_DEF DTWAIN_GetOCRTextInfoHandle(DTWAIN_OCRENGINE Engine, LONG nPageNo)
    {
        LOG_FUNC_ENTRY_PARAMS((Engine, nPageNo))
        auto [pHandle, pEngine, errorCode] = VerifyOCRHandlesEx(Engine);
        auto pEng = pEngine;
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return pEng == nullptr; }, errorCode, FALSE, FUNC_MACRO);

        // Check if OCR is active
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return !OCRIsActive(pEng); }, DTWAIN_ERR_OCR_NOTACTIVE, false, FUNC_MACRO);
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return !pEng->IsValidOCRPage(nPageNo); }, DTWAIN_ERR_OCR_INVALIDPAGENUM, NULL, FUNC_MACRO);

        // If nNumInfo is not NULL, fill it in with the number of items
        int status;
        std::vector<OCRCharacterInfo>& cInfo = pEngine->GetCharacterInfo(nPageNo, status);

        OCRCharacterInfo* pInfo = &cInfo[0];
        const auto pReturn = reinterpret_cast<DTWAIN_OCRTEXTINFOHANDLE>(pInfo);
        LOG_FUNC_EXIT_NONAME_PARAMS(pReturn)
        CATCH_BLOCK(nullptr)
    }


    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_GetOCRTextInfoLong(DTWAIN_OCRTEXTINFOHANDLE OCRTextInfo,LONG nCharPos,LONG nWhichItem,LPLONG pInfo)
    {
        LOG_FUNC_ENTRY_PARAMS((OCRTextInfo, nCharPos, nWhichItem, pInfo))
        auto [pHandle, pEngine, errorCode] = VerifyOCRHandles();
        auto pEng = pEngine;
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return pEng == nullptr; }, errorCode, FALSE, FUNC_MACRO);
    
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return !pInfo; }, DTWAIN_ERR_INVALID_PARAM, false, FUNC_MACRO);

        const OCRCharacterInfo *cInfo = reinterpret_cast<OCRCharacterInfo*>(OCRTextInfo);

        switch (nWhichItem)
        {
        case DTWAIN_OCRINFO_CHAR:
            *pInfo = cInfo->iChar[nCharPos];
            break;

        case DTWAIN_OCRINFO_CHARXPOS:
            *pInfo = cInfo->xPosition[nCharPos];
            break;

        case DTWAIN_OCRINFO_CHARYPOS:
            *pInfo = cInfo->yPosition[nCharPos];
            break;

        case DTWAIN_OCRINFO_CHARXWIDTH:
            *pInfo = cInfo->xWidth[nCharPos];
            break;

        case DTWAIN_OCRINFO_CHARYWIDTH:
            *pInfo = cInfo->yWidth[nCharPos];
            break;

        case DTWAIN_OCRINFO_PAGENUM:
            *pInfo = cInfo->nPage;
            break;

        case DTWAIN_OCRINFO_TEXTLENGTH:
            *pInfo = static_cast<LONG>(cInfo->iChar.size());
            break;

        default:
        {
            DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [] { return 1; }, DTWAIN_ERR_INVALID_PARAM, false, FUNC_MACRO);
        }
        break;
        }
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((pInfo))
        LOG_FUNC_EXIT_NONAME_PARAMS(true)
        CATCH_BLOCK(false)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_GetOCRTextInfoFloat(DTWAIN_OCRTEXTINFOHANDLE OCRTextInfo,LONG nCharPos,LONG nWhichItem,LPDTWAIN_FLOAT pInfo)
    {
        LOG_FUNC_ENTRY_PARAMS((OCRTextInfo, nCharPos, nWhichItem, pInfo))
        auto [pHandle, pEngine, errorCode] = VerifyOCRHandles();
        auto pEng = pEngine;
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return pEng == nullptr; }, errorCode, FALSE, FUNC_MACRO);

        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return !pInfo; }, DTWAIN_ERR_INVALID_PARAM, false, FUNC_MACRO);

        const OCRCharacterInfo *cInfo = reinterpret_cast<OCRCharacterInfo*>(OCRTextInfo);

        switch (nWhichItem)
        {
        case DTWAIN_OCRINFO_CHARCONFIDENCE:
            *pInfo = cInfo->dConfidence[nCharPos];
            break;

        default:
        {
            DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [] { return TRUE; }, DTWAIN_ERR_INVALID_PARAM, false, FUNC_MACRO);
        }
        break;

        }
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((pInfo))
        LOG_FUNC_EXIT_NONAME_PARAMS(true)
        CATCH_BLOCK(false)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_GetOCRTextInfoLongEx(DTWAIN_OCRTEXTINFOHANDLE OCRTextInfo,LONG nWhichItem,LPLONG pInfo,LONG bufSize)
    {

        LOG_FUNC_ENTRY_PARAMS((OCRTextInfo, nWhichItem, pInfo, bufSize))
        auto [pHandle, pEngine, errorCode] = VerifyOCRHandles();
        auto pEng = pEngine;
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return pEng == nullptr; }, errorCode, FALSE, FUNC_MACRO);
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return !pInfo; }, DTWAIN_ERR_INVALID_PARAM, false, FUNC_MACRO);

        auto cInfo = reinterpret_cast<OCRCharacterInfo*>(OCRTextInfo);

        auto itStart = cInfo->iChar.end();
        auto itEnd = cInfo->iChar.end();

        switch (nWhichItem)
        {
        case DTWAIN_OCRINFO_CHAR:
            itStart = cInfo->iChar.begin();
            itEnd = cInfo->iChar.end();
            break;

        case DTWAIN_OCRINFO_CHARXPOS:
            itStart = cInfo->xPosition.begin();
            itEnd = cInfo->xPosition.end();
            break;

        case DTWAIN_OCRINFO_CHARYPOS:
            itStart = cInfo->yPosition.begin();
            itEnd = cInfo->yPosition.end();
            break;

        case DTWAIN_OCRINFO_CHARXWIDTH:
            itStart = cInfo->xWidth.begin();
            itEnd = cInfo->xWidth.end();
            break;

        case DTWAIN_OCRINFO_CHARYWIDTH:
            itStart = cInfo->yWidth.begin();
            itEnd = cInfo->yWidth.end();
            break;

        default:
        {
            DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [] { return 1; }, DTWAIN_ERR_INVALID_PARAM, false, FUNC_MACRO);
        }
        break;
        }
        LONG actualSize = 0;
        if (itStart != itEnd)
        {
            --itEnd;
            const LONG realSize = static_cast<LONG>(std::distance(itStart, itEnd)) + 1;
            actualSize = (std::min)(bufSize, realSize);
        }
        std::copy_n(itStart, actualSize, pInfo);
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((pInfo))
        LOG_FUNC_EXIT_NONAME_PARAMS(true)
        CATCH_BLOCK(false)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_GetOCRTextInfoFloatEx(DTWAIN_OCRTEXTINFOHANDLE OCRTextInfo,LONG nWhichItem,LPDTWAIN_FLOAT pInfo,LONG bufSize)
    {
        LOG_FUNC_ENTRY_PARAMS((OCRTextInfo, nWhichItem, pInfo, bufSize))
        auto [pHandle, pEngine, errorCode] = VerifyOCRHandles();
        auto pEng = pEngine;
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return pEng == nullptr; }, errorCode, FALSE, FUNC_MACRO);
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return !pInfo; }, DTWAIN_ERR_INVALID_PARAM, false, FUNC_MACRO);

        auto cInfo = reinterpret_cast<OCRCharacterInfo*>(OCRTextInfo);
        const LONG realSize = std::distance(cInfo->dConfidence.begin(), cInfo->dConfidence.end());
        const LONG actualSize = (std::min)(bufSize, realSize);
        switch (nWhichItem)
        {
        case DTWAIN_OCRINFO_CHARCONFIDENCE:
            std::copy_n(cInfo->dConfidence.begin(), actualSize, pInfo);
            break;

        default:
        {
            DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [] { return 1; }, DTWAIN_ERR_INVALID_PARAM, false, FUNC_MACRO);
        }
        break;

        }
        LOG_FUNC_EXIT_NONAME_PARAMS(true)
            CATCH_BLOCK(false)
    }

    LONG DLLENTRY_DEF DTWAIN_SetPDFOCRConversion(DTWAIN_OCRENGINE Engine,LONG PageType, LONG FileType,LONG PixelType, LONG BitDepth, LONG Options)
    {
        LOG_FUNC_ENTRY_PARAMS((Engine, PageType, FileType, PixelType, BitDepth))
        auto [pHandle, pEngine, errorCode] = VerifyOCRHandlesEx(Engine);
        auto pEng = pEngine;
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return pEng == nullptr; }, errorCode, FALSE, FUNC_MACRO);
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return pEng == nullptr; }, errorCode, FALSE, FUNC_MACRO);

        // check if PageType is OK
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return !(PageType == 0 || PageType == 1); },
            DTWAIN_ERR_INVALID_PARAM, NULL, FUNC_MACRO);

        // Check if BW format, pixel type, and bit depth are supported
        const LONG bRet = GetOCRTextSupport(pEngine, FileType, PixelType, BitDepth);
        if (bRet == 0)
        {
            pEngine->m_OCRPDFInfo.FileType[PageType] = FileType;
            pEngine->m_OCRPDFInfo.PixelType[PageType] = PixelType;
            pEngine->m_OCRPDFInfo.BitDepth[PageType] = BitDepth;
            pEngine->SetBaseOption(OCROPTION_STORECLEANTEXT1, Options & OCROPTION_STORECLEANTEXT1);
            LOG_FUNC_EXIT_NONAME_PARAMS(1)
        }
        LOG_FUNC_EXIT_NONAME_PARAMS(bRet)
        CATCH_BLOCK(-1L)
    }
}

namespace
{
    LONG GetOCRTextSupport(OCREngine* pEngine, LONG fileType, LONG pixelType, LONG bitDepth)
    {
        // Get file type support
        OCREngine::OCRLongArrayValues vals;
        bool bOK = pEngine->GetCapValues(DTWAIN_OCRCV_IMAGEFILEFORMAT, DTWAIN_CAPGET, vals);
        if (!bOK)
            return DTWAIN_ERR_OCR_INVALIDFILETYPE;
        if (vals.empty())
            return DTWAIN_ERR_OCR_INVALIDFILETYPE;
        auto it = std::find(vals.begin(), vals.end(), fileType);
        if (it == vals.end())
            return DTWAIN_ERR_OCR_INVALIDFILETYPE;

        // File type exists, so see if pixel type exists
        bOK = pEngine->GetCapValues(DTWAIN_OCRCV_PIXELTYPE, DTWAIN_CAPGET, vals);
        if (!bOK)
            return DTWAIN_ERR_OCR_INVALIDPIXELTYPE;
        if (vals.empty())
            return DTWAIN_ERR_OCR_INVALIDPIXELTYPE;
        it = std::find(vals.begin(), vals.end(), pixelType);
        if (it == vals.end())
            return DTWAIN_ERR_OCR_INVALIDPIXELTYPE;

        // Now select the pixel type, but remember the last one to reset it.
        pEngine->GetCapValues(DTWAIN_OCRCV_PIXELTYPE, DTWAIN_CAPGETCURRENT, vals);
        const LONG lastPixelType = vals[0];
        vals[0] = pixelType;
        pEngine->SetCapValues(DTWAIN_OCRCV_PIXELTYPE, DTWAIN_CAPSET, vals);

        // Get the bit depths for this type
        bOK = pEngine->GetCapValues(DTWAIN_OCRCV_BITDEPTH, DTWAIN_CAPGET, vals);
        LONG retVal = 0;
        if (!bOK || vals.empty())
            retVal = DTWAIN_ERR_OCR_INVALIDBITDEPTH;
        if (retVal == 0)
        {
            const OCREngine::OCRLongArrayValues::iterator it2 = std::find(vals.begin(), vals.end(), bitDepth);
            if (it2 == vals.end())
                retVal = DTWAIN_ERR_OCR_INVALIDBITDEPTH;
        }

        // reset pixel type
        vals.resize(1);
        vals[0] = lastPixelType;
        pEngine->SetCapValues(DTWAIN_OCRCV_PIXELTYPE, DTWAIN_CAPSET, vals);
        return retVal;
    }
}

extern "C"
{
    LONG DLLENTRY_DEF DTWAIN_GetOCRVersionInfo(DTWAIN_OCRENGINE Engine, LPTSTR buffer, LONG maxBufSize)
    {
        LOG_FUNC_ENTRY_PARAMS((Engine, buffer, maxBufSize))
        auto [pHandle, pEngine, errorCode] = VerifyOCRHandlesEx(Engine);
        auto pEng = pEngine;
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return pEng == nullptr; }, errorCode, FALSE, FUNC_MACRO);

        std::string sVersion = pEngine->GetOCRVersionInfo();
        const auto retVal = CopyInfoToCString(stringconversion::Convert_Ansi_To_Native(sVersion), buffer, maxBufSize);
        LOG_FUNC_EXIT_NONAME_PARAMS(retVal)
        CATCH_BLOCK(0)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_GetOCRMajorMinorVersion(DTWAIN_OCRENGINE Engine, LPLONG lpMajor, LPLONG lpMinor)
    {
        LOG_FUNC_ENTRY_PARAMS((Engine, lpMajor, lpMinor))
        auto [pHandle, pEngine, errorCode] = VerifyOCRHandlesEx(Engine);
        auto pEng = pEngine;
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return pEng == nullptr; }, errorCode, FALSE, FUNC_MACRO);
        if (lpMajor)
            *lpMajor = pEngine->GetOCRVersionIdentity().Version.MajorNum;
        if (lpMinor)
            *lpMinor = pEngine->GetOCRVersionIdentity().Version.MinorNum;
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((lpMajor, lpMinor))
        LOG_FUNC_EXIT_NONAME_PARAMS(true)
        CATCH_BLOCK(false)
    }
 
    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_EnumOCRSupportedCaps(DTWAIN_OCRENGINE Engine, LPDTWAIN_ARRAY SupportedCaps)
    {
        LOG_FUNC_ENTRY_PARAMS((Engine, SupportedCaps))
        auto [pHandle, pEngine, errorCode] = VerifyOCRHandlesEx(Engine);
        int errCode = errorCode;
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return errCode != DTWAIN_NO_ERROR; }, errCode, FALSE, FUNC_MACRO);

        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return !SupportedCaps; }, DTWAIN_ERR_INVALID_PARAM, false, FUNC_MACRO);
        OCREngine::OCRLongArrayValues vals;
        pEngine->GetSupportedCaps(vals);
        auto retVal = CreateArrayFromFactory(pHandle, DTWAIN_ARRAYLONG, static_cast<LONG>(vals.size()));
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] {return !retVal.second; }, retVal.first, false, FUNC_MACRO);
        auto theArray = retVal.second;
        DTWAINArrayLowLevelPtr_RAII raii(pHandle, &theArray);

        if (!theArray)
            LOG_FUNC_EXIT_NONAME_PARAMS(false)
        auto& vValues = pHandle->m_ArrayFactory->underlying_container_t<LONG>(theArray);
        std::copy(vals.begin(), vals.end(), vValues.begin());
        MoveArray(pHandle, SupportedCaps, &theArray);
        LOG_FUNC_EXIT_NONAME_PARAMS(true)
        CATCH_BLOCK(false)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_IsOCRInterfaceInitialized()
    {
        LOG_FUNC_ENTRY_PARAMS(())
        auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        bool isArrayEmpty = pHandle->m_OCRInterfaceArray.empty();
        LOG_FUNC_EXIT_NONAME_PARAMS(!isArrayEmpty)
        CATCH_BLOCK(false)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_InitOCRInterface()
    {
        LOG_FUNC_ENTRY_PARAMS(())
        auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
    
        DTWAIN_BOOL bRet = {};
        if (pHandle->m_OCRInterfaceArray.empty())
            bRet = LoadOCRInterfaces(pHandle);
        else
            bRet = TRUE;
        LOG_FUNC_EXIT_NONAME_PARAMS(bRet)
        CATCH_BLOCK(false)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_CloseOCRInterface()
    {
        LOG_FUNC_ENTRY_PARAMS(())
        auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE);
        auto ret = UnloadOCRInterfaces(pHandle);
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return ret.second != DTWAIN_NO_ERROR; }, 
                                                ret.second, FALSE, FUNC_MACRO);
        LOG_FUNC_EXIT_NONAME_PARAMS(TRUE)
        CATCH_BLOCK(false)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_EnumOCREngines(LPDTWAIN_ARRAY OCRArray)
    {
        LOG_FUNC_ENTRY_PARAMS((OCRArray))
        DTWAIN_BOOL bRet = DTWAIN_EnumOCRInterfaces(OCRArray);
        LOG_FUNC_EXIT_NONAME_PARAMS(bRet)
        CATCH_BLOCK(FALSE)
    }

    DTWAIN_ARRAY DLLENTRY_DEF DTWAIN_EnumOCREnginesEx()
    {
        LOG_FUNC_ENTRY_PARAMS(())
        DTWAIN_ARRAY arr = DTWAIN_EnumOCRInterfacesEx();
        LOG_FUNC_EXIT_NONAME_PARAMS(arr)
        CATCH_BLOCK(nullptr)
    }

    DTWAIN_ARRAY DLLENTRY_DEF DTWAIN_EnumOCRInterfacesEx()
    {
        LOG_FUNC_ENTRY_PARAMS(())
        DTWAIN_ARRAY arr = {};
        DTWAIN_EnumOCRInterfaces(&arr);
        LOG_FUNC_EXIT_NONAME_PARAMS(arr)
        CATCH_BLOCK(nullptr)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_EnumOCRInterfaces(LPDTWAIN_ARRAY OCRArray)
    {
        LOG_FUNC_ENTRY_PARAMS((OCRArray))
        auto [pHandle, pEngine, errorCode] = VerifyOCRHandles();

        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return !OCRArray; }, DTWAIN_ERR_INVALID_PARAM, false, FUNC_MACRO);
        if (pHandle->m_OCRInterfaceArray.empty())
            *OCRArray = nullptr;
        else
        {
            auto retVal = CreateArrayFromFactory(pHandle, DTWAIN_ARRAYOCRENGINE, 0);
            DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] {return !retVal.second; }, retVal.first, false, FUNC_MACRO);
            auto theArray = retVal.second;
            DTWAINArrayLowLevelPtr_RAII raii(pHandle, &theArray);
            const auto& factory = pHandle->m_ArrayFactory;
            auto& vEnum = factory->underlying_container_t<OCREngine*>(theArray);
            vEnum.clear();

            for (auto &ocr : pHandle->m_OCRInterfaceArray)
                vEnum.push_back(ocr.get());

            MoveArray(pHandle, OCRArray, &theArray);
        }
        LOG_FUNC_EXIT_NONAME_PARAMS(true)
        CATCH_BLOCK(false)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_ShutdownOCREngine(DTWAIN_OCRENGINE Engine)
    {
        LOG_FUNC_ENTRY_PARAMS((Engine))
        auto [pHandle, pEngine, errorCode] = VerifyOCRHandlesEx(Engine);
        auto pEng = pEngine;
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return pEng == nullptr; }, errorCode, FALSE, FUNC_MACRO);

        int status;
        pEngine->ShutdownOCR(status);
        LOG_FUNC_EXIT_NONAME_PARAMS(true)
        CATCH_BLOCK(false)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_StartupOCREngine(DTWAIN_OCRENGINE Engine)
    {
        LOG_FUNC_ENTRY_PARAMS((Engine))
        auto [pHandle, pEngine, errorCode] = VerifyOCRHandlesEx(Engine);
        auto pEng = pEngine;
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return pEng == nullptr; }, errorCode, FALSE, FUNC_MACRO);

        if (!pEngine->IsActivated())
        {
            const LONG bRet = pEngine->StartupOCREngine();
            if (bRet != 0)
                LOG_FUNC_EXIT_NONAME_PARAMS(false)
                LOG_FUNC_EXIT_NONAME_PARAMS(true)
        }
        LOG_FUNC_EXIT_NONAME_PARAMS(true)
        CATCH_BLOCK(false)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_IsOCREngineActivated(DTWAIN_OCRENGINE Engine)
    {
        LOG_FUNC_ENTRY_PARAMS((Engine))
        auto [pHandle, pEngine, errorCode] = VerifyOCRHandlesEx(Engine);
        auto pEng = pEngine;
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return pEng == nullptr; }, errorCode, FALSE, FUNC_MACRO);

        const bool bRet = pEngine->IsActivated();
        LONG retVal = bRet ? TRUE : FALSE;
        LOG_FUNC_EXIT_NONAME_PARAMS(retVal)
        CATCH_BLOCK(false)
    }

    LONG DLLENTRY_DEF DTWAIN_GetOCRLastError(DTWAIN_OCRENGINE Engine)
    {
        LOG_FUNC_ENTRY_PARAMS((Engine))
        auto [pHandle, pEngine, errorCode] = VerifyOCRHandlesEx(Engine);
        auto pEng = pEngine;
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return pEng == nullptr; }, errorCode, FALSE, FUNC_MACRO);
        const LONG bRet = pEngine->GetLastError();
        LOG_FUNC_EXIT_NONAME_PARAMS(bRet)
        CATCH_BLOCK(0)
    }

    LONG DLLENTRY_DEF DTWAIN_GetOCRErrorString(DTWAIN_OCRENGINE Engine, LONG lError, LPTSTR lpszBuffer, LONG nMaxLen)
    {
        LOG_FUNC_ENTRY_PARAMS((Engine, lError, lpszBuffer, nMaxLen))
        auto [pHandle, pEngine, errorCode] = VerifyOCRHandlesEx(Engine);
        auto pEng = pEngine;
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return pEng == nullptr; }, errorCode, FALSE, FUNC_MACRO);
        if (lError < 0)
        {
            // This is a DTWAIN error, not an OCR specific error
            const LONG retval = DTWAIN_GetErrorString(lError, lpszBuffer, nMaxLen);
            LOG_FUNC_EXIT_NONAME_PARAMS(retval)
        }
        const LONG nTotalBytes = CopyInfoToCString(stringconversion::Convert_Ansi_To_Native(pEngine->GetErrorString(lError)), lpszBuffer, nMaxLen);
        LOG_FUNC_EXIT_DEREFERENCE_POINTERS((lpszBuffer))
        LOG_FUNC_EXIT_NONAME_PARAMS(nTotalBytes)
        CATCH_BLOCK(-1)
    }
}