// EncodingErrorDlg.cpp : implementation file
//

#include "stdafx.h"
#include "EncodingErrorBar.h"
#include "OptionsMgr.h"
#include "OptionsDef.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/////////////////////////////////////////////////////////////////////////////
// CEncodingErrorBar dialog


// 機能: 文字コードエラーバーを初期化する
CEncodingErrorBar::CEncodingErrorBar()
{
	//{{AFX_DATA_INIT(CEncodingErrorBar)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}


// 機能: ダイアログ項目とデータを交換する
void CEncodingErrorBar::DoDataExchange(CDataExchange* pDX)
{
	CDialogBar::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CEncodingErrorBar)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CEncodingErrorBar, CTrDialogBar)
	//{{AFX_MSG_MAP(CEncodingErrorBar)
	ON_UPDATE_COMMAND_UI(IDC_PLUGIN, OnUpdateBnClickedPlugin)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CEncodingErrorBar message handlers

// 機能: エラーバーを作る
BOOL CEncodingErrorBar::Create(CWnd *pParentWnd) 
{
	if (! CTrDialogBar::Create(pParentWnd, CEncodingErrorBar::IDD, 
			CBRS_BOTTOM | CBRS_TOOLTIPS | CBRS_FLYBY, CEncodingErrorBar::IDD))
		return FALSE;

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

// 機能: プラグインボタンの状態を更新する
void CEncodingErrorBar::OnUpdateBnClickedPlugin(CCmdUI* pCmdUI)
{
	pCmdUI->Enable(GetOptionsMgr()->GetBool(OPT_PLUGINS_ENABLED));
}

// 機能: エラーメッセージを設定する
void CEncodingErrorBar::SetText(const String& sText)
{
	SetDlgItemText((unsigned)IDC_STATIC, sText);
}
