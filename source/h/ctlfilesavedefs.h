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
#ifndef CTLFILESAVEDEFS_H
#define CTLFILESAVEDEFS_H

#include <vector>
#include <string>
#include "mapdefs.h"
#include "ctlstringdefs.h"

namespace dynarithmic
{
    struct FileSaveNode
    {
        int m_FileType;
        std::wstring m_sTotalFilter;
        std::wstring m_sExtension;
        FileSaveNode();
        FileSaveNode(int fType, const std::wstring& filter1, const std::wstring& filter2, std::wstring ext);
        auto& GetTotalFilter() { return m_sTotalFilter; }
        auto& GetExtension() { return m_sExtension; }
    };

    struct FileFormatNode
    {
        std::wstring m_formatName;
        std::vector<std::wstring> m_vExtensions;
        FileFormatNode(std::wstring name, std::vector<std::wstring> vExt) :
            m_formatName(std::move(name)), m_vExtensions(std::move(vExt)) {}
    };

    using CTL_FileSaveMap = BASIC_MAPTYPE_<int, FileSaveNode>;
    using CTL_AvailableFileFormatsMap = BASIC_MAPTYPE_<LONG, FileFormatNode>;
}
#endif
