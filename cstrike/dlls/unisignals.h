#ifndef UNISIGNALS_H
#define UNISIGNALS_H

#define SIGNAL_BUY (1 << 0)
#define SIGNAL_BOMB (1 << 1)
#define SIGNAL_RESCUE (1 << 2)
#define SIGNAL_ESCAPE (1 << 3)
#define SIGNAL_VIPSAFETY (1 << 4)

class CUnifiedSignals
{
	int m_flSignal;
	int m_flState;

public:
	CUnifiedSignals( void ) : m_flSignal( 0 ), m_flState( 0 ) { }
	int Update( void )
	{
		int old = m_flState;
		m_flState = m_flSignal;
		m_flSignal = 0;
		return old ^ m_flState;
	}
	void Signal( int flSignal ) { m_flSignal |= flSignal; }
	int GetState( void ) { return m_flState; }
};

#endif // UNISIGNALS_H
