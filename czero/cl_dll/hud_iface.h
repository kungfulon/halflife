//========= Copyright © 1996-2002, Valve LLC, All rights reserved. ============
//
// Purpose:
//
// $NoKeywords: $
//=============================================================================

#if !defined( HUD_IFACEH )
#define HUD_IFACEH
#pragma once

typedef int (*pfnUserMsgHook)(const char *pszName, int iSize, void *pbuf);
#include "../../common/compiler.h"
#include "wrect.h"
#include "../engine/cdll_int.h"
#ifdef _WIN32
#include "../../common/compiler.h"
#endif
extern cl_enginefunc_t gEngfuncs;

#endif
