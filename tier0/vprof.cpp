#include <tier0/vprof.h>
#include "../common/compiler.h"
#include <tier0/dbg.h>
#include <algorithm>
#include <map>
#include <vector>
#include <stdlib.h>

// The original startup list constructs this object before the default-priority globals.
CVProfile g_VProfCurrentProfile __attribute__( ( init_priority( 200 ) ) );
int CVProfNode::s_iCurrentUniqueNodeID;

struct TimeSums_t
{
	const tchar *pszProfileScope;
	unsigned int calls;
	double time;
	double timeLessChildren;
	double peak;
};

std::map<CVProfNode *, double> g_TimesLessChildren;
std::map<const tchar *, unsigned int> g_TimeSumsMap;
std::vector<TimeSums_t> g_TimeSums;
CVProfNode *g_pStartNode;
const tchar *g_pszSumNode;
static const int g_ColorLookup[4] = { 160, 255, 191, 223 };

void *CVProfNode::operator new( size_t bytes )
{
	return new char[bytes];
}

void CVProfNode::operator delete( void *p )
{
	delete (char *)p;
}

CVProfNode *CVProfNode::GetSubNode(
    const tchar *pszName, int detailLevel, const tchar *pBudgetGroupName, int budgetFlags )
{
	CVProfNode *child = m_pChild;
	while ( child )
	{
		if ( child->m_pvOrigNameAddress == pszName )
			return child;
		child = child->m_pSibling;
	}
	CVProfNode *node = new CVProfNode( pszName, detailLevel, this, pBudgetGroupName, budgetFlags );
	node->m_pSibling = m_pChild;
	m_pChild = node;
	return node;
}

CVProfNode *CVProfNode::GetSubNode( const tchar *pszName, int detailLevel, const tchar *pBudgetGroupName )
{
	return GetSubNode( pszName, detailLevel, pBudgetGroupName, 4 );
}

void CVProfNode::EnterScope()
{
	m_nCurFrameCalls++;
	if ( m_nRecursions++ == 0 )
	{
		m_Timer.Start();
		if ( g_VProfCurrentProfile.UsePME() )
			m_L2Cache.Start();
		g_VProfCurrentProfile.PushGroup( m_BudgetGroupID );
	}
}

bool CVProfNode::ExitScope()
{
	if ( --m_nRecursions == 0 && m_nCurFrameCalls )
	{
		m_Timer.End();
		m_CurFrameTime += m_Timer.GetDuration();
		if ( g_VProfCurrentProfile.UsePME() )
		{
			m_L2Cache.End();
			m_iCurL2CacheMiss += m_L2Cache.GetL2CacheMisses();
		}
		g_VProfCurrentProfile.PopGroup();
	}
	return m_nRecursions == 0;
}

void CVProfNode::Pause()
{
	if ( m_nRecursions > 0 )
	{
		m_Timer.End();
		m_CurFrameTime += m_Timer.GetDuration();
		if ( g_VProfCurrentProfile.UsePME() )
		{
			m_L2Cache.End();
			m_iCurL2CacheMiss += m_L2Cache.GetL2CacheMisses();
		}
	}
	if ( m_pChild )
		m_pChild->Pause();
	if ( m_pSibling )
		m_pSibling->Pause();
}

// Scout leaves both recursive calls out of line in this traversal.
#if defined( __GNUC__ ) && __GNUC__ == 5 && defined( __i386__ )
HLSDK_NO_INLINE
#endif
void CVProfNode::Resume()
{
	if ( m_nRecursions > 0 )
	{
		m_Timer.Start();
		if ( g_VProfCurrentProfile.UsePME() )
			m_L2Cache.Start();
	}
	if ( m_pChild )
		m_pChild->Resume();
	if ( m_pSibling )
		m_pSibling->Resume();
}

void CVProfNode::Reset()
{
	m_nPrevFrameCalls = 0;
	m_PrevFrameTime.Init();
	m_nCurFrameCalls = 0;
	m_CurFrameTime.Init();
	m_nTotalCalls = 0;
	m_TotalTime.Init();
	m_PeakTime.Init();
	m_iCurL2CacheMiss = 0;
	m_iTotalL2CacheMiss = 0;
	if ( m_pChild )
		m_pChild->Reset();
	if ( m_pSibling )
		m_pSibling->Reset();
}

void CVProfNode::MarkFrame()
{
	m_nPrevFrameCalls = m_nCurFrameCalls;
	m_PrevFrameTime = m_CurFrameTime;
	m_nTotalCalls += m_nCurFrameCalls;
	m_TotalTime += m_CurFrameTime;
	if ( m_PeakTime.IsLessThan( m_CurFrameTime ) )
		m_PeakTime = m_CurFrameTime;
	m_CurFrameTime.Init();
	m_nCurFrameCalls = 0;
	m_iTotalL2CacheMiss += m_iCurL2CacheMiss;
	m_iCurL2CacheMiss = 0;
	if ( m_pChild )
		m_pChild->MarkFrame();
	if ( m_pSibling )
		m_pSibling->MarkFrame();
}

// Inferred Scout setting. This, together with CollectTimes, reproduces the
// exact recursive inlining decisions for the node destructor in FreeNodes_R.
#if defined( __GNUC__ ) && __GNUC__ == 5 && defined( __i386__ )
HLSDK_GCC_OPTIMIZE("no-tree-fre")
#endif
void CVProfNode::ResetPeak()
{
	m_PeakTime.Init();
	if ( m_pChild )
		m_pChild->ResetPeak();
	if ( m_pSibling )
		m_pSibling->ResetPeak();
}

void CVProfNode::SetCurFrameTime( unsigned long milliseconds )
{
	m_CurFrameTime.Init( (float)milliseconds );
}

static bool TimeCompare( const TimeSums_t &lhs, const TimeSums_t &rhs )
{
	return lhs.time > rhs.time;
}

static bool TimeLessChildrenCompare( const TimeSums_t &lhs, const TimeSums_t &rhs )
{
	return lhs.timeLessChildren > rhs.timeLessChildren;
}

static bool PeakCompare( const TimeSums_t &lhs, const TimeSums_t &rhs )
{
	return lhs.peak > rhs.peak;
}

static bool AverageTimeCompare( const TimeSums_t &lhs, const TimeSums_t &rhs )
{
	double avgLhs = lhs.calls ? lhs.time / lhs.calls : 0;
	double avgRhs = rhs.calls ? rhs.time / rhs.calls : 0;
	return avgLhs > avgRhs;
}

static bool AverageTimeLessChildrenCompare( const TimeSums_t &lhs, const TimeSums_t &rhs )
{
	double avgLhs = lhs.calls ? lhs.timeLessChildren / lhs.calls : 0;
	double avgRhs = rhs.calls ? rhs.timeLessChildren / rhs.calls : 0;
	return avgLhs > avgRhs;
}

static bool PeakOverAverageCompare( const TimeSums_t &lhs, const TimeSums_t &rhs )
{
	double avgLhs = lhs.calls ? lhs.timeLessChildren / lhs.calls : 0;
	double avgRhs = rhs.calls ? rhs.timeLessChildren / rhs.calls : 0;
	double lhsPoA = avgLhs ? lhs.peak / avgLhs : 0;
	double rhsPoA = avgRhs ? rhs.peak / avgRhs : 0;
	return lhsPoA > rhsPoA;
}

void CVProfile::SumTimes( CVProfNode *pNode, int budgetGroupID )
{
	if ( !pNode )
		return;
	bool bSetStartNode = false;
	if ( !g_pStartNode && !strcmp( pNode->GetName(), g_pszSumNode ) )
	{
		g_pStartNode = pNode;
		bSetStartNode = true;
	}
	if ( g_pStartNode )
		if ( pNode != GetRoot() && pNode->GetTotalCalls() > 0 &&
		     ( budgetGroupID == -1 || pNode->GetBudgetGroupID() == budgetGroupID ) )
		{
			double timeLessChildren = pNode->GetTotalTimeLessChildren();
			g_TimesLessChildren.insert( std::make_pair( pNode, timeLessChildren ) );
			std::map<const char *, unsigned int>::iterator iter;
			bool bFound = false;
			for ( iter = g_TimeSumsMap.begin(); iter != g_TimeSumsMap.end(); iter++ )
			{
				if ( !stricmp( iter->first, pNode->GetName() ) )
				{
					bFound = true;
					break;
				}
			}
			if ( !bFound )
			{
				TimeSums_t timeSums = { pNode->GetName(), (unsigned int)pNode->GetTotalCalls(), pNode->GetTotalTime(),
				    timeLessChildren, pNode->GetPeakTime() };
				g_TimeSumsMap.insert( std::make_pair( pNode->GetName(), g_TimeSums.size() ) );
				g_TimeSums.push_back( timeSums );
			}
			else
			{
				TimeSums_t &timeSums = g_TimeSums[iter->second];
				timeSums.calls += pNode->GetTotalCalls();
				timeSums.time += pNode->GetTotalTime();
				timeSums.timeLessChildren += timeLessChildren;
				if ( pNode->GetPeakTime() > timeSums.peak )
					timeSums.peak = pNode->GetPeakTime();
			}
		}
	if ( pNode != &m_Root && ( !g_pStartNode || pNode != g_pStartNode ) && pNode->GetSibling() )
		SumTimes( pNode->GetSibling(), budgetGroupID );
	if ( pNode->GetChild() )
		SumTimes( pNode->GetChild(), budgetGroupID );
	if ( bSetStartNode )
		g_pStartNode = NULL;
}

CVProfNode *CVProfile::FindNode( CVProfNode *pStartNode, const tchar *pszNode )
{
	if ( !strcmp( pStartNode->GetName(), pszNode ) )
		return pStartNode;
	CVProfNode *pFoundNode = NULL;
	if ( pStartNode->GetSibling() )
		pFoundNode = FindNode( pStartNode->GetSibling(), pszNode );
	if ( !pFoundNode && pStartNode->GetChild() )
		pFoundNode = FindNode( pStartNode->GetChild(), pszNode );
	return pFoundNode;
}

// Inferred common implementation. Both callers have the same inlined traversal setup.
inline void CVProfile::CollectTimes( const tchar *pszStartNode, int budgetGroupID )
{
	if ( GetRoot()->GetChild() )
	{
		if ( !pszStartNode )
			g_pStartNode = GetRoot();
		else
			g_pStartNode = NULL;
		g_pszSumNode = pszStartNode;
		SumTimes( GetRoot(), budgetGroupID );
		g_pStartNode = NULL;
	}
}

void CVProfile::SumTimes( const tchar *pszStartNode, int budgetGroupID )
{
	CollectTimes( pszStartNode, budgetGroupID );
}

void CVProfile::DumpNodes( CVProfNode *pNode, int indent, bool bAverageAndCountOnly )
{
	if ( !pNode )
		return;
	bool fIsRoot = ( pNode == GetRoot() );
	if ( fIsRoot || pNode == g_pStartNode )
	{
		if ( bAverageAndCountOnly )
		{
			Msg( " Avg Time/Frame (ms)\n" );
			Msg( "[ func+child   func ]     Count\n" );
			Msg( "  ---------- ------      ------\n" );
		}
		else
		{
			Msg( "       Sum (ms)         Avg Time/Frame (ms)     Avg Time/Call (ms)\n" );
			Msg( "[ func+child   func ]  [ func+child   func ]  [ func+child   func ]  Count   Peak\n" );
			Msg( "  ---------- ------      ---------- ------      ---------- ------   ------ ------\n" );
		}
	}
	if ( !fIsRoot )
	{
		std::map<CVProfNode *, double>::iterator iterTimeLessChildren = g_TimesLessChildren.find( pNode );
		if ( bAverageAndCountOnly )
		{
			Msg( "  %10.3f %6.2f      %6d",
			    pNode->GetTotalCalls() > 0 ? pNode->GetTotalTime() / NumFramesSampled() : 0,
			    pNode->GetTotalCalls() > 0 ? iterTimeLessChildren->second / NumFramesSampled() : 0,
			    pNode->GetTotalCalls() );
		}
		else
		{
			Msg( "  %10.3f %6.2f      %10.3f %6.2f      %10.3f %6.2f   %6d %6.2f", pNode->GetTotalTime(),
			    iterTimeLessChildren->second,
			    pNode->GetTotalCalls() > 0 ? pNode->GetTotalTime() / NumFramesSampled() : 0,
			    pNode->GetTotalCalls() > 0 ? iterTimeLessChildren->second / NumFramesSampled() : 0,
			    pNode->GetTotalCalls() > 0 ? pNode->GetTotalTime() / pNode->GetTotalCalls() : 0,
			    pNode->GetTotalCalls() > 0 ? iterTimeLessChildren->second / pNode->GetTotalCalls() : 0,
			    pNode->GetTotalCalls(), pNode->GetPeakTime() );
		}
		Msg( "  " );
		for ( int i = 1; i < indent; ++i )
			Msg( "|  " );
		Msg( "%s\n", pNode->GetName() );
	}
	if ( pNode->GetChild() )
		DumpNodes( pNode->GetChild(), indent + 1, bAverageAndCountOnly );
	if ( !fIsRoot && g_pStartNode != pNode && pNode->GetSibling() )
		DumpNodes( pNode->GetSibling(), indent, bAverageAndCountOnly );
}

static void DumpSorted( const tchar *pszHeading, double totalTime,
    bool ( *pfnSort )( const TimeSums_t &, const TimeSums_t & ), int maxLen )
{
	unsigned int i;
	std::vector<TimeSums_t> sortedSums;
	sortedSums = g_TimeSums;
	std::sort( sortedSums.begin(), sortedSums.end(), pfnSort );
	Msg( "%s\n", pszHeading );
	Msg( "  Scope                                                      Calls  Time+Child    Pct        Time    Pct   "
	     "Avg+Child         Avg        Peak\n" );
	Msg( "  ---------------------------------------------------- ----------- ----------- ------ ----------- ------ "
	     "----------- ----------- -----------\n" );
	for ( i = 0; i < sortedSums.size() && i < (unsigned int)maxLen; i++ )
	{
		double avg = sortedSums[i].calls ? sortedSums[i].time / sortedSums[i].calls : 0;
		double avgLessChildren = sortedSums[i].calls ? sortedSums[i].timeLessChildren / sortedSums[i].calls : 0;
		Msg( "  %52s%12d%12.3f%6.2f%%%12.3f%6.2f%%%12.3f%12.3f%12.3f\n", sortedSums[i].pszProfileScope,
		    sortedSums[i].calls, sortedSums[i].time, sortedSums[i].time / totalTime * 100.0,
		    sortedSums[i].timeLessChildren, sortedSums[i].timeLessChildren / totalTime * 100.0, avg, avgLessChildren,
		    sortedSums[i].peak );
	}
}

void CVProfile::OutputReport( int type, const tchar *pszStartNode, int budgetGroupID )
{
	Msg( "******** BEGIN VPROF REPORT ********\n" );
	Msg( "  (note: this report exceeds the output capacity of MSVC debug window. Use console window or console log.) "
	     "\n" );
	if ( !NumFramesSampled() || GetTotalTimeSampled() == 0 )
	{
		Msg( "No samples\n" );
	}
	else
	{
		if ( type & VPRT_SUMMARY )
		{
			Msg( "-- Summary --\n" );
			Msg( "%d frames sampled for %.2f seconds\n", NumFramesSampled(), GetTotalTimeSampled() / 1000 );
			Msg( "Average %.2f fps, %.2f ms per frame\n", 1000.0 / ( GetTotalTimeSampled() / NumFramesSampled() ),
			    GetTotalTimeSampled() / NumFramesSampled() );
			Msg( "Peak %.2f ms frame\n", GetPeakFrameTime() );
			double timeAccountedFor = 100.0 - GetRoot()->GetTotalTimeLessChildren() / GetTotalTimeSampled();
			Msg( "%.0f pct of time accounted for\n", std::min( 100.0, timeAccountedFor ) );
			Msg( "\n" );
		}
		if ( !pszStartNode )
			pszStartNode = GetRoot()->GetName();
		CollectTimes( pszStartNode, budgetGroupID );
		if ( type & VPRT_HIERARCHY )
		{
			Msg( "-- Hierarchical Call Graph --\n" );
			if ( !pszStartNode )
				g_pStartNode = NULL;
			else
				g_pStartNode = FindNode( GetRoot(), pszStartNode );
			DumpNodes( g_pStartNode ? g_pStartNode : GetRoot(), 0, false );
			Msg( "\n" );
		}
		if ( type & VPRT_HIERARCHY_TIME_PER_FRAME_AND_COUNT_ONLY )
		{
			Msg( "-- Hierarchical Call Graph --\n" );
			if ( !pszStartNode )
				g_pStartNode = NULL;
			else
				g_pStartNode = FindNode( GetRoot(), pszStartNode );
			DumpNodes( g_pStartNode ? g_pStartNode : GetRoot(), 0, true );
			Msg( "\n" );
		}
		int maxLen = type & VPRT_LIST_TOP_ITEMS_ONLY ? 20 : 999999;
		if ( type & VPRT_LIST_BY_TIME )
		{
			DumpSorted( "-- Profile scopes sorted by time (including children) --", GetTotalTimeSampled(), TimeCompare,
			    maxLen );
			Msg( "\n" );
		}
		if ( type & VPRT_LIST_BY_TIME_LESS_CHILDREN )
		{
			DumpSorted( "-- Profile scopes sorted by time (without children) --", GetTotalTimeSampled(),
			    TimeLessChildrenCompare, maxLen );
			Msg( "\n" );
		}
		if ( type & VPRT_LIST_BY_AVG_TIME )
		{
			DumpSorted( "-- Profile scopes sorted by average time (including children) --", GetTotalTimeSampled(),
			    AverageTimeCompare, maxLen );
			Msg( "\n" );
		}
		if ( type & VPRT_LIST_BY_AVG_TIME_LESS_CHILDREN )
		{
			DumpSorted( "-- Profile scopes sorted by average time (without children) --", GetTotalTimeSampled(),
			    AverageTimeLessChildrenCompare, maxLen );
			Msg( "\n" );
		}
		if ( type & VPRT_LIST_BY_PEAK_TIME )
		{
			DumpSorted( "-- Profile scopes sorted by peak --", GetTotalTimeSampled(), PeakCompare, maxLen );
			Msg( "\n" );
		}
		if ( type & VPRT_LIST_BY_PEAK_OVER_AVERAGE )
		{
			DumpSorted( "-- Profile scopes sorted by peak over average (including children) --", GetTotalTimeSampled(),
			    PeakOverAverageCompare, maxLen );
			Msg( "\n" );
		}

		g_TimesLessChildren.clear();
		g_TimeSumsMap.clear();
		g_TimeSums.clear();
	}
	Msg( "******** END VPROF REPORT ********\n" );
}

CVProfile::CVProfile()
    : m_enabled( 0 ), m_fAtRoot( true ), m_pCurNode( &m_Root ), m_Root( "Root", 0, NULL, "Unaccounted", 0 ),
      m_nFrames( 0 ), m_pausedEnabledDepth( 0 ), m_bThreadSafe( false )
{

	m_GroupIDStackDepth = 1;
	m_GroupIDStack[0] = 0;
	m_pBudgetGroups = new CBudgetGroup[32];
	m_nBudgetGroupNames = 0;
	m_nBudgetGroupNamesAllocated = 32;
	m_iMainThreadSerial = 1;
	BudgetGroupNameToBudgetGroupID( "Unaccounted", 6 );
	BudgetGroupNameToBudgetGroupID( "World Rendering", 1 );
	BudgetGroupNameToBudgetGroupID( "Displacement Rendering", 1 );
	BudgetGroupNameToBudgetGroupID( "Game", 6 );
	BudgetGroupNameToBudgetGroupID( "NPCs", 6 );
	BudgetGroupNameToBudgetGroupID( "Server Animation", 6 );
	BudgetGroupNameToBudgetGroupID( "Client Animation", 1 );
	BudgetGroupNameToBudgetGroupID( "Physics", 6 );
	BudgetGroupNameToBudgetGroupID( "Static Prop Rendering", 1 );
	BudgetGroupNameToBudgetGroupID( "Other Model Rendering", 1 );
	BudgetGroupNameToBudgetGroupID( "Light Cache", 1 );
	BudgetGroupNameToBudgetGroupID( "Brush Model Rendering", 1 );
	BudgetGroupNameToBudgetGroupID( "Shadow Rendering", 1 );
	BudgetGroupNameToBudgetGroupID( "Detail Prop Rendering", 1 );
	BudgetGroupNameToBudgetGroupID( "Particle/Effect Rendering", 1 );
	BudgetGroupNameToBudgetGroupID( "Ropes", 1 );
	BudgetGroupNameToBudgetGroupID( "Dynamic Light Rendering", 1 );
	BudgetGroupNameToBudgetGroupID( "Networking", 6 );
	BudgetGroupNameToBudgetGroupID( "Sound", 6 );
	BudgetGroupNameToBudgetGroupID( "VGUI", 6 );
	BudgetGroupNameToBudgetGroupID( "FileSystem", 6 );
	BudgetGroupNameToBudgetGroupID( "Prediction", 1 );
	BudgetGroupNameToBudgetGroupID( "Interpolation", 1 );
	BudgetGroupNameToBudgetGroupID( "Swap Buffers", 1 );
	BudgetGroupNameToBudgetGroupID( "AINet", 6 );
	BudgetGroupNameToBudgetGroupID( "Occlusion", 1 );
	BudgetGroupNameToBudgetGroupID( "Overlays", 1 );

	m_bPMEInit = false;
	m_bPMEEnabled = false;
}

CVProfile::~CVProfile()
{
	Term();
}

// As shipped, freeing a child leaves the link in its parent until that parent is freed.
// On deeper trees the destructor can revisit a freed node.
void CVProfile::FreeNodes_R( CVProfNode *pNode )
{
	CVProfNode *pNext;
	for ( CVProfNode *pChild = pNode->GetChild(); pChild; pChild = pNext )
	{
		pNext = pChild->GetSibling();
		FreeNodes_R( pChild );
	}
	if ( pNode == GetRoot() )
		pNode->m_pChild = NULL;
	else
		delete pNode;
}

void CVProfile::Term()
{
	for ( int i = 0; i < m_nBudgetGroupNames; ++i )
	{
		free( m_pBudgetGroups[i].m_pName );
	}
	delete m_pBudgetGroups;
	m_nBudgetGroupNamesAllocated = 0;
	m_nBudgetGroupNames = 0;
	m_pBudgetGroups = NULL;
	for ( int n = 0; n < m_NumCounters; n++ )
	{
		delete[] m_CounterNames[n];
		m_CounterNames[n] = NULL;
	}
	m_NumCounters = 0;
	if ( GetRoot() )
		FreeNodes_R( GetRoot() );
}

void CVProfile::GetBudgetGroupColor( int budgetGroupID, int &r, int &g, int &b, int &a )
{
	int index = budgetGroupID % 64;
	r = g_ColorLookup[( ( (unsigned)index >> 4 ) & 2 ) | ( index & 1 )];
	g = g_ColorLookup[( ( (unsigned)index >> 3 ) & 2 ) | ( ( index >> 1 ) & 1 )];
	b = g_ColorLookup[( ( (unsigned)index >> 2 ) & 2 ) | ( ( index >> 2 ) & 1 )];
	a = 255;
}

int CVProfile::FindBudgetGroupName( const tchar *pBudgetGroupName )
{
	for ( int i = 0; i < m_nBudgetGroupNames; ++i )
		if ( !stricmp( pBudgetGroupName, m_pBudgetGroups[i].m_pName ) )
			return i;
	return -1;
}

int CVProfile::AddBudgetGroupName( const tchar *pBudgetGroupName, int budgetFlags )
{
	tchar *pNewString = (tchar *)malloc( strlen( pBudgetGroupName ) + 1 );
	strcpy( pNewString, pBudgetGroupName );
	if ( m_nBudgetGroupNames >= m_nBudgetGroupNamesAllocated )
	{
		m_nBudgetGroupNamesAllocated *= 2;
		m_nBudgetGroupNamesAllocated = std::max( m_nBudgetGroupNamesAllocated, m_nBudgetGroupNames + 6 );
		CBudgetGroup *pNew = new CBudgetGroup[m_nBudgetGroupNamesAllocated];
		for ( int i = 0; i < m_nBudgetGroupNames; i++ )
			pNew[i] = m_pBudgetGroups[i];
		delete[] m_pBudgetGroups;
		m_pBudgetGroups = pNew;
	}
	m_pBudgetGroups[m_nBudgetGroupNames].m_pName = pNewString;
	m_pBudgetGroups[m_nBudgetGroupNames].m_BudgetFlags = budgetFlags;
	m_nBudgetGroupNames++;
	if ( m_pNumBudgetGroupsChangedCallBack )
		m_pNumBudgetGroupsChangedCallBack();
	return m_nBudgetGroupNames - 1;
}

int CVProfile::BudgetGroupNameToBudgetGroupID( const tchar *pBudgetGroupName, int budgetFlagsToORIn )
{
	int budgetGroupID = FindBudgetGroupName( pBudgetGroupName );
	if ( budgetGroupID == -1 )
		budgetGroupID = AddBudgetGroupName( pBudgetGroupName, budgetFlagsToORIn );
	else
		m_pBudgetGroups[budgetGroupID].m_BudgetFlags |= budgetFlagsToORIn;
	return budgetGroupID;
}

int CVProfile::BudgetGroupNameToBudgetGroupID( const tchar *pBudgetGroupName )
{
	return BudgetGroupNameToBudgetGroupID( pBudgetGroupName, 4 );
}

int CVProfile::GetNumBudgetGroups()
{
	return m_nBudgetGroupNames;
}

void CVProfile::RegisterNumBudgetGroupsChangedCallBack( void ( *pCallBack )() )
{
	m_pNumBudgetGroupsChangedCallBack = pCallBack;
}

int *CVProfile::FindOrCreateCounter( const tchar *pName, CounterGroup_t eCounterGroup )
{
	if ( m_NumCounters >= 255 )
	{
		static int dummy;
		return &dummy;
	}
	for ( int i = 0; i < m_NumCounters; i++ )
	{
		if ( !stricmp( m_CounterNames[i], pName ) )
			return &m_Counters[i];
	}
	tchar *pNewName = new tchar[strlen( pName ) + 1];
	strcpy( pNewName, pName );
	m_Counters[m_NumCounters] = 0;
	m_CounterGroups[m_NumCounters] = eCounterGroup;
	m_CounterNames[m_NumCounters++] = pNewName;
	return &m_Counters[m_NumCounters - 1];
}

void CVProfile::ResetCounters( CounterGroup_t eCounterGroup )
{
	for ( int i = 0; i < m_NumCounters; i++ )
		if ( m_CounterGroups[i] == eCounterGroup )
			m_Counters[i] = 0;
}

int CVProfile::GetNumCounters() const
{
	return m_NumCounters;
}

const tchar *CVProfile::GetCounterName( int index ) const
{
	return m_CounterNames[index];
}

int CVProfile::GetCounterValue( int index ) const
{
	return m_Counters[index];
}

const tchar *CVProfile::GetCounterNameAndValue( int index, int &val ) const
{
	val = m_Counters[index];
	return m_CounterNames[index];
}

CounterGroup_t CVProfile::GetCounterGroup( int index ) const
{
	return (CounterGroup_t)m_CounterGroups[index];
}
