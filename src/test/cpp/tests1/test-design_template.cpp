/*! @file */
/*
	Copyright (C) 2021-2022, Sakura Editor Organization

	SPDX-License-Identifier: Zlib
*/
#include "pch.h"
#include <tchar.h>
#include <Windows.h>
#include <Shlwapi.h>

#include "util/design_template.h"


/*!
 * TSingleInstanceの挙動を検証するためのクラス
 */
class CSingleInstance : public TSingleInstance<CSingleInstance>
{
public:
	CSingleInstance() = default;
	virtual ~CSingleInstance() noexcept = default;
};

/*!
 * @brief TSingleInstanceの挙動を検証するテスト
 */
TEST(CSingleInstance, CSingleInstance)
{
	// インスタンスが生成される前にgetInstanceするとNULLが返る
	ASSERT_TRUE(CSingleInstance::getInstance() == nullptr);

	{
		// 1つ目のインスタンスを確保する
		CSingleInstance instance;

		// インスタンスが生成された後にgetInstanceするとNULL以外が返る
		ASSERT_FALSE(CSingleInstance::getInstance() == nullptr);

		// 返却されるポインタは、ローカルで確保したインスタンスと等しい
		ASSERT_EQ(&instance, CSingleInstance::getInstance());

		// 2つ目のインスタンスを確保しようとすると例外が発生する
		ASSERT_THROW({ CSingleInstance instance; }, std::domain_error);
	}

	// インスタンスが破棄された後にgetInstanceするとNULLが返る
	ASSERT_TRUE(CSingleInstance::getInstance() == nullptr);
}
