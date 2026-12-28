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
#include <vector>
#include <string>
#include <cstdint>
#include <cstring>
#include <limits>
#include <tchar.h>
#include "capconst.h"
#include "tesseract_ocrinterface.h"
#include "ctlfileutils.h"
#include "ctlwindowsimpl.h"
#include "errorcheck.h"

using namespace dynarithmic;

namespace
{
    struct TesseractImage
    {
        std::vector<unsigned char> pixels;
        int width = 0;
        int height = 0;
        int bytesPerPixel = 0;
        int bytesPerLine = 0;
    };

    bool ConvertDIBForTesseract(HANDLE hDib, TesseractImage& output)
    {
        output = {};

        if (!hDib)
            return false;

        auto* pDib = static_cast<const BYTE*>(GlobalLock(hDib));

        if (!pDib)
            return false;

        struct UnlockDIB
        {
            HANDLE handle;
            ~UnlockDIB() { GlobalUnlock(handle); }
        } unlock{ hDib };

        if (GlobalSize(hDib) < sizeof(BITMAPINFOHEADER))
            return false;

        const auto* bih = reinterpret_cast<const BITMAPINFOHEADER*>(pDib);

        if (bih->biSize != sizeof(BITMAPINFOHEADER) ||
            bih->biPlanes != 1 ||
            bih->biCompression != BI_RGB ||
            bih->biWidth <= 0 ||
            bih->biHeight == 0 ||
            bih->biHeight == std::numeric_limits<LONG>::min())
        {
            return false;
        }

        const int width = bih->biWidth;
        const int height = bih->biHeight < 0
            ? -bih->biHeight
            : bih->biHeight;

        const int bpp = bih->biBitCount;

        if (bpp != 8 && bpp != 24 && bpp != 32)
            return false;

        const bool bottomUp = bih->biHeight > 0;

        const uint64_t sourceStride = ((static_cast<uint64_t>(width) * bpp + 31) / 32) * 4;
        const uint64_t sourceBytes = sourceStride * height;
        const uint64_t paletteEntries = bpp == 8
            ? (bih->biClrUsed ? bih->biClrUsed : 256)
            : 0;

        if (paletteEntries > 256)
            return false;

        const uint64_t pixelOffset = static_cast<uint64_t>(bih->biSize) +
            paletteEntries * sizeof(RGBQUAD);

        if (pixelOffset > GlobalSize(hDib) ||
            sourceBytes > GlobalSize(hDib) - pixelOffset)
        {
            return false;
        }

        const auto* palette = reinterpret_cast<const RGBQUAD*>(pDib + bih->biSize);

        const BYTE* sourcePixels = pDib + pixelOffset;

        // For 8-bit images, use one byte per pixel if the
        // palette is grayscale. Otherwise expand to RGB.
        bool grayscale = bpp == 8;

        if (bpp == 8)
        {
            for (uint64_t i = 0; i < paletteEntries; ++i)
            {
                const RGBQUAD& c = palette[i];

                if (c.rgbRed != c.rgbGreen ||
                    c.rgbGreen != c.rgbBlue)
                {
                    grayscale = false;
                    break;
                }
            }
        }

        const int outputBpp = grayscale ? 1 : 3;
        const uint64_t outputStride = static_cast<uint64_t>(width) * outputBpp;
        const uint64_t outputBytes = outputStride * height;

        if (outputStride > std::numeric_limits<int>::max() ||
            outputBytes > std::numeric_limits<size_t>::max())
        {
            return false;
        }

        output.width = width;
        output.height = height;
        output.bytesPerPixel = outputBpp;
        output.bytesPerLine = static_cast<int>(outputStride);
        output.pixels.resize(static_cast<size_t>(outputBytes));

        for (int y = 0; y < height; ++y)
        {
            const int sourceY = bottomUp ? height - 1 - y : y;

            const BYTE* src = sourcePixels + sourceY * sourceStride;

            BYTE* dst = output.pixels.data() + y * outputStride;

            for (int x = 0; x < width; ++x)
            {
                if (bpp == 8)
                {
                    const BYTE index = src[x];

                    if (index >= paletteEntries)
                        return false;

                    const RGBQUAD& c = palette[index];

                    if (grayscale)
                    {
                        dst[x] = c.rgbRed;
                    }
                    else
                    {
                        dst[x * 3 + 0] = c.rgbRed;
                        dst[x * 3 + 1] = c.rgbGreen;
                        dst[x * 3 + 2] = c.rgbBlue;
                    }
                }
                else if (bpp == 24)
                {
                    const BYTE* pixel = src + x * 3;

                    dst[x * 3 + 0] = pixel[2];
                    dst[x * 3 + 1] = pixel[1];
                    dst[x * 3 + 2] = pixel[0];
                }
                else // 32-bit BGRX
                {
                    const BYTE* pixel = src + x * 4;

                    dst[x * 3 + 0] = pixel[2];
                    dst[x * 3 + 1] = pixel[1];
                    dst[x * 3 + 2] = pixel[0];
                }
            }
        }

        return true;
    }

    CTL_StringType GetTesseractDLLName()
    {
        // Load the resources
        auto* customProfile = CTL_StaticData::GetINIInterface();
        const char* defName = "Tesseract";
        if (customProfile)
            defName = customProfile->GetValue(CTL_StaticData::GetINIKey(CTL_StaticDataStruct::INI_OCRLIBRARY_KEY).data(), defName);
        auto val = stringconversion::Convert_AnsiPtr_To_Native(defName);
        if (val.empty())
            val = _T("libtesseract-5.dll");
        return val;
    }
}


DynamicLibraryLoader::FunctionTable TesseractDynamicLoader::CreateFunctionTable(Functions& funcs)
{
    using Loader = DynamicLibraryLoader;
    using F = Functions;

    std::string sDLLName = stringconversion::Convert_Native_To_Ansi(GetTesseractDLLName());
    const char* dllName = sDLLName.c_str();

    return
    {
        Loader::RegisterFunction(dllName, "TessVersion",
            funcs, &F::TessVersion),

        Loader::RegisterFunction(dllName, "TessBaseAPICreate",
            funcs, &F::TessBaseAPICreate),

        Loader::RegisterFunction(dllName, "TessBaseAPIDelete",
            funcs, &F::TessBaseAPIDelete),

        Loader::RegisterFunction(dllName, "TessBaseAPIInit3",
            funcs, &F::TessBaseAPIInit3),

        Loader::RegisterFunction(dllName, "TessBaseAPIEnd",
            funcs, &F::TessBaseAPIEnd),

        Loader::RegisterFunction(dllName, "TessBaseAPISetImage",
            funcs, &F::TessBaseAPISetImage),

        Loader::RegisterFunction(dllName,
            "TessBaseAPISetSourceResolution",
            funcs, &F::TessBaseAPISetSourceResolution),

        Loader::RegisterFunction(dllName, "TessBaseAPIRecognize",
            funcs, &F::TessBaseAPIRecognize),

        Loader::RegisterFunction(dllName, "TessBaseAPIGetUTF8Text",
            funcs, &F::TessBaseAPIGetUTF8Text),

        Loader::RegisterFunction(dllName, "TessDeleteText",
            funcs, &F::TessDeleteText)
    };
}

std::pair<bool, int> TesseractDynamicLoader::Load(const std::wstring& directory, OCRLoadingInfo& loadingInfo)
{
    m_loader.Unload();

    m_functions = {};
    m_loaded = false;

    std::vector<std::string> dllNames = { stringconversion::Convert_Native_To_Ansi(GetTesseractDLLName()) };    

    auto retValue = m_loader.Load(dllNames, directory);
    if (!retValue.first)
    {
        loadingInfo.m_lastError = m_loader.GetLastErrorCode();
        loadingInfo.m_failedFunction = m_loader.GetFailedName();

        return { false, static_cast<int>(loadingInfo.m_lastError) };
    }

    Functions funcs{};
    const auto table = CreateFunctionTable(funcs);

    if (!m_loader.ResolveFunctions(table))
    {
        loadingInfo.m_lastError = m_loader.GetLastErrorCode();
        loadingInfo.m_failedFunction = m_loader.GetFailedName();

        m_loader.Unload();

        return { false, static_cast<int>(loadingInfo.m_lastError) };
    }

    m_functions = funcs;
    m_loaded = true;

    return { true, ERROR_SUCCESS };
}

TesseractDynamicLoader::~TesseractDynamicLoader()
{
    m_loader.Unload();
}

TesseractOCR::TesseractOCR(CTL_TwainDLLHandle* pHandle) : OCREngine(pHandle) 
{
    SetOCREngineType(OCREngineType::Tesseract);

    m_sTesseractLoadDir = CTL_StaticData::GetComponentPath(DTWAIN_COMPONENT_TESSERACTOCR);
    // Load the Tesseract DLL
    auto bRet = m_TesseractSDK.Load(stringconversion::Convert_Native_To_Wide(m_sTesseractLoadDir), m_LoadingInfo);
    if ( bRet.first )
    {
        // Figure out the tessdata directory 
        if (m_sTesseractDataDir.empty() || basicstringutils::IsAllSpace(m_sTesseractDataDir.c_str()))
        {
            // Base DLL was found via Windows search
            auto& dllLoader = GetDynamicLoader();
            const auto loadDir = dllLoader.GetLibraryLoader().GetLoadDirectory();
            auto loadDirStr = stringconversion::Convert_Wide_To_Native(loadDir);
            m_sTesseractDataDir = WindowsAPIImplDef::AddBackslashToDirectory(loadDirStr) + _T("tessdata");
        }
    }
    if (bRet.first)
        SetAvailableCaps();
    m_bInitialized = bRet.first;
}

void TesseractOCR::SetAvailableCaps()
{
    const OCRCapInfo::ArrayConfigLong capsLongInfo[] = {
        { DTWAIN_OCRCV_SUPPORTEDCAPS, OCR_ALLOPS_GET, 
                {{{DTWAIN_OCRCV_LANGUAGE},
            {}}},{DTWAIN_CONTARRAY, DTWAIN_CONTARRAY, DTWAIN_CONTARRAY, 0},
            0, 0},
    };

    int numCaps = sizeof capsLongInfo / sizeof capsLongInfo[0];

    for (int i = 0; i < numCaps; ++i )
    {
        RegisterCapability(capsLongInfo[i].CapName, DTWAIN_ARRAYLONG, capsLongInfo[i].CapOps,
                           capsLongInfo[i].CapContainers, capsLongInfo[i].dataContainer);
    }

    const OCRCapInfo::ArrayConfigString capsStringInfo[] = {
    {
       DTWAIN_OCRCV_LANGUAGE, OCR_ALLOPS, {{{"eng"}, {"eng"}, {"eng"}, {}}},
               { DTWAIN_CONTARRAY, DTWAIN_CONTONEVALUE, DTWAIN_CONTONEVALUE, DTWAIN_CONTONEVALUE }},
    };

    numCaps = sizeof capsStringInfo / sizeof capsStringInfo[0];

    for (int i = 0; i < numCaps; ++i)
    {
        RegisterCapability(capsStringInfo[i].CapName,
            DTWAIN_ARRAYANSISTRING,
            capsStringInfo[i].CapOps,
            capsStringInfo[i].CapContainers, capsStringInfo[i].dataContainer);
    }
}

bool TesseractOCR::ProcessGetCapValues(LONG nOCRCap, LONG GetType, OCRStringArrayValues& vals)
{
    const OCRCapInfo& CapInfo = m_AllCapValues[nOCRCap];
    vals.resize(0);
    switch(nOCRCap)
    {
        case DTWAIN_OCRCV_LANGUAGE:
        {
            switch(GetType)
            {
                case DTWAIN_CAPGET:
                    vals = CapInfo.m_stringData.containerdata_array[OCRCapInfo::GETCONTAINER];
                break;

                case DTWAIN_CAPGETCURRENT:
                    vals = CapInfo.m_stringData.containerdata_array[OCRCapInfo::GETCURRENTCONTAINER];
                break;

                case DTWAIN_CAPGETDEFAULT:
                    vals = CapInfo.m_stringData.containerdata_array[OCRCapInfo::GETDEFAULTCONTAINER];
                break;
            }
        }
        break;
    }
    return true;
}

bool TesseractOCR::ProcessSetCapValues(LONG nOCRCap, LONG CapType, const OCRStringArrayValues& vals)
{
    OCRCapInfo& CapInfo = m_AllCapValues[nOCRCap];
    switch(nOCRCap)
    {
        case DTWAIN_OCRCV_LANGUAGE:
        {
            if ( CapType == DTWAIN_CAPSET )
            {
                if (!vals.empty())
                {
                    auto& curContainer = CapInfo.m_stringData.containerdata_array[OCRCapInfo::GETCURRENTCONTAINER];
                    curContainer.resize(1);
                    curContainer[0] = vals[0];
                    if (m_bInitialized)
                    {
                        CallBaseAPIInit();
                    }
                    return true;
                }
                return false;
            }
            else
            if (CapType == DTWAIN_CAPRESET)
            {
                CapInfo.m_stringData.containerdata_array[OCRCapInfo::GETCURRENTCONTAINER] = 
                    CapInfo.m_stringData.containerdata_array[OCRCapInfo::GETDEFAULTCONTAINER];
            }
        }
        break;
    }
    return true;
}

bool TesseractOCR::SetOCRVersionIdentity()
{
    OCRVersionIdentity identity{};

    identity.Manufacturer  = "Tesseract OCR Project";
    identity.ProductFamily = "Tesseract OCR";
    identity.ProductName   = "Tesseract OCR";

    identity.Version.Language = TWLG_ENGLISH_USA;
    identity.Version.Country  = TWCY_USA;
    auto& funcs = m_TesseractSDK.GetFunctions();
    const char* version = funcs.TessVersion();

    if (version)
    {
        identity.Version.Info = version;

        int major = 0;
        int minor = 0;

        if (std::sscanf(version, "%d.%d", &major, &minor) == 2)
        {
            identity.Version.MajorNum = major;
            identity.Version.MinorNum = minor;
        }
    }

    return OCREngine::SetOCRVersionIdentity(identity);
}

bool TesseractOCR::IsInitialized() const
{
    return m_bInitialized;
}

void TesseractOCR::UnloadTesseract() noexcept
{
    // Release the OCR session first.
    DestroyOCRSession();
    m_TesseractSDK.GetLibraryLoaderRef().Unload();
    m_bInitialized = false;
}

bool TesseractOCR::ShutdownOCR(int& status)
{
    DestroyOCRSession();

    status = 0;
    return true;
}

void TesseractOCR::DestroyOCRSession() noexcept
{
    if (m_pTessAPI && m_TesseractSDK.IsLoaded())
    {
        auto& funcs = m_TesseractSDK.GetFunctions();
        funcs.TessBaseAPIEnd(m_pTessAPI);
        funcs.TessBaseAPIDelete(m_pTessAPI);
        m_pTessAPI = nullptr;
    }
}

TesseractOCR::~TesseractOCR()
{
    UnloadTesseract();
}


LONG TesseractOCR::StartupOCREngine()
{
    // The Tesseract DLL must have been loaded
    // successfully by the constructor.
    if (!m_bInitialized)
        return -1;

    // Already started.
    if (m_pTessAPI)
        return 0;

    auto funcs = m_TesseractSDK.GetFunctions();
    // Create the Tesseract API instance.
    TessBaseAPI* pAPI = funcs.TessBaseAPICreate();

    if (!pAPI)
        return -1;

    m_pTessAPI = pAPI;
    int result = CallBaseAPIInit();
    if (result != DTWAIN_NO_ERROR)
    {
        m_pTessAPI = nullptr;
        // Initialization failed.
        SetActivated(false);
        return DTWAIN_ERR_OCR_STARTUPFAILURE;
    }

    // Initialization succeeded.
    m_pTessAPI = pAPI;
    SetActivated(true);
    return DTWAIN_NO_ERROR;
}

int TesseractOCR::CallBaseAPIInit()
{
    // Initialize Tesseract
    auto& funcs = m_TesseractSDK.GetFunctions();
    auto dataDir = stringconversion::Convert_Native_To_Ansi(m_sTesseractDataDir);

    // Get the language from the capability setting
    const OCRCapInfo& CapInfo = m_AllCapValues[DTWAIN_OCRCV_LANGUAGE];
    std::string sLanguage = "eng";
    auto vals = CapInfo.m_stringData.containerdata_array[OCRCapInfo::GETCURRENTCONTAINER];
    if (!vals.empty())
        sLanguage = vals[0];

    const int result = funcs.TessBaseAPIInit3(m_pTessAPI, dataDir.c_str(), sLanguage.c_str());

    if (result != 0)
    {
        // Initialization failed.
        funcs.TessBaseAPIEnd(m_pTessAPI);
        funcs.TessBaseAPIDelete(m_pTessAPI);
        return DTWAIN_ERR_OCR_STARTUPFAILURE;
    }
    return DTWAIN_NO_ERROR;
}

std::string TesseractOCR::GetOCRVersionInfo()
{
    const auto identity = GetOCRVersionIdentity();

    return identity.ProductName + " " + identity.Version.Info;
}

LONG TesseractOCR::StartOCR() { return 0; }
LONG TesseractOCR::StartOCR(CTL_StringType filename) { return 0; }

LONG TesseractOCR::StartOCR(HANDLE hDib)
{
    // Replace these with DTWAIN's actual OCR error codes.
    constexpr LONG OCR_SUCCESS = 0;
    constexpr LONG OCR_FAILURE = -1;

    // Clear the previous recognition result.
    SetCachedText("");

    if (!m_bInitialized || !hDib)
    {
        SetLastError(OCR_FAILURE);
        return OCR_FAILURE;
    }

    TesseractImage image;

    if (!ConvertDIBForTesseract(hDib, image))
    {
        SetLastError(OCR_FAILURE);
        return OCR_FAILURE;
    }

    auto& funcs = m_TesseractSDK.GetFunctions();

    // Supply the converted pixels to Tesseract.
    funcs.TessBaseAPISetImage(
        m_pTessAPI,
        image.pixels.data(),
        image.width,
        image.height,
        image.bytesPerPixel,
        image.bytesPerLine);

    // Perform recognition.
    const int result = funcs.TessBaseAPIRecognize(m_pTessAPI, nullptr);

    if (result != 0)
    {
        SetLastError(OCR_FAILURE);
        return OCR_FAILURE;
    }

    // Retrieve the recognized UTF-8 text.
    char* pText = funcs.TessBaseAPIGetUTF8Text(m_pTessAPI);

    if (!pText)
    {
        SetLastError(OCR_FAILURE);
        return OCR_FAILURE;
    }

    // Copy text into DTWAIN's OCR cache before
    // releasing the Tesseract-owned allocation.
    SetCachedText(std::string(pText));

    funcs.TessDeleteText(pText);

    SetLastError(OCR_SUCCESS);
    return OCR_SUCCESS;
}

std::string TesseractOCR::GetOCRText(LONG nPage)
{
    return GetCachedText();
}
