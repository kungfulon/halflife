#include <tier0/platform.h>
#include <tier0/dbg.h>
#include <string.h>

static bool cpuid( unsigned long function, unsigned long &out_eax, unsigned long &out_ebx, unsigned long &out_ecx,
    unsigned long &out_edx )
{
	// Preserve the caller's EBX while returning the CPUID result in ESI.
	__asm__( "movl %%ebx, %%esi\n\tcpuid\n\txchgl %%esi, %%ebx"
	         : "=a"( out_eax ), "=S"( out_ebx ), "=c"( out_ecx ), "=d"( out_edx )
	         : "a"( function ) );
	return true;
}
extern uint64 CalculateCPUFreq();

static int64 CalculateClockSpeed()
{
	int64 freq = CalculateCPUFreq();
	if ( !freq )
		Error( "Unable to determine CPU Frequency\n" );
	return freq;
}
bool CheckMMXTechnology()
{
	unsigned long eax, ebx, edx, unused;
	if ( !cpuid( 1, eax, ebx, unused, edx ) )
		return false;
	return ( edx & ( 1UL << 23 ) ) != 0;
}

bool CheckSSETechnology()
{
	unsigned long eax, ebx, edx, unused;
	if ( !cpuid( 1, eax, ebx, unused, edx ) )
		return false;
	return ( edx & ( 1UL << 25 ) ) != 0;
}

bool CheckSSE2Technology()
{
	unsigned long eax, ebx, edx, unused;
	if ( !cpuid( 1, eax, ebx, unused, edx ) )
		return false;
	return ( edx & ( 1UL << 26 ) ) != 0;
}

bool Check3DNowTechnology()
{
	unsigned long eax, unused;
	if ( !cpuid( 0x80000000, eax, unused, unused, unused ) )
		return false;
	if ( eax > 0x80000000 )
	{
		if ( !cpuid( 0x80000001, unused, unused, unused, eax ) )
			return false;
		return ( eax & 0x80000000 ) != 0;
	}
	return false;
}

bool CheckCMOVTechnology()
{
	unsigned long eax, ebx, edx, unused;
	if ( !cpuid( 1, eax, ebx, unused, edx ) )
		return false;
	return ( edx & ( 1UL << 15 ) ) != 0;
}

bool CheckFCMOVTechnology()
{
	unsigned long eax, ebx, edx, unused;
	if ( !cpuid( 1, eax, ebx, unused, edx ) )
		return false;
	return ( edx & ( 1UL << 16 ) ) != 0;
}

bool CheckRDTSCTechnology()
{
	unsigned long eax, ebx, edx, unused;
	if ( !cpuid( 1, eax, ebx, unused, edx ) )
		return false;
	return ( edx & ( 1UL << 4 ) ) != 0;
}

const tchar *GetProcessorVendorId()
{
	unsigned long unused, VendorIDRegisters[3];
	static tchar VendorID[13];
	memset( VendorID, 0, sizeof( VendorID ) );
	if ( cpuid( 0, unused, VendorIDRegisters[0], VendorIDRegisters[2], VendorIDRegisters[1] ) )
		memcpy( VendorID, VendorIDRegisters, 12 );
	return VendorID;
}

const CPUInformation &GetCPUInformation()
{
	static CPUInformation pi;
	if ( pi.m_Size == sizeof( pi ) )
		return pi;
	memset( &pi, 0, sizeof( pi ) );
	pi.m_Size = sizeof( pi );
	pi.m_Speed = CalculateClockSpeed();
	pi.m_nPhysicalProcessors = 1;
	pi.m_nLogicalProcessors = 1;
	pi.m_bRDTSC = CheckRDTSCTechnology();
	pi.m_bCMOV = CheckCMOVTechnology();
	pi.m_bFCMOV = CheckFCMOVTechnology();
	pi.m_bMMX = CheckMMXTechnology();
	pi.m_bSSE = CheckSSETechnology();
	pi.m_bSSE2 = CheckSSE2Technology();
	pi.m_b3DNow = Check3DNowTechnology();
	pi.m_szProcessorID = (tchar *)GetProcessorVendorId();
	return pi;
}
