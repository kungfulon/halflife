#ifndef CVARLATCH_H
#define CVARLATCH_H
#ifdef _WIN32
#pragma once
#endif

class CvarLatch
{
public:
	CvarLatch( const char *cvarName, const char *defaultValue = 0 );
	~CvarLatch();

private:
	char *m_cvarName;
	char *m_oldValue;
};

#endif // CVARLATCH_H
