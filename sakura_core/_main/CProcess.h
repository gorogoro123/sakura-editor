/*!	@file
	@brief プロセス基底クラスヘッダーファイル

	@author aroka
	@date	2002/01/08 作成
*/
/*
	Copyright (C) 2002, aroka 新規作成
	Copyright (C) 2009, ryoji
	Copyright (C) 2018-2022, Sakura Editor Organization

	This source code is designed for sakura editor.
	Please contact the copyright holder to use this code for other purpose.
*/
#pragma once

#include <filesystem>

#include "global.h"
#include "util/design_template.h"
#include "env/CShareData.h"

class CCommandLine;

/*-----------------------------------------------------------------------
クラスの宣言
-----------------------------------------------------------------------*/
/*!
	@brief プロセス基底クラス
*/
class CProcess : public TSingleInstance<CProcess> {
public:
	CProcess(HINSTANCE hInstance, CCommandLine& cCommandLine );
	bool Run();
	virtual ~CProcess(){}
	virtual void RefreshString();

	virtual std::filesystem::path GetIniFileName() const;

	HINSTANCE		GetProcessInstance() const{ return m_hInstance; }
	CShareData&		GetShareData()   { return m_cShareData; }
	HWND			GetMainWindow() const{ return m_hWnd; }

	[[nodiscard]] const CShareData* GetShareDataPtr() const { return &m_cShareData; }

	bool IsSetProfile() const;
	LPCWSTR GetProfileName() const;

protected:
	virtual bool InitializeProcess();
	virtual bool MainLoop() = 0;
	virtual void OnExitProcess() = 0;

	void			SetMainWindow(HWND hwnd){ m_hWnd = hwnd; }
	CCommandLine& m_cCommandLine;

private:
	HINSTANCE	m_hInstance;
	HWND		m_hWnd = nullptr;
	CShareData		m_cShareData;
};
