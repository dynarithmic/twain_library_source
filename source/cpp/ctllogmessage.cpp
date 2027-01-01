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

#include "logwriterutils.h"
#include "ctldtwainhandle.h"
#include "ctlstringconversion.h"
#include "ctlloadresources.h"
#include "dtwain_resource_constants2.h"
#include "winconst.h"
#include "ctllogmessage.h"

#include "dtwstrfn.h"
using namespace dynarithmic;

namespace dynarithmic
{
    bool LogMessageImpl(LPCWSTR message)
    {
        auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE | DTWAIN_TEST_NOTHROW);
        if (pHandle)
        {
            std::wstring actualMessage;
            if (message)
                actualMessage = message;
            auto sMsg = GetResourceStringFromMapW(IDS_DTWAIN_USERMSG_INDICATOR) + L' ' + actualMessage;

            LogWriterUtils::WriteLogInfoW(sMsg);
            return true;
        }
        return false;
    }
}

extern "C" DTWAIN_BOOL DLLENTRY_DEF DTWAIN_LogMessage(LPCTSTR message)
{
    auto [pHandle, pSource] = VerifyHandles(nullptr, DTWAIN_VERIFY_DLLHANDLE | DTWAIN_TEST_NOTHROW);
    #ifdef _UNICODE
    auto bRet = DTWAIN_LogMessageW(message);
    #else
    auto bRet = DTWAIN_LogMessageA(message);
    #endif
    return bRet;
}

