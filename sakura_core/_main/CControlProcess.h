/*!	@file
	@brief コントロールプロセスクラスヘッダーファイル

	@author aroka
	@date	2002/01/08 作成
*/
/*
	Copyright (C) 2002, aroka 新規作成, YAZAKI
	Copyright (C) 2006, ryoji
	Copyright (C) 2018-2022, Sakura Editor Organization

	This source code is designed for sakura editor.
	Please contact the copyright holder to use this code for other purpose.
*/
#pragma once

#include <filesystem>
#include <memory>

#include "global.h"
#include "CProcess.h"

class CControlTray;
class CCommandLine;

/*-----------------------------------------------------------------------
クラスの宣言
-----------------------------------------------------------------------*/
/*!
	@brief コントロールプロセスクラス
	
	コントロールプロセスはCControlTrayクラスのインスタンスを作る。
	
	@date 2002.2.17 YAZAKI CShareDataのインスタンスは、CProcessにひとつあるのみ。
*/
class CControlProcess final : public CProcess {
public:
	CControlProcess( HINSTANCE hInstance, LPCWSTR lpCmdLine, CCommandLine& cCommandLine );
	~CControlProcess();

	std::filesystem::path GetIniFileName() const override;

protected:
	CControlProcess();
	bool InitializeProcess() override;
	bool MainLoop() override;
	void OnExitProcess() override;

private:
	std::filesystem::path GetPrivateIniFileName(const std::wstring& exeIniPath, const std::wstring& filename) const;

	HANDLE			m_hMutex = nullptr;					//!< アプリケーション実行検出用ミューテックス
	HANDLE			m_hMutexCP = nullptr;				//!< コントロールプロセスミューテックス
	HANDLE			m_hEventCPInitialized = nullptr;	//!< コントロールプロセス初期化完了イベント 2006.04.10 ryoji
	std::unique_ptr<CControlTray> m_pcTray;
	CCommandLine& m_cCommandLine;
};
