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
#ifndef CTLCONSTEXPRUTILS_H
#define CTLCONSTEXPRUTILS_H

#include <array>
#include <string_view>
#include <tuple>
#include "ctlconstexprfind.h"
#include "twain.h"
#include "ctlenum.h"
#include "dtwpdft.h"

namespace dynarithmic
{
    struct RawTwainTriplet
    {
        TW_UINT32    nDG;
        TW_UINT16    nDAT;
        TW_UINT16    nMSG;
        constexpr RawTwainTriplet(TW_UINT32 dg, TW_UINT16 dat, TW_UINT16 msg) : nDG(dg), nDAT(dat), nMSG(msg) {}
    };

    constexpr bool IsTwainStringType(TW_UINT16 nItemType)
    {
        switch (nItemType)
        {
            case TWTY_STR32:
            case TWTY_STR64:
            case TWTY_STR128:
            case TWTY_STR255:
            case TWTY_STR1024:
            case TWTY_UNI512:
                return true;
        }
        return false;
    }

    constexpr bool IsTwainShortStringType(TW_UINT16 nItemType)
    {
        switch (nItemType)
        {
            case TWTY_STR32:
            case TWTY_STR64:
            case TWTY_STR128:
            case TWTY_STR255:
                return true;
        }
        return false;
    }

    constexpr bool IsTwainLongStringType(TW_UINT16 nItemType)
    {
        switch (nItemType)
        {
            case TWTY_STR1024:
                return true;
        }
        return false;
    }

    constexpr bool IsTwainUnicodeStringType(TW_UINT16 nItemType)
    {
        switch (nItemType)
        {
            case TWTY_UNI512:
                return true;
        }
        return false;
    }

    constexpr bool IsTwainIntegralType(TW_UINT16 nItemType)
    {
        switch (nItemType)
        {
            case TWTY_INT8:
            case TWTY_INT16:
            case TWTY_INT32:
            case TWTY_UINT8:
            case TWTY_UINT16:
            case TWTY_UINT32:
            case TWTY_BOOL:
                return true;
        }
        return false;
    }

    constexpr bool IsTwain32BitIntegralType(TW_UINT16 nDataType)
    {
        switch (nDataType)
        {
            case TWTY_INT32:
                return true;
        }
        return false;
    }

    constexpr bool IsTwain32BitUIntegralType(TW_UINT16 nDataType)
    {
        switch (nDataType)
        {
            case TWTY_UINT32:
                return true;
        }
        return false;
    }

    constexpr bool IsTwain16BitIntegralType(TW_UINT16 nItemType)
    {
        switch (nItemType)
        {
            case TWTY_INT16:
                return TRUE;
        }
        return false;
    }

    constexpr bool IsTwain16BitUIntegralType(TW_UINT16 nItemType)
    {
        switch (nItemType)
        {
            case TWTY_UINT16:
                return TRUE;
        }
        return false;
    }

    constexpr bool IsTwainANSIStringType(TW_UINT16 nItemType)
    {
        return IsTwainShortStringType(nItemType) || IsTwainLongStringType(nItemType);
    }

    constexpr bool IsTwainUIntegralType(TW_UINT16 nItemType)
    {
        return IsTwain16BitUIntegralType(nItemType) || IsTwain32BitUIntegralType(nItemType);
    }

    constexpr bool IsTwain8BitIntegralType(TW_UINT16 nItemType)
    {
        switch (nItemType)
        {
            case TWTY_INT8:
                return TRUE;
        }
        return false;
    }

    constexpr bool IsTwainHandleType(TW_UINT16 nItemType)
    {
        return nItemType == TWTY_HANDLE;
    }

    constexpr bool IsTwainFix32Type(TW_UINT16 nItemType)
    {
        return nItemType == TWTY_FIX32;
    }

    constexpr bool IsTwainFrameType(TW_UINT16 nItemType)
    {
        return nItemType == TWTY_FRAME;
    }

    constexpr TW_UINT16 GetTwainItemSize(TW_UINT16 nItemType)
    {
        switch (nItemType)
        {
            case TWTY_INT8:
                return sizeof(TW_INT8);
            case TWTY_INT16:
                return sizeof(TW_INT16);
            case TWTY_INT32:
                return sizeof(TW_INT32);
            case TWTY_UINT8:
                return sizeof(TW_UINT8);
            case TWTY_UINT16:
                return sizeof(TW_UINT16);
            case TWTY_UINT32:
                return sizeof(TW_UINT32);
            case TWTY_BOOL:
                return sizeof(TW_BOOL);
            case TWTY_FIX32:
                return sizeof(TW_FIX32);
            case TWTY_FRAME:
                return sizeof(TW_FRAME);
            case TWTY_STR32:
                return sizeof(TW_STR32);
            case TWTY_STR64:
                return sizeof(TW_STR64);
            case TWTY_STR128:
                return sizeof(TW_STR128);
            case TWTY_STR255:
                return sizeof(TW_STR255);
            case TWTY_STR1024:
                return sizeof(TW_STR1024);
            case TWTY_UNI512:
                return sizeof(TW_UNI512);
            case TWTY_HANDLE:
                return sizeof(TW_HANDLE);
        }
        return 0;
    }

    constexpr bool IsFileTypeMultiPage(CTL_TwainFileFormatEnum FileType)
    {
        return FileType == TWAINFileFormat_TIFFGROUP3MULTI ||
            FileType == TWAINFileFormat_TIFFGROUP4MULTI ||
            FileType == TWAINFileFormat_TIFFNONEMULTI ||
            FileType == TWAINFileFormat_TIFFJPEGMULTI ||
            FileType == TWAINFileFormat_TIFFPACKBITSMULTI ||
            FileType == TWAINFileFormat_TIFFDEFLATEMULTI ||
            FileType == TWAINFileFormat_PDFMULTI ||
            FileType == TWAINFileFormat_POSTSCRIPT1MULTI ||
            FileType == TWAINFileFormat_POSTSCRIPT2MULTI ||
            FileType == TWAINFileFormat_POSTSCRIPT3MULTI ||
            FileType == TWAINFileFormat_TIFFLZWMULTI ||
            FileType == TWAINFileFormat_TIFFPIXARLOGMULTI ||
            FileType == TWAINFileFormat_TIFFCCITTRLEMULTI ||
            FileType == TWAINFileFormat_TIFFCCITTRLEWMULTI ||
            FileType == TWAINFileFormat_DCX ||
            FileType == TWAINFileFormat_TEXTMULTI ||
            FileType == TWAINFileFormat_TEXTTesseractMULTI ||
            FileType == TWAINFileFormat_BIGTIFFLZWMULTI ||
            FileType == TWAINFileFormat_BIGTIFFNONEMULTI ||
            FileType == TWAINFileFormat_BIGTIFFPACKBITSMULTI ||
            FileType == TWAINFileFormat_BIGTIFFDEFLATEMULTI ||
            FileType == TWAINFileFormat_BIGTIFFGROUP3MULTI ||
            FileType == TWAINFileFormat_BIGTIFFGROUP4MULTI ||
            FileType == TWAINFileFormat_BIGTIFFCCITTRLEMULTI ||
            FileType == TWAINFileFormat_BIGTIFFCCITTRLEWMULTI ||
            FileType == TWAINFileFormat_BIGTIFFJPEGMULTI ||
            FileType == DTWAIN_FF_TIFFMULTI;
    }

    constexpr bool IsFileTypeTIFF(CTL_TwainFileFormatEnum FileType)
    {
        constexpr std::array<CTL_TwainFileFormatEnum,37> setInfo = {
                                TWAINFileFormat_TIFFGROUP3MULTI,
                                TWAINFileFormat_TIFFGROUP4MULTI,
                                TWAINFileFormat_TIFFNONEMULTI,
                                TWAINFileFormat_TIFFJPEGMULTI,
                                TWAINFileFormat_TIFFPACKBITSMULTI,
                                TWAINFileFormat_TIFFDEFLATEMULTI,
                                TWAINFileFormat_TIFFLZWMULTI,
                                TWAINFileFormat_TIFFGROUP4,
                                TWAINFileFormat_TIFFGROUP3,
                                TWAINFileFormat_TIFFNONE,
                                TWAINFileFormat_TIFFJPEG,
                                TWAINFileFormat_TIFFPACKBITS,
                                TWAINFileFormat_TIFFDEFLATE,
                                TWAINFileFormat_TIFFPIXARLOG,
                                TWAINFileFormat_TIFFLZW,
                                TWAINFileFormat_TIFFCCITTRLE,
                                TWAINFileFormat_TIFFCCITTRLEW,
                                TWAINFileFormat_TIFFCCITTRLEMULTI,
                                TWAINFileFormat_TIFFCCITTRLEWMULTI,
                                TWAINFileFormat_BIGTIFFLZW,
                                TWAINFileFormat_BIGTIFFLZWMULTI,
                                TWAINFileFormat_BIGTIFFNONE,
                                TWAINFileFormat_BIGTIFFNONEMULTI,
                                TWAINFileFormat_BIGTIFFPACKBITS,
                                TWAINFileFormat_BIGTIFFPACKBITSMULTI,
                                TWAINFileFormat_BIGTIFFDEFLATE,
                                TWAINFileFormat_BIGTIFFDEFLATEMULTI,
                                TWAINFileFormat_BIGTIFFGROUP3,
                                TWAINFileFormat_BIGTIFFGROUP3MULTI,
                                TWAINFileFormat_BIGTIFFGROUP4,
                                TWAINFileFormat_BIGTIFFGROUP4MULTI,
                                TWAINFileFormat_BIGTIFFCCITTRLE,
                                TWAINFileFormat_BIGTIFFCCITTRLEW,
                                TWAINFileFormat_BIGTIFFCCITTRLEMULTI,
                                TWAINFileFormat_BIGTIFFCCITTRLEWMULTI,
                                TWAINFileFormat_BIGTIFFJPEG,
                                TWAINFileFormat_BIGTIFFJPEGMULTI };
        return generic_array_finder(setInfo, FileType).first;
    }

    constexpr bool IsFileTypeBigTiff(CTL_TwainFileFormatEnum FileType)
    {
        constexpr std::array<CTL_TwainFileFormatEnum, 18> setInfo = {
                                TWAINFileFormat_BIGTIFFLZWMULTI,
                                TWAINFileFormat_BIGTIFFLZW,
                                TWAINFileFormat_BIGTIFFNONEMULTI,
                                TWAINFileFormat_BIGTIFFNONE,
                                TWAINFileFormat_BIGTIFFPACKBITS,
                                TWAINFileFormat_BIGTIFFPACKBITSMULTI,
                                TWAINFileFormat_BIGTIFFDEFLATE,
                                TWAINFileFormat_BIGTIFFDEFLATEMULTI,
                                TWAINFileFormat_BIGTIFFGROUP3,
                                TWAINFileFormat_BIGTIFFGROUP3MULTI,
                                TWAINFileFormat_BIGTIFFGROUP4,
                                TWAINFileFormat_BIGTIFFGROUP4MULTI,
                                TWAINFileFormat_BIGTIFFCCITTRLE,
                                TWAINFileFormat_BIGTIFFCCITTRLEMULTI,
                                TWAINFileFormat_BIGTIFFCCITTRLEW,
                                TWAINFileFormat_BIGTIFFCCITTRLEWMULTI,
                                TWAINFileFormat_BIGTIFFJPEG,
                                TWAINFileFormat_BIGTIFFJPEGMULTI };
        return generic_array_finder(setInfo, FileType).first;
    }

    constexpr bool IsFileTypePostscript(CTL_TwainFileFormatEnum FileType)
    {
        return FileType == TWAINFileFormat_POSTSCRIPT1 ||
            FileType == TWAINFileFormat_POSTSCRIPT1MULTI ||
            FileType == TWAINFileFormat_POSTSCRIPT2 ||
            FileType == TWAINFileFormat_POSTSCRIPT2MULTI ||
            FileType == TWAINFileFormat_POSTSCRIPT3 ||
            FileType == TWAINFileFormat_POSTSCRIPT3MULTI;
    }

    constexpr CTL_TwainFileFormatEnum GetMultiPageType(CTL_TwainFileFormatEnum FileType)
    {
        constexpr std::array<std::pair<CTL_TwainFileFormatEnum, CTL_TwainFileFormatEnum>, 25> pageMap =
        { {
            { TWAINFileFormat_TIFFNONE,        TWAINFileFormat_TIFFNONEMULTI },
            { TWAINFileFormat_TIFFGROUP3,      TWAINFileFormat_TIFFGROUP3MULTI },
            { TWAINFileFormat_TIFFGROUP4,      TWAINFileFormat_TIFFGROUP4MULTI },
            { TWAINFileFormat_TIFFJPEG,        TWAINFileFormat_TIFFJPEGMULTI },
            { TWAINFileFormat_TIFFLZW,         TWAINFileFormat_TIFFLZWMULTI },
            { TWAINFileFormat_TIFFPACKBITS,    TWAINFileFormat_TIFFPACKBITSMULTI },
            { TWAINFileFormat_TIFFDEFLATE,     TWAINFileFormat_TIFFDEFLATEMULTI },
            { TWAINFileFormat_TIFFCCITTRLE,    TWAINFileFormat_TIFFCCITTRLEMULTI },
            { TWAINFileFormat_TIFFCCITTRLEW,   TWAINFileFormat_TIFFCCITTRLEWMULTI },
            { TWAINFileFormat_PDF,             TWAINFileFormat_PDFMULTI },
            { TWAINFileFormat_POSTSCRIPT1,     TWAINFileFormat_POSTSCRIPT1MULTI },
            { TWAINFileFormat_POSTSCRIPT2,     TWAINFileFormat_POSTSCRIPT2MULTI },
            { TWAINFileFormat_POSTSCRIPT3,     TWAINFileFormat_POSTSCRIPT3MULTI },
            { TWAINFileFormat_BIGTIFFLZW,      TWAINFileFormat_BIGTIFFLZWMULTI },
            { TWAINFileFormat_BIGTIFFNONE,     TWAINFileFormat_BIGTIFFNONEMULTI },
            { TWAINFileFormat_BIGTIFFPACKBITS, TWAINFileFormat_BIGTIFFPACKBITSMULTI },
            { TWAINFileFormat_BIGTIFFDEFLATE,  TWAINFileFormat_BIGTIFFDEFLATEMULTI },
            { TWAINFileFormat_BIGTIFFGROUP3,   TWAINFileFormat_BIGTIFFGROUP3MULTI },
            { TWAINFileFormat_BIGTIFFGROUP4,   TWAINFileFormat_BIGTIFFGROUP4MULTI },
            { TWAINFileFormat_BIGTIFFCCITTRLE, TWAINFileFormat_BIGTIFFCCITTRLEMULTI },
            { TWAINFileFormat_BIGTIFFCCITTRLEW, TWAINFileFormat_BIGTIFFCCITTRLEWMULTI },
            { TWAINFileFormat_BIGTIFFJPEG,     TWAINFileFormat_BIGTIFFJPEGMULTI },
            { TWAINFileFormat_TIFFPIXARLOG,    TWAINFileFormat_TIFFPIXARLOGMULTI },
            { TWAINFileFormat_PCX,             TWAINFileFormat_DCX },
            { TWAINFileFormat_TEXT,            TWAINFileFormat_TEXTMULTI }
        } };

        const auto iter = generic_array_finder_if(pageMap, [&](auto& pr) { return pr.first == FileType; });
        if (iter.first)
            return pageMap[iter.second].second;
        return FileType;
    }

    /////////////// Supported formats for File transfers ////////////////
    constexpr auto EnumTwainFileFormats()
    {
        constexpr std::array<int, 70> ca = {
            TWAINFileFormat_BMP, TWAINFileFormat_BMPRLE, TWAINFileFormat_PCX, TWAINFileFormat_DCX, TWAINFileFormat_TIFFLZW,
            TWAINFileFormat_PDF, TWAINFileFormat_PDFMULTI, TWAINFileFormat_TIFFNONE, TWAINFileFormat_TIFFGROUP3,TWAINFileFormat_TIFFGROUP4,
            TWAINFileFormat_TIFFPACKBITS, TWAINFileFormat_TIFFDEFLATE, TWAINFileFormat_TIFFJPEG, TWAINFileFormat_TIFFNONEMULTI,
            TWAINFileFormat_TIFFGROUP3MULTI, TWAINFileFormat_TIFFGROUP4MULTI, TWAINFileFormat_TIFFPACKBITSMULTI,TWAINFileFormat_TIFFDEFLATEMULTI,TWAINFileFormat_TIFFJPEGMULTI,
            TWAINFileFormat_TIFFLZWMULTI ,TWAINFileFormat_WMF,TWAINFileFormat_EMF,TWAINFileFormat_PSD,TWAINFileFormat_JPEG,TWAINFileFormat_TGA,
            TWAINFileFormat_JPEG2000,TWAINFileFormat_POSTSCRIPT1,TWAINFileFormat_POSTSCRIPT1MULTI,TWAINFileFormat_POSTSCRIPT2,TWAINFileFormat_POSTSCRIPT2MULTI,
            TWAINFileFormat_POSTSCRIPT3,TWAINFileFormat_POSTSCRIPT3MULTI,TWAINFileFormat_GIF,TWAINFileFormat_PNG,TWAINFileFormat_TEXT,
            TWAINFileFormat_TEXTMULTI,TWAINFileFormat_ICO,TWAINFileFormat_ICO_VISTA, TwainFileFormat_ICO_RESIZED, TwainFileFormat_WBMP_RESIZED,
            TWAINFileFormat_WBMP, TWAINFileFormat_WEBP, TWAINFileFormat_PBM, TWAINFileFormat_TGARLE, TWAINFileFormat_BIGTIFFLZW, TWAINFileFormat_BIGTIFFLZWMULTI,
            TWAINFileFormat_BIGTIFFNONE, TWAINFileFormat_BIGTIFFNONEMULTI, TWAINFileFormat_BIGTIFFPACKBITS, TWAINFileFormat_BIGTIFFPACKBITSMULTI,
            TWAINFileFormat_BIGTIFFDEFLATE, TWAINFileFormat_BIGTIFFDEFLATEMULTI, TWAINFileFormat_BIGTIFFGROUP3, TWAINFileFormat_BIGTIFFGROUP3MULTI,
            TWAINFileFormat_BIGTIFFGROUP4, TWAINFileFormat_BIGTIFFGROUP4MULTI, TWAINFileFormat_BIGTIFFJPEG, TWAINFileFormat_BIGTIFFJPEGMULTI,
            TWAINFileFormat_JPEGXR, TWAINFileFormat_SVG, TWAINFileFormat_SVGZ, TWAINFileFormat_JPEGXL,
            TWAINFileFormat_TIFFCCITTRLE, TWAINFileFormat_TIFFCCITTRLEW, TWAINFileFormat_TIFFCCITTRLEMULTI, TWAINFileFormat_TIFFCCITTRLEWMULTI,
            TWAINFileFormat_BIGTIFFCCITTRLE, TWAINFileFormat_BIGTIFFCCITTRLEW, TWAINFileFormat_BIGTIFFCCITTRLEMULTI, TWAINFileFormat_BIGTIFFCCITTRLEWMULTI
        };
        return ca;
    }

    constexpr bool IsSupportedFileFormat(int nFileFormat) 
    {
        return generic_array_finder(EnumTwainFileFormats(), nFileFormat).first;
    }

    constexpr bool IsSupportedFileFormatEx(int nFileFormat) 
    {
        constexpr std::array<int, 2> ca = { TWAINFileFormat_TEXTTesseract, TWAINFileFormat_TEXTTesseractMULTI };
        return generic_array_finder(EnumTwainFileFormats(), nFileFormat).first || 
               generic_array_finder(ca, nFileFormat).first;
    }

    constexpr LONG GetArrayTypeFromCapType(TW_UINT16 CapType) noexcept
    {
        if (IsTwainANSIStringType(CapType))
            return DTWAIN_ARRAYANSISTRING;
        if (IsTwainUnicodeStringType(CapType))
            return DTWAIN_ARRAYWIDESTRING;
        if ( IsTwainFrameType(CapType))
            return DTWAIN_ARRAYFRAME;
        if ( IsTwainFix32Type(CapType))
            return DTWAIN_ARRAYFLOAT;
        return DTWAIN_ARRAYLONG;
    }

    constexpr LONG GetArrayTypeFromTwainType(LONG TwainType) noexcept
    {
        TW_UINT16 actualType = static_cast<TW_UINT16>(TwainType);
        if (IsTwainIntegralType(actualType))
            return DTWAIN_ARRAYLONG;
        if (IsTwainStringType(actualType))
            return DTWAIN_ARRAYANSISTRING;
        if (IsTwainHandleType(actualType))
            return DTWAIN_ARRAYHANDLE;
        if (IsTwainFrameType(actualType))
            return DTWAIN_ARRAYFRAME;
        if (IsTwainFix32Type(actualType))
            return DTWAIN_ARRAYFLOAT;
        return DTWAIN_ARRAYLONG;
    }

    constexpr int GetCapMaskFromCap(TW_UINT16  Cap) noexcept
    {
        // Jump table
        constexpr int CapAll = CTL_CapMaskGET | CTL_CapMaskGETCURRENT | CTL_CapMaskGETDEFAULT |
            CTL_CapMaskSET | CTL_CapMaskRESET;

        constexpr int CapSupport = CTL_CapMaskGET | CTL_CapMaskGETCURRENT | CTL_CapMaskGETDEFAULT |
            CTL_CapMaskRESET;
        constexpr int CapAllGets = CTL_CapMaskGET | CTL_CapMaskGETCURRENT | CTL_CapMaskGETDEFAULT;

        switch (Cap)
        {
            case CAP_XFERCOUNT:
            case CAP_AUTOFEED:
            case CAP_CLEARPAGE:
            case CAP_REWINDPAGE:
                return CapAll;

            case ICAP_COMPRESSION:
            case ICAP_PIXELTYPE:
            case ICAP_UNITS:
            case ICAP_XFERMECH:
            case ICAP_BITDEPTH:
            case ICAP_BITORDER:
            case ICAP_XRESOLUTION:
            case ICAP_YRESOLUTION:
                return CapSupport;

            case CAP_UICONTROLLABLE:
            case CAP_SUPPORTEDCAPS:
                return CTL_CapMaskGET;

            case ICAP_PLANARCHUNKY:
            case ICAP_PHYSICALHEIGHT:
            case ICAP_PHYSICALWIDTH:
            case ICAP_PIXELFLAVOR:
            case CAP_FEEDERENABLED:
            case CAP_FEEDERLOADED:
                return CapAllGets;
        }
        return 0;
    }

    constexpr float Fix32ToFloat(TW_FIX32 Fix32) noexcept
    {
        return static_cast<float>(Fix32.Whole) + static_cast<float>(Fix32.Frac) / static_cast<float>(65536.0);
    }

    constexpr TW_FIX32 FloatToFix32(float fnum) noexcept
    {
        TW_FIX32 fix32_value{};
        const bool sign = fnum < 0;
        auto value = static_cast<TW_INT32>(fnum * 65536.0 + (sign ? -0.5 : 0.5));
        fix32_value.Whole = static_cast<TW_INT16>(value >> 16);
        fix32_value.Frac = static_cast<TW_UINT16>(value & 0x0000ffffL);
        return fix32_value;
    }

    constexpr LONG GetTwainGetType(LONG gettype) noexcept
    {
        switch (gettype)
        {
            case DTWAIN_CAPGETHELP:
                return MSG_GETHELP;

            case DTWAIN_CAPGETLABEL:
                return MSG_GETLABEL;

            case DTWAIN_CAPGETLABELENUM:
                return MSG_GETLABELENUM;
        }
        return gettype;
    }

    constexpr bool IsMSGGetType(TW_UINT16 msgType) noexcept
    {
        return  msgType == MSG_GET ||
            msgType == MSG_GETCURRENT ||
            msgType == MSG_GETDEFAULT ||
            msgType == MSG_GETHELP ||
            msgType == MSG_GETLABEL ||
            msgType == MSG_GETLABELENUM;
    }

    constexpr bool IsMSGSetType(TW_UINT16 msgType) noexcept
    {
        return msgType == MSG_SET || msgType == MSG_SETCONSTRAINT;
    }

    constexpr bool IsMSGResetType(TW_UINT16 msgType) noexcept
    {
        return msgType == MSG_RESET || msgType == MSG_RESETALL;
    }

    constexpr bool IsMSGSetOrResetType(TW_UINT16 msgType) noexcept
    {
        return IsMSGSetType(msgType) || IsMSGResetType(msgType);
    }

    constexpr bool IsTwainDSM2(long DSMType) noexcept
    {
        return DSMType == DTWAIN_TWAINDSM_VERSION2 ||
               DSMType == DTWAIN_TWAINDSM_LATESTVERSION;
    }

    constexpr std::tuple<int, std::string_view, std::wstring_view> GetType1FontNameFromType(int nType)
    {
        using tupletype = std::tuple<int, std::string_view, std::wstring_view>;
        constexpr std::array<tupletype, 14> retValues =
        { {
            {DTWAIN_FONT_HELVETICA,             "Helvetica", L"Helvetica"},
            {DTWAIN_FONT_HELVETICABOLD,         "Helvetica-Bold", L"Helvetica-Bold"},
            {DTWAIN_FONT_HELVETICABOLDOBLIQUE,  "Helvetica-BoldOblique", L"Helvetica-BoldOblique"},
            {DTWAIN_FONT_HELVETICAOBLIQUE,      "Helvetica-Oblique", L"Helvetica-Oblique"},
            {DTWAIN_FONT_COURIER,               "Courier", L"Courier"},
            {DTWAIN_FONT_COURIERBOLD,           "Courier-Bold", L"Courier-Bold"},
            {DTWAIN_FONT_COURIERBOLDOBLIQUE,    "Courier-BoldOblique", L"Courier-BoldOblique"},
            {DTWAIN_FONT_COURIEROBLIQUE,        "Courier-Oblique", L"Courier-Oblique"},
            {DTWAIN_FONT_TIMESBOLD,             "Times-Bold", L"Times-Bold"},
            {DTWAIN_FONT_TIMESBOLDITALIC,       "Times-BoldItalic", L"Times-BoldItalic"},
            {DTWAIN_FONT_TIMESROMAN,            "Times-Roman", L"Times-Roman"},
            {DTWAIN_FONT_TIMESITALIC,           "Times-Italic", L"Times-Italic"},
            {DTWAIN_FONT_SYMBOL,                "Symbol", L"Symbol"},
            {DTWAIN_FONT_ZAPFDINGBATS,          "ZapfDingbats", L"ZapfDingbats"}
        } };

        auto isFoundPr = generic_array_finder_if(retValues, [&](const auto& retValue) { return std::get<0>(retValue) == nType; });
        if (isFoundPr.first)
            return retValues[isFoundPr.second];
        return {};
    }

    constexpr std::pair<std::array<const char*, 4>, int> GetContainerNamesFromType(int nType) noexcept
    {
        using arrayret_type = std::array<const char*, 4>;
        using arrayintret_type = std::pair<arrayret_type, int>;
        using arrayall_type = std::array<arrayintret_type, 16>;
        
        constexpr arrayall_type retValues = {{
            {{""},0},
            {{"TW_ARRAY"},1},
            {{"TW_ENUMERATION"},1},
            {{"TW_ARRAY", "TW_ENUMERATION"},2},
            {{"TW_ONEVALUE"},1},
            {{"TW_ONEVALUE", "TW_ARRAY"}, 2},
            {{"TW_ONEVALUE", "TW_ENUMERATION"}, 2},
            {{"TW_ONEVALUE", "TW_ENUMERATION", "TW_ARRAY"}, 3},
            {{"TW_RANGE"}, 1},
            {{"TW_ARRAY", "TW_RANGE"}, 2},
            {{"TW_ENUMERATION", "TW_RANGE"}, 2},
            {{"TW_ARRAY", "TW_ENUMERATION", "TW_RANGE"}, 3},
            {{"TW_ONEVALUE", "TW_RANGE"}, 2},
            {{"TW_ARRAY", "TW_ONEVALUE", "TW_RANGE"}, 3},
            {{"TW_ONEVALUE", "TW_ENUMERATION", "TW_RANGE"}, 3},
            {{"TW_ARRAY", "TW_ENUMERATION", "TW_ONEVALUE", "TW_RANGE"}, 4}
            }};

        auto nShifted = nType >> 3;
        if (nShifted > 15)
            nShifted = 0;
        return retValues[nShifted];
    }

    constexpr bool IsCapMaskOnGet(TW_UINT16 Cap, TW_UINT16 GetType) noexcept
    {
        return (GetCapMaskFromCap(Cap) & GetType);
    }


    constexpr bool IsCapMaskOnSet(TW_UINT16 Cap, TW_UINT16 SetType) noexcept
    {
        return (GetCapMaskFromCap(Cap) & SetType);
    }

    constexpr bool IsTimeOutTripletIgnored(const RawTwainTriplet& trip)
    {
        constexpr std::array<RawTwainTriplet, 7> Trips = {
            {{DG_AUDIO, DAT_AUDIOFILEXFER, MSG_GET},
            {DG_AUDIO, DAT_AUDIONATIVEXFER, MSG_GET},
            {DG_CONTROL, DAT_USERINTERFACE, MSG_ENABLEDS},
            {DG_CONTROL, DAT_USERINTERFACE, MSG_ENABLEDSUIONLY},
            {DG_IMAGE, DAT_IMAGEFILEXFER, MSG_GET},
            {DG_IMAGE, DAT_IMAGENATIVEXFER, MSG_GET},
            {DG_IMAGE, DAT_IMAGEMEMXFER, MSG_GET}} };
        
        auto isFoundPr = generic_array_finder_if(Trips, [&](auto& trip2)
            { return std::tie(trip.nDG, trip.nDAT, trip.nMSG) == std::tie(trip2.nDG, trip2.nDAT, trip2.nMSG); });
        return isFoundPr.first;
    }

    constexpr uint32_t RoundUpToNearest(uint32_t value, uint32_t upto) noexcept
    {
        return  (value + (upto - 1)) / upto * upto;
    }

    constexpr int GetDTWAINContainerFromTWAINContainer(int containerType) noexcept
    {
        switch (containerType)
        {
            case TWON_ONEVALUE:
            case DTWAIN_CONTONEVALUE:
                return DTWAIN_CONTONEVALUE;

            case TWON_RANGE:
            case DTWAIN_CONTRANGE:
                return DTWAIN_CONTRANGE;

            case TWON_ARRAY:
            case DTWAIN_CONTARRAY:
                return DTWAIN_CONTARRAY;

            case TWON_ENUMERATION:
            case DTWAIN_CONTENUMERATION:
                return DTWAIN_CONTENUMERATION;
        }
        return containerType;
    }

    constexpr int GetTWAINContainerFromDTWAINContainer(int containerType) noexcept
    {
        switch (containerType)
        {
            case DTWAIN_CONTONEVALUE:
                return TWON_ONEVALUE;

            case DTWAIN_CONTRANGE:
                return TWON_RANGE;

            case DTWAIN_CONTARRAY:
                return TWON_ARRAY;

            case DTWAIN_CONTENUMERATION:
                return TWON_ENUMERATION;
        }
        return containerType;
    }

    template <typename T>
    constexpr TW_UINT16 GetTWAINContainerFromType()
    {
        if constexpr (std::is_same_v<T, TW_ONEVALUE>)
            return TWON_ONEVALUE;
        if constexpr (std::is_same_v<T, TW_ENUMERATION>)
            return TWON_ENUMERATION;
        if constexpr (std::is_same_v<T, TW_RANGE>)
            return TWON_RANGE;
        if constexpr (std::is_same_v<T, TW_ARRAY>)
            return TWON_ARRAY;
        return TWON_ONEVALUE;
    }

    constexpr bool IsValidContainerType(TW_UINT16 containerType, bool testDTWAINType = true)
    {
        switch (containerType)
        {
            case TWON_ONEVALUE:
            case TWON_RANGE:
            case TWON_ARRAY:
            case TWON_ENUMERATION:
                return true;
        }
        if (testDTWAINType)
        {
            switch (containerType)
            {
                case DTWAIN_CONTONEVALUE:
                case DTWAIN_CONTRANGE:
                case DTWAIN_CONTARRAY:
                case DTWAIN_CONTENUMERATION:
                case DTWAIN_CONTDEFAULT:
                    return true;
            }
        }
        return false;
    }

    constexpr bool IsValidMeasureUnit(LONG Unit)
    {
        return Unit == DTWAIN_INCHES ||
            Unit == DTWAIN_CENTIMETERS ||
            Unit == DTWAIN_PICAS ||
            Unit == DTWAIN_POINTS ||
            Unit == DTWAIN_TWIPS ||
            Unit == DTWAIN_PIXELS;
    }

    constexpr double GetScaleFactorPerInch(LONG Unit)
    {
        switch (Unit)
        {
            case DTWAIN_TWIPS:
                return 1440.0;
            case DTWAIN_POINTS:
                return 72.0;
            case DTWAIN_PICAS:
                return 6.0;
            case DTWAIN_CENTIMETERS:
                return 2.54;
        }
        return 1.0;
    }

    constexpr bool DeviceEventHasInfo(TW_UINT16 devEvent)
    {
        switch(devEvent)
        {
            case TWDE_CHECKBATTERY:
            case TWDE_CHECKPOWERSUPPLY:
            case TWDE_CHECKRESOLUTION:
            case TWDE_CHECKFLASH:
            case TWDE_CHECKAUTOMATICCAPTURE:
                return true;
        }
        return false;
    }

    constexpr int GetDeviceEventArrayType(TW_UINT16 devEvent)
    {
        switch (devEvent)
        {
            case TWDE_CHECKBATTERY:
            case TWDE_CHECKPOWERSUPPLY:
            case TWDE_CHECKFLASH:
            case TWDE_CHECKAUTOMATICCAPTURE:
                return DTWAIN_ARRAYLONG;
            case TWDE_CHECKRESOLUTION:
                return DTWAIN_ARRAYFLOAT;
        }
        return DTWAIN_ARRAYLONG;
    }

    constexpr bool IsValidComponent(int nComponent)
    {
        switch (nComponent)
        {
            case DTWAIN_COMPONENT_JPEGXL:
            case DTWAIN_COMPONENT_RESOURCES:
            case DTWAIN_COMPONENT_TRANSYMOCR:
            case DTWAIN_COMPONENT_TESSERACTOCR:    
            case DTWAIN_COMPONENT_TESSERACTDATADIR:    
                return true;
        }
        return false;
    }

    constexpr bool IsDTWAINNotification(uint64_t notification)
    {
        switch (notification)
	    {
	        case DTWAIN_TN_ACQUIREDONE:
	        case DTWAIN_TN_ACQUIREFAILED:
	        case DTWAIN_TN_ACQUIRECANCELED:
	        case DTWAIN_TN_ACQUIRESTARTED:
	        case DTWAIN_TN_PAGECONTINUE:
	        case DTWAIN_TN_PAGEFAILED:
	        case DTWAIN_TN_PAGECANCELLED:
	        case DTWAIN_TN_TRANSFERREADY:
	        case DTWAIN_TN_TRANSFERDONE:
	        case DTWAIN_TN_UICLOSING:
	        case DTWAIN_TN_UICLOSED:
	        case DTWAIN_TN_UIOPENED:
	        case DTWAIN_TN_UIOPENING:
	        case DTWAIN_TN_UIOPENFAILURE:
	        case DTWAIN_TN_CLIPTRANSFERDONE:
	        case DTWAIN_TN_INVALIDIMAGEFORMAT:
	        case DTWAIN_TN_ACQUIRETERMINATED:
	        case DTWAIN_TN_TRANSFERSTRIPREADY:
	        case DTWAIN_TN_TRANSFERSTRIPDONE:
	        case DTWAIN_TN_TRANSFERSTRIPFAILED:
	        case DTWAIN_TN_IMAGEINFOERROR:
	        case DTWAIN_TN_TRANSFERCANCELLED:
	        case DTWAIN_TN_FILESAVECANCELLED:
	        case DTWAIN_TN_FILESAVEOK:
	        case DTWAIN_TN_FILESAVEERROR:
	        case DTWAIN_TN_FILEPAGESAVEOK:
	        case DTWAIN_TN_FILEPAGESAVEERROR:
	        case DTWAIN_TN_PROCESSEDDIB:
	        case DTWAIN_TN_FEEDERLOADED:
	        case DTWAIN_TN_GENERALERROR:
	        case DTWAIN_TN_MANDUPFLIPPAGES:
	        case DTWAIN_TN_MANDUPSIDE1DONE:
	        case DTWAIN_TN_MANDUPSIDE2DONE:
	        case DTWAIN_TN_MANDUPPAGECOUNTERROR:
	        case DTWAIN_TN_MANDUPACQUIREDONE:
	        case DTWAIN_TN_MANDUPSIDE1START:
	        case DTWAIN_TN_MANDUPSIDE2START:
	        case DTWAIN_TN_MANDUPMERGEERROR:
	        case DTWAIN_TN_MANDUPMEMORYERROR:
	        case DTWAIN_TN_MANDUPFILEERROR:
	        case DTWAIN_TN_MANDUPFILESAVEERROR:
	        case DTWAIN_TN_ENDOFJOBDETECTED:
	        case DTWAIN_TN_EOJDETECTED_XFERDONE:
	        case DTWAIN_TN_QUERYPAGEDISCARD:
	        case DTWAIN_TN_PAGEDISCARDED:
	        case DTWAIN_TN_PROCESSDIBACCEPTED:
	        case DTWAIN_TN_PROCESSDIBFINALACCEPTED:
	        case DTWAIN_TN_CLOSEDIBFAILED:
	        case DTWAIN_TN_INVALID_TWAINDSM2_BITMAP:
	        case DTWAIN_TN_IMAGE_RESAMPLE_FAILURE:
	        case DTWAIN_TN_DEVICEEVENT:
	        case DTWAIN_TN_DEVICEEVENTFAILED:
	        case DTWAIN_TN_TWAINPAGECANCELLED:
	        case DTWAIN_TN_TWAINPAGEFAILED:
	        case DTWAIN_TN_APPUPDATEDDIB:
	        case DTWAIN_TN_FILEPAGESAVING:
	        case DTWAIN_TN_EOJBEGINFILESAVE:
	        case DTWAIN_TN_EOJENDFILESAVE:
	        case DTWAIN_TN_CROPFAILED:
	        case DTWAIN_TN_PROCESSEDDIBFINAL:
	        case DTWAIN_TN_BLANKPAGEDETECTED1:
	        case DTWAIN_TN_BLANKPAGEDETECTED2:
	        case DTWAIN_TN_BLANKPAGEDETECTED3:
	        case DTWAIN_TN_BLANKPAGEDISCARDED1:
	        case DTWAIN_TN_BLANKPAGEDISCARDED2:
	        case DTWAIN_TN_OCRTEXTRETRIEVED:
	        case DTWAIN_TN_QUERYOCRTEXT:
	        case DTWAIN_TN_PDFOCRREADY:
	        case DTWAIN_TN_PDFOCRDONE:
	        case DTWAIN_TN_PDFOCRERROR:
	        case DTWAIN_TN_SETCALLBACKINIT:
	        case DTWAIN_TN_SETCALLBACK64INIT:
	        case DTWAIN_TN_FILENAMECHANGING:
	        case DTWAIN_TN_FILENAMECHANGED:
	        case DTWAIN_TN_PROCESSEDAUDIOFINAL:
	        case DTWAIN_TN_PROCESSAUDIOFINALACCEPTED:
	        case DTWAIN_TN_PROCESSEDAUDIOFILE:
	        case DTWAIN_TN_TWAINTRIPLETBEGIN:
	        case DTWAIN_TN_TWAINTRIPLETEND:
	        case DTWAIN_TN_FEEDERNOTLOADED:
	        case DTWAIN_TN_FEEDERTIMEOUT:
	        case DTWAIN_TN_FEEDERNOTENABLED:
	        case DTWAIN_TN_FEEDERNOTSUPPORTED:
	        case DTWAIN_TN_FEEDERTOFLATBED:
	        case DTWAIN_TN_PREACQUIRESTART:
	        case DTWAIN_TN_TRANSFERTILEREADY:
	        case DTWAIN_TN_TRANSFERTILEDONE:
	        case DTWAIN_TN_FILECOMPRESSTYPEMISMATCH:
	        case DTWAIN_TN_SOURCEDETAILS:
	        case DTWAIN_TN_QUERYACQUIREPAGES:
	        case DTWAIN_TN_ACQUIREPAGESSTOPPING:
	        case DTWAIN_TN_ACQUIREPAGESSTOPPED:
	        case DTWAIN_TN_QUERYUPDATEDIBORIG:
	        case DTWAIN_TN_QUERYUPDATEDIBRESAMPLED:
	        case DTWAIN_TN_PENDINGXFERSRETRIEVED:
	        case DTWAIN_TN_STRIPALIGNMENTFAILURE:
	            return true;
        }  		     
        return false;
    }  
}
#endif
