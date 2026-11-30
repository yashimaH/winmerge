/**
 * @file  MergeResultContainer.cpp
 *
 * @brief Implementation of CMergeResultContainer class
 */

#include "stdafx.h"
#include "MergeResultContainer.h"
#include "MergeDoc.h"
#include "MergeResultView.h"
#include "MergeResultStatusBar.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

IMPLEMENT_DYNAMIC(CMergeResultContainer, CWnd)

BEGIN_MESSAGE_MAP(CMergeResultContainer, CWnd)
	ON_WM_CREATE()
	ON_WM_SIZE()
END_MESSAGE_MAP()

// 機能: マージ結果ペインの入れ物を初期化する
CMergeResultContainer::CMergeResultContainer()
	: m_pDoc(nullptr)
	, m_pResultView(nullptr)
{
}

// 機能: マージ結果ペインの入れ物を破棄する
CMergeResultContainer::~CMergeResultContainer()
{
	// Destroy the window if it still exists
	if (IsWindow(m_hWnd))
	{
		DestroyWindow();
	}
}

// 機能: 入れ物ウィンドウを作る
BOOL CMergeResultContainer::Create(CWnd* pParentWnd, CMergeDoc* pDoc)
{
	m_pDoc = pDoc;

	// Register and create the window class
	CString wndclass = ::AfxRegisterWndClass(CS_DBLCLKS,
		::LoadCursor(nullptr, IDC_ARROW),
		::GetSysColorBrush(COLOR_BTNFACE), 0);

	DWORD dwStyle = WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN;
	if (!CWnd::Create(wndclass, _T("MergeResultContainer"), dwStyle,
		CRect(0, 0, 0, 0), pParentWnd, 0))
		return FALSE;

	return TRUE;
}

// 機能: 結果ビューとステータスバーを作る
int CMergeResultContainer::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CWnd::OnCreate(lpCreateStruct) == -1)
		return -1;

	// Create the status bar first
	if (!m_statusBar.Create(this))
	{
		TRACE0("Failed to create merge result status bar\n");
		return -1;
	}

	// The result view will be created by the frame (MergeEditFrm)
	// via standard MFC document/view mechanism
	// We just prepare the space for it here

	return 0;
}

// 機能: 結果ビューとステータスバーを配置する
void CMergeResultContainer::OnSize(UINT nType, int cx, int cy)
{
	CWnd::OnSize(nType, cx, cy);

	if (!IsWindow(m_statusBar.m_hWnd))
		return;

	// Calculate layout: status bar at bottom
	int nStatusBarHeight = MulDiv(STATUS_BAR_HEIGHT, GetSystemMetrics(SM_CXSMICON), 16);
	if (cy < nStatusBarHeight)
		nStatusBarHeight = cy / 2;

	// Position the result view - look for first child and position it
	if (m_pResultView != nullptr)
		m_pResultView->MoveWindow(0, 0, cx, cy - nStatusBarHeight);

	// Position the status bar at the bottom
	m_statusBar.MoveWindow(0, cy - nStatusBarHeight, cx, nStatusBarHeight);
}

// 機能: 未解決の衝突数の表示を更新する
void CMergeResultContainer::UpdateConflictInfo(const String& sOutputPath, bool bModified, int nConflicts, int nUnresolved, int nWhiteSpaceOnly)
{
	if (IsWindow(m_statusBar.m_hWnd))
	{
		m_statusBar.SetPath(sOutputPath, bModified);
		m_statusBar.SetConflictInfo(nConflicts, nUnresolved, nWhiteSpaceOnly);
	}
}

// 機能: 表示言語の変更後にリソースを更新する
void CMergeResultContainer::UpdateResources()
{
	if (IsWindow(m_statusBar.m_hWnd))
	{
		m_statusBar.UpdateResources();
	}
}
