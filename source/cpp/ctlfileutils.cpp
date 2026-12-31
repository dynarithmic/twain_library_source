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
#include <fstream>
#include "ctlfileutils.h"
#include "ctlwindowsimpl.h"
#include "ctlguidimpl.h"
#include "ctlstringconversion.h"
namespace dynarithmic
{
    namespace fileutils
    {
        bool delete_file(const wchar_t* filename)
        {
            try
            {
                filesys::remove(filename);
            }
            catch (filesys::filesystem_error&)
            {
                return false;
            }
            return true;
        }

        std::uintmax_t delete_directory(const wchar_t* directory)
        {
            auto p = filesys::path(directory);
            return filesys::remove_all(p);
        }

        std::wstring get_parent_directory(const wchar_t* filename, bool bAddBackSlash)
        {
            auto p = filesys::path(filename);
            const auto& p2 = p.remove_filename();
            auto str = p2.wstring();
            if (!bAddBackSlash)
                str = WindowsAPIImplW::RemoveBackslashFromDirectory(str);
            else
                str = WindowsAPIImplW::AddBackslashToDirectory(str);
            return str;
        }

        std::pair<bool, std::wstring> parent_directory_exists(const wchar_t* filename)
        {
            try
            {
                const auto str = get_parent_directory(filename);
                if (str.empty())
                    return { true, {} };
                if (filesys::exists(str))
                    return { true, {} };
                return { false, {} };
            }
            catch (filesys::filesystem_error& e)
            {
                return { false, stringconversion::Convert_AnsiPtr_To_Wide(e.what()) };
            }
        }

        bool file_exists(const wchar_t* filename)
        {
            return filesys::exists(filename);
        }

        std::wstring temp_directory_path(bool bWithSeparator)
        {
            auto retVal = filesys::temp_directory_path().string();
            if (bWithSeparator && !retVal.empty())
            {
                std::wstring tempStr(retVal.begin(), retVal.end());
                tempStr = WindowsAPIImplW::AddBackslashToDirectory(tempStr);
                return tempStr;
            }
            return { retVal.begin(), retVal.end() };
        }

        std::pair<bool, std::wstring> create_directory(const wchar_t* directory)
        {
            try
            {
                std::error_code eCode;
                bool directory_created = filesys::create_directories(directory, eCode);
                if (eCode.value() == 0 || directory_created)
                    return { true, {} };
                return { false, stringconversion::Convert_Ansi_To_Wide(eCode.message()) };
            }
            catch (std::exception& e)
            {
                return { false, stringconversion::Convert_AnsiPtr_To_Wide(e.what()) };
            }
        }

        bool directory_writeable(const wchar_t* filename)
        {
            auto parentDir = get_parent_directory(filename);
            auto guidName = parentDir + GetGUIDImpl<std::wstring>();
            std::ofstream testStream(guidName); 
            if (testStream.is_open())
            {
                testStream.close();
                delete_file(guidName.c_str());
                return true;
            }
            return false;
        }

        std::pair<bool, std::error_code> copy_file(const wchar_t* strIn, const wchar_t* strOut, filesys::copy_options opts)
        {
            if (strIn && strOut)
            {
                std::wstring inFile = strIn;
                std::wstring outFile = strOut;
                std::error_code ec;
                const bool copied = filesys::copy_file(filesys::path(inFile), filesys::path(outFile), opts, ec);
                return { copied, ec };
            }
            return { false, {} };
        }
    }
}