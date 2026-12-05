/*! @file */
/*
	Copyright (C) 2008, kobake
	Copyright (C) 2018-2022, Sakura Editor Organization

	SPDX-License-Identifier: Zlib
*/
#pragma once

#include "util/design_template.h"
#include "doc/CDocListener.h"

class CEditDoc;
class CEditWnd;

class CAppMode final : public CDocListener{ //###仮
public:
	CAppMode(CEditDoc& cEditDoc, CEditWnd& cEditWnd);

	//インターフェース
	bool	IsViewMode() const				{ return m_bViewMode; }			//!< ビューモードを取得
	void	SetViewMode(bool bViewMode)		{ m_bViewMode = bViewMode; }	//!< ビューモードを設定
	bool	IsDebugMode() const				{ return m_bDebugMode; }
	void	SetDebugModeON();	//!< デバッグモニタモード設定
	void	SetDebugModeOFF();	//!< デバッグモニタモード解除
	const WCHAR* GetGrepKey() const { return m_szGrepKey.c_str(); }
	void SetGrepKey(const WCHAR* pszKey) { m_szGrepKey = pszKey; }

	//イベント
	void OnAfterSave(const SSaveInfo& sSaveInfo) override;

private:
	CEditWnd& m_cEditWnd;
	bool			m_bViewMode = false;		//!< ビューモード
	bool			m_bDebugMode = false;		//!< デバッグモニタモード
	StaticString<1024>	m_szGrepKey;			//!< Grepモードの場合、その検索キー
};
