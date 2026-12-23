/***
*
*	Copyright (c) 1996-2002, Valve LLC. All rights reserved.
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
#include "hud.h"
#include "cl_util.h"
#include "entity_state.h"
#include "cl_entity.h"
#include "com_model.h"
#include "triangleapi.h"
#include "pm_defs.h"
#include "event_api.h"
#include "r_efx.h"
#include "r_studioint.h"
#include "effects/e_effectclasses.h"

bool UTIL_CheckForWater( Vector startPos, Vector endPos, Vector &waterLevel )
{
	if ( gEngfuncs.PM_PointContents( startPos, NULL ) == CONTENTS_WATER )
		return false;

	float diff = startPos.z - endPos.z;
	Vector midPos = startPos;
	Vector vecDir = (endPos - startPos).Normalize();
	midPos = midPos + vecDir;

	while ( diff > 1 )
	{
		if ( gEngfuncs.PM_PointContents( midPos, NULL ) == CONTENTS_WATER )
		{
			waterLevel = midPos;
			return true;
		}
		midPos = midPos + vecDir;
		diff = midPos.z - endPos.z;
	}
	return false;
}
