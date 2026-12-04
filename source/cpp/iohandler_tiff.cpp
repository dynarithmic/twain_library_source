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

#include "ctlfileutils.h"
#include "tiff.h"
#include "logwriterutils.h"
#include "iohandler_tiff.h"
#include "ctldib32ex.h"
#include "ctlenum.h"
#include "ctlconstexprutils.h"
#include "ctlstringconversion.h"
#include "ctltwainsource.h"

#ifdef _MSC_VER
    #pragma message ("Using LibTiff version " TIFFLIB_VERSION_STR_MAJ_MIN_MIC)
#endif

using namespace dynarithmic;
///////////////////////////////////////////////////////////////////////////////////////////////////////////////

namespace 
{
    constexpr TiffCompression TranslateCompression(int nCompression)
    {
        switch (nCompression)
        {
            case COMPRESSION_NONE: return TiffCompression::None;
            case COMPRESSION_CCITTFAX3: return TiffCompression::Group3;
            case COMPRESSION_CCITTFAX4: return TiffCompression::Group4;
            case COMPRESSION_CCITTRLE: return TiffCompression::Rle;
            case COMPRESSION_CCITTRLEW: return TiffCompression::Rlew;
            case COMPRESSION_LZW: return TiffCompression::Lzw;
            case COMPRESSION_ADOBE_DEFLATE: return TiffCompression::Flate;
            case COMPRESSION_PACKBITS: return TiffCompression::PackBits;
            case COMPRESSION_JPEG:     return TiffCompression::Jpeg;
        }
        return TiffCompression::None;
    }

    constexpr std::pair<int, int> ProcessCompressionType(int nFormat)
    {
        switch (nFormat)
        {
            case CTL_TwainDib::TiffFormatLZW:
            case CTL_TwainDib::TiffFormatLZWMULTI:
            case CTL_TwainDib::BigTiffFormatLZW:
            case CTL_TwainDib::BigTiffFormatLZWMULTI:
                return { true, COMPRESSION_LZW };

            case CTL_TwainDib::TiffFormatNONE:
            case CTL_TwainDib::TiffFormatNONEMULTI:
            case CTL_TwainDib::BigTiffFormatNONE:
            case CTL_TwainDib::BigTiffFormatNONEMULTI:
                return { true, COMPRESSION_NONE };

            case CTL_TwainDib::TiffFormatGROUP3:
            case CTL_TwainDib::TiffFormatGROUP3MULTI:
            case CTL_TwainDib::BigTiffFormatGROUP3:
            case CTL_TwainDib::BigTiffFormatGROUP3MULTI:
                return { true, COMPRESSION_CCITTFAX3 };

            case CTL_TwainDib::TiffFormatGROUP4:
            case CTL_TwainDib::TiffFormatGROUP4MULTI:
            case CTL_TwainDib::BigTiffFormatGROUP4:
            case CTL_TwainDib::BigTiffFormatGROUP4MULTI:
                return { true, COMPRESSION_CCITTFAX4 };

            case CTL_TwainDib::TiffFormatCCITTRLE:
            case CTL_TwainDib::TiffFormatCCITTRLEMULTI:
            case CTL_TwainDib::BigTiffFormatCCITTRLE:
            case CTL_TwainDib::BigTiffFormatCCITTRLEMULTI:
                return { true, COMPRESSION_CCITTRLE };

            case CTL_TwainDib::TiffFormatCCITTRLEW:
            case CTL_TwainDib::TiffFormatCCITTRLEWMULTI:
            case CTL_TwainDib::BigTiffFormatCCITTRLEW:
            case CTL_TwainDib::BigTiffFormatCCITTRLEWMULTI:
                return { true, COMPRESSION_CCITTRLEW };

            case CTL_TwainDib::TiffFormatPACKBITS:
            case CTL_TwainDib::TiffFormatPACKBITSMULTI:
            case CTL_TwainDib::BigTiffFormatPACKBITS:
            case CTL_TwainDib::BigTiffFormatPACKBITSMULTI:
                return { true, COMPRESSION_PACKBITS };

            case CTL_TwainDib::TiffFormatDEFLATE:
            case CTL_TwainDib::TiffFormatDEFLATEMULTI:
            case CTL_TwainDib::BigTiffFormatDEFLATE:
            case CTL_TwainDib::BigTiffFormatDEFLATEMULTI:
                return { true, COMPRESSION_ADOBE_DEFLATE };

            case CTL_TwainDib::TiffFormatJPEG:
            case CTL_TwainDib::TiffFormatJPEGMULTI:
            case CTL_TwainDib::BigTiffFormatJPEG:
            case CTL_TwainDib::BigTiffFormatJPEGMULTI:
                return { true, COMPRESSION_JPEG };

            case CTL_TwainDib::TiffFormatPIXARLOG:
            case CTL_TwainDib::TiffFormatPIXARLOGMULTI:
                return { true, COMPRESSION_PIXARLOG };
        }
        return { false, DTWAIN_ERR_INVALID_BITDEPTH };
    }
}

int CTL_TiffIOHandler::WriteOneTiffPage(LPCTSTR path, HANDLE bitmap, const DibMultiPageStruct* multiPageStruct)
{
    auto& outputHandler = GetOutputHandler();

    // Check if this is first page of multi-page TIFF or
    // if only a single page TIFF

    // Last page, which only signals that TIFF file is to be closed
    if (multiPageStruct && multiPageStruct->Stage == DIB_MULTI_LAST)
    {
        outputHandler.OnLastPage();
        return DTWAIN_NO_ERROR;
    }

    SetPageWriteStatus(m_nFormat, multiPageStruct ? multiPageStruct->Stage : 0);

    // If we get here, then a TIFF page will be produced and appended
    TiffSessionOptions tiffOptions;

    // Set the big tiff option if this is a big TIFF file
    if (IsFileTypeBigTiff(static_cast<CTL_TwainFileFormatEnum>(GetTiffFormat())))
        tiffOptions.containerFormat = TiffContainerFormat::BigTiff;

    // Get the DIB
    LockedDibPage lockedPage(bitmap);

    // Get a reference to the DIB
    auto pageInfo = TiffSessionWriter::MakePreparedTiffDibPage(lockedPage.GetView());
    if (!pageInfo.has_value())
        return DTWAIN_ERR_FILEWRITE;

    auto& theDibPage = pageInfo.value();

    // Get the bits-per-pixel
    auto bpp = theDibPage.bitsPerPixel;

    // Get the page settings
    TiffPageSettings tiffPageSettings;

    // Check if the compression is supported (this should always work)
    auto retVal = ProcessCompressionType(m_nFormat);
    if (!retVal.first)
        return retVal.second;

    // Convert the compression to one the TiffWriter knows about
    tiffPageSettings.compression = TranslateCompression(retVal.second);

    // Now go through the special Group 3/4 options
    bool isGroup3Or4Compression = (tiffPageSettings.compression == TiffCompression::Group3 ||
        tiffPageSettings.compression == TiffCompression::Group4);

    if (bpp == 1)
    {
        if (!isGroup3Or4Compression)
        {
            tiffPageSettings.bilevelPhotometric = static_cast<uint16_t>(m_ImageInfoEx.PhotoMetric);
            tiffPageSettings.forceFillOrder = true;
            tiffPageSettings.forcedFillOrder = FILLORDER_MSB2LSB;
        }
        else
        {
            tiffPageSettings.bilevelPhotometric = PHOTOMETRIC_MINISWHITE;
            tiffPageSettings.forceFillOrder = true;
            tiffPageSettings.forcedFillOrder = FILLORDER_MSB2LSB;
        }
    }

    tiffPageSettings.invertImage = (m_ImageInfoEx.PhotoMetric == PHOTOMETRIC_MINISWHITE);

    // Set the JPEG quality
    tiffPageSettings.jpegQuality = m_ImageInfoEx.nJpegQuality;

    if (!multiPageStruct || multiPageStruct->Stage == 0 || multiPageStruct->Stage == DIB_MULTI_FIRST)
    {
        // If first page or if single page TIFF, write first page
        const std::wstring fnameW = stringconversion::Convert_NativePtr_To_Wide(path);

        tiffOptions.software = GetCopyrightString();

        // These on handlers should return a pair {true/false, error_return_code}
        auto writeRetValue = outputHandler.OnFirstPage(fnameW, tiffOptions, theDibPage, tiffPageSettings);
        if (!writeRetValue.first)
            return writeRetValue.second;

        if (!multiPageStruct || multiPageStruct->Stage == 0)
        {
            // These on handlers should return a pair {true/false, error_return_code}
            writeRetValue = outputHandler.OnLastPage();
            return writeRetValue.second;
        }
    }
    else
    {
        // Write subsequent page
        // These on handlers should return a pair {true/false, error_return_code}
        auto writeRetValue = outputHandler.OnNextPage(theDibPage, tiffPageSettings);
        return writeRetValue.second;
    }
    return DTWAIN_NO_ERROR;
}

int CTL_TiffIOHandler::WriteBitmap(LPCTSTR szFile, bool /*bOpenFile*/, int /*fhFile*/, DibMultiPageStruct* pMultiPageStruct)
{
    // Get the current TIFF type from the Source
    if (m_ImageInfoEx.theSource &&
        !m_ImageInfoEx.IsPDF &&
        !m_ImageInfoEx.IsOCRTempImage)
        m_nFormat = m_ImageInfoEx.theSource->GetAcquireFileStatusRef().GetAcquireFileFormat();

    bool isFirstPage = (!pMultiPageStruct || pMultiPageStruct->Stage == 0 || pMultiPageStruct->Stage == DIB_MULTI_FIRST);

    sActualFileName = szFile;
    if (isFirstPage)
    {
        // Attempt to delete the file
        if (!fileutils::delete_file(sActualFileName.c_str()))
            LogWriterUtils::WriteLogInfoIndentedA("Could not delete existing file " + stringconversion::Convert_Native_To_Ansi(sActualFileName));
    }

    auto retVal = WriteOneTiffPage(sActualFileName.c_str(), m_pDib->GetHandle(), pMultiPageStruct);
    return retVal;
}
