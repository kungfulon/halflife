#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "hostage.h"
#include "hostage_localnav.h"

#define MAX_LOCAL_NODES 100
#define LOCAL_NODE_SIZE 26.0f

// Only the lazy sprite precache survives in this build's navigation diagnostics.
void CONSOLE_ECHO( char *pszMsg, ... )
{
	va_list argptr;
	char szStr[1024];
}

void CONSOLE_ECHO_LOGGED( char *pszMsg, ... )
{
	va_list argptr;
	char szStr[1024];
}

void UTIL_DrawBeamPoints( Vector vecStart, Vector vecEnd, int iLifetime, byte bRed, byte bGreen, byte bBlue )
{
	static short iSprite = PRECACHE_MODEL( "sprites/smoke.spr" );
}

float CLocalNav::s_flStepSize;

EHANDLE CLocalNav::queue[20];
int CLocalNav::qptr;
int CLocalNav::tot_inqueue;
float CLocalNav::nodeval;
float CLocalNav::flNextCvarCheck;
float CLocalNav::flLastThinkTime;

EHANDLE CLocalNav::hostages[20];
int CLocalNav::tot_hostages;

CLocalNav::CLocalNav( CHostage *pOwner )
{
	m_pOwner = pOwner;
	m_pTargetEnt = NULL;
	m_nodeArr = new localnode_t[MAX_LOCAL_NODES];
	s_flStepSize = CVAR_GET_FLOAT( "sv_stepsize" );

	if ( tot_hostages < (int)ARRAYSIZE( hostages ) )
	{
		hostages[tot_hostages] = pOwner;
		++tot_hostages;
	}
}

CLocalNav::~CLocalNav( void )
{
	delete [] m_nodeArr;
}

node_index_t CLocalNav::AddNode( node_index_t nindexParent, Vector &vecLoc, int offsetX, int offsetY, byte bDepth )
{
	localnode_t *nodeNew;
	if ( m_nindexAvailableNode == MAX_LOCAL_NODES )
		return -1;

	nodeNew = GetNode( m_nindexAvailableNode );
	nodeNew->vecLoc = vecLoc;
	nodeNew->offsetX = offsetX;
	nodeNew->offsetY = offsetY;
	nodeNew->bDepth = bDepth;
	nodeNew->fSearched = FALSE;
	nodeNew->nindexParent = nindexParent;

	return m_nindexAvailableNode++;
}

inline localnode_t *CLocalNav::GetNode( node_index_t nindex )
{
	return &m_nodeArr[nindex];
}

node_index_t CLocalNav::NodeExists( int offsetX, int offsetY )
{
	node_index_t nindexCurrent;
	localnode_t *nodeCurrent;

	nindexCurrent = m_nindexAvailableNode;
	nodeCurrent = GetNode( nindexCurrent );
	while ( nindexCurrent-- != 0 )
	{
		--nodeCurrent;
		if ( nodeCurrent->offsetX == offsetX && nodeCurrent->offsetY == offsetY )
			return nindexCurrent;
	}
	return -1;
}

void CLocalNav::AddPathNodes( node_index_t nindexSource, int fNoMonsters )
{
	AddPathNode( nindexSource, 1, 0, fNoMonsters );
	AddPathNode( nindexSource, -1, 0, fNoMonsters );
	AddPathNode( nindexSource, 0, 1, fNoMonsters );
	AddPathNode( nindexSource, 0, -1, fNoMonsters );
	AddPathNode( nindexSource, 1, 1, fNoMonsters );
	AddPathNode( nindexSource, 1, -1, fNoMonsters );
	AddPathNode( nindexSource, -1, 1, fNoMonsters );
	AddPathNode( nindexSource, -1, -1, fNoMonsters );
}

void CLocalNav::AddPathNode( node_index_t nindexSource, int offsetX, int offsetY, int fNoMonsters )
{
	int bDepth;
	Vector vecSource;
	Vector vecDest;
	int offsetXAbs;
	int offsetYAbs;

	if ( nindexSource == -1 )
	{
		vecSource = m_vecStartingLoc;
		vecDest = vecSource + Vector( offsetX * LOCAL_NODE_SIZE, offsetY * LOCAL_NODE_SIZE, 0 );
		bDepth = 1;
		offsetXAbs = offsetX;
		offsetYAbs = offsetY;
	}
	else
	{
		localnode_t *nodeSource;
		localnode_t *nodeCurrent;
		node_index_t nindexCurrent;

		nodeSource = GetNode( nindexSource );
		offsetXAbs = nodeSource->offsetX + offsetX;
		offsetYAbs = nodeSource->offsetY + offsetY;

		if ( NodeExists( offsetXAbs, offsetYAbs ) != -1 )
			return;

		vecSource = nodeSource->vecLoc;
		vecDest = vecSource + Vector( offsetX * LOCAL_NODE_SIZE, offsetY * LOCAL_NODE_SIZE, 0 );

		nindexCurrent = m_nindexAvailableNode;
		nodeCurrent = &m_nodeArr[nindexCurrent];
		while ( nindexCurrent-- != 0 )
		{
			--nodeCurrent;
			if ( (nodeCurrent->offsetX - offsetXAbs) * (nodeCurrent->offsetX - offsetXAbs < 0 ? -1 : 1) > 1 )
				continue;
			if ( (nodeCurrent->offsetY - offsetYAbs) * (nodeCurrent->offsetY - offsetYAbs < 0 ? -1 : 1) > 1 )
				continue;

			if ( PathTraversable( nodeCurrent->vecLoc, vecDest, fNoMonsters ) )
			{
				nodeSource = nodeCurrent;
				nindexSource = nindexCurrent;
			}
		}

		vecSource = nodeSource->vecLoc;
		bDepth = nodeSource->bDepth + 1;
	}

	if ( PathTraversable( vecSource, vecDest, fNoMonsters ) )
		AddNode( nindexSource, vecDest, offsetXAbs, offsetYAbs, bDepth );
}

node_index_t CLocalNav::GetBestNode( Vector &vecOrigin, Vector &vecDest )
{
	node_index_t nindexCurrent;
	localnode_t *nodeCurrent;
	node_index_t nindexBest = -1;
	float flBestVal = 1000000;

	for ( nindexCurrent = 0, nodeCurrent = m_nodeArr; nindexCurrent < m_nindexAvailableNode; ++nindexCurrent, ++nodeCurrent )
	{
		float flCurrentVal;
		float flDistFromStart;
		float flDistToDest;
		float flZDiff;

		if ( nodeCurrent->fSearched == TRUE )
			continue;

		flDistFromStart = (float)nodeCurrent->bDepth * LOCAL_NODE_SIZE;
		flDistToDest = (nodeCurrent->vecLoc - vecDest).Length();
		flZDiff = nodeCurrent->vecLoc.z - vecDest.z;
		flZDiff *= flZDiff < 0 ? -1 : 1;
		flCurrentVal = flZDiff > s_flStepSize ? 1.25f : 1.0f;
		flCurrentVal *= (flDistFromStart + flDistToDest);
		if ( flCurrentVal < flBestVal )
		{
			nindexBest = nindexCurrent;
			flBestVal = flCurrentVal;
		}
	}

	return nindexBest;
}

int CLocalNav::SetupPathNodes( node_index_t nindex, Vector *vecNodes, int fNoMonsters )
{
	node_index_t nCurrentIndex = nindex;
	int nNodeCount = 0;
	while ( nCurrentIndex != -1 )
	{
		localnode_t *nodeCurrent = GetNode( nCurrentIndex );
		Vector vecCurrentLoc;
		vecCurrentLoc = nodeCurrent->vecLoc;
		vecNodes[nNodeCount++] = vecCurrentLoc;
		nCurrentIndex = nodeCurrent->nindexParent;
	}
	return nNodeCount;
}

int CLocalNav::GetFurthestTraversableNode( Vector &vecStartingLoc, Vector *vecNodes, int nTotalNodes, int fNoMonsters )
{
	for ( int nCount = 0; nCount < nTotalNodes; ++nCount )
	{
		if ( PathTraversable( vecStartingLoc, vecNodes[nCount], fNoMonsters ) )
			return nCount;
	}
	return -1;
}

node_index_t CLocalNav::FindPath( Vector &vecStart, Vector &vecDest, float flTargetRadius, int fNoMonsters )
{
	node_index_t nIndexBest;

	nIndexBest = FindDirectPath( vecStart, vecDest, flTargetRadius, fNoMonsters );
	if ( nIndexBest == -1 )
	{
		m_vecStartingLoc = vecStart;
		m_nindexAvailableNode = 0;

		AddPathNodes( -1, fNoMonsters );
		nIndexBest = GetBestNode( vecStart, vecDest );
		while ( nIndexBest != -1 )
		{
			localnode_t *node;
			Vector vecNodeLoc;
			float flDistToDest;

			node = GetNode( nIndexBest );
			node->fSearched = TRUE;
			vecNodeLoc = node->vecLoc;
			flDistToDest = (vecDest - vecNodeLoc).Length2D();

			if ( flDistToDest <= flTargetRadius )
				break;
			if ( flDistToDest <= LOCAL_NODE_SIZE )
				break;

			if ( flDistToDest - flTargetRadius > (MAX_LOCAL_NODES - m_nindexAvailableNode) * LOCAL_NODE_SIZE )
			{
				nIndexBest = -1;
				break;
			}

			if ( m_nindexAvailableNode == MAX_LOCAL_NODES )
			{
				nIndexBest = -1;
				break;
			}

			AddPathNodes( nIndexBest, fNoMonsters );
			nIndexBest = GetBestNode( vecNodeLoc, vecDest );
		}

		if ( m_nindexAvailableNode <= 10 )
			nodeval += 2;
		else if ( m_nindexAvailableNode <= 20 )
			nodeval += 4;
		else if ( m_nindexAvailableNode <= 30 )
			nodeval += 8;
		else if ( m_nindexAvailableNode <= 40 )
			nodeval += 13;
		else if ( m_nindexAvailableNode <= 50 )
			nodeval += 19;
		else if ( m_nindexAvailableNode <= 60 )
			nodeval += 26;
		else if ( m_nindexAvailableNode <= 70 )
			nodeval += 34;
		else if ( m_nindexAvailableNode <= 80 )
			nodeval += 43;
		else if ( m_nindexAvailableNode <= 90 )
			nodeval += 53;
		else if ( m_nindexAvailableNode <= 100 )
			nodeval += 64;
		else if ( m_nindexAvailableNode <= 110 )
			nodeval += 76;
		else if ( m_nindexAvailableNode <= 120 )
			nodeval += 89;
		else if ( m_nindexAvailableNode <= 130 )
			nodeval += 103;
		else if ( m_nindexAvailableNode <= 140 )
			nodeval += 118;
		else if ( m_nindexAvailableNode <= 150 )
			nodeval += 134;
		else if ( m_nindexAvailableNode <= 160 )
			nodeval += 151;
		else
			nodeval += 169;
	}

	return nIndexBest;
}

node_index_t CLocalNav::FindDirectPath( Vector &vecStart, Vector &vecDest, float flTargetRadius, int fNoMonsters )
{
	Vector vecActualDest;
	Vector vecPathDir;
	Vector vecNodeLoc;
	node_index_t nindexLast = -1;

	vecPathDir = (vecDest - vecStart).Normalize();
	vecActualDest = vecDest - vecPathDir * flTargetRadius;

	if ( !PathTraversable( vecStart, vecActualDest, fNoMonsters ) )
		return -1;

	m_nindexAvailableNode = 0;
	vecNodeLoc = vecStart;
	while ( (vecNodeLoc - vecActualDest).Length2D() >= LOCAL_NODE_SIZE )
	{
		node_index_t nindexCurrent;
		vecNodeLoc = vecNodeLoc + vecPathDir * LOCAL_NODE_SIZE;

		nindexCurrent = AddNode( nindexLast, vecNodeLoc, 0, 0, 0 );
		if ( nindexCurrent == -1 )
			break;
		nindexLast = nindexCurrent;
	}
	return nindexLast;
}

BOOL CLocalNav::PathClear( Vector &vecOrigin, Vector &vecDest, int fNoMonsters, TraceResult &tr )
{
	TRACE_MONSTER_HULL( m_pOwner->edict(), vecOrigin, vecDest, fNoMonsters, m_pOwner->edict(), &tr );
	if ( tr.fStartSolid )
		return FALSE;
	if ( tr.flFraction == 1 )
		return TRUE;
	if ( tr.pHit == m_pTargetEnt )
	{
		m_fTargetEntHit = TRUE;
		return TRUE;
	}
	return FALSE;
}

int CLocalNav::PathTraversable( Vector &vecSource, Vector &vecDest, int fNoMonsters )
{
	TraceResult tr;
	Vector vecSrcTmp;
	Vector vecDestTmp;
	Vector vecDir;
	float flTotal;
	int retval = 0;

	vecSrcTmp = vecSource;
	vecDir = (vecDest - vecSource).Normalize();
	vecDir.z = 0;
	flTotal = (vecDest - vecSource).Length2D();

	while ( flTotal > 1 )
	{
		BOOL fProgressThisTime = FALSE;
		Vector vecSrcThisTime;
		vecSrcThisTime = vecSrcTmp;

		if ( flTotal < s_flStepSize )
			vecDestTmp = vecDest;
		else
			vecDestTmp = vecSrcTmp + vecDir * s_flStepSize;

		m_fTargetEntHit = FALSE;
		if ( PathClear( vecSrcTmp, vecDestTmp, fNoMonsters, tr ) )
		{
			vecDestTmp = tr.vecEndPos;
			fProgressThisTime = TRUE;
			if ( !retval )
				retval = 1;
		}
		else
		{
			if ( tr.fStartSolid )
				return 0;
			if ( !fNoMonsters && tr.pHit )
			{
				if ( VARS( tr.pHit )->classname && FClassnameIs( VARS( tr.pHit ), "monster_hostage" ) )
					return 0;
			}

			vecSrcTmp = tr.vecEndPos;
			if ( tr.vecPlaneNormal.z > 0.7 )
			{
				if ( SlopeTraversable( vecSrcTmp, vecDestTmp, fNoMonsters, tr ) )
				{
					fProgressThisTime = TRUE;
					if ( !retval )
						retval = 1;
				}
			}
			else
			{
				if ( StepTraversable( vecSrcTmp, vecDestTmp, fNoMonsters, tr ) )
				{
					fProgressThisTime = TRUE;
					if ( !retval )
						retval = 2;
				}
				else if ( StepJumpable( vecSrcTmp, vecDestTmp, fNoMonsters, tr ) )
				{
					fProgressThisTime = TRUE;
					if ( !retval )
						retval = 3;
				}
			}
		}

		if ( !fProgressThisTime )
			return 0;

		Vector vecDropDest;
		vecDropDest = vecDestTmp;
		vecDropDest.z -= 300;

		if ( PathClear( vecDestTmp, vecDropDest, fNoMonsters, tr ) )
			return 0;

		if ( !tr.fStartSolid )
			vecDestTmp = tr.vecEndPos;

		vecSrcTmp = vecDestTmp;
		if ( m_fTargetEntHit )
		{
			flTotal = 0;
		}
		else
		{
			flTotal = (vecDest - vecSrcTmp).Length2D();
		}
	}

	// The original only initializes the temporary destination inside the loop.
	vecDest = vecDestTmp;
	return retval;
}

BOOL CLocalNav::SlopeTraversable( Vector &vecSource, Vector &vecDest, int fNoMonsters, TraceResult &tr )
{
	Vector vecSlopeEnd;
	Vector vecDown;

	vecSlopeEnd = vecDest;
	vecSlopeEnd.z = vecSource.z + tan( (90 - UTIL_VecToAngles( tr.vecPlaneNormal ).x) * M_PI / 180 ) * (vecDest - vecSource).Length2D();

	if ( !PathClear( vecSource, vecSlopeEnd, fNoMonsters, tr ) )
	{
		if ( tr.fStartSolid )
			return FALSE;
		if ( (tr.vecEndPos - vecSource).Length2D() < 1 )
			return FALSE;
	}

	vecSlopeEnd = tr.vecEndPos;
	vecDown = vecSlopeEnd;
	vecDown.z -= s_flStepSize;
	if ( !PathClear( vecSlopeEnd, vecDown, fNoMonsters, tr ) )
	{
		if ( tr.fStartSolid )
			vecDest = vecSlopeEnd;
		else
			vecDest = tr.vecEndPos;
	}
	else
		vecDest = tr.vecEndPos;

	return TRUE;
}

BOOL CLocalNav::LadderTraversable( Vector &vecSource, Vector &vecDest, int fNoMonsters, TraceResult &tr )
{
	Vector vecLadderStart;
	Vector vecLadderDest;

	vecLadderStart = tr.vecEndPos;
	vecLadderDest = vecLadderStart;
	vecLadderDest.z += LOCAL_NODE_SIZE;

	if ( !PathClear( vecLadderStart, vecLadderDest, fNoMonsters, tr ) )
	{
		if ( tr.fStartSolid )
			return FALSE;
		if ( (tr.vecEndPos - vecLadderStart).Length() < 1 )
			return FALSE;
	}

	vecLadderStart = tr.vecEndPos;
	vecDest.z = vecLadderStart.z;
	return PathTraversable( vecLadderStart, vecDest, fNoMonsters );
}

BOOL CLocalNav::StepTraversable( Vector &vecSource, Vector &vecDest, int fNoMonsters, TraceResult &tr )
{
	Vector vecStepStart;
	Vector vecStepDest;
	BOOL fFwdTrace;
	float flFwdFraction;

	vecStepStart = vecSource;
	vecStepStart.z += s_flStepSize;
	vecStepDest = vecDest;
	vecStepDest.z = vecStepStart.z;

	fFwdTrace = PathClear( vecStepStart, vecStepDest, fNoMonsters, tr );
	flFwdFraction = tr.flFraction;
	if ( !fFwdTrace )
	{
		if ( tr.fStartSolid )
			return FALSE;
		if ( (tr.vecEndPos - vecStepStart).Length() < 1 )
			return FALSE;
	}

	vecStepStart = tr.vecEndPos;
	vecStepDest = vecStepStart;
	vecStepDest.z -= s_flStepSize;

	if ( !PathClear( vecStepStart, vecStepDest, fNoMonsters, tr ) && tr.fStartSolid )
		vecDest = vecStepStart;
	else
		vecDest = tr.vecEndPos;

	return TRUE;
}

BOOL CLocalNav::StepJumpable( Vector &vecSource, Vector &vecDest, int fNoMonsters, TraceResult &tr )
{
	Vector vecStepStart;
	Vector vecStepDest;
	BOOL fFwdTrace;
	float flFwdFraction;
	float flJumpHeight = s_flStepSize + 1;
	BOOL fJumpClear = FALSE;
	edict_t *hit = NULL;

	vecStepStart = vecSource;
	vecStepStart.z += flJumpHeight;
	while ( flJumpHeight < 40 )
	{
		vecStepDest = vecDest;
		vecStepDest.z = vecStepStart.z;

		fFwdTrace = PathClear( vecStepStart, vecStepDest, fNoMonsters, tr );
		flFwdFraction = tr.flFraction;
		if ( !fFwdTrace )
		{
			if ( tr.fStartSolid )
				break;
			if ( (tr.vecEndPos - vecStepStart).Length2D() < 1 )
			{
				flJumpHeight += 10;
				vecStepStart.z += 10;
				continue;
			}
		}

		fJumpClear = TRUE;
		break;
	}

	if ( !fJumpClear )
		return FALSE;

	vecStepStart = tr.vecEndPos;
	vecStepDest = vecStepStart;
	vecStepDest.z -= s_flStepSize;

	if ( !PathClear( vecStepStart, vecStepDest, fNoMonsters, tr ) && tr.fStartSolid )
		vecDest = vecStepStart;
	else
		vecDest = tr.vecEndPos;

	return TRUE;
}

BOOL CLocalNav::LadderHit( Vector &vecSource, Vector &vecDest, TraceResult &tr )
{
	Vector vecFwd;
	Vector vecRight;
	Vector vecUp;

	UTIL_MakeVectorsPrivate( UTIL_VecToAngles( -tr.vecPlaneNormal ), vecFwd, vecRight, vecUp );

	if ( UTIL_PointContents( tr.vecEndPos + vecFwd * 15 + vecUp * 36 ) == CONTENTS_LADDER )
		return TRUE;
	if ( UTIL_PointContents( tr.vecEndPos + vecFwd * 15 - vecUp * 36 ) == CONTENTS_LADDER )
		return TRUE;
	if ( UTIL_PointContents( tr.vecEndPos + vecFwd * 15 + vecRight * 16 + vecUp * 36 ) == CONTENTS_LADDER )
		return TRUE;
	if ( UTIL_PointContents( tr.vecEndPos + vecFwd * 15 - vecRight * 16 + vecUp * 36 ) == CONTENTS_LADDER )
		return TRUE;
	if ( UTIL_PointContents( tr.vecEndPos + vecFwd * 15 + vecRight * 16 - vecUp * 36 ) == CONTENTS_LADDER )
		return TRUE;
	if ( UTIL_PointContents( tr.vecEndPos + vecFwd * 15 - vecRight * 16 - vecUp * 36 ) == CONTENTS_LADDER )
		return TRUE;
	return FALSE;
}

void CLocalNav::Think( void )
{
	float flElapsedTime;
	EHANDLE hCallback;
	if ( gpGlobals->time >= flNextCvarCheck )
	{
		flNextCvarCheck = gpGlobals->time + 1;
		s_flStepSize = CVAR_GET_FLOAT( "sv_stepsize" );
	}

	flElapsedTime = gpGlobals->time - flLastThinkTime;
	flLastThinkTime = gpGlobals->time;

	HostagePrethink();

	nodeval -= flElapsedTime * 250;
	if ( nodeval < 0 )
		nodeval = 0;
	if ( nodeval > 50 )
		return;

	if ( !tot_inqueue )
		return;

	hCallback = NULL;
	hCallback = queue[qptr];
	while ( !hCallback && tot_inqueue > 0 )
	{
		if ( ++qptr == 20 )
			qptr = 0;
		if ( --tot_inqueue == 0 )
		{
			hCallback = NULL;
			break;
		}
		hCallback = queue[qptr];
	}

	if ( hCallback )
	{
		CHostage *pHostage = GetClassPtr( (CHostage *)hCallback->pev );
		if ( ++qptr == 20 )
			qptr = 0;
		--tot_inqueue;
		pHostage->NavReady();
	}
}

void CLocalNav::RequestNav( CHostage *pCaller )
{
	if ( nodeval <= 50 && !tot_inqueue )
	{
		pCaller->NavReady();
		return;
	}

	if ( tot_inqueue < 20 )
	{
		int curr = qptr;
		int found = FALSE;
		for ( int i = 0; i < tot_inqueue; ++i )
		{
			CHostage *pQueueItem = GetClassPtr( (CHostage *)queue[curr]->pev );
			if ( pQueueItem == pCaller )
			{
				found = TRUE;
				break;
			}

			if ( ++curr == 20 )
				curr = 0;
		}

		if ( !found )
		{
			queue[curr] = pCaller;
			++tot_inqueue;
		}
	}
}

void CLocalNav::Reset( void )
{
	flNextCvarCheck = 0;
	flLastThinkTime = 0;
	tot_inqueue = 0;
	nodeval = 0;
	qptr = 0;
	tot_hostages = 0;
}

void CLocalNav::HostagePrethink( void )
{
	int iCount;

	for ( iCount = 0; iCount < tot_hostages; ++iCount )
	{
		if ( hostages[iCount] )
			GetClassPtr( (CHostage *)hostages[iCount]->pev )->PreThink();
	}
}
