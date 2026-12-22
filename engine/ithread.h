#ifndef HL_ENGINE_ITHREAD_H
#define HL_ENGINE_ITHREAD_H


class CCDAudio;
typedef void (CCDAudio::*vfunc)( int, int );

class IThread
{
public:
	virtual ~IThread( void ) {}
	virtual bool Init( void ) = 0;
	virtual bool Shutdown( void ) = 0;
	virtual bool AddThreadItem( vfunc pfn, int param1 = 0, int param2 = 0 ) = 0;
};

extern IThread *thread;

#endif // HL_ENGINE_ITHREAD_H
