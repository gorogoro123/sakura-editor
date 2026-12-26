/*!	@file
	@brief プロファイルマネージャ

	@author Moca
	@date 2013.12.31
*/
/*
	Copyright (C) 2013, Moca
	Copyright (C) 2018-2022, Sakura Editor Organization

	SPDX-License-Identifier: Zlib
*/
#pragma once

#include "dlg/CDialog.h"
#include <filesystem>
#include <string>
#include <string_view>

struct SProfileSettings;
class CCommandLine;

class CDlgProfileMgr final : public CDialog
{
public:
	//! コマンドラインだけでプロファイルが確定するか調べる
	bool TrySelectProfile() noexcept;

	/*
	||  Constructors
	*/
	CDlgProfileMgr(CCommandLine& cCommandLine);
	/*
	||  Attributes & Operations
	*/
	int		DoModal(HINSTANCE hInstance, HWND hwndParent, LPARAM lParam);	/* モーダルダイアログの表示 */

protected:

	BOOL	OnBnClicked(int wID) override;
	INT_PTR	DispatchEvent( HWND hWnd, UINT wMsg, WPARAM wParam, LPARAM lParam ) override;

	void	SetData() override;	/* ダイアログデータの設定 */
	void	SetData(int nSelIndex);	/* ダイアログデータの設定 */
	int		GetData() override;	/* ダイアログデータの取得 */
	int		GetData(bool bStart);	/* ダイアログデータの取得 */
	LPVOID	GetHelpIdTable() override;

	void	UpdateIni();
	void	CreateProf();
	void	DeleteProf();
	void	RenameProf();
	void	SetDefaultProf(int index);
	void	ClearDefaultProf();
	bool IOProfSettings( SProfileSettings& settings, bool bWrite );

	CCommandLine& m_cCommandLine;

public:
	std::wstring m_strProfileName;

	bool ReadProfSettings(SProfileSettings& settings);
	bool WriteProfSettings(SProfileSettings& settings);
	std::filesystem::path GetProfileMgrFileName();
	std::filesystem::path GetProfileDirectory(std::wstring_view name);
	[[nodiscard]] std::wstring GetProfileMgrFileName(std::wstring_view name);
};
