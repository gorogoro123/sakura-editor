/*!	@file
	@brief 文書関連情報の管理

	@author Norio Nakatani
	@date	1998/03/13 作成
*/
/*
	Copyright (C) 1998-2001, Norio Nakatani
	Copyright (C) 2000, genta
	Copyright (C) 2001, genta, MIK, hor
	Copyright (C) 2002, genta, Moca, YAZAKI
	Copyright (C) 2003, genta, ryoji, zenryaku, naoh
	Copyright (C) 2004, Moca, novice, genta
	Copyright (C) 2005, Moca, genta, aroka
	Copyright (C) 2006, ryoji
	Copyright (C) 2007, ryoji, maru
	Copyright (C) 2008, ryoji, nasukoji
	Copyright (C) 2018-2022, Sakura Editor Organization

	SPDX-License-Identifier: Zlib
*/
#pragma once

#include "_main/global.h"
#include "_main/CAppMode.h"
#include "CDocEditor.h"
#include "CDocFile.h"
#include "CDocFileOperation.h"
#include "CDocType.h"
#include "CDocOutline.h"
#include "CDocLocker.h"
#include "layout/CLayoutMgr.h"
#include "logic/CDocLineMgr.h"
#include "agent/CBackupAgent.h"
#include "agent/CAutoSaveAgent.h"
#include "agent/CAutoReloadAgent.h"
#include "func/CFuncLookup.h"
#include "basis/CEol.h"
#include "macro/CCookieManager.h"
#include "util/design_template.h"

class CSMacroMgr; // 2002/2/10 aroka
class CEditWnd; // Sep. 10, 2002 genta
struct EditInfo; // 20050705 aroka
class CFuncInfoArr;
class CColorStrategyPool;
class CFigureManager;
class CCodeChecker;

/*!
	文書関連情報の管理

	@date 2002.02.17 YAZAKI CShareDataのインスタンスは、CProcessにひとつあるのみ。
	@date 2007.12.13 kobake GetDocumentEncoding作成
	@date 2007.12.13 kobake SetDocumentEncoding作成
	@date 2007.12.13 kobake IsViewMode作成
*/
class CEditDoc
: public CDocSubject
, public TInstanceHolder<CEditDoc>
{
public:
	//コンストラクタ・デストラクタ
	CEditDoc();
	~CEditDoc();

	//初期化
	BOOL Create(CEditWnd& cEditWnd);
	void InitDoc();	/* 既存データのクリア */
	void InitAllView();	/* 全ビューの初期化：ファイルオープン/クローズ時等に、ビューを初期化する */
	void Clear();

	//設定
	void SetFilePathAndIcon(std::span<const WCHAR> szFile);	// Sep. 9, 2002 genta

	//属性
	ECodeType	GetDocumentEncoding() const;				//!< ドキュメントの文字コードを取得
	bool		GetDocumentBomExist() const;				//!< ドキュメントのBOM付加を取得
	void		SetDocumentEncoding(ECodeType eCharCode, bool bBom);	//!< ドキュメントの文字コードを設定
	bool IsModificationForbidden( EFunctionCode nCommand ) const;	//!< 指定コマンドによる書き換えが禁止されているかどうか	//Aug. 14, 2000 genta
	bool IsEditable() const;	//!< 編集可能かどうか
	void GetSaveInfo(SSaveInfo* pSaveInfo) const;			//!< セーブ情報を取得

	//状態
	void GetEditInfo( EditInfo* ) const;	//!< 編集ファイル情報を取得 //2007.10.24 kobake 関数名変更: SetFileInfo→GetEditInfo
	bool IsAcceptLoad() const;				//!< このウィンドウで(新しいウィンドウを開かずに)新しいファイルを開けるか

	//イベント
	BOOL HandleCommand(EFunctionCode nCommand);
	void OnChangeType();
	void OnChangeSetting(bool bDoLayout = true,
						 bool bBlockingHook = true,
						 bool bFromSetFontSize = false);		// ビューに設定変更を反映させる
	BOOL OnFileClose(bool bGrepNoConfirm);			/* ファイルを閉じるときのMRU登録 & 保存確認 ＆ 保存実行 */

	void RunAutoMacro( int idx, LPCWSTR pszSaveFilePath = nullptr );	// 2006.09.01 ryoji マクロ自動実行

	void SetBackgroundImage();

	void SetCurDirNotitle();

	void SetAllEol(CEol cEol);

	CColorStrategyPool* GetColorStrategyPool() const noexcept { return m_pColorStrategyPool.get(); }
	CFigureManager* GetCFigureManager() const noexcept { return m_pCFigureManager.get(); }

	// -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- //
	//                       メンバ変数群                          //
	// -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- -- //
public:
	//参照

	//データ構造
	CDocLineMgr		m_cDocLineMgr;
	CLayoutMgr		m_cLayoutMgr;

	//各種機能
public:
	CDocFile			m_cDocFile;
	CDocFileOperation	m_cDocFileOperation;
	CDocEditor			m_cDocEditor;
	CDocType			m_cDocType;
	CCookieManager		m_cCookie;

	//ヘルパ
public:
	std::unique_ptr<CBackupAgent>		m_pcBackupAgent;
	std::unique_ptr<CAutoSaveAgent>		m_pcAutoSaveAgent; //!< 自動保存管理
	std::unique_ptr<CAutoReloadAgent>	m_pcAutoReloadAgent;
	CDocOutline			m_cDocOutline;
	std::unique_ptr<CDocLocker>			m_pcDocLocker;
	std::unique_ptr<CModifyManager>		m_pcModifyManager;
	std::unique_ptr<CCodeChecker>		m_pcCCodeChecker;

	//動的状態
public:
	int				m_nCommandExecNum = 0;			//!< コマンド実行回数

	//環境情報
public:
	CFuncLookup		m_cFuncLookup;				//!< 機能名，機能番号などのresolve

	//未整理変数
public:
	int				m_nTextWrapMethodCur;		// 折り返し方法					// 2008.05.30 nasukoji
	bool			m_bTextWrapMethodCurTemp = false;	// 折り返し方法一時設定適用中	// 2008.05.30 nasukoji
	LOGFONT			m_lfCur;					// 一時設定フォント
	int				m_nPointSizeCur = -1;		// 一時設定フォントサイズ
	bool			m_blfCurTemp = false;		// フォント設定適用中
	int				m_nPointSizeOrg = -1;		// 元のフォントサイズ
	double			m_nCurrentZoom;				// 一時設定フォントのズーム倍率
	bool			m_bTabSpaceCurTemp = false;	// タブ幅一時設定適用中			// 2013.05.30 Moca

	HBITMAP			m_hBackImg = nullptr;
	int				m_nBackImgWidth;
	int				m_nBackImgHeight;

	const CEditWnd&	GetEditWnd() const;
	CEditWnd& 		GetEditWnd();
	HWND GetEditWndHwnd() const;

private:
	CEditWnd* 		m_pcEditWnd = nullptr;
	std::unique_ptr<CColorStrategyPool> m_pColorStrategyPool;
	std::unique_ptr<CFigureManager> m_pCFigureManager;
};

CEditDoc* GetDocument() noexcept;
