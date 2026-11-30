/**
 * @file  MergeResultBar.cpp
 *
 * @brief Implementation file for CMergeResultBar
 *
 */

#include "stdafx.h"
#include "MergeResultBar.h"
#include "MergeResultContainer.h"
#include "MergeResultView.h"
#include "MergeDoc.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

IMPLEMENT_DYNAMIC(CMergeResultBar, TViewBarBase);

// 機能: マージ結果ペインのドッキングバーを初期化する
CMergeResultBar::CMergeResultBar()
: m_hwndFrame(nullptr)
, m_pCreateContext(nullptr)
, m_pDoc(nullptr)
, m_pContainer(nullptr)
{
}

// 機能: ドッキングバーを破棄する
CMergeResultBar::~CMergeResultBar()
{
}

BEGIN_MESSAGE_MAP(CMergeResultBar, TViewBarBase)
	//{{AFX_MSG_MAP(CMergeResultBar)
	ON_WM_CREATE()
	ON_WM_LBUTTONDOWN()
	ON_WM_WINDOWPOSCHANGED()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/**
* @brief Just create ourself
*
* @note The controls are created in the parent frame CMergeEditFrame
*
*/
// 機能: ドッキングバーを作る
BOOL CMergeResultBar::Create(
	CWnd* pParentWnd,
	LPCTSTR lpszWindowName /*= nullptr*/,
	DWORD dwStyle /*= WS_CHILD | WS_VISIBLE | CBRS_TOP*/,
	UINT nID /*= AFX_IDW_PANE_FIRST*/,
	CCreateContext* pContext /*= nullptr*/,
	CMergeDoc* pDoc /*= nullptr*/)
{
	// Store context and document before calling TViewBarBase::Create
	// This ensures they're available in OnCreate()
	m_pCreateContext = pContext;
	m_pDoc = pDoc;

	return TViewBarBase::Create(
		lpszWindowName,
		pParentWnd,
		nID,
		dwStyle);
}

// 機能: 入れ物と結果ビューを作る
int CMergeResultBar::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (TViewBarBase::OnCreate(lpCreateStruct) == -1)
		return -1;

	SetSCBStyle(SCBS_EDGETOP | SCBS_EDGEBOTTOM | SCBS_SIZECHILD);

	// Create the container that holds both the result view and status bar
	m_pContainer.reset(new CMergeResultContainer());
	if (!m_pContainer->Create(this, m_pDoc))
	{
		TRACE0("Failed to create merge result container\n");
		m_pContainer.reset();
		return -1;
	}

	// Create the result view inside the container
	if (m_pCreateContext != nullptr && m_pDoc != nullptr)
	{
		CMergeResultView* pView = new CMergeResultView();
		DWORD dwStyle = AFX_WS_DEFAULT_VIEW & ~WS_BORDER;
		if (!pView->Create(nullptr, nullptr, dwStyle, CRect(0,0,1,1), m_pContainer.get(), 154, m_pCreateContext))
		{
			TRACE0("Failed to create CMergeResultView\n");
			delete pView;
			return -1;
		}
		m_pContainer->SetResultView(pView);
		m_pDoc->SetMergeResultView(pView);
	}

	return 0;
}

/**
* @note The window must always be docked after movement
* there are too much troubles if we get reparented to some minidockbar
*
*/
// 機能: バーが浮動しないようにドラッグを制限する
void CMergeResultBar::OnLButtonDown(UINT nFlags, CPoint point)
{
	TViewBarBase::OnLButtonDown(nFlags, point);
	if (m_pDockBar != nullptr)
	{
		if (!IsHorzDocked())
			m_pDockContext->ToggleDocking();
	}
}

/**
 * @brief Informs parent frame (CMergeEditFrame) when bar is closed.
 *
 * After bar is closed parent frame saves bar states.
 */
// 機能: バーが閉じられたことをフレームに通知する
void CMergeResultBar::OnWindowPosChanged(WINDOWPOS* lpwndpos)
{
	TViewBarBase::OnWindowPosChanged(lpwndpos);

	if (m_hwndFrame != nullptr)
	{
		// If WINDOWPOS.flags has SWP_HIDEWINDOW flag set
		if ((lpwndpos->flags & SWP_HIDEWINDOW) != 0)
			::PostMessage(m_hwndFrame, MSG_STORE_PANESIZES, 0, 0);
	}
}

/**
 * @brief Stores HWND of frame window (CMergeEditFrame).
 */
// 機能: 親フレームのウィンドウハンドルを保持する
void CMergeResultBar::SetFrameHwnd(HWND hwndFrame)
{
	m_hwndFrame = hwndFrame;
}

/**
 * @brief Stores create context for MFC view creation.
 */
// 機能: ビュー作成用のコンテキストを保持する
void CMergeResultBar::SetCreateContext(CCreateContext* pContext)
{
	m_pCreateContext = pContext;
}

/**
 * @brief Stores reference to merge document.
 */
// 機能: テキスト比較ドキュメントを保持する
void CMergeResultBar::SetMergeDoc(CMergeDoc* pDoc)
{
	m_pDoc = pDoc;
}

/**
 * @brief Update any resources necessary after a GUI language change
 */
// 機能: 表示言語の変更後にリソースを更新する
void CMergeResultBar::UpdateResources()
{
	String sCaption = _("Merge Result Pane");
	SetWindowText(sCaption.c_str());
	if (m_pContainer != nullptr)
	{
		m_pContainer->UpdateResources();
	}
}

/**
 * @brief Update conflict statistics information in status bar
 */
// 機能: 衝突の統計をステータスに表示する
void CMergeResultBar::UpdateConflictInfo(const String& sOutputPath, bool bModified, int nConflicts, int nUnresolved, int nWhiteSpaceOnly)
{
	if (m_pContainer != nullptr)
		m_pContainer->UpdateConflictInfo(sOutputPath, bModified, nConflicts, nUnresolved, nWhiteSpaceOnly);
}


