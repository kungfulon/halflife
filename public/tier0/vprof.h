#ifndef TIER0_VPROF_H
#define TIER0_VPROF_H
#ifdef _WIN32
#pragma once
#endif

#include "fasttimer.h"
#include "threadtools.h"
#include "l2cache.h"
#include <string.h>
#include <stddef.h>

class PLATFORM_CLASS CVProfNode
{
	friend class CVProfile;
	static int s_iCurrentUniqueNodeID;
	const tchar *m_pszName;
	const void *m_pvOrigNameAddress;
	CFastTimer m_Timer;
	CL2Cache m_L2Cache;
	int m_iCurL2CacheMiss;
	int m_iTotalL2CacheMiss;
	int m_nRecursions;
	unsigned int m_nCurFrameCalls;
	CCycleCount m_CurFrameTime;
	unsigned int m_nPrevFrameCalls;
	CCycleCount m_PrevFrameTime;
	unsigned int m_nTotalCalls;
	CCycleCount m_TotalTime;
	CCycleCount m_PeakTime;
	CVProfNode *m_pParent;
	CVProfNode *m_pChild;
	CVProfNode *m_pSibling;
	int m_BudgetGroupID;
	int m_iClientData;
	int m_iUniqueNodeID;

public:
	CVProfNode( const tchar *, int, CVProfNode *, const tchar *, int );
	~CVProfNode( void );
	CVProfNode *GetSubNode( const tchar *, int, const tchar *, int );
	CVProfNode *GetSubNode( const tchar *, int, const tchar * );
	CVProfNode *GetParent( void );
	CVProfNode *GetSibling( void );
	CVProfNode *GetPrevSibling( void );
	CVProfNode *GetChild( void );
	void MarkFrame( void );
	void ResetPeak( void );
	void Pause( void );
	void Resume( void );
	void Reset( void );
	void EnterScope( void );
	bool ExitScope( void );
	const tchar *GetName( void );
	const void *GetOrigNameAddress( void );
	int GetBudgetGroupID()
	{
		return m_BudgetGroupID;
	}
	void SetBudgetGroupID( int );
	int GetCurCalls( void );
	double GetCurTime( void );
	int GetPrevCalls( void );
	double GetPrevTime( void );
	int GetTotalCalls( void );
	double GetTotalTime( void );
	double GetPeakTime( void );
	double GetCurTimeLessChildren( void );
	double GetPrevTimeLessChildren( void );
	double GetTotalTimeLessChildren( void );
	void ClearPrevTime( void );
	int GetL2CacheMisses( void );
	void SetCurFrameTime( unsigned long );
	void SetClientData( int );
	int GetClientData( void ) const;

private:
	void SetUniqueNodeID( int );
	int GetUniqueNodeID( void ) const;
	static void *operator new( size_t );
	static void operator delete( void * );
};
enum VProfReportType_t
{
	VPRT_SUMMARY = 1,
	VPRT_HIERARCHY = 2,
	VPRT_HIERARCHY_TIME_PER_FRAME_AND_COUNT_ONLY = 4,
	VPRT_LIST_BY_TIME = 8,
	VPRT_LIST_BY_TIME_LESS_CHILDREN = 16,
	VPRT_LIST_BY_AVG_TIME = 32,
	VPRT_LIST_BY_AVG_TIME_LESS_CHILDREN = 64,
	VPRT_LIST_BY_PEAK_TIME = 128,
	VPRT_LIST_BY_PEAK_OVER_AVERAGE = 256,
	VPRT_LIST_TOP_ITEMS_ONLY = 512,
	VPRT_FULL = 4294966779,
};
enum CounterGroup_t
{
	COUNTER_GROUP_DEFAULT = 0,
	COUNTER_GROUP_NO_RESET = 1,
	COUNTER_GROUP_TEXTURE_GLOBAL = 2,
	COUNTER_GROUP_TEXTURE_PER_FRAME = 3,
};
class PLATFORM_CLASS CVProfile
{
protected:
	bool m_bVTuneGroupEnabled;
	int m_nVTuneGroupID;
	int m_GroupIDStack[1024];
	int m_GroupIDStackDepth;
	int m_enabled;
	bool m_fAtRoot;
	CVProfNode *m_pCurNode;
	CVProfNode m_Root;
	int m_nFrames;
	int m_ProfileDetailLevel;
	int m_pausedEnabledDepth;
	bool m_bThreadSafe;
	CThreadLocal<int> m_iThreadLocalSerial;
	int m_iMainThreadSerial;
	class CBudgetGroup
	{
	public:
		tchar *m_pName;
		int m_BudgetFlags;
	};
	CBudgetGroup *m_pBudgetGroups;
	int m_nBudgetGroupNamesAllocated;
	int m_nBudgetGroupNames;
	void ( *m_pNumBudgetGroupsChangedCallBack )();
	bool m_bPMEInit;
	bool m_bPMEEnabled;
	int m_Counters[256];
	char m_CounterGroups[256];
	tchar *m_CounterNames[256];
	int m_NumCounters;

public:
	CVProfile( void );
	~CVProfile( void );
	void Term( void );
	void Start( void );
	void Stop( void );
	void EnterScope( const tchar *, int, const tchar *, bool );
	void EnterScope( const tchar *, int, const tchar *, bool, int );
#if defined( CHROMEHTML_DLL ) && defined( __GNUC__ )
	__attribute__( ( visibility( "hidden" ) ) )
#endif
	void ExitScope( void );
	void MarkFrame( void );
	void ResetPeaks( void );
	void Pause( void );
	void Resume( void );
	void Reset( void );
	bool IsEnabled( void ) const;
	int GetDetailLevel( void ) const;
	bool AtRoot( void ) const;
	void EnableVTuneGroup( const tchar * );
	void DisableVTuneGroup( void );
	void PushGroup( int );
	void PopGroup( void );
	int NumFramesSampled()
	{
		return m_nFrames;
	}
	double GetPeakFrameTime( void );
	double GetTotalTimeSampled( void );
	double GetTimeLastFrame( void );
	CVProfNode *GetRoot( void );
	CVProfNode *FindNode( CVProfNode *, const tchar * );
	void OutputReport( int, const tchar *, int );
	const tchar *GetBudgetGroupName( int );
	int GetBudgetGroupFlags( int ) const;
	int GetNumBudgetGroups( void );
	void GetBudgetGroupColor( int, int &, int &, int &, int & );
	int BudgetGroupNameToBudgetGroupID( const tchar * );
	int BudgetGroupNameToBudgetGroupID( const tchar *, int );
	void RegisterNumBudgetGroupsChangedCallBack( void ( * )( void ) );
	int *FindOrCreateCounter( const tchar *, CounterGroup_t );
	void ResetCounters( CounterGroup_t );
	int GetNumCounters( void ) const;
	const tchar *GetCounterName( int ) const;
	int GetCounterValue( int ) const;
	const tchar *GetCounterNameAndValue( int, int & ) const;
	CounterGroup_t GetCounterGroup( int ) const;
	void PMEInitialized( bool );
	void PMEEnable( bool );
	bool UsePME()
	{
		return m_bPMEInit && m_bPMEEnabled;
	}
	void SetThreadSafe( bool );
	bool RequiresThreadSafety( void );

protected:
	void FreeNodes_R( CVProfNode * );
	bool VTuneGroupEnabled()
	{
		return m_bVTuneGroupEnabled;
	}
	int VTuneGroupID()
	{
		return m_nVTuneGroupID;
	}
	void SumTimes( const tchar *, int );
	// Shared by the public report routine and the name-based overload.
	void CollectTimes( const tchar *, int );
	void SumTimes( CVProfNode *, int );
	void DumpNodes( CVProfNode *, int, bool );
	int FindBudgetGroupName( const tchar * );
	int AddBudgetGroupName( const tchar *, int );
};

extern PLATFORM_CLASS CVProfile g_VProfCurrentProfile;

inline void CVProfile::PushGroup( int nGroupID )
{
	m_GroupIDStack[m_GroupIDStackDepth] = nGroupID;
	m_GroupIDStackDepth++;
	if ( m_GroupIDStack[m_GroupIDStackDepth - 1] != m_GroupIDStack[m_GroupIDStackDepth - 2] && VTuneGroupEnabled() &&
	     m_GroupIDStack[m_GroupIDStackDepth - 1] == VTuneGroupID() )
		vtune( true );
}
inline void CVProfile::PopGroup()
{
	--m_GroupIDStackDepth;
	// Preserve the original stack indices.
	if ( m_GroupIDStack[m_GroupIDStackDepth] != m_GroupIDStack[m_GroupIDStackDepth + 1] && VTuneGroupEnabled() &&
	     m_GroupIDStack[m_GroupIDStackDepth + 1] == VTuneGroupID() )
		vtune( false );
}

inline CVProfNode::CVProfNode(
    const tchar *pszName, int detailLevel, CVProfNode *pParent, const tchar *pBudgetGroupName, int budgetFlags )
    : m_pszName( NULL ), m_pvOrigNameAddress( pszName ), m_nRecursions( 0 ), m_nCurFrameCalls( 0 ),
      m_nPrevFrameCalls( 0 ), m_pParent( pParent ), m_pChild( NULL ), m_pSibling( NULL ), m_iClientData( -1 )
{
	size_t nLen = strlen( pszName ) + 1;
	m_pszName = new tchar[nLen];
	memcpy( (void *)m_pszName, pszName, nLen );
	m_iUniqueNodeID = s_iCurrentUniqueNodeID++;
	if ( m_iUniqueNodeID > 0 )
		m_BudgetGroupID = g_VProfCurrentProfile.BudgetGroupNameToBudgetGroupID( pBudgetGroupName, budgetFlags );
	else
		m_BudgetGroupID = 0;
	Reset();
	if ( m_pParent && m_BudgetGroupID == 0 )
		m_BudgetGroupID = m_pParent->m_BudgetGroupID;
}
inline CVProfNode::~CVProfNode()
{
	// Preserve scalar deletion and ownership of both links, including after FreeNodes_R.
	delete m_pszName;
	delete m_pChild;
	delete m_pSibling;
}
inline CVProfNode *CVProfNode::GetParent()
{
	return m_pParent;
}
inline CVProfNode *CVProfNode::GetSibling()
{
	return m_pSibling;
}
inline CVProfNode *CVProfNode::GetChild()
{
	return m_pChild;
}
inline const tchar *CVProfNode::GetName()
{
	return m_pszName;
}
inline const void *CVProfNode::GetOrigNameAddress()
{
	return m_pvOrigNameAddress;
}
inline int CVProfNode::GetTotalCalls()
{
	return m_nTotalCalls;
}
inline double CVProfNode::GetTotalTime()
{
	return m_TotalTime.GetMillisecondsF();
}
inline double CVProfNode::GetPeakTime()
{
	return m_PeakTime.GetMillisecondsF();
}
inline double CVProfNode::GetTotalTimeLessChildren()
{
	double result = GetTotalTime();
	CVProfNode *pChild = GetChild();
	while ( pChild )
	{
		result -= pChild->GetTotalTime();
		pChild = pChild->GetSibling();
	}
	return result;
}
inline double CVProfile::GetTotalTimeSampled()
{
	return m_Root.GetTotalTime();
}
inline double CVProfile::GetPeakFrameTime()
{
	return m_Root.GetPeakTime();
}
inline CVProfNode *CVProfile::GetRoot()
{
	return &m_Root;
}

inline bool CVProfile::RequiresThreadSafety()
{
	return m_bThreadSafe;
}

inline void CVProfile::EnterScope( const tchar *pszName, int detailLevel, const tchar *pBudgetGroupName,
	bool bAssertAccounted, int budgetFlags )
{
	if ( m_enabled || !m_fAtRoot )
	{
		if ( !RequiresThreadSafety() || m_iThreadLocalSerial.Get() == m_iMainThreadSerial )
		{
			if ( m_pCurNode->GetName() != pszName )
			{
				m_pCurNode = m_pCurNode->GetSubNode( pszName, detailLevel, pBudgetGroupName, budgetFlags );
			}
			m_pBudgetGroups[m_pCurNode->GetBudgetGroupID()].m_BudgetFlags |= budgetFlags;
			m_pCurNode->EnterScope();
			m_fAtRoot = false;
		}
	}
}

inline void CVProfile::ExitScope()
{
	if ( !m_fAtRoot || m_enabled )
	{
		if ( !RequiresThreadSafety() || m_iThreadLocalSerial.Get() == m_iMainThreadSerial )
		{
			if ( m_pCurNode->ExitScope() )
				m_pCurNode = m_pCurNode->GetParent();
			m_fAtRoot = m_pCurNode == &m_Root;
		}
	}
}

class CVProfScope
{
public:
	CVProfScope( const tchar *pszName, int detailLevel, const tchar *pBudgetGroupName, bool bAssertAccounted,
		int budgetFlags )
	{
		g_VProfCurrentProfile.EnterScope( pszName, detailLevel, pBudgetGroupName, bAssertAccounted, budgetFlags );
	}
	~CVProfScope()
	{
		g_VProfCurrentProfile.ExitScope();
	}
};

#define VPROF( name ) CVProfScope VProf_( name, 0, "Unaccounted", false, 4 )

#endif // TIER0_VPROF_H
