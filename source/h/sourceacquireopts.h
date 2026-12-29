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
#ifndef SOURCEACQUIREOPTS_H
#define SOURCEACQUIREOPTS_H

#include "ctliface.h"
#include "notimpl.h"
#include <tchar.h>
#include "ctlstringconversion.h"

namespace dynarithmic
{
    enum { ACQUIRENATIVE=1, ACQUIREBUFFERED, ACQUIREFILE, ACQUIRECLIPBOARD, ACQUIRENATIVEEX, ACQUIREBUFFEREDEX,
        ACQUIREAUDIONATIVE, ACQUIREAUDIOFILE, ACQUIREAUDIONATIVEEX};
    struct SourceAcquireOptions : NotImpl<SourceAcquireOptions>
    {
        DTWAIN_HANDLE DLLHandle;
        DTWAIN_SOURCE Source;
        LONG nPixelType;
        LONG nMaxPages;
        LONG nTransferMode;
        bool bShowUI;
        bool bIsUIOnly;
        bool bRemainOpen;
        int nOrigAcquireType;
        int nActualAcquireType;
        LONG   return_status;
        DTWAIN_ARRAY UserArray = {};
        bool     bDiscardDibs; // = false,
        LONG     lFileType; // = -1,
        LONG     lFileFlags; // = 0,
        std::wstring lpszFile; // = _T(""),
        DTWAIN_ARRAY  FileList; //
        bool bUseClipboard = false;

        SourceAcquireOptions(DTWAIN_HANDLE hnd = nullptr,
                             DTWAIN_SOURCE src = nullptr,
                             LONG pixType=0,
                             LONG maxPages=0,
                             LONG transferMode=0,
                             bool showui=true,
                             bool remainopen=true,
                             bool isUIOnly = false,
                             int whichTrans=0,
                             LONG status=0,
                             DTWAIN_ARRAY uArray = nullptr,
                             bool discardPages=false,
                             LONG fileType=-1,
                             LONG fileflags=0,
                             std::wstring fileName = {},
                             DTWAIN_ARRAY fList = nullptr) :

                             DLLHandle(hnd),
                             Source(src),
                             nPixelType(pixType),
                             nMaxPages(maxPages),
                             nTransferMode(transferMode),
                             bShowUI(showui),
                             bIsUIOnly(isUIOnly),
                             bRemainOpen(remainopen),
                             nOrigAcquireType(whichTrans),
                             nActualAcquireType(0),
                             return_status(status),
                             UserArray(uArray),
                             bDiscardDibs(discardPages),
                             lFileType(fileType),
                             lFileFlags(fileflags),
                             lpszFile(fileName),
                             FileList(fList)
                              {}

        SourceAcquireOptions& setHandle(DTWAIN_HANDLE handle) { DLLHandle = handle; return *this;}
        SourceAcquireOptions& setSource(DTWAIN_SOURCE src) { Source = src; return *this; }
        SourceAcquireOptions& setPixelType(LONG pixType) { nPixelType = pixType; return *this; }
        SourceAcquireOptions& setMaxPages(LONG pages) { nMaxPages = pages; return *this; }
        SourceAcquireOptions& setTransferMode(LONG transMode) { nTransferMode = transMode; return *this; }
        SourceAcquireOptions& setShowUI(bool bShow) { bShowUI = bShow; return *this; }
        SourceAcquireOptions& setRemainOpen(bool bOpen) { bRemainOpen = bOpen; return *this; }
        SourceAcquireOptions& setAcquireType(int nType) { nOrigAcquireType = nType; return *this; }
        SourceAcquireOptions& setUserArray(DTWAIN_ARRAY uArray) { UserArray = uArray; return *this; }
        SourceAcquireOptions& setDiscardDibs(bool bSet) { bDiscardDibs = bSet; return *this; }
        SourceAcquireOptions& setFileType(LONG nType) { lFileType = nType; return *this; }
        SourceAcquireOptions& setFileFlags(LONG nFlags) { lFileFlags = nFlags; return *this; }
        SourceAcquireOptions& setFileName(LPCWSTR szFile) { lpszFile = szFile?szFile:L""; return *this; }
        SourceAcquireOptions& setFileList(DTWAIN_ARRAY fList) { FileList = fList; return *this; }
        SourceAcquireOptions& setStatus(LONG nStatus) { return_status = nStatus; return *this;}
        SourceAcquireOptions& setActualAcquireType(LONG acqType) { nActualAcquireType = acqType; return *this;}
        SourceAcquireOptions& setIsUIIOnly(bool bSet) { bIsUIOnly = bSet; return *this; }
        SourceAcquireOptions& setUseClipboard(bool bSet) { bUseClipboard = bSet; return *this; }
        LONG getStatus() const { return return_status; }
        DTWAIN_SOURCE getSource() const { return Source; }
        DTWAIN_HANDLE getHandle() const { return DLLHandle; }
        LONG getPixelType() const { return nPixelType; }
        bool getDiscardDibs() const { return bDiscardDibs; }
        bool getRemainOpen() const { return bRemainOpen; }
        LONG getAcquireType() const { return nOrigAcquireType; }
        bool getIsUIOnly() const { return bIsUIOnly; }
        DTWAIN_ARRAY getUserArray() const { return UserArray; }
        bool getShowUI() const { return bShowUI; }
        LONG getMaxPages() const { return nMaxPages; }
        DTWAIN_ARRAY getFileList() const { return FileList; }
        LONG getFileFlags() const { return lFileFlags; }
        LONG getFileType() const { return lFileType; }
        std::wstring getFileName() const { return lpszFile; }
        LONG getTransferMode() const { return nTransferMode; }
        LONG getActualAcquireType() const { return nActualAcquireType; }
        bool getUseClipboard() const { return bUseClipboard; }

        friend std::wostream& operator << (std::wostream& strm, const SourceAcquireOptions& src);
        friend std::ostream& operator << (std::ostream& strm, const SourceAcquireOptions& src);
    };

    inline std::wostream& operator << (std::wostream& strm, const SourceAcquireOptions& src)
    {
        std::wstring nuller = L"null";
        strm << L"DLLHandle=" << src.DLLHandle
            << L", Source=" << src.Source
            << L", nPixelType=" << src.nPixelType
            << L", nMaxPages=" << src.nMaxPages
            << L", nTransferMode=" << src.nTransferMode
            << L", bShowUI=" << src.bShowUI
            << L", bRemainOpen=" << src.bRemainOpen
            << L", nOrigAcquireType=" << src.nOrigAcquireType
            << L", nActualAcquireType=" << src.nActualAcquireType
            << L", return_status=" << src.return_status
            << L", UserArray=" << src.UserArray
            << L", bDiscardDibs=" << src.bDiscardDibs
            << L", lFileType=" << src.lFileType
            << L", lFileFlags=" << src.lFileFlags
            << L", lpszFile=" << src.lpszFile
            << L", FileList=" << src.FileList;
        return strm;
    }

    inline std::ostream& operator << (std::ostream& strm, const SourceAcquireOptions& src)
    {
        std::string nuller = "null";
        strm << "DLLHandle=" << src.DLLHandle
            << ", Source=" << src.Source
            << ", nPixelType=" << src.nPixelType
            << ", nMaxPages=" << src.nMaxPages
            << ", nTransferMode=" << src.nTransferMode
            << ", bShowUI=" << src.bShowUI
            << ", bRemainOpen=" << src.bRemainOpen
            << ", nOrigAcquireType=" << src.nOrigAcquireType
            << ", nActualAcquireType=" << src.nActualAcquireType
            << ", return_status=" << src.return_status
            << ", UserArray=" << src.UserArray
            << ", bDiscardDibs=" << src.bDiscardDibs
            << ", lFileType=" << src.lFileType
            << ", lFileFlags=" << src.lFileFlags
            << ", lpszFile=" << stringconversion::Convert_UTF16_To_UTF8(src.lpszFile).first
            << ", FileList=" << src.FileList;
        return strm;
    }

    DTWAIN_ACQUIRE    DTWAIN_LLAcquireNative( SourceAcquireOptions& opts );
    DTWAIN_ACQUIRE    DTWAIN_LLAcquireBuffered( SourceAcquireOptions& opts);
    DTWAIN_ACQUIRE    DTWAIN_LLAcquireFile( SourceAcquireOptions& opts );
    DTWAIN_ACQUIRE    DTWAIN_LLAcquireAudioNative(SourceAcquireOptions& opts);
    DTWAIN_ACQUIRE    DTWAIN_LLAcquireAudioFile(SourceAcquireOptions& opts);

    struct FileAcquireOptions
    {
        int fileType;
        int fileFlags;
        std::wstring fileName;
        DTWAIN_ARRAY fileList;
    };

    std::pair<DTWAIN_ARRAY, bool> AcquireHelper(CTL_TwainDLLHandle* pHandle, CTL_ITwainSource* pSource,
                                                int acquireType, bool discardDibs, int nTransferMode, bool bUseClipboard, 
                                                DTWAIN_ARRAY userArray, int PixelType, int nMaxPages, 
                                                bool bShowUI, const FileAcquireOptions* fileOps, LONG* pStatus);
    bool  AcquireAudioFileImpl(DTWAIN_SOURCE Source, LPCWSTR lpszFile, LONG lFileFlags,
                               LONG nMaxAudioClips, DTWAIN_BOOL bShowUI, DTWAIN_BOOL bCloseSource, LPLONG pStatus);
    bool  AcquireFileImpl(DTWAIN_SOURCE Source, LPCWSTR lpszFile, LONG lFileType, LONG  lFileFlags,
                          LONG PixelType, LONG lMaxPages, DTWAIN_BOOL bShowUI, DTWAIN_BOOL bCloseSource, LPLONG pStatus);

}
#endif
