#ifndef TRACEINIT_H
#define TRACEINIT_H

void TraceInit( const char *i, const char *s, int listnum = 0 );
void TraceShutdown( const char *s, int listnum = 0 );

#define TRACEINIT( init, shutdown ) \
	do { TraceInit( #init, #shutdown ); init; } while ( 0 )
#define TRACESHUTDOWN( shutdown ) \
	do { TraceShutdown( #shutdown ); shutdown; } while ( 0 )

#endif // TRACEINIT_H
