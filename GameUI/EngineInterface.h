#ifndef ENGINEINTERFACE_H
#define ENGINEINTERFACE_H
#ifdef _WIN32
#pragma once
#endif

#include "../common/compiler.h"
#include "util_vector.h"
#include "mathlib.h"
#include "wrect.h"

typedef int (*pfnUserMsgHook)( const char *pszName, int iSize, void *pbuf );

#include "cdll_int.h"
#ifdef _WIN32
#include "../common/compiler.h"
#endif
#include "igameuifuncs.h"

extern cl_enginefunc_t gEngfuncs;
extern cl_enginefunc_t *engine;
extern IGameUIFuncs *gameuifuncs;

#endif // ENGINEINTERFACE_H
