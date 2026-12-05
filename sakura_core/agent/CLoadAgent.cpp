/*! @file */
/*
	Copyright (C) 2008, kobake
	Copyright (C) 2018-2022, Sakura Editor Organization

	SPDX-License-Identifier: Zlib
*/
#include "agent/CLoadAgent.h"
#include "env/CReadManager.h"
#include "_main/CAppMode.h"
#include "_main/CControlTray.h"
#include "CEditApp.h"
#include "env/CDocTypeManager.h"
#include "env/CShareData.h"
#include "doc/CEditDoc.h"
#include "view/CEditView.h"
#include "window/CEditWnd.h"
#include "uiparts/CVisualProgress.h"
#include "util/file.h"
#include "io/CFileLoad.h"
#include "apiwrap/StdApi.h"
#include "config/app_constants.h"

CLoadAgent::CLoadAgent(CEditDoc& cEditDoc, CEditWnd& cEditWnd)
: CDocListener(cEditDoc),
m_cEditDoc(cEditDoc),
m_cEditWnd(cEditWnd)
{
}

ECallbackResult CLoadAgent::OnCheckLoad(SLoadInfo* pLoadInfo)
{
	// リロード要求の場合は、継続。
	if(pLoadInfo->bRequestReload)goto next;

	//フォルダーが指定された場合は「ファイルを開く」ダイアログを表示し、実際のファイル入力を促す
	if( IsDirectory(pLoadInfo->cFilePath) ){
		std::vector<std::wstring> files;
		SLoadInfo sLoadInfo(L"", CODE_AUTODETECT, false);
		bool bDlgResult = m_cEditDoc.m_cDocFileOperation.OpenFileDialog(
			m_cEditWnd.GetHwnd(),
			pLoadInfo->cFilePath,	//指定されたフォルダー
			&sLoadInfo,
			files
		);
		if( !bDlgResult ){
			return CALLBACK_INTERRUPT; //キャンセルされた場合は中断
		}
		size_t nSize = files.size();
		if( 0 < nSize ){
			sLoadInfo.cFilePath = files[0].c_str();
			// 他のファイルは新規ウィンドウ
			for( size_t i = 1; i < nSize; i++ ){
				SLoadInfo sFilesLoadInfo = sLoadInfo;
				sFilesLoadInfo.cFilePath = files[i].c_str();
				CControlTray::OpenNewEditor(
					m_cEditWnd.GetHwnd(),
					sFilesLoadInfo,
					nullptr,
					true
				);
			}
		}
		*pLoadInfo = sLoadInfo;
	}

	// 他のウィンドウで既に開かれている場合は、それをアクティブにする
	HWND	hWndOwner;
	if( CShareData::getInstance()->ActiveAlreadyOpenedWindow(pLoadInfo->cFilePath, &hWndOwner, pLoadInfo->eCharCode) ){
		pLoadInfo->bOpened = true;
		return CALLBACK_INTERRUPT;
	}

	// 現在のウィンドウに対してファイルを読み込めない場合は、新たなウィンドウを開き、そこにファイルを読み込ませる
	if(!m_cEditDoc.IsAcceptLoad()){
		CControlTray::OpenNewEditor(
			m_cEditWnd.GetHwnd(),
			*pLoadInfo
		);
		return CALLBACK_INTERRUPT;
	}

next:
	// オプション：開こうとしたファイルが存在しないとき警告する
	if( GetDllShareData().m_Common.m_sFile.GetAlertIfFileNotExist() ){
		if(!fexist(pLoadInfo->cFilePath)){
			InfoBeep();
			//	Feb. 15, 2003 genta Popupウィンドウを表示しないように．
			//	ここでステータスメッセージを使っても画面に表示されない．
			TopInfoMessage(
				m_cEditWnd.GetHwnd(),
				LS(STR_NOT_EXSIST_SAVE),	//Mar. 24, 2001 jepro 若干修正
				pLoadInfo->cFilePath.c_str()
			);
		}
	}

	// 読み取り可能チェック
	do{
		CFile cFile(pLoadInfo->cFilePath.c_str());

		//ファイルが存在しない場合はチェック省略
		if(!cFile.IsFileExist())break;

		// ロックは一時的に解除してチェックする（チェックせずに後戻りできないところまで進めるより安全）
		// ※ ロックしていてもアクセス許可の変更によって読み取れなくなっていることもある
		bool bLock = (pLoadInfo->IsSamePath(m_cEditDoc.m_cDocFile.GetFilePath()) && m_cEditDoc.m_cDocFile.IsFileLocking());
		if( bLock ) m_cEditDoc.m_cDocFileOperation.DoFileUnlock();

		//チェック
		if(!cFile.IsFileReadable()){
			if( bLock ) m_cEditDoc.m_cDocFileOperation.DoFileLock(false);
			ErrorMessage(
				m_cEditWnd.GetHwnd(),
				LS(STR_LOADAGENT_ERR_OPEN),
				pLoadInfo->cFilePath.c_str()
			);
			return CALLBACK_INTERRUPT; //ファイルが存在しているのに読み取れない場合は中断
		}
		if( bLock ) m_cEditDoc.m_cDocFileOperation.DoFileLock(false);
	}
	while(false);	//	1回しか通らない. breakでここまで飛ぶ

	// ファイルサイズチェック
	WIN32_FIND_DATA wfd;
	HANDLE nFind = ::FindFirstFile(pLoadInfo->cFilePath.c_str(), &wfd);
	if (nFind != INVALID_HANDLE_VALUE) {
		::FindClose(nFind);

		LARGE_INTEGER nFileSize;
		nFileSize.HighPart = wfd.nFileSizeHigh;
		nFileSize.LowPart = wfd.nFileSizeLow;

		if (!CFileLoad::IsLoadableSize(nFileSize.QuadPart)) {
			// ファイルサイズがシステム的に大きすぎるため、エラーとしてファイルロードを中断する。
			// ※32bit 版の場合は 2GB あたりを上限とする。
			//   ここでエラーを出さずに OnLoad に突入させてしまうと CFileLoad::FileOpen が例外を吐くので、
			//   この段階でエラーを出して処理を中断させる。
			ErrorMessage(
				m_cEditWnd.GetHwnd(),
				LS(STR_LOADAGENT_BIG_ERROR),
				pLoadInfo->cFilePath.c_str(),
				CFileLoad::GetSizeStringForHuman(nFileSize.QuadPart).c_str(),
				CFileLoad::GetSizeStringForHuman(CFileLoad::GetLimitSize()).c_str()
			);
			return CALLBACK_INTERRUPT;
		}

		// ファイルサイズがユーザー設定の閾値以上の場合は警告ダイアログを出す
		if (GetDllShareData().m_Common.m_sFile.m_bAlertIfLargeFile) {
			// GetDllShareData().m_Common.m_sFile.m_nAlertFileSize はMB単位
			if( (nFileSize.QuadPart>>20) >= (GetDllShareData().m_Common.m_sFile.m_nAlertFileSize) ){
				// 本当に開いて良いかどうかの警告ダイアログ
				int nRet = MYMESSAGEBOX( m_cEditWnd.GetHwnd(),
					MB_ICONQUESTION | MB_YESNO | MB_TOPMOST,
					LS(STR_GSTR_APPNAME),
					LS(STR_LOADAGENT_BIG_WARNING),
					pLoadInfo->cFilePath.c_str(),
					GetDllShareData().m_Common.m_sFile.m_nAlertFileSize );
				if( nRet != IDYES ){
					return CALLBACK_INTERRUPT;
				}
			}
		}
	}

	return CALLBACK_CONTINUE;
}

void CLoadAgent::OnBeforeLoad([[maybe_unused]] SLoadInfo* pLoadInfo)
{
}

ELoadResult CLoadAgent::OnLoad(const SLoadInfo& sLoadInfo)
{
	ELoadResult eRet = LOADED_OK;

	/* 既存データのクリア */
	m_cEditDoc.InitDoc(); //$$

	// パスを確定
	m_cEditDoc.SetFilePathAndIcon( sLoadInfo.cFilePath );

	// 文書種別確定
	m_cEditDoc.m_cDocType.SetDocumentType( sLoadInfo.nType, true );
	m_cEditWnd.m_pcViewFontMiniMap->UpdateFont(&m_cEditWnd.GetLogfont());
	InitCharWidthCache( m_cEditWnd.m_pcViewFontMiniMap->GetLogfont(), CWM_FONT_MINIMAP );
	SelectCharWidthCache( CWM_FONT_EDIT, m_cEditWnd.GetLogfontCacheMode() );
	InitCharWidthCache( m_cEditWnd.GetLogfont() );
	m_cEditWnd.m_pcViewFont->UpdateFont(&m_cEditWnd.GetLogfont());

	// 起動と同時に読む場合は予めアウトライン解析画面を配置しておく
	// （ファイル読み込み開始とともにビューが表示されるので、あとで配置すると画面のちらつきが大きいの）
	if( !m_cEditWnd.m_cDlgFuncList.m_bEditWndReady ){
		m_cEditWnd.m_cDlgFuncList.Refresh(&m_cEditWnd.GetActiveView());
		HWND hEditWnd = m_cEditWnd.GetHwnd();
		if( !::IsIconic( hEditWnd ) && m_cEditWnd.m_cDlgFuncList.GetHwnd() ){
			RECT rc;
			::GetClientRect( hEditWnd, &rc );
			::SendMessageW( hEditWnd, WM_SIZE, ::IsZoomed( hEditWnd )? SIZE_MAXIMIZED: SIZE_RESTORED, MAKELONG( rc.right - rc.left, rc.bottom - rc.top ) );
		}
	}

	//ファイルが存在する場合はファイルを読む
	if(fexist(sLoadInfo.cFilePath)){
		//CDocLineMgrの構成
		CReadManager cReader(m_cEditWnd);
		auto* pcEditApp = CEditApp::getInstance();
		CProgressSubject* pOld = pcEditApp->GetVisualProgress()->CProgressListener::Listen(&cReader);
		EConvertResult eReadResult = cReader.ReadFile_To_CDocLineMgr(
			&m_cEditDoc.m_cDocLineMgr,
			sLoadInfo,
			&m_cEditDoc.m_cDocFile.m_sFileInfo
		);
		if(eReadResult==RESULT_LOSESOME){
			eRet = LOADED_LOSESOME;
		}
		pcEditApp->GetVisualProgress()->CProgressListener::Listen(pOld);
	}
	else{
		// 存在しないときもドキュメントに文字コードを反映する
		const STypeConfig& types = m_cEditDoc.m_cDocType.GetDocumentAttribute();
		m_cEditDoc.m_cDocFile.SetCodeSet( sLoadInfo.eCharCode,
			( sLoadInfo.eCharCode == types.m_encoding.m_eDefaultCodetype ) ?
				types.m_encoding.m_bDefaultBom : CCodeTypeName( sLoadInfo.eCharCode ).IsBomDefOn() );
	}

	/* レイアウト情報の変更 */
	// 2008.06.07 nasukoji	折り返し方法の追加に対応
	// 「指定桁で折り返す」以外の時は折り返し幅をMAXLINEKETASで初期化する
	// 「右端で折り返す」は、この後のOnSize()で再設定される
	const STypeConfig& ref = m_cEditDoc.m_cDocType.GetDocumentAttribute();
	CKetaXInt nMaxLineKetas = ref.m_nMaxLineKetas;
	if( ref.m_nTextWrapMethod != WRAP_SETTING_WIDTH )
		nMaxLineKetas = CKetaXInt(MAXLINEKETAS);

	// テキストの折り返し方法
	// CLayoutMgr::CreateLayoutで参照されるのでここで設定
	m_cEditDoc.m_nTextWrapMethodCur = m_cEditDoc.m_cDocType.GetDocumentAttribute().m_nTextWrapMethod;

	// ファイルを読んだらタブ位置を再計算
	// この後のSetLayoutInfoの中でもCTsvModeInfo::CalcTabLengthを呼ぶ所があるが
	// TsvModeの変化がない場合にはそこでは呼ばれないので必要な場合はここでやっておく
	if (ref.m_nTsvMode != TSV_MODE_NONE) {
		m_cEditDoc.m_cLayoutMgr.m_tsvInfo.m_nTsvMode = ref.m_nTsvMode;
		m_cEditDoc.m_cLayoutMgr.m_tsvInfo.CalcTabLength(m_cEditDoc.m_cLayoutMgr.m_pcDocLineMgr);
	}

	CProgressSubject* pOld = CEditApp::getInstance()->GetVisualProgress()->CProgressListener::Listen(&m_cEditDoc.m_cLayoutMgr);
	m_cEditDoc.m_cLayoutMgr.SetLayoutInfo( true, true, ref, ref.m_nTabSpace, ref.m_nTsvMode, nMaxLineKetas, CLayoutXInt(-1), &m_cEditWnd.GetLogfont() );
	m_cEditWnd.ClearViewCaretPosInfo();
	
	CEditApp::getInstance()->GetVisualProgress()->CProgressListener::Listen(pOld);

	return eRet;
}

void CLoadAgent::OnAfterLoad([[maybe_unused]] const SLoadInfo& sLoadInfo)
{
	/* 親ウィンドウのタイトルを更新 */
	m_cEditWnd.UpdateCaption();

	// -- -- ※ InitAllViewでやってたこと -- -- //	// 2009.08.28 nasukoji	CEditView::OnAfterLoad()からここに移動
	m_cEditDoc.m_nCommandExecNum=0;

	// テキストの折り返し方法を初期化
	m_cEditDoc.m_nTextWrapMethodCur = m_cEditDoc.m_cDocType.GetDocumentAttribute().m_nTextWrapMethod;	// 折り返し方法
	m_cEditDoc.m_bTextWrapMethodCurTemp = false;													// 一時設定適用中を解除
	m_cEditDoc.m_blfCurTemp = false;
	m_cEditDoc.m_bTabSpaceCurTemp = false;

	// 2009.08.28 nasukoji	「折り返さない」ならテキスト最大幅を算出、それ以外は変数をクリア
	if( m_cEditDoc.m_nTextWrapMethodCur == WRAP_NO_TEXT_WRAP )
		// CLayoutMgr::_DoLayoutにて長さ算出済みなのでbCalLineLen=FALSE指定
		m_cEditDoc.m_cLayoutMgr.CalculateTextWidth(FALSE);	// テキスト最大幅を算出する
	else
		m_cEditDoc.m_cLayoutMgr.ClearLayoutLineWidth();		// 各行のレイアウト行長の記憶をクリアする
}

void CLoadAgent::OnFinalLoad(ELoadResult eLoadResult)
{
	if(eLoadResult==LOADED_FAILURE){
		m_cEditDoc.SetFilePathAndIcon( L"" );
		m_cEditDoc.m_cDocFile.SetBomDefoult();
	}
	if(eLoadResult==LOADED_LOSESOME){
		CAppMode* pcAppMode = CEditApp::getInstance()->GetAppMode();
		pcAppMode->SetViewMode(true);
	}

	//再描画 $$不足
	bool bDraw = m_cEditWnd.GetActiveView().GetDrawSwitch();
	if( bDraw ){
		m_cEditWnd.Views_RedrawAll(); //ビュー再描画
		InvalidateRect( m_cEditWnd.GetHwnd(), nullptr, TRUE );
	}
	CCaret& cCaret = m_cEditWnd.GetActiveView().GetCaret();
	cCaret.MoveCursor(cCaret.GetCaretLayoutPos(),true);
	m_cEditWnd.GetActiveView().AdjustScrollBars();
}
