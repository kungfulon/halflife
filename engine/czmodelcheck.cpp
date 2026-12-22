#include "quakedef.h"

qboolean IsCZPlayerModel( uint32 crc, const char *filename )
{
	if ( !filename )
		return false;

	switch ( crc )
	{
	case 0x29FE156C:
	case 0xC37369F6:
		return !stricmp( filename, "models/player/leet/leet.mdl" );

	case 0x35AC6FED:
	case 0x1AAA3360:
		return !stricmp( filename, "models/player/gign/gign.mdl" );

	case 0x72DB74E4:
	case 0x02B95E5F:
		return !stricmp( filename, "models/player/vip/vip.mdl" );

	case 0x0DA8922A:
	case 0x56DD2D02:
		return !stricmp( filename, "models/player/gsg9/gsg9.mdl" );

	case 0x1B6C4115:
	case 0x1F3CD80B:
		return !stricmp( filename, "models/player/guerilla/guerilla.mdl" );

	case 0x4986827B:
	case 0xA37D8680:
		return !stricmp( filename, "models/player/arctic/arctic.mdl" );

	case 0x270FB2D7:
	case 0xEC43F76D:
		return !stricmp( filename, "models/player/terror/terror.mdl" );

	case 0x068168DB:
	case 0xC7F0DBF3:
		return !stricmp( filename, "models/player/urban/urban.mdl" );

	case 0x43E67FF3:
	case 0xF141AE3F:
		return !stricmp( filename, "models/player/sas/sas.mdl" );

	case 0x3BCAA016:
		return !stricmp( filename, "models/player/militia/militia.mdl" );

	case 0x27FB4D2F:
		return !stricmp( filename, "models/player/spetsnaz/spetsnaz.mdl" );

	default:
		return false;
	}
}
