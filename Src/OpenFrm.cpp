// OpenFrm.cpp : implementation of the COpenFrame class
//
#include "stdafx.h"
#include "OpenFrm.h"
#include "OpenView.h"
#include "OptionsDef.h"
#include "OptionsMgr.h"
#include "MergeFrameCommon.h"
#include "DarkModeLib.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif


// COpenFrame

IMPLEMENT_DYNCREATE(COpenFrame, CMergeFrameCommon)

BEGIN_MESSAGE_MAP(COpenFrame, CMergeFrameCommon)
	//{{AFX_MSG_MAP(COpenFrame)
	ON_WM_ERASEBKGND()
	ON_WM_NCHITTEST()
	ON_WM_WINDOWPOSCHANGING()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()


// COpenFrame construction/destruction

// 機能: 「開く」画面のフレームを初期化する
COpenFrame::COpenFrame()
{
	// TODO: add member initialization code here
}

// 機能: フレームを破棄する
COpenFrame::~COpenFrame()
{
}


// 機能: ウィンドウのスタイルを設定する
BOOL COpenFrame::PreCreateWindow(CREATESTRUCT& cs)
{
	// TODO: Modify the Window class or styles here by modifying the CREATESTRUCT cs
	if( !__super::PreCreateWindow(cs) )
		return FALSE;
	cs.style |= WS_CLIPCHILDREN;
	return TRUE;
}

// 機能: 背景を描画する
BOOL COpenFrame::OnEraseBkgnd(CDC* pDC)
{
	CRect rect;
	GetClientRect(&rect);
	pDC->FillSolidRect(&rect, DarkMode::isEnabled() ? DarkMode::getBackgroundColor() : ::GetSysColor(COLOR_APPWORKSPACE));
	return TRUE;
}

// 機能: サイズ変更の領域を制限する
LRESULT COpenFrame::OnNcHitTest(CPoint point)
{
	switch (LRESULT const ht = CMDIChildWnd::OnNcHitTest(point))
	{
	case HTTOP:
	case HTBOTTOM:
	case HTLEFT:
	case HTTOPLEFT:
	case HTBOTTOMLEFT:
		return HTCAPTION;
	case HTTOPRIGHT:
	case HTBOTTOMRIGHT:
		return HTRIGHT;
	default:
		return ht;
	}
}

// 機能: フレームの大きさをビューに合わせる
void COpenFrame::ResizeToView()
{
	if (!IsZoomed())
	{
		if (COpenView* const pView = static_cast<COpenView*>(GetActiveView()))
		{
			CRect rc;
			GetClientRect(&rc);
			rc.bottom = rc.top + pView->GetFormHeight();
			CalcWindowRect(&rc, CWnd::adjustOutside);

			SetWindowPos(nullptr, 0, 0, rc.Width(), rc.Height(), SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
		}
	}
	RecalcLayout();
}

// 機能: 大きさの変更を制限する
void COpenFrame::OnWindowPosChanging(WINDOWPOS* lpwndpos)
{
	// Retain frame sizes during tile operations (tolerate overlapping)
	if ((lpwndpos->flags & (SWP_NOSIZE | SWP_NOOWNERZORDER)) == 0 && !IsZoomed())
	{
		if (COpenView* const pView = static_cast<COpenView*>(GetActiveView()))
		{
			CRect rc;
			pView->GetWindowRect(&rc);
			rc.bottom = rc.top + pView->GetFormHeight();
			CalcWindowRect(&rc, CWnd::adjustOutside);
			lpwndpos->cx = rc.Width();
			lpwndpos->cy = rc.Height();
		}
	}
}

// 機能: フレームをアクティブにする
void COpenFrame::ActivateFrame(int nCmdShow) 
{
	__super::ActivateFrame(nCmdShow);
	if (COpenView *const pView = static_cast<COpenView*>(GetActiveView()))
	{
		if (!IsZoomed())
		{
			WINDOWPLACEMENT wp = { sizeof wp };
			GetWindowPlacement(&wp);
			CRect rc;
			pView->GetWindowRect(&rc);
			rc.bottom = rc.top + pView->GetFormHeight();
			CalcWindowRect(&rc, CWnd::adjustOutside);
			wp.rcNormalPosition.right = wp.rcNormalPosition.left + rc.Width();
			wp.rcNormalPosition.bottom = wp.rcNormalPosition.top + rc.Height();
			SetWindowPlacement(&wp);
			pView->ShowWindow(SW_SHOW);
		}
	}
}

/**
 * @brief Update any resources necessary after a GUI language change
 */
// 機能: 表示言語の変更後にリソースを更新する
void COpenFrame::UpdateResources()
{
}

/**
 * @brief Save the window's position, free related resources, and destroy the window
 */
// 機能: 破棄前にウィンドウ状態を保存する
BOOL COpenFrame::DestroyWindow() 
{
	SaveWindowState();
	return __super::DestroyWindow();
}

// COpenFrame message handlers
