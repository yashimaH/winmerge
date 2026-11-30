// SPDX-License-Identifier: GPL-2.0-or-later
/** 
 * @file  DiffFileInfo.cpp
 *
 * @brief Implementation for DiffFileInfo routines
 */

#include "pch.h"
#include "DiffFileInfo.h"
#include "DebugNew.h"

/**
 * @brief Clears FileInfo data.
 */
// 機能: ファイル情報を消去する
void DiffFileInfo::ClearPartial()
{
	DirItem::ClearPartial();
	version.Clear();
	encoding.Clear();
	m_textStats.clear();
}
