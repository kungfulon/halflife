#ifndef NODES_H
#define NODES_H

#define bits_NODE_LAND ( 1 << 0 )

class CLink
{
public:
	entvars_t *m_pLinkEnt;
};

class CGraph
{
public:
	BOOL m_fGraphPresent;
	BOOL m_fGraphPointersSet;
	int m_cLinks;
	CLink *m_pLinkPool;

	void InitGraph( void );
	int AllocNodes( void );
	int CheckNODFile(char *);
	int FLoadGraph(char *);
	int FSetGraphPointers( void );
	void ShowNodeConnections(int);
	int FindNearestNode(const Vector &, CBaseEntity *);
	int FindNearestNode(const Vector &, int);
};

extern CGraph WorldGraph;

#endif // NODES_H
