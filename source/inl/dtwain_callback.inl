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
#ifndef DTWAINCALLBACK_INL
#define DTWAINCALLBACK_INL
#include "ctltwainlogging.h"
#include "dtwtype.h"
#include "logwriterutils.h"

#define CALLBACK32_EXISTS(pHandle) ((pHandle)->m_pCallbackFn != 0)
#define CALLBACK64_EXISTS(pHandle) ((pHandle)->m_pCallbackFn64 != 0)
#define CALLBACK_EXISTS(pHandle) (CALLBACK32_EXISTS(pHandle) || CALLBACK64_EXISTS(pHandle))

namespace dynarithmic
{
    template <typename CallbackType, typename UserType>
    struct CallbackInfo
    {
        CallbackType Fn;
        UserType UserData;
        LRESULT retvalue;
        CallbackInfo(CallbackType theFn = NULL, UserType theUserData = 0) :
            Fn(theFn), UserData(theUserData), retvalue(1)
        {
        }
    };

    template <typename CallbackType, typename UserType>
    LRESULT CallOneCallback(CallbackType Fn, WPARAM wParam, LPARAM lParam, UserType UserData)
    {
        return (*Fn)(wParam, lParam, UserData);
    }

    template <typename CallbackType, typename UserType>
    struct CallBatchProcessor
    {
        CallBatchProcessor(WPARAM wParam, LPARAM lParam) :thewparm(wParam), thelparm(lParam) {}

        void operator() (CallbackInfo<CallbackType, UserType>& Info)
        {
            Info.retvalue = CallOneCallback(Info.Fn, thewparm, thelparm, Info.UserData);
        }

    private:
        WPARAM thewparm;
        LPARAM thelparm;
    };

    template <typename CallbackType, typename UserType>
    LRESULT ExecuteCallback(CallbackType Fn, HWND hWnd, UINT uMsg,
        WPARAM wParam, LPARAM lParam, UserType uType)
    {
        LRESULT lResult = -1;
        try
        {
            LogDTWAINMessage(hWnd, uMsg, wParam, lParam, true);
            lResult = CallOneCallback(Fn, wParam, lParam, uType);
        }
        catch (...)
        {
            if (CTL_StaticData::GetLogFilterFlags() & DTWAIN_LOG_MISCELLANEOUS)
            {
                const std::string sError = "In ExecuteCallback: Exception encountered when logging using callback...";
                LogWriterUtils::WriteLogInfoIndentedA(sError);
            }
        }
        return lResult;
    }
}
#endif
