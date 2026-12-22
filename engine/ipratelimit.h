#ifndef IPRATELIMIT_H
#define IPRATELIMIT_H

#include "netadr.h"
#include "utlrbtree.h"

class CIPRateLimit
{
public:
	CIPRateLimit();
	~CIPRateLimit();
	bool CheckIP( netadr_t adr );

private:
	enum
	{
		MAX_TREE_SIZE = 512,
		START_TREE_SIZE = 256,
		FLUSH_TIMEOUT = 120
	};
	typedef int ip_t;
	struct iprate_s
	{
		ip_t ip;
		long lastTime;
		int count;
	};
	static bool LessIP( const iprate_s &lhs, const iprate_s &rhs );
	CUtlRBTree<iprate_s, int> m_IPTree;
	int m_iGlobalCount;
	long m_lLastTime;
};

#endif // IPRATELIMIT_H
