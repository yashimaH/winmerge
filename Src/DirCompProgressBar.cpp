/** 
 * @file  DirCompProgressBar.cpp
 *
 * @brief Implementation file for Directory compare state dialog
 */

#include "stdafx.h"
#include "DirCompProgressBar.h"
#include "CompareStats.h"
#include "DiffContext.h"
#include "DarkModeLib.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

/** @brief ID for timer updating UI. */
static const UINT IDT_UPDATE = 1;

/** @brief Interval (in milliseconds) for UI updates. */
static const UINT UPDATE_INTERVAL = 600;

/** @brief Reset all UI fields to zero. */
// 機能: 表示項目を 0 に戻す
void DirCompProgressBar::ClearStat()
{
	m_prevState = CompareStats::STATE_IDLE;

	CProgressCtrl *pProg = (CProgressCtrl*) GetDlgItem(IDC_PROGRESSCOMPARE);
	if (!pProg) return;
	pProg->SetPos(0);

	SetDlgItemInt(IDC_ITEMSCOMPARED, 0);
	SetDlgItemInt(IDC_ITEMSTOTAL, 0);
}

/**
 * @brief Constructor.
 * @param [in] pParent Parent window for progress dialog.
 */
// 機能: 比較の進捗表示を初期化する
DirCompProgressBar::DirCompProgressBar()
: m_bCompareReady(false)
, m_prevState(CompareStats::STATE_IDLE)
, m_pCompareStats(nullptr)
#ifdef __ITaskbarList3_INTERFACE_DEFINED__
, m_pTaskbarList(nullptr)
#endif
{
}

// 機能: 進捗表示を破棄する
DirCompProgressBar::~DirCompProgressBar()
{
#ifdef __ITaskbarList3_INTERFACE_DEFINED__
	if (m_pTaskbarList != nullptr)
	{
		m_pTaskbarList->SetProgressState(AfxGetMainWnd()->m_hWnd, TBPF_NOPROGRESS);
		m_pTaskbarList->Release();
	}
#endif
}

BEGIN_MESSAGE_MAP(DirCompProgressBar, CTrDialogBar)
	//{{AFX_MSG_MAP(DirCompProgressBar)
	ON_WM_WINDOWPOSCHANGING()
	ON_WM_TIMER()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////

/**
 * @brief Initialize the dialog.
 * Center the dialog to main window.
 * @return TRUE (see the comment inside function).
 */
// 機能: 進捗表示のダイアログバーを作る
BOOL DirCompProgressBar::Create(CWnd* pParentWnd)
{
	if (! CTrDialogBar::Create(pParentWnd, DirCompProgressBar::IDD, 
			CBRS_BOTTOM | CBRS_TOOLTIPS | CBRS_FLYBY, DirCompProgressBar::IDD))
		return FALSE; 

#ifdef __ITaskbarList3_INTERFACE_DEFINED__
	if (SUCCEEDED(CoCreateInstance(CLSID_TaskbarList, nullptr, CLSCTX_ALL, IID_ITaskbarList3, (void**)&m_pTaskbarList)))
		m_pTaskbarList->SetProgressState(AfxGetMainWnd()->m_hWnd, TBPF_INDETERMINATE);
#endif

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

// 機能: 進捗の状態を設定する
void DirCompProgressBar::SetProgressState(int comparedItems, int totalItems)
{
	CProgressCtrl *pProg = (CProgressCtrl*) GetDlgItem(IDC_PROGRESSCOMPARE);
	if (!pProg) return;
	String itemsPerSecond = m_prevComparedItems.empty() ? _T("") : strutils::format(_("%.1f[items/sec]"),
		(double)(comparedItems - m_prevComparedItems.front()) * 1000.0 / (UPDATE_INTERVAL * m_prevComparedItems.size()));
	SetDlgItemInt(IDC_ITEMSTOTAL, totalItems);
	SetDlgItemInt(IDC_ITEMSCOMPARED, comparedItems);
	SetDlgItemText(IDC_ITEMS_PER_SEC, itemsPerSecond);
	pProg->SetPos(comparedItems);
	pProg->SetRange32(0, totalItems);
	m_prevComparedItems.push_back(comparedItems);
	if (m_prevComparedItems.size() > 10)
		m_prevComparedItems.pop_front();

#ifdef __ITaskbarList3_INTERFACE_DEFINED__
	if (m_pTaskbarList != nullptr)
		m_pTaskbarList->SetProgressValue(AfxGetMainWnd()->m_hWnd, comparedItems, totalItems);
#endif
}

// 機能: 使用できる CPU コア数の上限を設定する
void DirCompProgressBar::SetNumberOfCPUCoresToUseMax(int max)
{
	CComboBox * cbo = (CComboBox *)GetDlgItem(IDC_COMPARISON_CPUCORES);
	if (!cbo)
		return;
	cbo->ResetContent();
	for (int i = 1; i <= max; ++i)
		cbo->AddString(strutils::format(_T("%3d"), i).c_str());
}

// 機能: 使用する CPU コア数を返す
int DirCompProgressBar::GetNumberOfCPUCoresToUse() const
{
	CComboBox * cbo = (CComboBox *)GetDlgItem(IDC_COMPARISON_CPUCORES);
	if (!cbo)
		return 0;
	return cbo->GetCurSel() + 1;
}

// 機能: 使用する CPU コア数を設定する
void DirCompProgressBar::SetNumberOfCPUCoresToUse(int num)
{
	CComboBox * cbo = (CComboBox *)GetDlgItem(IDC_COMPARISON_CPUCORES);
	if (cbo)
		cbo->SetCurSel(num - 1);
}

/**
 * @brief Timer message received.
 * Handle timer messages. When timer fires, update the dialog.
 * @param [in] nIDEvent ID of the timer that fired.
 */
// 機能: 一定間隔で比較統計を表示に反映する
void DirCompProgressBar::OnTimer(UINT_PTR nIDEvent)
{
	if (nIDEvent == IDT_UPDATE)
	{
		const CompareStats::CMP_STATE state = m_pCompareStats->GetCompareState();
		
		// New compare started
		if (m_prevState == CompareStats::STATE_IDLE &&
			state == CompareStats::STATE_START)
		{
			m_prevState = CompareStats::STATE_START;
		}
		// Collecting items to compare
		else if (m_prevState == CompareStats::STATE_START &&
			state == CompareStats::STATE_START)
		{
			SetProgressState(0, m_pCompareStats->GetTotalItems());
		}
		// Started comparing items
		else if ((m_prevState == CompareStats::STATE_START ||
				m_prevState == CompareStats::STATE_IDLE) &&
				state == CompareStats::STATE_COMPARE)
		{
			// Start comparing, init progressDlg
			SetProgressState(m_pCompareStats->GetComparedItems(), m_pCompareStats->GetTotalItems());
			SetNumberOfCPUCoresToUseMax(m_pCompareStats->GetCompareThreadCount());
			const int activeThreads =
				m_pCompareStats->GetCompareThreadCount() -
				static_cast<int>(m_pCompareStats->GetIdleCompareThreadCount());
			SetNumberOfCPUCoresToUse(activeThreads);
			m_prevState = CompareStats::STATE_COMPARE;
		}
		// Comparing items
		else if (m_prevState == CompareStats::STATE_COMPARE &&
				state == CompareStats::STATE_COMPARE)
		{
			SetProgressState(m_pCompareStats->GetComparedItems(), m_pCompareStats->GetTotalItems());
			const DIFFITEM *pdi = m_pCompareStats->GetCurDiffItem();
			if (pdi != nullptr)
				SetDlgItemText(IDC_PATH_COMPARING, pdi->diffFileInfo[0].GetFile());
		}
		// Compare is ready
		// Update total items too since we might get only this one state
		// when compare is fast.
		else if (state == CompareStats::STATE_IDLE &&
			!m_bCompareReady && m_pCompareStats->IsCompareDone() )
		{
			SetProgressState(m_pCompareStats->GetComparedItems(), m_pCompareStats->GetTotalItems());
			EndUpdating();
			m_prevState = CompareStats::STATE_COMPARE;
			m_bCompareReady = true;
		}
	}
	else
		CDialogBar::OnTimer(nIDEvent);
}

/**
 * @brief Start timer for UI updating.
 */
// 機能: 表示更新のタイマーを開始する
void DirCompProgressBar::StartUpdating()
{
	ClearStat();
	SetTimer(IDT_UPDATE, UPDATE_INTERVAL, nullptr);
}

/**
 * @brief Stop timer updating UI.
 */
// 機能: 表示更新のタイマーを止める
void DirCompProgressBar::EndUpdating()
{
	KillTimer(IDT_UPDATE);
}

// 機能: 一時停止状態を表示する
void DirCompProgressBar::SetPaused(bool paused)
{
	ShowDlgItem(IDC_COMPARISON_PAUSE, !paused);
	ShowDlgItem(IDC_COMPARISON_CONTINUE, paused);
}
