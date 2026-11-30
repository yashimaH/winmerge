/**
 * @file  MergeResultView.cpp
 *
 * @brief Implementation of CMergeResultView (kdiff3-style merge result pane)
 */

#include "stdafx.h"
#include "MergeResultView.h"
#include "MergeResultTextBuffer.h"
#include "MergeResultPane.h"
#include "MergeResultContainer.h"
#include "MergeResultStatusBar.h"
#include "Common/PopupList.h"
#include "MergeDiffNavigation.h"
#include "MergeConflictNavigation.h"
#include "Merge.h"
#include "MergeDoc.h"
#include "MergeEditView.h"
#include "OptionsMgr.h"
#include "OptionsDef.h"
#include "SyntaxColors.h"
#include "BCMenu.h"
#include "I18nGUI.h"
#include "resource.h"
#include "DarkModeLib.h"
#include "IDirDoc.h"
#include "MouseHook.h"
#include "../Externals/crystaledit/editlib/dialogs/gotodlg.h"
#include <algorithm>
#include <vector>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

#ifndef WM_MOUSEHWHEEL
#  define WM_MOUSEHWHEEL 0x20e
#endif

IMPLEMENT_DYNCREATE(CMergeResultView, CGhostTextView)

// 機能: マージ結果ビューを初期化する
CMergeResultView::CMergeResultView()
: m_bSyncingCurrentDiff(false)
{
	SetParser(&m_xParser);
	memset(&m_cachedColors, 0, sizeof(m_cachedColors));
	Options::DiffColors::Load(GetOptionsMgr(), m_cachedColors);
}

// 機能: マージ結果ビューを破棄する
CMergeResultView::~CMergeResultView()
{
	// Make sure the document does not keep a dangling pointer to us
	CMergeDoc* pDoc = GetDocument();
	if (pDoc != nullptr && pDoc->GetMergeResultView() == this)
		pDoc->SetMergeResultView(nullptr);
}

BEGIN_MESSAGE_MAP(CMergeResultView, CGhostTextView)
	//{{AFX_MSG_MAP(CMergeResultView)
	ON_WM_LBUTTONUP()
	ON_WM_LBUTTONDBLCLK()
	ON_WM_RBUTTONUP()
	ON_WM_CONTEXTMENU()
	ON_WM_GETDLGCODE()
	ON_WM_MOUSEWHEEL()
	ON_WM_MOUSEHWHEEL()
	ON_WM_SETTINGCHANGE()
	// Difference/conflict navigation and Auto Merge are implemented by the
	// compare views; forward them so they also work while this view is active
	// [Edit] menu
	ON_COMMAND(ID_EDIT_WMGOTO, OnWMGoto)
	ON_COMMAND(ID_EDIT_UNDO, OnEditUndo)
	ON_UPDATE_COMMAND_UI(ID_EDIT_UNDO, OnUpdateEditUndo)
	ON_COMMAND(ID_EDIT_REDO, OnEditRedo)
	ON_UPDATE_COMMAND_UI(ID_EDIT_REDO, OnUpdateEditRedo)
	// [View] menu
	ON_COMMAND_RANGE(ID_COLORSCHEME_FIRST, ID_COLORSCHEME_LAST, OnForwardToMergeView)
	ON_UPDATE_COMMAND_UI_RANGE(ID_COLORSCHEME_FIRST, ID_COLORSCHEME_LAST, OnUpdateForwardToMergeView)
	ON_COMMAND_RANGE(ID_COLORSCHEME_FIRST, ID_COLORSCHEME_LAST, OnForwardToMergeView)
	ON_UPDATE_COMMAND_UI(ID_VIEW_CHANGESCHEME, OnUpdateForwardToMergeView)
	ON_COMMAND_RANGE(ID_VIEW_WORDWRAP, ID_VIEW_WORDWRAP, OnForwardToMergeView)
	ON_UPDATE_COMMAND_UI_RANGE(ID_VIEW_WORDWRAP, ID_VIEW_WORDWRAP, OnUpdateForwardToMergeView)
	ON_COMMAND_RANGE(ID_VIEW_LINENUMBERS, ID_VIEW_LINENUMBERS, OnForwardToMergeView)
	ON_UPDATE_COMMAND_UI_RANGE(ID_VIEW_LINENUMBERS, ID_VIEW_LINENUMBERS, OnUpdateForwardToMergeView)
	ON_COMMAND_RANGE(ID_VIEW_WHITESPACE, ID_VIEW_WHITESPACE, OnForwardToMergeView)
	ON_UPDATE_COMMAND_UI_RANGE(ID_VIEW_WHITESPACE, ID_VIEW_WHITESPACE, OnUpdateForwardToMergeView)
	ON_COMMAND_RANGE(ID_VIEW_EOL, ID_VIEW_EOL, OnForwardToMergeView)
	ON_UPDATE_COMMAND_UI_RANGE(ID_VIEW_EOL, ID_VIEW_EOL, OnUpdateForwardToMergeView)
	ON_COMMAND_RANGE(ID_VIEW_TOPMARGIN, ID_VIEW_TOPMARGIN, OnForwardToMergeView)
	ON_UPDATE_COMMAND_UI_RANGE(ID_VIEW_TOPMARGIN, ID_VIEW_TOPMARGIN, OnUpdateForwardToMergeView)
	ON_COMMAND_RANGE(ID_VIEW_ZOOMIN, ID_VIEW_ZOOMNORMAL, OnForwardToMergeView)
	// [Merge] menu
	ON_COMMAND(ID_CURDIFF, OnCurdiff)
	ON_UPDATE_COMMAND_UI(ID_CURDIFF, OnUpdateCurdiff)
	ON_COMMAND(ID_FIRSTDIFF, OnFirstdiff)
	ON_UPDATE_COMMAND_UI(ID_FIRSTDIFF, OnUpdateFirstdiff)
	ON_COMMAND(ID_LASTDIFF, OnLastdiff)
	ON_UPDATE_COMMAND_UI(ID_LASTDIFF, OnUpdateLastdiff)
	ON_COMMAND(ID_NEXTDIFF, OnNextdiff)
	ON_UPDATE_COMMAND_UI(ID_NEXTDIFF, OnUpdateNextdiff)
	ON_COMMAND(ID_PREVDIFF, OnPrevdiff)
	ON_UPDATE_COMMAND_UI(ID_PREVDIFF, OnUpdatePrevdiff)
	ON_COMMAND(ID_NEXTCONFLICT, OnNextConflict)
	ON_UPDATE_COMMAND_UI(ID_NEXTCONFLICT, OnUpdateNextConflict)
	ON_COMMAND(ID_PREVCONFLICT, OnPrevConflict)
	ON_UPDATE_COMMAND_UI(ID_PREVCONFLICT, OnUpdatePrevConflict)
	ON_COMMAND_RANGE(ID_AUTO_MERGE, ID_AUTO_MERGE, OnForwardToMergeView)
	ON_UPDATE_COMMAND_UI_RANGE(ID_AUTO_MERGE, ID_AUTO_MERGE, OnUpdateForwardToMergeView)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

// 機能: 所属するテキスト比較ドキュメントを返す
CMergeDoc* CMergeResultView::GetDocument() const
{
	return static_cast<CMergeDoc*>(m_pDocument);
}

// 機能: 構文種別を設定してステータスに表示する
bool CMergeResultView::DoSetTextType(LangServices::TextDefinition* def)
{
	const bool result = __super::DoSetTextType(def);
	SetDisableBSAtSOL(false);
	UpdateSyntaxStatus();
	return result;
}

// 機能: ステータスバーに構文種別を表示する
void CMergeResultView::UpdateSyntaxStatus()
{
	if (m_pDocument == nullptr || m_CurSourceDef == nullptr)
		return;
	if (auto* pContainer = dynamic_cast<CMergeResultContainer*>(GetParent()))
		pContainer->GetStatusBar()->SetSyntaxType(static_cast<int>(m_CurSourceDef->type),
			GetOptionsMgr()->GetBool(OPT_SYNTAX_HIGHLIGHT));
}

// 機能: 構文種別の一覧をポップアップ表示する
void CMergeResultView::ShowSyntaxTypeMenu(CPoint ptScreen, CFont* pFont)
{
	std::vector<int> types;
	std::vector<String> names;
	const int currentType = m_CurSourceDef ? static_cast<int>(m_CurSourceDef->type) : 0;
	int selectedIndex = 0;
	for (UINT nID = ID_COLORSCHEME_FIRST; nID <= ID_COLORSCHEME_LAST; ++nID)
	{
		const int type = static_cast<int>(nID - ID_COLORSCHEME_FIRST);
		if (type == currentType)
			selectedIndex = static_cast<int>(types.size());
		types.push_back(type);
		names.push_back(I18n::LoadString(nID));
	}
	const bool enabled = GetOptionsMgr()->GetBool(OPT_SYNTAX_HIGHLIGHT);
	const auto selection = PopupList::Show(this, pFont, names, selectedIndex, enabled, String(), false, ptScreen);
	if (selection.index >= 0)
	{
		CWaitCursor waitstatus;
		SetTextType(LangServices::LanguageId(types[selection.index]));
		Invalidate();
	}
}

/**
 * @brief The attached buffer is the document's merge result buffer.
 */
// 機能: マージ結果バッファを返す
CCrystalTextBuffer *CMergeResultView::LocateTextBuffer()
{
	return GetDocument()->GetMergeResultBuffer();
}

// 機能: 結果行に対応する差分の番号を返す
int CMergeResultView::LineToDiff(int nLine) const
{
	const MergeResultSegment* pSeg = GetDocument()->GetResultSegmentByLine(nLine);
	return (pSeg != nullptr) ? pSeg->diffIdx : -1;
}

// 機能: 結果行以降の次の差分の番号を返す
int CMergeResultView::NextSignificantDiffFromLine(int nLine) const
{
	const CMergeDoc* pDoc = GetDocument();
	int nDiff = -1;
	const int size = (int)pDoc->m_diffList.GetSize();

	for (int i = 0; i < size; i++)
	{
		const auto* seg = pDoc->GetResultSegmentByDiff(i);
		if (seg == nullptr || seg->state == ResultSegmentState::Common)
			continue;
		if (seg->diffIdx >= 0 && seg->nStartLine >= static_cast<int>(nLine))
		{
			nDiff = seg->diffIdx;
			break;
		}
	}
	return nDiff;
}

// 機能: 結果行より前の差分の番号を返す
int CMergeResultView::PrevSignificantDiffFromLine(int nLine) const
{
	const CMergeDoc* pDoc = GetDocument();
	int nDiff = -1;
	const int size = (int)pDoc->m_diffList.GetSize();

	for (int i = size - 1; i >= 0 ; i--)
	{
		const auto* seg = pDoc->GetResultSegmentByDiff(i);
		if (seg == nullptr || seg->state == ResultSegmentState::Common)
			continue;
		const int nSegEnd = seg->nStartLine + ((seg->nLines > 0) ? (seg->nLines - 1) : 0);
		if (seg && seg->diffIdx >= 0 && nSegEnd <= static_cast<int>(nLine))
		{
			nDiff = seg->diffIdx;
			break;
		}
	}
	return nDiff;
}

// 機能: 3 方向比較で指定種別の次の差分の番号を返す
int CMergeResultView::NextSignificant3wayDiffFromLine(int line, int nDiffType) const
{
	const CMergeDoc* pDoc = GetDocument();
	const MergeResultSegment* seg = pDoc->GetResultSegmentByLine(line);
	while (seg != nullptr && seg->diffIdx < 0)
	{
		line += seg->nLines;
		seg = pDoc->GetResultSegmentByLine(line);
	}
	if (!seg || seg->diffIdx == -1)
		return -1;
	return pDoc->m_diffList.NextSignificant3wayDiff(seg->diffIdx, nDiffType);
}

// 機能: 3 方向比較で指定種別の前の差分の番号を返す
int CMergeResultView::PrevSignificant3wayDiffFromLine(int line, int nDiffType) const
{
	const CMergeDoc* pDoc = GetDocument();
	const MergeResultSegment* seg = pDoc->GetResultSegmentByLine(line);
	while (seg != nullptr && seg->diffIdx < 0)
	{
		line = seg->nStartLine - 1;
		seg = pDoc->GetResultSegmentByLine(line);
	}
	if (!seg || seg->diffIdx == -1)
		return -1;
	return pDoc->m_diffList.PrevSignificant3wayDiff(seg->diffIdx, nDiffType);
}

// 機能: 編集可能かを確認する
bool CMergeResultView::QueryEditable()
{
	CCrystalTextBuffer* pBuf = m_pTextBuffer;
	return pBuf != nullptr && !pBuf->GetReadOnly();
}

// 機能: 初期表示時にフォントと設定を適用する
void CMergeResultView::OnInitialUpdate()
{
	// Do not attach to the buffer yet: the result buffer is only
	// initialized after the first rescan (BuildMergeResult()).
	CView::OnInitialUpdate();
	LOGFONT lf = theApp.m_lfDiff;
	lf.lfHeight = static_cast<LONG>(lf.lfHeight * GetOptionsMgr()->GetInt(OPT_VIEW_ZOOM) / 1000.0);
	SetFont(lf);
	// All documents & views share one set of syntax colors and markers
	SetColorContext(theApp.GetMainSyntaxColors());
	SetMarkersContext(theApp.GetMainMarkers());

	if (HWND hSelf = GetSafeHwnd())
		DarkMode::setDarkScrollBar(hSelf);
}

// 機能: システム設定の変更を反映する
void CMergeResultView::OnSettingChange(UINT uFlags, LPCTSTR lpszSection)
{
	if (WinMergeDarkMode::IsImmersiveColorSet(lpszSection))
		DarkMode::setDarkScrollBar(GetSafeHwnd());
	__super::OnSettingChange(uFlags, lpszSection);
}

// 機能: 設定を読み直してビューに反映する
void CMergeResultView::RefreshOptions()
{
	// Apply the same view options as the compare panes. Layout-affecting
	// calls need an attached buffer; before the first BuildMergeResult
	// this view has none.
	if (m_pTextBuffer != nullptr)
	{
		SetRenderingMode(static_cast<RENDERING_MODE>(GetOptionsMgr()->GetInt(OPT_RENDERING_MODE)));
		SetInsertTabs(GetOptionsMgr()->GetInt(OPT_TAB_TYPE) == 0);
		// The margin always stays on: it carries the per-line provenance
		// markers (which pane each result line was taken from)
		SetSelectionMargin(true);
		SetTopMargin(GetOptionsMgr()->GetBool(
		GetDocument()->m_ptBuf[0]->GetTableEditing() ? OPT_VIEW_TOPMARGIN_TABLE : OPT_VIEW_TOPMARGIN));
		SetViewLineNumbers(GetOptionsMgr()->GetBool(OPT_VIEW_LINENUMBERS));
		SetViewTabs(GetOptionsMgr()->GetBool(OPT_VIEW_WHITESPACE));
		SetViewEols(GetOptionsMgr()->GetBool(OPT_VIEW_EOL),
			GetOptionsMgr()->GetBool(OPT_ALLOW_MIXED_EOL));
		SetWordWrapping(GetOptionsMgr()->GetBool(OPT_WORDWRAP));
	}
	Options::DiffColors::Load(GetOptionsMgr(), m_cachedColors);
	if (m_hWnd != nullptr)
	{
		Invalidate();
		UpdateStatusbar();
	}
}

/**
 * @brief Close the compare window with Esc, like the compare panes do.
 */
// 機能: ESC で比較ウィンドウを閉じるなどのキー入力を前処理する
BOOL CMergeResultView::PreTranslateMessage(MSG* pMsg)
{
	if (pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_ESCAPE)
	{
		if (GetOptionsMgr()->GetInt(OPT_CLOSE_WITH_ESC) != 0)
			GetParentFrame()->PostMessage(WM_CLOSE, 0, 0);
		return false;
	}
	if (pMsg->message == WM_SYSKEYDOWN)
	{
		switch (pMsg->wParam)
		{
		case '1':
			PostMessage(WM_COMMAND, ID_MERGE_RESULT_CHOOSE_1ST);
			return TRUE;
		case '2':
			PostMessage(WM_COMMAND, ID_MERGE_RESULT_CHOOSE_2ND);
			return TRUE;
		case '3':
			PostMessage(WM_COMMAND, ID_MERGE_RESULT_CHOOSE_3RD);
			return TRUE;
		}
	}
	return CGhostTextView::PreTranslateMessage(pMsg);
}

/**
 * @brief Color result lines by the resolution state of their segment.
 */
// 機能: 結果行の色をセグメントの解決状態 (解決済み / 衝突 / 未解決) から決める
void CMergeResultView::GetLineColors(int nLineIndex, CEColor & crBkgnd,
		CEColor & crText, bool & bDrawWhitespace)
{
	// Default (syntax) colors first
	CGhostTextView::GetLineColors(nLineIndex, crBkgnd, crText, bDrawWhitespace);

	CMergeDoc* pDoc = GetDocument();
	if (pDoc == nullptr)
		return;
	const MergeResultSegment* pSegment = pDoc->GetResultSegmentByLine(nLineIndex);
	if (pSegment == nullptr ||
		(pSegment->state == ResultSegmentState::Common && !pSegment->bNoSrc))
		return;

	const bool bCurrent = pSegment->diffIdx >= 0 &&
		(pSegment->diffIdx == pDoc->GetCurrentDiff());
	bDrawWhitespace = true;
	switch (pSegment->state)
	{
	case ResultSegmentState::Common:
	case ResultSegmentState::Conflict:
	case ResultSegmentState::Unresolved:
	case ResultSegmentState::Auto:
	case ResultSegmentState::Chosen:
	case ResultSegmentState::Edited:
		if (bCurrent)
		{
			if (pSegment->bNoSrc)
				crBkgnd = m_cachedColors.clrSelDiffDeleted;
			else
				crBkgnd = m_cachedColors.clrSelDiff;
			crText = m_cachedColors.clrSelDiffText;
		}
		else
		{
			if (pSegment->bNoSrc)
				crBkgnd = m_cachedColors.clrDiffDeleted;
			else
				crBkgnd = m_cachedColors.clrDiff;
			crText = m_cachedColors.clrDiffText;
		}
		if (pSegment->state == ResultSegmentState::Conflict ||
			pSegment->state == ResultSegmentState::Unresolved)
			crText = GetColor(COLORINDEX_NORMALTEXT);
		break;
	default:
		break;
	}
}

/**
 * @brief Draw the provenance marker into the margin, kdiff3 style:
 * '1'/'2'/'3' = line taken from that pane (the toolbar button numbers),
 * '?' = unresolved placeholder, 'm' = segment modified by hand.
 */
// 機能: 余白に結果行の由来マーカー (1 / 2 / 3) を描画する
void CMergeResultView::DrawMargin(const CRect & rect, int nLineIndex, int nLineNumber)
{
	CGhostTextView::DrawMargin(rect, nLineIndex, nLineNumber);
	if (nLineIndex < 0 || m_pTextBuffer == nullptr)
		return;
	CMergeDoc* pDoc = GetDocument();
	if (pDoc == nullptr)
		return;
	const tchar_t marker = pDoc->GetResultLineMarker(nLineIndex);
	if (marker == 0)
		return;
	m_pCrystalRenderer->SetTextColor(RGB(0x55, 0x55, 0x55));
	int nWidth = GetCharWidth();
	m_pCrystalRenderer->SwitchFont(false, false);
	m_pCrystalRenderer->DrawText(rect.left + 2, rect.top, rect, &marker, 1, &nWidth);
}

/**
 * @brief Ask for all keyboard input.
 *
 * This view lives inside a docking control bar, whose input
 * pre-translation runs the dialog-navigation logic (IsDialogMessage).
 * Without DLGC_WANTALLKEYS that logic swallows printable keys as
 * potential dialog mnemonics and the result cannot be edited by typing.
 * The compare panes are not hosted in a control bar, which is why they
 * are not affected.
 */
// 機能: 全キー入力を受け取るよう要求する
UINT CMergeResultView::OnGetDlgCode()
{
	return DLGC_WANTALLKEYS | DLGC_WANTARROWS | DLGC_WANTCHARS;
}

/**
 * @brief Make this view the frame's active, focused view.
 *
 * A view hosted inside a docking bar does not always become the active
 * view through the default CView mouse activation path, in which case
 * keyboard input keeps going to a (read-only) compare pane and the
 * result cannot be edited by typing. Force activation explicitly.
 */
// 機能: このビューをフレームのアクティブビューにしてフォーカスを与える
void CMergeResultView::TakeFocus()
{
	CFrameWnd* pFrame = GetParentFrame();
	if (pFrame != nullptr && pFrame->GetActiveView() != this)
		pFrame->SetActiveView(this);
	if (::GetFocus() != m_hWnd)
		SetFocus();
}

// 機能: カーソルが選択中の差分外なら選択を解除する
void CMergeResultView::DeselectDiffIfCursorNotInCurrentDiff()
{
	CMergeDoc *pDoc = GetDocument();
	// If we have a selected diff, deselect it
	int nCurrentDiff = pDoc->GetCurrentDiff();
	if (nCurrentDiff != -1)
	{
		CEPoint pos = GetCursorPos();
		const MergeResultSegment* pSegment = pDoc->GetResultSegmentByLine(pos.y);
		if (pSegment == nullptr || pSegment->diffIdx != nCurrentDiff)
		{
			pDoc->SetCurrentDiff(-1);
			Invalidate();
			pDoc->UpdateAllViews(this);
		}
	}
}

/**
 * @brief Called when mouse left button is released.
 *
 * If button is released outside diffs, current diff
 * is deselected.
 */
// 機能: 差分外でボタンを離したら差分の選択を解除する
void CMergeResultView::OnLButtonUp(UINT nFlags, CPoint point)
{
	__super::OnLButtonUp(nFlags, point);
	DeselectDiffIfCursorNotInCurrentDiff();
}

/**
 * @brief Clicking a resolved/conflict segment selects the matching diff
 * in the compare panes.
 */
// 機能: ダブルクリックしたセグメントに対応する差分を比較ペインで選択する
void CMergeResultView::OnLButtonDblClk(UINT nFlags, CPoint point)
{
	__super::OnLButtonDblClk(nFlags, point);

	CMergeDoc* pDoc = GetDocument();
	if (pDoc == nullptr || m_pTextBuffer == nullptr)
		return;
	const CEPoint pos = GetCursorPos();
	const MergeResultSegment* pSegment = pDoc->GetResultSegmentByLine(pos.y);
	if (pSegment == nullptr || pSegment->diffIdx < 0)
		return;
	if (pSegment->diffIdx == pDoc->GetCurrentDiff())
		return;
	m_bSyncingCurrentDiff = true;
	SelectDiff(pSegment->diffIdx, true, false);
	m_bSyncingCurrentDiff = false;
	Invalidate();
}

/**
 * @brief Called when mouse right button is pressed.
 *
 * If right button is pressed outside diffs, and it is not
 * right button + wheel scrolling combination, current diff
 * is deselected.
 */
// 機能: 右クリック位置が差分外なら選択を解除する
void CMergeResultView::OnRButtonUp(UINT nFlags, CPoint point)
{
	if (!CMouseHook::IsRightWheelScrolling())
	{
		DeselectDiffIfCursorNotInCurrentDiff();
	}
	CCrystalTextView::OnRButtonUp(nFlags, point);
}

/**
 * @brief Run a navigation command on a compare view.
 * The current-diff machinery lives in CMergeEditView; when this view is
 * the active one those commands would otherwise have no handler.
 */
// 機能: 差分移動コマンドを比較ペインのビューへ転送する
void CMergeResultView::OnForwardToMergeView(UINT nID)
{
	CMergeEditView* pView = GetDocument()->GetActiveMergeView();
	if (pView != nullptr && pView->GetSafeHwnd() != nullptr)
		pView->SendMessage(WM_COMMAND, nID);
}

// 機能: 転送する差分移動コマンドの状態を更新する
void CMergeResultView::OnUpdateForwardToMergeView(CCmdUI* pCmdUI)
{
	CMergeEditView* pView = GetDocument()->GetActiveMergeView();
	if (pView == nullptr || pView->GetSafeHwnd() == nullptr ||
		!pView->OnCmdMsg(pCmdUI->m_nID, CN_UPDATE_COMMAND_UI, pCmdUI, nullptr))
		pCmdUI->Enable(FALSE);
}

/**
 * @brief Show the result pane context menu (merge, edit and save commands).
 */
// 機能: 結果ペインの右クリックメニューを表示する
void CMergeResultView::OnContextMenu(CWnd* pWnd, CPoint point)
{
	if (CMouseHook::IsRightWheelScrolling())
		return;

	if (point.x == -1 && point.y == -1)
	{
		// Keyboard invocation: pop up at the caret
		CEPoint ptCursor = GetCursorPos();
		CPoint ptClient = TextToClient(ptCursor);
		ClientToScreen(&ptClient);
		point = ptClient;
	}

	BCMenu menu;
	VERIFY(menu.LoadMenu(GetDocument()->GetFileCount() < 3 ? IDR_POPUP_MERGERESULTVIEW_2WAY : IDR_POPUP_MERGERESULTVIEW_3WAY));
	I18n::TranslateMenu(menu.m_hMenu);
	BCMenu* pSub = static_cast<BCMenu*>(menu.GetSubMenu(0));
	if (pSub != nullptr)
		pSub->TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON,
			point.x, point.y, AfxGetMainWnd());
}

/**
 * @brief Scroll so the segment belonging to nDiff is visible.
 */
// 機能: 差分に対応するセグメントが見えるようにスクロールする
void CMergeResultView::ScrollToDiff(int nDiff)
{
	if (m_bSyncingCurrentDiff || m_pTextBuffer == nullptr)
	{
		Invalidate();
		return;
	}
	CMergeDoc* pDoc = GetDocument();
	if (pDoc == nullptr)
		return;
	const MergeResultSegment* pSegment = pDoc->GetResultSegmentByDiff(nDiff);
	if (pSegment == nullptr)
		return;
	const int nLine = (std::min)(pSegment->nStartLine, m_pTextBuffer->GetLineCount() - 1);
	if (nLine < 0)
		return;
	const CEPoint pt(0, nLine);
	SetCursorPos(pt);
	SetAnchor(pt);
	SetSelection(pt, pt);
	CEPoint ptBefore = pt, ptAfter = pt;
	if (GetScreenLines() > CONTEXT_LINES_ABOVE)
	{
		ptBefore.y -= CONTEXT_LINES_ABOVE;
		if (ptBefore.y < 0)
			ptBefore.y = 0;
	}
	ptAfter.y += CONTEXT_LINES_BELOW;
	if (ptAfter.y >= m_pTextBuffer->GetLineCount())
		ptAfter.y = m_pTextBuffer->GetLineCount() - 1;
	EnsureVisible(ptBefore, ptAfter);
	Invalidate();
}

// 機能: 選択範囲にかかる差分の最初と最後の番号を返す
void CMergeResultView::GetSelectedDiffs(int& firstDiff, int& lastDiff)
{
	firstDiff = -1;
	lastDiff = -1;

	CMergeDoc* pDoc = GetDocument();
	const int nDiffCount = pDoc->m_diffList.GetSize();
	if (nDiffCount == 0)
		return;

	int firstLine, lastLine;
	auto [ptStart, ptEnd] = GetSelection();
	firstLine = ptStart.y;
	lastLine = ptEnd.y;

	for (int i = 0; i < nDiffCount; ++i)
	{
		const MergeResultSegment* seg = pDoc->GetResultSegmentByDiff(i);
		if (!seg)
			continue;
		const int nSegEnd = seg->nStartLine + ((seg->nLines > 0) ? (seg->nLines - 1) : 0);
		if (nSegEnd < firstLine)
			continue; // segment fully before selection
		if (seg->nStartLine > lastLine)
			break; // segment fully after selection
		if (seg->diffIdx >= 0)
		{
			if (firstDiff == -1 || seg->diffIdx < firstDiff)
				firstDiff = seg->diffIdx;
			if (lastDiff == -1 || seg->diffIdx > lastDiff)
				lastDiff = seg->diffIdx;
		}
	}
}

/**
 * @brief Is the hosting bar visible?
 */
// 機能: 結果ペインのバーが表示されているかを判定する
bool CMergeResultView::IsResultPaneVisible() const
{
	const CWnd* pParent = GetParent();
	return pParent != nullptr && !!pParent->IsWindowVisible();
}

// 機能: 結果ペインのステータスバーを更新する
void CMergeResultView::UpdateStatusbar()
{
	OnUpdateCaret();
}

// 機能: カーソル移動時にステータスバーを更新する
void CMergeResultView::OnUpdateCaret()
{
	if (m_bCursorHidden || !IsTextBufferInitialized())
		return;

	CMergeResultContainer* pContainer = dynamic_cast<CMergeResultContainer*>(GetParent());
	if (pContainer == nullptr)
		return;

	CMergeResultStatusBar* pStatusBar = pContainer->GetStatusBar();
	if (pStatusBar == nullptr)
		return;

	CEPoint cursorPos = GetCursorPos();
	int nScreenLine = cursorPos.y;
	CString sLine;
	sLine.Format(_T("%d"), nScreenLine + 1);
	int curChar = cursorPos.x + 1;
	int chars = GetLineLength(nScreenLine);
	int column = CalculateActualOffset(nScreenLine, cursorPos.x, true) + 1;
	int columns = CalculateActualOffset(nScreenLine, chars, true) + 1;
	chars++;

	auto [selectedLines, selectedChars] = GetSelectedLineAndCharacterCount();

	pStatusBar->SetLineInfo(sLine, column, columns, curChar, chars, selectedLines, selectedChars);

	// Update encoding and EOL info if available
	CMergeDoc* pDoc = GetDocument();
	if (pDoc != nullptr)
	{
		CMergeResultTextBuffer* pBuf = pDoc->GetMergeResultBuffer();
		if (pBuf != nullptr && pBuf->IsInitialized())
		{
			pStatusBar->SetSyntaxType(static_cast<int>(m_CurSourceDef->type),
				GetOptionsMgr()->GetBool(OPT_SYNTAX_HIGHLIGHT));
			pStatusBar->SetEncodingAndEol(pBuf->getCodepage(), pBuf->getHasBom(), pBuf->GetDefaultEol());
			pStatusBar->SetReadOnly(pBuf->GetReadOnly());
		}
	}
}

// 機能: 「移動」ダイアログを表示する
void CMergeResultView::OnWMGoto()
{
	CGotoDlg dlg(this);
	dlg.DoModal();
}

// 機能: 結果ペインの編集を元に戻す
void CMergeResultView::OnEditUndo()
{
	__super::OnEditUndo();
	--GetDocument()->curUndo;
}

// 機能: 「元に戻す」メニューの状態を更新する
void CMergeResultView::OnUpdateEditUndo(CCmdUI* pCmdUI)
{
	bool bCanUndo = m_pTextBuffer != nullptr && m_pTextBuffer->CanUndo();
	pCmdUI->Enable(bCanUndo);
}

// 機能: 結果ペインの編集をやり直す
void CMergeResultView::OnEditRedo()
{
	__super::OnEditRedo();
	++GetDocument()->curUndo;
}

// 機能: 「やり直し」メニューの状態を更新する
void CMergeResultView::OnUpdateEditRedo(CCmdUI* pCmdUI)
{
	bool bCanRedo = m_pTextBuffer != nullptr && m_pTextBuffer->CanRedo();
	pCmdUI->Enable(bCanRedo);
}

/**
 * @brief Called when mouse's wheel is scrolled.
 */
// 機能: マウスホイールを処理する
BOOL CMergeResultView::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
	if (nFlags == MK_CONTROL)
	{
		CMergeEditView* pView = GetDocument()->GetActiveMergeView();
		if (pView != nullptr && pView->GetSafeHwnd() != nullptr)
			return (BOOL)pView->SendMessage(WM_MOUSEWHEEL, MAKELONG(nFlags, zDelta), MAKELONG(pt.x, pt.y));
	}
	if (nFlags == MK_SHIFT)
	{
		HandleHorizontalScrollWheel(-zDelta);
		// no default CCrystalTextView
		return CView::OnMouseWheel(nFlags, zDelta, pt);
	}
	return CGhostTextView::OnMouseWheel(nFlags, zDelta, pt);
}

/**
 * @brief Called when mouse's horizontal wheel is scrolled.
 */
// 機能: 横ホイールを処理する
void CMergeResultView::OnMouseHWheel(UINT nFlags, short zDelta, CPoint pt)
{
	HandleHorizontalScrollWheel(zDelta);

	// no default CCrystalTextView
	CView::OnMouseHWheel(nFlags, zDelta, pt);
}

/**
 * @brief Selects diff by number and syncs other file
 * @param [in] nDiff Diff to select, must be >= 0
 * @param [in] bScroll Scroll diff to view
 * @param [in] bSelectText Select diff text
 * @sa CMergeEditView::ShowDiff()
 * @sa CMergeDoc::SetCurrentDiff()
 * @todo Parameter bSelectText is never used?
 */
// 機能: 番号で差分を選択し、比較ペインも同期する
void CMergeResultView::SelectDiff(int nDiff, bool bScroll /*= true*/, bool bSelectText /*= true*/)
{
	CMergeDoc *pDoc = GetDocument();
	CMergeEditView* pView = pDoc->GetActiveMergeView();
	if (pView == nullptr)
		return;
	pView->SelectDiff(nDiff, true, false);
}

/**
* @brief Determine if difference is visible on screen.
* @param [in] nDiff Number of diff to check.
* @return true if difference is visible.
*/
// 機能: 差分が画面内に見えているかを判定する
bool CMergeResultView::IsDiffVisible(int nDiff)
{
	return true;
}

/**
 * @brief Check if difference is hidden by line filter.
 * @param [in] nDiff Number of diff to check.
 * @return true if all lines in the diff block are hidden by filter.
 */
// 機能: 差分が行フィルタで隠されているかを判定する
bool CMergeResultView::IsDiffFiltered(int nDiff)
{
	return false;
}

// 機能: 現在の差分へ移動する
void CMergeResultView::OnCurdiff()
{
	CMergeDiffNavigation::OnCurdiff(this);
}

// 機能: 「現在の差分」メニューの状態を更新する
void CMergeResultView::OnUpdateCurdiff(CCmdUI* pCmdUI)
{
	CMergeDiffNavigation::OnUpdateCurdiff(this, pCmdUI);
}

// 機能: 最初の差分へ移動する
void CMergeResultView::OnFirstdiff()
{
	CMergeDiffNavigation::OnFirstdiff(this);
}

// 機能: 「最初の差分」メニューの状態を更新する
void CMergeResultView::OnUpdateFirstdiff(CCmdUI* pCmdUI)
{
	CMergeDiffNavigation::OnUpdateFirstdiff(this, pCmdUI);
}

// 機能: 最後の差分へ移動する
void CMergeResultView::OnLastdiff()
{
	CMergeDiffNavigation::OnLastdiff(this);
}

// 機能: 「最後の差分」メニューの状態を更新する
void CMergeResultView::OnUpdateLastdiff(CCmdUI* pCmdUI)
{
	CMergeDiffNavigation::OnUpdateLastdiff(this, pCmdUI);
}

// 機能: 次の差分へ移動する
void CMergeResultView::OnNextdiff()
{
	CMergeDiffNavigation::OnNextdiff(this);
}

// 機能: 「次の差分」メニューの状態を更新する
void CMergeResultView::OnUpdateNextdiff(CCmdUI* pCmdUI)
{
	CMergeDiffNavigation::OnUpdateNextdiff(this, pCmdUI);
}

// 機能: 前の差分へ移動する
void CMergeResultView::OnPrevdiff()
{
	CMergeDiffNavigation::OnPrevdiff(this);
}

// 機能: 「前の差分」メニューの状態を更新する
void CMergeResultView::OnUpdatePrevdiff(CCmdUI* pCmdUI)
{
	CMergeDiffNavigation::OnUpdatePrevdiff(this, pCmdUI);
}

// 機能: 次の衝突へ移動する
void CMergeResultView::OnNextConflict()
{
	CMergeConflictNavigation::OnConflict(this, true);
}

// 機能: 「次の衝突」メニューの状態を更新する
void CMergeResultView::OnUpdateNextConflict(CCmdUI* pCmdUI)
{
	CMergeConflictNavigation::OnUpdateConflict(this, pCmdUI, true);
}

// 機能: 前の衝突へ移動する
void CMergeResultView::OnPrevConflict()
{
	CMergeConflictNavigation::OnConflict(this, false);
}

// 機能: 「前の衝突」メニューの状態を更新する
void CMergeResultView::OnUpdatePrevConflict(CCmdUI* pCmdUI)
{
	CMergeConflictNavigation::OnUpdateConflict(this, pCmdUI, false);
}

// 機能: 3 方向比較で指定種別の次の差分へ移動する
void CMergeResultView::OnNext3wayDiff(int nDiffType)
{
	CMergeDiffNavigation::OnNext3wayDiff(this, nDiffType);
}

// 機能: 3 方向比較で指定種別の前の差分へ移動する
void CMergeResultView::OnPrev3wayDiff(int nDiffType)
{
	CMergeDiffNavigation::OnPrev3wayDiff(this, nDiffType);
}

/**
 * @brief Update "Next 3-way diff" UI items
 */
// 機能: 3 方向比較の「次の差分」メニューの状態を更新する
void CMergeResultView::OnUpdateNext3wayDiff(CCmdUI* pCmdUI, int nDiffType)
{
	CMergeDoc *pd = GetDocument();

	if (pd->m_nBuffers < 3)
	{
		pCmdUI->Enable(false);
		return;
	}

	const int nDiff = pd->m_diffList.LastSignificant3wayDiff(nDiffType);
	const MergeResultSegment* pSegment = pd->GetResultSegmentByDiff(nDiff);

	if (pSegment == nullptr)
	{
		// There aren't any significant differences
		pCmdUI->Enable(false);
	}
	else
	{
		// Enable if the beginning of the last significant difference is after caret
		CEPoint pos = GetCursorPos();
		pCmdUI->Enable((pd->GetCurrentDiff() < 0 && pos.y <= (long)pSegment->nStartLine)
			|| (pos.y < (long)pSegment->nStartLine));
	}
}

/**
 * @brief Update "Previous diff X and Y" UI items
 */
// 機能: 3 方向比較の「前の差分」メニューの状態を更新する
void CMergeResultView::OnUpdatePrev3wayDiff(CCmdUI* pCmdUI, int nDiffType)
{
	CMergeDoc *pd = GetDocument();

	if (pd->m_nBuffers < 3)
	{
		pCmdUI->Enable(false);
		return;
	}

	const int nDiff = pd->m_diffList.FirstSignificant3wayDiff(nDiffType);
	const MergeResultSegment* pSegment = pd->GetResultSegmentByDiff(nDiff);

	if (pSegment == nullptr)
	{
		// There aren't any significant differences
		pCmdUI->Enable(false);
	}
	else
	{
		// Enable if the end of the first significant difference is before caret
		const CEPoint pos = GetCursorPos();
		const int nSegEnd = pSegment->nStartLine + ((pSegment->nLines > 0) ? (pSegment->nLines - 1) : 0);
		pCmdUI->Enable((pd->GetCurrentDiff() < 0 && pos.y >= (long)nSegEnd)
			|| (pos.y > (long)nSegEnd));
	}
}

