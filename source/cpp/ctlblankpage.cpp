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
#include "dtwainc.h"
#include "dtwainx.h"
#include "ctltwainmanager.h"
#include "errorcheck.h"
#include "ctldtwainhandle.h"
using namespace dynarithmic;

using CharType = TCHAR;
extern "C"
{
    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_SetBlankPageDetectionExString(DTWAIN_SOURCE Source, LPCTSTR threshold,
                                                                  LONG autodetect, LONG detectOpts, DTWAIN_BOOL bSet)
    {
        LOG_FUNC_ENTRY_PARAMS((Source, threshold, autodetect, detectOpts, bSet))
        const DTWAIN_FLOAT val1 = CharTraits<CharType>::ToDouble(threshold, 100.0);
        const DTWAIN_BOOL bRet = DTWAIN_SetBlankPageDetectionEx(Source, val1, autodetect, detectOpts, bSet);
        LOG_FUNC_EXIT_NONAME_PARAMS(bRet)
        CATCH_BLOCK(false)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_SetBlankPageDetectionString(DTWAIN_SOURCE Source, LPCTSTR threshold,
                                                                LONG autodetect, DTWAIN_BOOL bSet)
    {
        LOG_FUNC_ENTRY_PARAMS((Source, threshold, autodetect, bSet))
        const DTWAIN_FLOAT val1 = CharTraits<CharType>::ToDouble(threshold, 100.0);
        const DTWAIN_BOOL bRet = DTWAIN_SetBlankPageDetection(Source, val1, autodetect, bSet);
        LOG_FUNC_EXIT_NONAME_PARAMS(bRet)
        CATCH_BLOCK(false)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_SetBlankPageDetection(DTWAIN_SOURCE Source, DTWAIN_FLOAT threshold,
                                                          LONG autodetect, DTWAIN_BOOL bSet)
    {
        LOG_FUNC_ENTRY_PARAMS((Source, threshold, autodetect, bSet))
        const DTWAIN_BOOL bRet = DTWAIN_SetBlankPageDetectionEx(Source, threshold, autodetect,
                                                                DTWAIN_BP_DETECTADJUSTED | DTWAIN_BP_DETECTORIGINAL, bSet);
        LOG_FUNC_EXIT_NONAME_PARAMS(bRet)
        CATCH_BLOCK(false)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_SetBlankPageDetectionEx(DTWAIN_SOURCE Source, DTWAIN_FLOAT threshold,
                                                            LONG autodetect, LONG detectOpts, DTWAIN_BOOL bSet)
    {
        LOG_FUNC_ENTRY_PARAMS((Source, threshold, autodetect, detectOpts, bSet))
        auto [pHandle, pSource] = VerifyHandles(Source);
        DTWAIN_Check_Error_Condition_WithThrow_Ex(pHandle, [&] { return threshold < 0.0 || threshold > 100.0; }, DTWAIN_ERR_INVALID_PARAM, 
                                          FALSE, FUNC_MACRO);
        if (detectOpts & DTWAIN_BP_DETECTORIGINAL )
            pSource->SetBlankPageDetectionNoSampleOn(bSet ? true : false);
        if (detectOpts & DTWAIN_BP_DETECTADJUSTED)
            pSource->SetBlankPageDetectionSampleOn(bSet ? true : false);
        pSource->SetBlankPageDetectionOn(pSource->IsBlankPageDetectionNoSampleOn() || pSource->IsBlankPageDetectionSampleOn());
        pSource->SetBlankPageThreshold(threshold);
        if (autodetect > DTWAIN_BP_AUTODISCARD_ANY || autodetect < DTWAIN_BP_AUTODISCARD_NONE)
            autodetect = DTWAIN_BP_AUTODISCARD_NONE;
        pSource->SetBlankPageAutoDetect(autodetect);
        LOG_FUNC_EXIT_NONAME_PARAMS(true)
        CATCH_BLOCK_LOG_PARAMS(false)
    }

    LONG DLLENTRY_DEF DTWAIN_GetBlankPageAutoDetection(DTWAIN_SOURCE Source)
    {
        LOG_FUNC_ENTRY_PARAMS((Source))
        auto [pHandle, pSource] = VerifyHandles(Source);
        const LONG retval = pSource->GetBlankPageAutoDetect();
        LOG_FUNC_EXIT_NONAME_PARAMS(retval)
        CATCH_BLOCK_LOG_PARAMS(-1)
    }

    DTWAIN_BOOL DLLENTRY_DEF DTWAIN_IsBlankPageDetectionOn(DTWAIN_SOURCE Source)
    {
        LOG_FUNC_ENTRY_PARAMS((Source))
        auto [pHandle, pSource] = VerifyHandles(Source);
        const DTWAIN_BOOL retval = pSource->IsBlankPageDetectionOn()?1:0;
        LOG_FUNC_EXIT_NONAME_PARAMS(retval)
        CATCH_BLOCK_LOG_PARAMS(false)
    }


    LONG DLLENTRY_DEF DTWAIN_IsDIBBlankString(HANDLE hDib, LPCTSTR threshold)
    {
        LOG_FUNC_ENTRY_PARAMS((hDib, threshold))
        const DTWAIN_FLOAT val = CharTraits<CharType>::ToDouble(threshold, 100.0);
        const LONG retval = DTWAIN_IsDIBBlank(hDib, val);
        LOG_FUNC_EXIT_NONAME_PARAMS(retval)
        CATCH_BLOCK(0)
    }

    LONG DLLENTRY_DEF DTWAIN_IsDIBBlank(HANDLE hDib, DTWAIN_FLOAT threshold)
    {
        LOG_FUNC_ENTRY_PARAMS((hDib, threshold))
        auto retval = CDibInterface::IsBlankDIBEx(hDib, threshold);
        LOG_FUNC_EXIT_NONAME_PARAMS(retval.m_bIsBlank)
        CATCH_BLOCK(0)
    }
}