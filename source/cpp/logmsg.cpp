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
#include <windows.h>
#include <ctime>
#include <cstdio>
#include <sstream>
#include <iostream>
#ifdef _WIN32
#else
#include <dlfcn.h>
#endif
#include <string>
#include "logmsg.h"
#include "ctlstringdefs.h"
#include "ctlfileutils.h"
#include "ctlthreadutils.h"
#include "ctltwainlogging.h"
#include "ctlstringconversion.h"
#include "dtwain_resource_constants2.h"
#include "ctlloadresources.h"
#include "ctliface.h"

using namespace dynarithmic;

/////////////////////////////////////////////////////////////////////////////
std::mutex CLogSystem::s_logMutex;

namespace dynarithmic
{
    std::string CBaseLogger::getTime()
    {
        const auto currentDateTime = std::chrono::system_clock::now();
        const auto currentDateTimeTimeT = std::chrono::system_clock::to_time_t(currentDateTime);
        std::tm currentDateTimeLocalTime = {};
        #ifdef _MSC_VER
        localtime_s(&currentDateTimeLocalTime, &currentDateTimeTimeT);
        #else
        ::localtime_r(&currentDateTimeLocalTime, &currentDateTimeTimeT);
        #endif
        const auto ms = std::chrono::time_point_cast<std::chrono::milliseconds>(currentDateTime).time_since_epoch().count() % 1000;
        std::ostringstream strm;
        strm << std::put_time(&currentDateTimeLocalTime, "[%Y-%m-%d %X")
            << "." << std::setfill('0') << std::setw(3) << ms << "] ";
        return strm.str();
    }

    std::string CBaseLogger::getThreadID()
    {
        auto str = getThreadIdAsString();
        std::string result = "Thread [" + str + "] ";
        return result;
    }

    std::string CBaseLogger::applyDecoration(std::string_view msg)
    {
        std::string total = getTime() + getThreadID() + msg.data();
        if (total.back() != '\n')
            total += '\n';
        return total;
    }

    void CBaseLogger::generic_outstream(std::ostream& os, std::string_view msg)
    {
        os << msg << '\n';
    }

    void StdCout_Logger::trace(std::string_view msg)
    {
        std::cout << applyDecoration(msg);
    }

    #ifdef _WIN32
    void DebugMonitor_Logger::trace(std::string_view msg)
    {
        const auto decoratedMsg = applyDecoration(msg);

        const auto [wideMsg, converted] =
            stringconversion::Convert_UTF8_To_UTF16(decoratedMsg);

        if (converted)
            OutputDebugStringW(wideMsg.c_str());
        else
            OutputDebugStringA(decoratedMsg.c_str());
    }
    #else
    void DebugMonitor_Logger::trace(std::string_view ) { generic_outstream(std::cout, applyDecoration()); }
    #endif

    File_Logger::File_Logger(const LPCSTR filename, const LoggingTraits& fTraits)
    {
        if (fTraits.m_bCreateDirectory)
        {
            // auto-create the directory
            const auto dirCreated = fileutils::create_directory(fileutils::get_parent_directory(fTraits.m_filename.c_str(), false).c_str());
            if (!dirCreated.first)
            {
                m_bFileCreated = false;
                return;
            }
        }
        if (fTraits.m_bAppend)
            m_ostr.open(filename, std::ios::app);
        else
            m_ostr.open(filename);
        m_bFileCreated = m_ostr?true:false;
        if (m_bFileCreated)
            m_fileName = filename;
    }

    File_Logger::~File_Logger()
    {
        try
        {
            if (m_ostr.is_open())
                m_ostr.close();
        }
        catch (...)
        {
        }
    }

    void File_Logger::checkAutoCount()
    {
        if (m_autoSaveThreshold > 0 && m_currentLineCount > 0)
        {
            if ((m_currentLineCount % m_autoSaveThreshold) == 0)
            {
                // Save the current log file and reopen it for appending
                if (m_ostr.is_open())
                    m_ostr.close();

                if (m_ostr.fail()) 
                {
                    std::ostringstream strm;
                    strm << "Error closing log file " << m_fileName;
                    OutputDebugStringA(strm.str().c_str());
                }
                else
                    m_ostr.open(m_fileName, std::ios::app);
            }
        }
    }

    void File_Logger::setAutoSaveThreshold(int64_t count)
    {

        m_autoSaveThreshold = count < 0 ? -1LL : count;
        m_currentLineCount = 0;
    }

    void File_Logger::trace(std::string_view msg)
    {
        // Bump up the line count
        ++m_currentLineCount;

        // Check if the log file is to be saved and then reopened
        checkAutoCount();

        if (m_ostr)
            generic_outstream(m_ostr, getTime() + getThreadID() + msg.data());
    }

    BOOL StdCout_Logger::ConsoleCtrlHandler(DWORD dwCtrlType)
    {
        switch (dwCtrlType) 
        {
            case CTRL_C_EVENT:
            case CTRL_BREAK_EVENT:
            case CTRL_CLOSE_EVENT:
            case CTRL_LOGOFF_EVENT:
            case CTRL_SHUTDOWN_EVENT:
                SysDestroyNoCheck();
                return TRUE;
            default:
                return FALSE;
        }
    }

    StdCout_Logger::StdCout_Logger(const LoggingTraits& lTraits)
    {
        if (lTraits.m_bSetConsoleHandler)
            SetConsoleCtrlHandler(ConsoleCtrlHandler, TRUE);
    }

    StdCout_Logger::~StdCout_Logger()
    {
        FreeConsole();
    }
}

void Callback_Logger::trace(std::string_view msg)
{
    if (UserDefinedLoggerExists(m_pHandle))
    {
        auto fullMessage = getTime() + getThreadID();
        fullMessage.append(msg);

        WriteUserDefinedLogMsgA(m_pHandle, fullMessage.c_str());
    }
}

CLogSystem::CLogSystem() : m_pDLLHandle{}, m_nCurrentIndentLevel(0),
                           m_nIndentSize(3), m_bEnable(false),
                           m_bPrintTime(false), m_bPrintAppName(false), m_bFileOpenedOK(false),
                           m_bErrorDisplayed(false)
{}

/////////////////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////////////////

void CLogSystem::GetModuleName(HINSTANCE hInst)
{
    // get application path and name
    #ifdef WIN32
    char buf[_MAX_PATH+1];
    GetModuleFileNameA(hInst, buf, _MAX_PATH);
    m_csAppName = GetBaseName(buf);
#else
    // code for Linux using dladdr
    #endif
}

bool CLogSystem::SetLogSaveThreshold(int64_t lineCount)
{
    auto iter = app_logger_map.find(FILE_LOGGING);
    if (iter != app_logger_map.end())
    {
        auto pFileLogger = static_cast<File_Logger*>(iter->second.get());
        pFileLogger->setAutoSaveThreshold(lineCount);
        return true;
    }
    return false;
}

bool CLogSystem::InitLogger(int loggerType, LPCTSTR pOutputFilename, HINSTANCE hInst, const LoggingTraits& lTraits)
{
    bool loggerSet = false;
    GetModuleName(hInst);
    auto iter = app_logger_map.find(loggerType);
    if (iter == app_logger_map.end())
    {
        switch (loggerType)
        {
            case CONSOLE_LOGGING:
                app_logger_map[CONSOLE_LOGGING] = std::make_shared<StdCout_Logger>(lTraits);
                loggerSet = true;
            break;
            case DEBUG_WINDOW_LOGGING:
                app_logger_map[DEBUG_WINDOW_LOGGING] = std::make_shared<DebugMonitor_Logger>();
                loggerSet = true;
            break;
            case FILE_LOGGING:
            {
                auto filelogging = std::make_shared<File_Logger>(stringconversion::Convert_NativePtr_To_Ansi(pOutputFilename).c_str(), lTraits);
                if (filelogging->isFileCreated())
                {
                    app_logger_map[FILE_LOGGING] = filelogging;
                    filelogging->setAutoSaveThreshold(CTL_StaticData::GetLogFileSaveThreshold());
                    loggerSet = true;
                }
                else
                    loggerSet = false;
            }
            break;
            case CALLBACK_LOGGING:
                app_logger_map[CALLBACK_LOGGING] = std::make_shared<Callback_Logger>(m_pDLLHandle);
                loggerSet = true;
            break;
            default:;
        }
    }
    else
        loggerSet = true;
    m_bEnable = loggerSet;
    return m_bEnable;
}

void CLogSystem::DisableLogger(int loggerType)
{
    app_logger_map.erase(loggerType);
    m_bEnable = !app_logger_map.empty();
}

void CLogSystem::DisableAllLoggers()
{
    app_logger_map.clear();
    m_bEnable = false;
}

bool CLogSystem::InitConsoleLogging(HINSTANCE hInst, const LoggingTraits& lTraits)
{
#ifdef _WIN32
    FILE* fDummy;
    BOOL bRet = AllocConsole();
    if (bRet)
    {
        freopen_s(&fDummy, "CONOUT$", "w", stdout);
        SetConsoleOutputCP(65001); // Use UTF-8 for console logging
#endif
        InitLogger(CONSOLE_LOGGING, nullptr, hInst, lTraits);
    }
    return bRet ? true : false;
}

bool CLogSystem::InitDebugWindowLogging(HINSTANCE hInst)
{
    InitLogger(DEBUG_WINDOW_LOGGING, nullptr, hInst);
    return true;
}

bool  CLogSystem::InitCallbackLogging(HINSTANCE hInst)
{
    InitLogger(CALLBACK_LOGGING, nullptr, hInst);
    return true;
}

bool CLogSystem::InitFileLogging(LPCTSTR pOutputFilename, HINSTANCE hInst, const LoggingTraits& fTraits)
{
    bool bLogOpen = false;
    if (pOutputFilename)
        bLogOpen = InitLogger(FILE_LOGGING, pOutputFilename, hInst, fTraits);
    return bLogOpen;
}

void CLogSystem::SetDLLHandle(CTL_TwainDLLHandle* pHandle)
{
    m_pDLLHandle = pHandle;
}

void CLogSystem::PrintBanner(bool bStarted) const
{
    std::string LogMsg;
    if (bStarted)
        LogMsg = "****** " + GetResourceStringFromMap(IDS_LOGMSG_LOGSTARTED) + " ******\n";
    else
        LogMsg = "****** " + GetResourceStringFromMap(IDS_LOGMSG_LOGENDED) + " ******\n";
    StatusOutFast(LogMsg.c_str());
}

/////////////////////////////////////////////////////////////////////////////

void CLogSystem::Enable(bool bEnable)
{
    m_bEnable = bEnable;
}

/////////////////////////////////////////////////////////////////////////////
bool CLogSystem::StatusOutFast(LPCSTR fmt) const
{
    if (!m_bEnable)
        return true;

    WriteOnDemand(fmt);
    return true;
}

bool CLogSystem::WriteOnDemand(std::string_view fmt) const
{
    std::scoped_lock g(s_logMutex);
    for (const auto& m : app_logger_map)
        m.second->trace(fmt);
    return true;
}

bool CLogSystem::Flush() const
{
    return WriteOnDemand("");
}
/////////////////////////////////////////////////////////////////////////////

std::string CLogSystem::GetBaseName(std::string_view path)
{
    StringArray rArray;
    filenameutils::SplitPath(path, rArray);
    return rArray[filenameutils::NAME_POS];
}

/////////////////////////////////////////////////////////////////////////////

std::string CLogSystem::GetBaseDir(std::string_view path)
{
    StringArray rArray;
    filenameutils::SplitPath(path, rArray);
    return rArray[filenameutils::DIRECTORY_POS];
}

void CLogSystem::OutputDebugStringFull(std::string_view s) const
{
    for (const auto& m : app_logger_map)
        m.second->trace(s);
}

std::string CLogSystem::GetDebugStringFull(std::string_view s)
{
    std::ostringstream strm;
    if ( m_csAppName.empty() )
        m_csAppName = "Unknown App";
    strm << m_csAppName << " : " << CBaseLogger::getTime() << " : " << s;
    return strm.str();
}
