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
#ifndef OCRINTERFACE_H
#define OCRINTERFACE_H

#include <string>
#include <vector>
#include <unordered_map>
#include <bitset>
#include <array>
#include <algorithm>
#include <dtwtype.h>
#include "ctlstringdefs.h"
#include "ctlstringutils.h"
#include "mapdefs.h"

#define OCROPTION_GETINFO         0
#define OCROPTION_STORECLEANTEXT1 1
#define OCROPTION_STORECLEANTEXT2 2
#ifdef _MSC_VER
#pragma warning (disable:4100)
#endif

#define OCR_ALLOPS_GET  (DTWAIN_CO_GET | DTWAIN_CO_GETDEFAULT |DTWAIN_CO_GETCURRENT )
#define OCR_ALLOPS_SET  (DTWAIN_CO_SET | DTWAIN_CO_RESET)
#define OCR_ALLOPS      (OCR_ALLOPS_GET | OCR_ALLOPS_SET)

namespace dynarithmic
{
    class CTL_TwainDLLHandle;

    enum class OCRInputType
    {
        File,
        DIB
    };

    struct OCRJobOptions
    {
        std::string sFileName;
        UINT nFileType;
        void *pOtherOptions;
    };

    enum class OCREngineType : int
    {
        Transym    = 0,
        Tesseract  = 1,
    };

    struct OCRVersionInfo
    {
        int MajorNum;  /* Major revision number of the software. */
        int MinorNum;  /* Incremental revision number of the software. */
        int Language;  /* e.g. TWLG_SWISSFRENCH */
        int Country;   /* e.g. TWCY_SWITZERLAND */
        std::string Info;      /* e.g. "1.0b3 Beta release" */
    };

    struct OCRVersionIdentity
    {
        OCRVersionInfo Version;         /* Identifies the piece of code              */
        std::string Manufacturer;    /* Manufacturer name, e.g. "Hewlett-Packard" */
        std::string ProductFamily;   /* Product family name, e.g. "ScanJet"       */
        std::string ProductName;     /* Product name, e.g. "ScanJet Plus"         */
    };

    class OCREngine;
    using OCREnginePtr = std::unique_ptr<OCREngine>;

    struct OCRCharacterInfo
    {
        std::vector<double> dConfidence;
        std::vector<int>    xPosition;
        std::vector<int>    yPosition;
        std::vector<int>    iChar;
        std::vector<int>    xWidth;
        std::vector<int>    yWidth;
        OCREngine *sourceEngine;
        int    nPage;
        OCRCharacterInfo(OCREngine* pEngine, int page = 0) : sourceEngine(pEngine),
                                                             nPage(page) { }

        void AddCharacterInfo(double dC, int xPos, int yPos, int iC, int xW, int yW)
        {
            dConfidence.push_back( dC );
            xPosition.push_back( xPos );
            yPosition.push_back( yPos );
            iChar.push_back( iC );
            xWidth.push_back( xW );
            yWidth.push_back( yW );
        }
    };

    struct OCRCapInfo
    {
        enum {GETCONTAINER, GETCURRENTCONTAINER, GETDEFAULTCONTAINER, SETCONTAINER, LASTCONTAINER};

        using DoubleDataContainer = std::array<std::vector<double>, LASTCONTAINER>;
        using LongDataContainer = std::array<std::vector<LONG>, LASTCONTAINER>;
        using StringDataContainer = std::array<std::vector<std::string>, LASTCONTAINER>;
        using CapDataContainer = std::vector<LONG>;

        struct ArrayConfigLong
        {
            LONG CapName;
            LONG CapOps;
            LongDataContainer dataContainer;
            CapDataContainer CapContainers;
            LONG RangeMin;
            LONG RangeMax;
        };

        struct ArrayConfigString
        {
            LONG CapName;
            LONG CapOps;
            StringDataContainer dataContainer;
            CapDataContainer CapContainers;
        };

        LONG m_CapValue;
        LONG m_CapDataType;
        LONG m_CapOperations;
        CapDataContainer m_CapContainerType;

        OCRCapInfo(LONG capValue,
                   LONG capDataType,
                   LONG capOperations,
                   const std::vector<LONG>& vCapContainerTypes) : m_CapValue(capValue),
                                         m_CapDataType(capDataType),
                                         m_CapOperations(capOperations),
                                         m_CapContainerType(4,0),
                                         m_doubleData{},
                                         m_longData{}
        { 
            SetCapContainerTypes(vCapContainerTypes);
        }

        OCRCapInfo() : m_CapValue(0), m_CapDataType(-1), m_CapOperations(-1), m_doubleData{}, m_longData{} { }

        LONG GetCapDataType() const { return m_CapDataType; }
        LONG GetCapOperations() const { return m_CapOperations; }

        struct DoubleData
        {
            DoubleDataContainer containerdata_array;
            double minvalue, maxvalue;
        };

        struct LongData
        {
            LongDataContainer containerdata_array;
            LONG minvalue, maxvalue;
        };

        struct StringData
        {
            StringDataContainer containerdata_array;
        };

        DoubleData m_doubleData;
        LongData m_longData;
        StringData m_stringData;

        DoubleData& GetDoubleData() { return m_doubleData; }
        LongData& GetLongData() { return m_longData; }
        StringData& GetStringData() { return m_stringData; }

        void SetCapInfo(LONG capValue, LONG capDataType, LONG capOps)
        {
            m_CapValue = capValue;
            m_CapDataType = capDataType;
            m_CapOperations = capOps;
        }

        void SetCapContainerTypes(const std::vector<LONG>& vGetTypes)
        {
            auto numVals = std::min<std::size_t>(4, vGetTypes.size());
            std::copy_n(vGetTypes.begin(), numVals, m_CapContainerType.begin());
            m_CapContainerType.resize(4);
        }

        void SetCapDataInfo(const DoubleDataContainer& aContainerData, double minvalue, double maxvalue)
        {
            m_doubleData.containerdata_array = aContainerData;
            m_doubleData.minvalue = minvalue;
            m_doubleData.maxvalue = maxvalue;
        }

        void SetCapDataInfo(const LongDataContainer& aContainerData, LONG minvalue, LONG maxvalue)
        {
            m_longData.containerdata_array = aContainerData;
            m_longData.minvalue = minvalue;
            m_longData.maxvalue = maxvalue;
        }

        void SetCapDataInfo(const StringDataContainer& aContainerData)
        {
            m_stringData.containerdata_array = aContainerData;
        }

        void SetStringData(const StringData& sData)
        {
            m_stringData = sData;
        }

        void RegisterCapability(LONG capNameIn,
                                LONG capDataTypeIn,
                                LONG capOperationsIn,
                                const CapDataContainer& vContainerTypes,
                                const LongDataContainer& dataContainer);

        void RegisterCapability(LONG capNameIn,
                                LONG capDataTypeIn,
                                LONG capOperationsIn,
                                const CapDataContainer& vContainerTypes,
                                const StringDataContainer& dataContainer);

    };

    struct OCRCacheInfo
    {
        std::string sOCRText;
        std::string  sOCRFileName;
    };

    struct OCRPDFInfo
    {
        using enumPDFColorType = enum {PDFINFO_BW, PDFINFO_COLOR, PDFINFO_GRAY};
        std::array<LONG, 3> FileType = {};
        std::array<LONG, 3> PixelType = {};
        std::array<LONG, 3> BitDepth = {};
    };

    struct OCRLoadingInfo
    {
        DWORD m_lastError = ERROR_SUCCESS;
        std::wstring m_failedFunction;
    };

    class OCREngine
    {
    public:
        using OCRLongArrayValues = std::vector<LONG>;
        using OCRStringArrayValues = std::vector<std::string>;
        using FileTypeArray = std::vector<UINT>;
        using OptionList = std::bitset<16>;
        using OCRCharacterInfoMap = BASIC_UNORDERED_MAPTYPE_<LONG, std::vector<OCRCharacterInfo> >;
        using OCRPageTextMap = BASIC_UNORDERED_MAPTYPE_<LONG, std::string>;

        BASIC_UNORDERED_MAPTYPE_<LONG, OCRCapInfo> m_AllCapValues;
        BASIC_UNORDERED_MAPTYPE_<LONG, LONG> m_mapOperations;
        OCRCacheInfo m_OCRCache;
        OCRPDFInfo m_OCRPDFInfo;
        OCRCapInfo& GetOCRCapInfo(LONG nCap);
        OCRLoadingInfo m_LoadingInfo;

        OCREngine(CTL_TwainDLLHandle* m_pHandle);
        virtual ~OCREngine();
        virtual bool IsInitialized() const;
        virtual bool SetOptions(OCRJobOptions& options);
        virtual LONG StartupOCREngine();
        virtual LONG StartOCR();
        virtual LONG StartOCR(std::wstring filename);
        virtual LONG StartOCR(HANDLE hDib) { return 0; };
        virtual LONG GetLastError() const;
        virtual std::string GetErrorString(LONG errCode);
        virtual void SetOkErrorCode();
        virtual void SetLastError(LONG errCode);
        virtual bool IsReturnCodeOk(LONG returnCode);
        virtual std::string GetReturnCodeString(LONG returnCode);
        virtual bool SetFileType();
        virtual bool SetFileName();
        virtual std::string GetOCRText(LONG nPage=0);
        virtual std::string GetOCRVersionInfo();
        virtual bool SetOCRVersionIdentity(const OCRVersionIdentity& vIdentity);
        virtual bool SetOCRVersionIdentity();
        virtual bool ShutdownOCR(int& status);
        virtual int GetNumPagesInFile(std::wstring /*szFileName*/, int&) {return 1;}
        virtual OCRInputType GetInputType() const { return OCRInputType::File; }
        std::string GetManufacturer() const;
        std::string GetProductFamily() const;
        std::string GetProductName() const;
        LONG GetPDFColorFileType() const { return m_OCRPDFInfo.FileType[OCRPDFInfo::PDFINFO_COLOR]; }
        LONG GetPDFBWFileType() const { return m_OCRPDFInfo.FileType[OCRPDFInfo::PDFINFO_BW]; }
        OCRVersionIdentity GetOCRVersionIdentity();
        std::string GetCachedFile() const;
        std::string GetCachedText() const;

        void AddCharacterInfo(LONG nPage, const OCRCharacterInfo& cInfo);
        void SetBaseOption(int nWhichOption, bool bSet=true);
        bool GetBaseOption(int nWhichOption) const;
        void SetCachedFile(const std::string& filename);
        void SetCachedText(const std::string& sText);
        void SetCurrentPageNumber(int PageNo);
        int GetCurrentPageNumber() const;
        bool IsActivated() const;
        void SetActivated(bool bActive=true);

        // OCR capability functions similar to TWAIN protocol
        bool GetCapValues(LONG nOCRCap, LONG CapType, OCRLongArrayValues& vals);
        bool GetCapValues(LONG nOCRCap, LONG CapType, OCRStringArrayValues& vals);
        bool SetCapValues(LONG nOCRCap, LONG SetType, const OCRLongArrayValues& vals);
        bool SetCapValues(LONG nOCRCap, LONG SetType, const OCRStringArrayValues& vals);
        bool IsCapSupported(LONG nOCRCap) const;
        bool GetSupportedCaps(OCRLongArrayValues& vals) const;
        bool SetPDFFileTypes(OCRPDFInfo::enumPDFColorType nWhich, LONG fileType, LONG pixelType, LONG bitDepth);
        bool SetAllFileTypes(const FileTypeArray& allTypes);
        FileTypeArray GetAllFileTypes() const;
        void AddCapValue(LONG nCap, const OCRCapInfo& capInfo);
        LONG GetCapDataType(LONG nOCRCap) const;
        void ClearCharacterInfoMap();
        std::vector<OCRCharacterInfo>& GetCharacterInfo(LONG nPage, int &status);
        void SetPageTextMap(LONG nPage, const std::string& sData);
        bool IsValidOCRPage(LONG nPage) const;
        CTL_TwainDLLHandle* GetDTWAINHandle() const { return m_pHandle; }
        OCREngineType GetOCREngineType() const { return m_EngineType; }
        void SetOCREngineType(OCREngineType eType) { m_EngineType = eType; }
        static int GetInternalOCRFileType(int fileType, OCREngineType engineType);
        auto& GetLoadingInfo() { return m_LoadingInfo; }

    protected:
        void RegisterCapability(LONG capNameIn,
                                LONG capDataTypeIn,
                                LONG capOperationsIn,
                                const OCRCapInfo::CapDataContainer& vContainerTypes,
                                const OCRCapInfo::LongDataContainer& dataContainer);

        void RegisterCapability(LONG capNameIn,
                                LONG capDataTypeIn,
                                LONG capOperationsIn,
                                const OCRCapInfo::CapDataContainer& vContainerTypes,
                                const OCRCapInfo::StringDataContainer& dataContainer);

        virtual bool ProcessGetCapValues(LONG, LONG, OCRLongArrayValues&);
        virtual bool ProcessGetCapValues(LONG, LONG, OCRStringArrayValues&);
        virtual bool ProcessSetCapValues(LONG, LONG, const OCRLongArrayValues&);
        virtual bool ProcessSetCapValues(LONG, LONG, const OCRStringArrayValues&);

    private:
        FileTypeArray m_fileTypes;
        OCRVersionIdentity m_OCRIdentity;
        OptionList m_baseOptions;
        OCRCharacterInfoMap m_OCRCharMap;
        OCRPageTextMap      m_OCRPageTextMap;
        int m_nCurrentPage;
        std::vector<OCRCharacterInfo> m_InvalidOCRCharInfo;
        bool m_bIsActivated;
        LONG m_nLastOCRError;
        CTL_TwainDLLHandle* m_pHandle;
        OCREngineType m_EngineType = OCREngineType::Transym;
    };

    struct OCRVerificationStatus
    {
        CTL_TwainDLLHandle* m_pHandle = {};
        OCREngine * m_pOCREngine = {};
        int m_ErrorCode = 0;
    };

    OCRVerificationStatus VerifyOCRHandles(DTWAIN_OCRENGINE Engine = nullptr);
    OCRVerificationStatus VerifyOCRHandlesEx(DTWAIN_OCRENGINE Engine);

    using OCRINFOFUNC = std::string(OCREngine::*)() const;
    LONG GetOCRInfo(OCREngine* pEngine, OCRINFOFUNC pFunc, LPTSTR szInfo, LONG nMaxLen);
}
#endif
