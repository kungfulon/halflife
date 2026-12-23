/***
*
*	Copyright (c) 1996-2001, Valve LLC. All rights reserved.
*
*	This product contains software technology licensed from Id
*	Software, Inc. ("Id Technology").  Id Technology (c) 1996 Id Software, Inc.
*	All Rights Reserved.
*
*   Use, distribution, and modification of this source code and/or resulting
*   object code is restricted to non-commercial enhancements to products from
*   Valve LLC.  All other use, distribution, or modification is prohibited
*   without written permission from Valve LLC.
*
****/
/*

===== lights.cpp ========================================================

  spawn and think functions for editor-placed lights

*/

#include "extdll.h"
#include "util.h"
#include "cbase.h"

class CLight : public CPointEntity
{
public:
	virtual void	KeyValue( KeyValueData* pkvd );
	virtual void	Spawn( void );
	void	Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value );

	virtual int		Save( CSave &save );
	virtual int		Restore( CRestore &restore );

	static	TYPEDESCRIPTION m_SaveData[];

private:
	int		m_iStyle;
	int		m_iszPattern;
};
LINK_ENTITY_TO_CLASS( light, CLight );

TYPEDESCRIPTION	CLight::m_SaveData[] =
{
	DEFINE_FIELD( CLight, m_iStyle, FIELD_INTEGER ),
	DEFINE_FIELD( CLight, m_iszPattern, FIELD_STRING ),
};

IMPLEMENT_SAVERESTORE( CLight, CPointEntity );

//
// Cache user-entity-field values until spawn is called.
//
void CLight :: KeyValue( KeyValueData* pkvd)
{
	if (FStrEq(pkvd->szKeyName, "style"))
	{
		m_iStyle = atoi(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "pitch"))
	{
		pev->angles.x = atof(pkvd->szValue);
		pkvd->fHandled = TRUE;
	}
	else if (FStrEq(pkvd->szKeyName, "pattern"))
	{
		m_iszPattern = ALLOC_STRING( pkvd->szValue );
		pkvd->fHandled = TRUE;
	}
	else
	{
		CPointEntity::KeyValue( pkvd );
	}
}

/*QUAKED light (0 1 0) (-8 -8 -8) (8 8 8) LIGHT_START_OFF
Non-displayed light.
Default light value is 300
Default style is 0
If targeted, it will toggle between on or off.
*/

void CLight :: Spawn( void )
{
	if (FStringNull(pev->targetname))
	{       // inert light
		REMOVE_ENTITY(ENT(pev));
		return;
	}

	if (m_iStyle >= 32)
	{
//		CHANGE_METHOD(ENT(pev), em_use, light_use);
		if (FBitSet(pev->spawnflags, SF_LIGHT_START_OFF))
			LIGHT_STYLE(m_iStyle, "a");
		else if (m_iszPattern)
			LIGHT_STYLE(m_iStyle, (char *)STRING( m_iszPattern ));
		else
			LIGHT_STYLE(m_iStyle, "m");
	}
}

void CLight :: Use( CBaseEntity *pActivator, CBaseEntity *pCaller, USE_TYPE useType, float value )
{
	if (m_iStyle >= 32)
	{
		if ( !ShouldToggle( useType, !FBitSet(pev->spawnflags, SF_LIGHT_START_OFF) ) )
			return;

		if (FBitSet(pev->spawnflags, SF_LIGHT_START_OFF))
		{
			if (m_iszPattern)
				LIGHT_STYLE(m_iStyle, (char *)STRING( m_iszPattern ));
			else
				LIGHT_STYLE(m_iStyle, "m");
			ClearBits(pev->spawnflags, SF_LIGHT_START_OFF);
		}
		else
		{
			LIGHT_STYLE(m_iStyle, "a");
			SetBits(pev->spawnflags, SF_LIGHT_START_OFF);
		}
	}
}

//
// shut up spawn functions for new spotlights
//
LINK_ENTITY_TO_CLASS( light_spot, CLight );

class CEnvLight : public CLight
{
public:
	void	KeyValue( KeyValueData* pkvd );
	void	Spawn( void );
	virtual int Save( CSave &save );
	virtual int Restore( CRestore &restore );
	static TYPEDESCRIPTION m_SaveData[];

	float m_skycolor_r;
	float m_skycolor_g;
	float m_skycolor_b;
	float m_skyvec_x;
	float m_skyvec_y;
	float m_skyvec_z;
};

LINK_ENTITY_TO_CLASS( light_environment, CEnvLight );

TYPEDESCRIPTION CEnvLight::m_SaveData[] =
{
	DEFINE_FIELD( CEnvLight, m_skycolor_r, FIELD_FLOAT ),
	DEFINE_FIELD( CEnvLight, m_skycolor_g, FIELD_FLOAT ),
	DEFINE_FIELD( CEnvLight, m_skycolor_b, FIELD_FLOAT ),
	DEFINE_FIELD( CEnvLight, m_skyvec_x, FIELD_FLOAT ),
	DEFINE_FIELD( CEnvLight, m_skyvec_y, FIELD_FLOAT ),
	DEFINE_FIELD( CEnvLight, m_skyvec_z, FIELD_FLOAT ),
};

void CEnvLight::KeyValue( KeyValueData* pkvd )
{
	if (FStrEq(pkvd->szKeyName, "_light"))
	{
		int r, g, b, v, j;
		char szColor[64];
		j = sscanf( pkvd->szValue, "%d %d %d %d\n", &r, &g, &b, &v );
		if (j == 1)
		{
			g = b = r;
		}
		// The fourth light component isn't used. Maps must supply one or at least three.
		m_skycolor_r = pow( r / 255.0, 0.6 ) * 255;
		m_skycolor_g = pow( g / 255.0, 0.6 ) * 255;
		m_skycolor_b = pow( b / 255.0, 0.6 ) * 255;

		pkvd->fHandled = TRUE;
		sprintf( szColor, "%g", m_skycolor_r );
		CVAR_SET_STRING( "sv_skycolor_r", szColor );
		sprintf( szColor, "%g", m_skycolor_g );
		CVAR_SET_STRING( "sv_skycolor_g", szColor );
		sprintf( szColor, "%g", m_skycolor_b );
		CVAR_SET_STRING( "sv_skycolor_b", szColor );
	}
	else
	{
		CLight::KeyValue( pkvd );
	}
}

void CEnvLight :: Spawn( void )
{
	char szVector[64];
	UTIL_MakeAimVectors( pev->angles );

	m_skyvec_x = gpGlobals->v_forward.x;
	m_skyvec_y = gpGlobals->v_forward.y;
	m_skyvec_z = gpGlobals->v_forward.z;
	sprintf( szVector, "%f", m_skyvec_x );
	CVAR_SET_STRING( "sv_skyvec_x", szVector );
	sprintf( szVector, "%f", m_skyvec_y );
	CVAR_SET_STRING( "sv_skyvec_y", szVector );
	sprintf( szVector, "%f", m_skyvec_z );
	CVAR_SET_STRING( "sv_skyvec_z", szVector );

	CLight::Spawn( );
}

int CEnvLight::Save( CSave &save )
{
	if ( !CLight::Save( save ) )
		return 0;

	int status = save.WriteFields( "CEnvLight", this, m_SaveData, ARRAYSIZE(m_SaveData) );
	return status;
}

int CEnvLight::Restore( CRestore &restore )
{
	if ( !CLight::Restore( restore ) )
		return 0;

	int status = restore.ReadFields( "CEnvLight", this, m_SaveData, ARRAYSIZE(m_SaveData) );

	char szTmp[64];
	// Preserve the original i386 format mismatch. Restore passes promoted
	// color values to an integer conversion, unlike KeyValue.
	sprintf( szTmp, "%d", m_skycolor_r );
	CVAR_SET_STRING( "sv_skycolor_r", szTmp );
	sprintf( szTmp, "%d", m_skycolor_g );
	CVAR_SET_STRING( "sv_skycolor_g", szTmp );
	sprintf( szTmp, "%d", m_skycolor_b );
	CVAR_SET_STRING( "sv_skycolor_b", szTmp );
	sprintf( szTmp, "%f", m_skyvec_x );
	CVAR_SET_STRING( "sv_skyvec_x", szTmp );
	sprintf( szTmp, "%f", m_skyvec_y );
	CVAR_SET_STRING( "sv_skyvec_y", szTmp );
	sprintf( szTmp, "%f", m_skyvec_z );
	CVAR_SET_STRING( "sv_skyvec_z", szTmp );

	return status;
}
