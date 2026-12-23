#ifndef HOSTAGE_LOCALNAV_H
#define HOSTAGE_LOCALNAV_H

class CHostage;

void UTIL_DrawBeamPoints( Vector vecStart, Vector vecEnd, int iLifetime, byte bRed, byte bGreen, byte bBlue );

typedef int node_index_t;

struct localnode_s
{
	Vector vecLoc;
	int offsetX;
	int offsetY;
	byte bDepth;
	BOOL fSearched;
	node_index_t nindexParent;

	localnode_s( void ) {}
};

typedef localnode_s localnode_t;

class CLocalNav
{
public:
	static float s_flStepSize;

private:
	CHostage *m_pOwner;
	edict_t *m_pTargetEnt;
	BOOL m_fTargetEntHit;
	localnode_t *m_nodeArr;
	node_index_t m_nindexAvailableNode;
	Vector m_vecStartingLoc;
	static EHANDLE queue[20];
	static int qptr;
	static int tot_inqueue;
	static float nodeval;
	static float flNextCvarCheck;
	static float flLastThinkTime;
	static EHANDLE hostages[20];
	static int tot_hostages;

public:
	CLocalNav(CHostage *);
	virtual ~CLocalNav( void );
	void SetTargetEnt( CBaseEntity *pTarget )
	{
		if ( pTarget )
			m_pTargetEnt = pTarget->edict();
		else
			m_pTargetEnt = NULL;
	}
	node_index_t FindPath(Vector &, Vector &, float, int);
	int SetupPathNodes(node_index_t, Vector *, int);
	int GetFurthestTraversableNode(Vector &, Vector *, int, int);
	int PathTraversable(Vector &, Vector &, int);
	BOOL PathClear(Vector &, Vector &, int, TraceResult &);
	BOOL PathClear(Vector &, Vector &, int);
	static void Think( void );
	void RequestNav(CHostage *);
	static void Reset( void );

private:
	static void HostagePrethink( void );
	node_index_t AddNode(node_index_t, Vector &, int, int, byte);
	localnode_t *GetNode( node_index_t nindex );
	node_index_t NodeExists(int, int);
	void AddPathNodes(node_index_t, int);
	void AddPathNode(node_index_t, int, int, int);
	node_index_t GetBestNode(Vector &, Vector &);
	BOOL SlopeTraversable(Vector &, Vector &, int, TraceResult &);
	BOOL LadderTraversable(Vector &, Vector &, int, TraceResult &);
	BOOL StepTraversable(Vector &, Vector &, int, TraceResult &);
	BOOL StepJumpable(Vector &, Vector &, int, TraceResult &);
	node_index_t FindDirectPath(Vector &, Vector &, float, int);
	BOOL LadderHit(Vector &, Vector &, TraceResult &);
};

#endif // HOSTAGE_LOCALNAV_H
