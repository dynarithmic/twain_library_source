/*
    This file is part of the Dynarithmic TWAIN Library (DTWAIN).
    Copyright (c) 2002-2026 Dynarithmic Software.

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
#include "dtwaindefs.h"
#include "OCRInterface.h"
#include "ctlstringutils.h"
#include "ctlstringconversion.h"
#include <tchar.h>

#include "capconst.h"

namespace dynarithmic
{
    LONG GetOCRInfo(OCREngine* pEngine, OCRINFOFUNC pFunc, LPTSTR szInfo, LONG nMaxLen)
    {
        const CTL_StringType pName = stringconversion::Convert_Ansi_To_Native((pEngine->*pFunc)());
        const int nLen = static_cast<int>(pName.length());
        if (szInfo == nullptr)
            return nLen;
        const int nRealLen = (std::min)(static_cast<int>(nMaxLen), nLen);
        basicstringutils::CopyN(szInfo, pName.c_str(), nRealLen);
        szInfo[nRealLen] = _T('\0');
        return nRealLen;
    }
}

using namespace dynarithmic;

OCRCapInfo& OCREngine::GetOCRCapInfo(LONG nCap) { return m_AllCapValues[nCap]; }

OCREngine::OCREngine(CTL_TwainDLLHandle* pHandle) : m_OCRIdentity{}, m_nCurrentPage(0), m_bIsActivated(false), 
                                                    m_nLastOCRError(0), m_pHandle(pHandle)
{
    m_mapOperations[DTWAIN_CAPGET] = DTWAIN_CO_GET;
    m_mapOperations[DTWAIN_CAPGETDEFAULT] = DTWAIN_CO_GETDEFAULT;
    m_mapOperations[DTWAIN_CAPGETCURRENT] = DTWAIN_CO_GETCURRENT;
    m_mapOperations[DTWAIN_CAPSET] = DTWAIN_CO_SET;
    m_mapOperations[DTWAIN_CAPRESET] = DTWAIN_CO_RESET;
}

OCREngine::~OCREngine() = default;
bool OCREngine::IsInitialized() const { return false; }
bool OCREngine::SetOptions(OCRJobOptions& /*options*/) { return false; }
LONG OCREngine::StartOCR() { return 0; }
LONG OCREngine::StartOCR(CTL_StringType /*filename*/) {return 0;}
LONG OCREngine::GetLastError() const { return m_nLastOCRError; }
std::string OCREngine::GetErrorString(LONG /*errCode*/) { return ""; }
void OCREngine::SetOkErrorCode() { m_nLastOCRError = 0; }
void OCREngine::SetLastError(LONG errCode) { m_nLastOCRError = errCode; }
bool OCREngine::IsReturnCodeOk(LONG /*returnCode*/) { return true; }
std::string OCREngine::GetReturnCodeString(LONG /*returnCode*/) { return ""; }
bool OCREngine::SetFileType() { return false; }
bool OCREngine::SetFileName() { return false;}
std::string OCREngine::GetOCRVersionInfo() { return "Unknown OCR Engine"; }
bool OCREngine::SetOCRVersionIdentity(const OCRVersionIdentity& vIdentity) { m_OCRIdentity = vIdentity; return true;}
bool OCREngine::SetOCRVersionIdentity() { return false; }
std::string OCREngine::GetManufacturer() const { return m_OCRIdentity.Manufacturer;}
std::string OCREngine::GetProductFamily() const { return m_OCRIdentity.ProductFamily;}
std::string OCREngine::GetProductName() const { return m_OCRIdentity.ProductName;}
OCRVersionIdentity OCREngine::GetOCRVersionIdentity() { return m_OCRIdentity; }
bool OCREngine::ShutdownOCR(int&) { return true; }
bool OCREngine::IsActivated() const { return m_bIsActivated; }
void OCREngine::SetActivated(bool bActive) { m_bIsActivated = bActive; }
LONG OCREngine::StartupOCREngine() { return 0; }

std::string OCREngine::GetCachedFile() const { return m_OCRCache.sOCRFileName; }
std::string OCREngine::GetCachedText() const { return m_OCRCache.sOCRText; }

void OCREngine::AddCharacterInfo(LONG nPage, const OCRCharacterInfo& cInfo)
{
    auto itMap = m_OCRCharMap.find(nPage);
    if ( itMap == m_OCRCharMap.end() )
        itMap = m_OCRCharMap.insert(make_pair(nPage, std::vector<OCRCharacterInfo>())).first;
    itMap->second.push_back(cInfo);
}

void OCREngine::SetBaseOption(int nWhichOption, bool bSet/*=true*/)
{
    if ( bSet)
        m_baseOptions.set(nWhichOption);
    else
        m_baseOptions.reset(nWhichOption);
}

void OCREngine::SetCachedFile(const std::string& filename) { m_OCRCache.sOCRFileName = filename; }
void OCREngine::SetCachedText(const std::string& sText) { m_OCRCache.sOCRText = sText; }

    // OCR capability functions similar to TWAIN protocol
bool OCREngine::GetCapValues(LONG nOCRCap, LONG CapType, OCRLongArrayValues& vals)
{
    const auto it = m_AllCapValues.find(nOCRCap);
    if ( it != m_AllCapValues.end())
    {
        const OCRCapInfo &CapInfo = it->second;
        if (nOCRCap == DTWAIN_OCRCV_SUPPORTEDCAPS)
        {
            vals = CapInfo.m_longData.containerdata_array[OCRCapInfo::GETCONTAINER];
            return true;
        }
        if ( CapInfo.GetCapDataType() == DTWAIN_ARRAYLONG )
        {
            // Check if operation exists
            const auto itOp = m_mapOperations.find(CapType);
            if ( itOp != m_mapOperations.end())
            {
                // Now check if cap supports these operations
                if (CapInfo.GetCapOperations() & itOp->second)
                {
                    // Cap is supported, and supports the operation
                    // so now call the process function
                    return ProcessGetCapValues(nOCRCap, CapType, vals);
                }
            }
        }
    }
    return false;
}

bool OCREngine::GetCapValues(LONG nOCRCap, LONG CapType, OCRStringArrayValues& vals)
{
    const auto it = m_AllCapValues.find(nOCRCap);
    if ( it != m_AllCapValues.end())
    {
        const OCRCapInfo &CapInfo = it->second;
        if ( CapInfo.GetCapDataType() == DTWAIN_ARRAYANSISTRING )
        {
            // Check if operation exists
            const auto itOp = m_mapOperations.find(CapType);
            if ( itOp != m_mapOperations.end())
            {
                // Now check if cap supports these operations
                if (CapInfo.GetCapOperations() & itOp->second)
                {
                    // Cap is supported, and supports the operation
                    // so now call the process function
                    return ProcessGetCapValues(nOCRCap, CapType, vals);
                }
            }
        }
    }
    return false;
}


bool OCREngine::SetCapValues(LONG nOCRCap, LONG SetType, const OCRLongArrayValues& vals)
{
    const auto it = m_AllCapValues.find(nOCRCap);
    if ( it != m_AllCapValues.end())
    {
        const OCRCapInfo &CapInfo = it->second;
        if ( CapInfo.GetCapDataType() == DTWAIN_ARRAYLONG )
        {
            // Check if operation exists
            const auto itOp = m_mapOperations.find(SetType);
            if ( itOp != m_mapOperations.end())
            {
                // Now check if cap supports these operations
                if (CapInfo.GetCapOperations() & itOp->second)
                {
                    // Cap is supported, and supports the operation
                    // so now call the process function
                    return ProcessSetCapValues(nOCRCap, SetType, vals);
                }
            }
        }
    }
    return false;
}

bool OCREngine::SetCapValues(LONG nOCRCap, LONG SetType, const OCRStringArrayValues& vals)
{
    const auto it = m_AllCapValues.find(nOCRCap);
    if ( it != m_AllCapValues.end())
    {
        const OCRCapInfo &CapInfo = it->second;
        if ( CapInfo.GetCapDataType() == DTWAIN_ARRAYANSISTRING )
        {
            // Check if operation exists
            const auto itOp = m_mapOperations.find(SetType);
            if ( itOp != m_mapOperations.end())
            {
                // Now check if cap supports these operations
                if (CapInfo.GetCapOperations() & itOp->second)
                {
                    // Cap is supported, and supports the operation
                    // so now call the process function
                    return ProcessSetCapValues(nOCRCap, SetType, vals);
                }
            }
        }
    }
    return false;
}

bool OCREngine::IsCapSupported(LONG nOCRCap) const
{
    return m_AllCapValues.find(nOCRCap) != m_AllCapValues.end();
}

bool OCREngine::SetAllFileTypes(const FileTypeArray& allTypes)
{
    m_fileTypes = allTypes;
    return true;
}

OCREngine::FileTypeArray OCREngine::GetAllFileTypes() const { return m_fileTypes; }
void OCREngine::AddCapValue(LONG nCap, const OCRCapInfo& capInfo)
{
    m_AllCapValues.insert({ nCap, capInfo });
}

LONG OCREngine::GetCapDataType(LONG nOCRCap) const
{
    const auto it = m_AllCapValues.find(nOCRCap);
    if ( it != m_AllCapValues.end())
    {
        const OCRCapInfo &CapInfo = it->second;
        return CapInfo.GetCapDataType();
    }
    return -1;
}

bool OCREngine::GetSupportedCaps(OCRLongArrayValues& vals) const
{
    vals.resize(0);
    auto it = m_AllCapValues.begin();
    while (it != m_AllCapValues.end())
    {
        vals.push_back(it->first);
        ++it;
    }
    return true;
}

bool OCREngine::GetBaseOption(int nWhichOption) const
{
    return m_baseOptions.test(nWhichOption);
}

void OCREngine::RegisterCapability(LONG capNameIn, LONG capDataTypeIn, LONG capOperationsIn,
                                   const OCRCapInfo::CapDataContainer& vContainerTypes, 
                                   const OCRCapInfo::LongDataContainer& dataContainer)
{
    OCRCapInfo capInfo;
    capInfo.RegisterCapability(capNameIn, capDataTypeIn, capOperationsIn, vContainerTypes, dataContainer);
    AddCapValue(capNameIn, capInfo);
}

void OCREngine::RegisterCapability(LONG capNameIn, LONG capDataTypeIn, LONG capOperationsIn,
                                   const OCRCapInfo::CapDataContainer& vContainerTypes, 
                                   const OCRCapInfo::StringDataContainer& dataContainer)
{
    OCRCapInfo capInfo;
    capInfo.RegisterCapability(capNameIn, capDataTypeIn, capOperationsIn, vContainerTypes, dataContainer);
    AddCapValue(capNameIn, capInfo);
}

bool OCREngine::ProcessGetCapValues(LONG, LONG, OCRLongArrayValues&) { return false; }
bool OCREngine::ProcessGetCapValues(LONG, LONG, OCRStringArrayValues&) { return false; }
bool OCREngine::ProcessSetCapValues(LONG, LONG, const OCRLongArrayValues&) { return false; }
bool OCREngine::ProcessSetCapValues(LONG, LONG, const OCRStringArrayValues&) { return false; }
void OCREngine::ClearCharacterInfoMap() { m_OCRCharMap.clear(); }
void OCREngine::SetCurrentPageNumber(int PageNo) { m_nCurrentPage = PageNo; }
int OCREngine::GetCurrentPageNumber() const { return m_nCurrentPage; }

std::vector<OCRCharacterInfo>& OCREngine::GetCharacterInfo(LONG nPage, int& status)
{
    const auto it = m_OCRCharMap.find(nPage);
    status = -1;
    if ( it != m_OCRCharMap.end())
    {
        status = 0;
        return it->second;
    }
    return m_InvalidOCRCharInfo;
}

void OCREngine::SetPageTextMap(LONG nPage, const std::string& sData)
{
    m_OCRPageTextMap[nPage] = sData;
}

std::string OCREngine::GetOCRText(LONG nPage)
{
    const auto it = m_OCRPageTextMap.find(nPage);
    if ( it != m_OCRPageTextMap.end())
        return it->second;
    return {};
}

bool OCREngine::IsValidOCRPage(LONG nPage) const
{
    return
        m_OCRPageTextMap.find(nPage) != m_OCRPageTextMap.end();
}

bool OCREngine::SetPDFFileTypes(OCRPDFInfo::enumPDFColorType nWhich, LONG fileType, LONG pixelType, LONG bitDepth)
{
    m_OCRPDFInfo.FileType[nWhich] = fileType;
    m_OCRPDFInfo.BitDepth[nWhich] = bitDepth;
    m_OCRPDFInfo.PixelType[nWhich] = pixelType;
    return true;
}

int OCREngine::GetInternalOCRFileType(int fileType, OCREngineType engineType)
{
    if (fileType != DTWAIN_TEXT && fileType != DTWAIN_TEXTMULTI)
    {
        return fileType;
    }

    constexpr int formatsPerEngine = 2;

    return fileType + static_cast<int>(engineType) * formatsPerEngine;
}