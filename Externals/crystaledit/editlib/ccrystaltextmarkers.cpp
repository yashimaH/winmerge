/**
 * @file  ccrystaltextmarkers.cpp
 *
 * @brief Imprementation file for CCrystalTextMarkers.
 */
#pragma once

#include "stdafx.h"
#include "ccrystaltextmarkers.h"
#include "ccrystaltextview.h"
#include "editreg.h"
#include <algorithm>

// 機能: マーカー管理を初期化する
CCrystalTextMarkers::CCrystalTextMarkers() :
	m_enabled(true)
{
}

// 機能: マーカー管理を破棄する
CCrystalTextMarkers::~CCrystalTextMarkers()
{
}

// 機能: マーカー (強調する文字列と色) を設定する
bool CCrystalTextMarkers::SetMarker(const tchar_t *pKey, const CString& sFindWhat, findtext_flags_t dwFlags, enum COLORINDEX nBgColorIndex, bool bUserDefined, bool bVisible)
{
	Marker marker = { sFindWhat, dwFlags, nBgColorIndex, bUserDefined, bVisible };
	m_markers.insert_or_assign(pKey, marker);
	return true;
}

// 機能: マーカーを削除する
void CCrystalTextMarkers::DeleteMarker(const tchar_t *pKey)
{
	m_markers.erase(pKey);
}

// 機能: 全マーカーを削除する
void CCrystalTextMarkers::DeleteAllMarker()
{
	m_markers.clear();
}

// 機能: 新しいマーカー ID を作る
CString CCrystalTextMarkers::MakeNewId() const
{
	int id_max = 0;
	for (const auto& marker : m_markers)
	{
		if (marker.first.GetLength() > 6)
		{
			int tmp = tc::ttoi(marker.first.Mid(6));
			if (id_max < tmp)
				id_max = tmp;
		}
	}
	CString newid;
	newid.Format(_T("MARKER%4d"), id_max + 1);
	return newid;
}

// 機能: マーカーを表示するビューを登録する
void CCrystalTextMarkers::AddView(CCrystalTextView *pView)
{
	auto it = std::find(m_views.begin(), m_views.end(), pView);
	if (it == m_views.end())
		m_views.push_back(pView);
}

// 機能: ビューの登録を解除する
void CCrystalTextMarkers::DeleteView(CCrystalTextView *pView)
{
	auto it = std::find(m_views.begin(), m_views.end(), pView);
	if (it != m_views.end())
		m_views.erase(it);
}

// 機能: 全ビューを再描画する
void CCrystalTextMarkers::UpdateViews()
{
	for (auto& pView : m_views)
		pView->UpdateView(nullptr, nullptr, 0, -1);
}

// 機能: マーカーを文字列に変換する
CString CCrystalTextMarkers::Serialize() const
{
	CString text;
	text += m_enabled ? _T("Enabled") : _T("Disabled");
	text += _T("\n");
	for (const auto& marker : m_markers)
	{
		if (marker.second.bUserDefined)
		{
			text.AppendFormat(_T("%s:%s\t%d\t%d\t%d\t%d\n"),
				(const tchar_t*)marker.first, (const tchar_t*)marker.second.sFindWhat, 
				marker.second.dwFlags, marker.second.nBgColorIndex,
				marker.second.bUserDefined, marker.second.bVisible);
		}
	}
	return text;
}

// 機能: 文字列からマーカーを復元する
bool CCrystalTextMarkers::Deserialize(const CString& value)
{
	for (const auto& marker : m_markers)
	{
		if (marker.second.bUserDefined)
			m_markers.erase(marker.first);
	}

	int pos = 0;
	int pos_delim = value.Find(_T("\n"), pos);
	if (pos_delim == -1)
		return false;
	m_enabled = (value.Mid(pos, pos_delim - pos) == _T("Enabled"));
	pos = pos_delim + 1;

	while (pos < value.GetLength())
	{
		pos_delim = value.Find(_T(":"), pos);
		if (pos_delim == -1)
			return false;
		CString key = value.Mid(pos, pos_delim - pos);
		pos = pos_delim + 1;

		std::vector<CString> ary;
		for (int i = 0; i < 4; ++i)
		{
			pos_delim = value.Find(_T("\t"), pos);
			if (pos_delim == -1)
				return false;
			ary.push_back (value.Mid(pos, pos_delim - pos));
			pos = pos_delim + 1;
		}

		Marker marker;
		marker.sFindWhat = ary[0];
		marker.dwFlags = tc::ttoi(ary[1]);
		marker.nBgColorIndex = static_cast<COLORINDEX>(tc::ttoi(ary[2]));
		marker.bVisible = tc::ttoi(ary[3]) != 0;
		marker.bUserDefined = true;

		pos_delim = value.Find(_T("\n"), pos);
		if (pos_delim == -1)
			return false;
		pos = pos_delim + 1;

		m_markers.insert_or_assign(key, marker);
	}
	return true;
}

// 機能: マーカーを設定に保存する
bool CCrystalTextMarkers::SaveToRegistry() const
{
    return AfxGetApp()->WriteProfileString (EDITPAD_SECTION, _T ("Marker") + m_sGroupName, Serialize());
}

// 機能: マーカーを設定から読み込む
bool CCrystalTextMarkers::LoadFromRegistry()
{
	auto value = AfxGetApp()->GetProfileString (EDITPAD_SECTION, _T ("Marker") + m_sGroupName, _T(""));
	return Deserialize(value);
}
