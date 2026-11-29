/*! @file */
/*
	Copyright (C) 2008, kobake
	Copyright (C) 2018-2022, Sakura Editor Organization

	SPDX-License-Identifier: Zlib
*/
#pragma once

#include "view/colors/CColorStrategy.h"

class CEditView;
struct STypeConfig;

class CColor_Quote : public CColorStrategy{
public:
	CColor_Quote(wchar_t cQuote) : m_cQuote(cQuote) {
		m_szQuote[0] = cQuote;
		m_szQuote[1] = cQuote;
		m_szQuote[2] = cQuote;
	}
	void Update(const STypeConfig* pTypeData) override;
	CLayoutColorInfo* GetStrategyColorInfo() const override;
	void InitStrategyStatus() override{ m_nCOMMENTEND = -1; }
	void SetStrategyColorInfo(const CLayoutColorInfo*) override;
	bool BeginColor(CEditView* pcView, std::span<const WCHAR> cStr, int nPos) override;
	bool EndColor(CEditView* pcView, std::span<const WCHAR> cStr, int nPos) override;
	bool Disp() const override{ return m_pTypeData->m_ColorInfoArr[GetStrategyColor()].m_bDisp; }

	static bool IsCppRawString(std::span<const WCHAR> cStr, int nPos);
	static int Match_Quote( wchar_t wcQuote, int nPos, std::span<const WCHAR> cLineStr, EStringLiteralType escapeType, bool* pbEscapeEnd = nullptr );
	static int Match_QuoteStr( const wchar_t* szQuote, int nQuoteLen, int nPos, std::span<const WCHAR> cLineStr, bool bEscape );
private:
	wchar_t m_cQuote;
	wchar_t m_szQuote[3];
	int m_nCOMMENTEND = -1;
	std::wstring m_tag;

	int m_nStringType = 0;
	EStringLiteralType m_nEscapeType = STRING_LITERAL_CPP;
	bool* m_pbEscapeEnd = nullptr;
	bool m_bEscapeEnd = false;
	int m_nColorTypeIndex = 0;
};

class CColor_SingleQuote final : public CColor_Quote{
public:
	CColor_SingleQuote() : CColor_Quote(L'\'') { }
	EColorIndexType GetStrategyColor() const override{ return COLORIDX_SSTRING; }
};

class CColor_DoubleQuote final : public CColor_Quote{
public:
	CColor_DoubleQuote() : CColor_Quote(L'"') { }
	EColorIndexType GetStrategyColor() const override{ return COLORIDX_WSTRING; }
};
