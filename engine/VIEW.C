#include "engine_common.h"
#include "client.h"
#include "client_api.h"
#ifdef SW_ENGINE
#include "server.h"
#include "pr_dlls.h"
#include "host.h"
#include "mem.h"
#include "zone.h"
#include "conprint.h"
#else
#include "server_internal.h"
#include "pmove.h"
#endif
#include "sound.h"
#include "render.h"
#include "vid.h"
#include "console.h"
#include "screen.h"
#ifdef SW_ENGINE
#include "cmd.h"
#include "cvar.h"
#else
#include "cmd_internal.h"
#include "cvar_internal.h"
#endif
#include "usermsg.h"
#include "draw.h"
#include "view.h"
#ifdef SW_ENGINE
extern cvar_t r_ambient_r, r_ambient_g, r_ambient_b;
void R_PushDlights( void );
#else
#include "GLQUAKE.H"
#endif
#include "cl_demo.h"
#include "chase.h"
#include <math.h>

extern qboolean con_forcedup;

extern int g_bIsCStrike;
void ClientDLL_CalcRefdef( struct ref_params_s *pparams );
#ifndef SW_ENGINE
void R_RenderView( void );
#endif

float v_lambert1 = 1.4953241f;
cvar_t lcd_x = { "lcd_x", "0" };
cvar_t lcd_yaw = { "lcd_yaw", "0" };
cvar_t v_dark = { "v_dark", "0" };
cvar_t v_lambert = { "lambert", "1.5" };
cvar_t crosshair = { "crosshair", "0", FCVAR_ARCHIVE };
cvar_t v_gamma = { "gamma", "2.2", FCVAR_ARCHIVE };
cvar_t v_brightness = { "brightness", "0.0", FCVAR_ARCHIVE };
cvar_t v_lightgamma = { "lightgamma", "2.5" };
cvar_t v_texgamma = { "texgamma", "2.0" };
cvar_t v_direct = { "direct", "0.9" };
byte texgammatable[256];
int lightgammatable[1024];
int lineargammatable[1024];
int screengammatable[1024];
#ifndef SW_ENGINE
byte ramps[3][256];
float v_blend[4];
#endif
vec3_t r_soundOrigin = { 0 };
vec3_t r_playerViewportAngles = { 0 };
static vec3_t forward;
static vec3_t right;
static vec3_t up;
struct
{
	float time;
	float duration;
	float amplitude;
	float frequency;
	float nextShake;
	vec3_t offset;
	float angle;
	vec3_t appliedOffset;
	float appliedAngle;
} gVShake;

void FilterLightParams( void )
{
	if ( g_bIsCStrike )
	{
		Cvar_DirectSet( &v_lightgamma, "2.5" );
		Cvar_DirectSet( &v_texgamma, "2.0" );
	}
	if ( Host_GetMaxClients() > 1 && v_brightness.value > 2 )
		Cvar_DirectSet( &v_brightness, "2.0" );
	if ( v_gamma.value < 1.8 )
		Cvar_DirectSet( &v_gamma, "1.8" );
	else if ( v_gamma.value > 3.0 )
		Cvar_DirectSet( &v_gamma, "3.0" );
	if ( v_texgamma.value < 1.8 )
		Cvar_DirectSet( &v_texgamma, "1.8" );
	else if ( v_texgamma.value > 3.0 )
		Cvar_DirectSet( &v_texgamma, "3.0" );
	if ( v_lightgamma.value < 1.8 )
		Cvar_DirectSet( &v_lightgamma, "1.8" );
	else if ( v_lightgamma.value > 3.0 )
		Cvar_DirectSet( &v_lightgamma, "3.0" );
	if ( v_brightness.value < 0 )
		Cvar_DirectSet( &v_brightness, "0.0" );
	else if ( v_brightness.value > 100.0 )
		Cvar_DirectSet( &v_brightness, "100.0" );
}

void BuildGammaTable( float g )
{
	int i, inf;
	float g1, g2, g3;

	if ( !g )
		g1 = 0.4f;
	else
		g1 = 1.0 / g;
	g2 = g1 * v_texgamma.value;
	if ( v_brightness.value <= 0 )
		g3 = 0.125;
	else if ( v_brightness.value > 1 )
		g3 = 0.05;
	else
		g3 = 0.125 - v_brightness.value * v_brightness.value * 0.075;

	for ( i = 0; i < 256; i++ )
	{
		inf = 255 * pow( i / 255.0, g2 );
		if ( inf < 0 )
			inf = 0;
		if ( inf > 255 )
			inf = 255;
		texgammatable[i] = inf;
	}
	for ( i = 0; i < 1024; i++ )
	{
		float f = pow( i / 1023.0, v_lightgamma.value );
		if ( v_brightness.value > 1 )
			f *= v_brightness.value;
		if ( f <= g3 )
			f = f / g3 * 0.125;
		else
			f = (f - g3) / (1.0 - g3) * 0.875 + 0.125;
		inf = 1023 * pow( f, g1 );
		if ( inf < 0 )
			inf = 0;
		if ( inf > 1023 )
			inf = 1023;
		lightgammatable[i] = inf;
	}
	for ( i = 0; i < 1024; i++ )
	{
		lineargammatable[i] = 1023.0 * pow( i / 1023.0, v_gamma.value );
		screengammatable[i] = 1023.0 * pow( i / 1023.0, 1.0 / v_gamma.value );
	}
}

qboolean V_CheckGamma( void )
{
	static float oldgammavalue, oldlightgamma, oldtexgamma, oldbrightness, ambientr, ambientg, ambientb;

	FilterLightParams();
	if ( v_gamma.value == oldgammavalue && v_lightgamma.value == oldlightgamma &&
		v_texgamma.value == oldtexgamma && v_brightness.value == oldbrightness
#ifdef SW_ENGINE
		&& r_ambient_r.value == ambientr && r_ambient_g.value == ambientg && r_ambient_b.value == ambientb
#endif
		)
		return false;

	BuildGammaTable( v_gamma.value );
	oldgammavalue = v_gamma.value;
	oldlightgamma = v_lightgamma.value;
	oldtexgamma = v_texgamma.value;
	oldbrightness = v_brightness.value;
#ifdef SW_ENGINE
	ambientr = r_ambient_r.value;
	ambientg = r_ambient_g.value;
	ambientb = r_ambient_b.value;
#endif
	D_FlushCaches();
	vid.recalc_refdef = 1;
	return true;
}

#ifdef SW_ENGINE
void V_UpdatePalette( void )
{
	V_CheckGamma();
}
#else
void V_CalcBlend( void )
{
	float r, g, b, a;

	r = g = b = a = 0;
	v_blend[0] = r;
	v_blend[1] = g;
	v_blend[2] = b;
	v_blend[3] = a;
}

void V_UpdatePalette( void )
{
	int i;
	qboolean newFlag;
	float r, g, b, a;
	int ir, ig, ib;
	qboolean force;

	force = V_CheckGamma();
	newFlag = force;
	if ( !newFlag )
		return;
	V_CalcBlend();
	a = v_blend[3];
	r = 255 * v_blend[0] * a;
	g = 255 * v_blend[1] * a;
	b = 255 * v_blend[2] * a;
	a = 1 - a;
	for ( i = 0; i < 256; i++ )
	{
		ir = i * a + r;
		ig = i * a + g;
		ib = i * a + b;
		if ( ir > 255 )
			ir = 255;
		if ( ig > 255 )
			ig = 255;
		if ( ib > 255 )
			ib = 255;
		ramps[0][i] = texgammatable[ir];
		ramps[1][i] = texgammatable[ig];
		ramps[2][i] = texgammatable[ib];
	}
}
#endif

void V_SetRefParams( ref_params_t *pparams )
{
	Q_memset( pparams, 0, sizeof( *pparams ) );
	VectorCopy( r_refdef.vieworg, pparams->vieworg );
	VectorCopy( r_refdef.viewangles, pparams->viewangles );
	VectorCopy( forward, pparams->forward );
	VectorCopy( right, pparams->right );
	VectorCopy( up, pparams->up );
	pparams->time = cl.time;
	pparams->frametime = (float)host_frametime;
	pparams->intermission = cl.intermission != 0;
	pparams->paused = cl.paused != 0;
	pparams->spectator = cls.spectator != 0;
	pparams->onground = cl.onground != -1;
	pparams->waterlevel = cl.waterlevel;
	VectorCopy( cl.simvel, pparams->simvel );
	VectorCopy( cl.simorg, pparams->simorg );
	VectorCopy( cl.viewheight, pparams->viewheight );
	pparams->idealpitch = cl.idealpitch;
	VectorCopy( cl.viewangles, pparams->cl_viewangles );
	pparams->health = cl.stats[STAT_HEALTH];
	VectorCopy( cl.crosshairangle, pparams->crosshairangle );
	pparams->viewsize = scr_viewsize.value;
	VectorCopy( cl.punchangle, pparams->punchangle );
	pparams->maxclients = cl.maxclients;
	pparams->viewentity = cl.viewentity;
	pparams->playernum = cl.playernum;
	pparams->max_entities = cl.max_edicts;
	pparams->demoplayback = cls.demoplayback;
	pparams->cmd = &cl.cmd;
	pparams->movevars = &movevars;
#ifndef SW_ENGINE
	pparams->hardware = 1;
#endif
	pparams->smoothing = cl.pushmsec;
	pparams->viewport[0] = 0;
	pparams->viewport[1] = 0;
	pparams->viewport[2] = vid.width;
	pparams->viewport[3] = vid.height;
	pparams->nextView = 0;
	pparams->onlyClientDraw = 0;
}

void V_GetRefParams( ref_params_t *pparams )
{
	VectorCopy( pparams->vieworg, r_refdef.vieworg );
	VectorCopy( pparams->viewangles, r_refdef.viewangles );
	VectorCopy( pparams->forward, forward );
	VectorCopy( pparams->right, right );
	VectorCopy( pparams->up, up );
	VectorCopy( pparams->simvel, cl.simvel );
	VectorCopy( pparams->simorg, cl.simorg );
	VectorCopy( pparams->cl_viewangles, cl.viewangles );
	VectorCopy( pparams->crosshairangle, cl.crosshairangle );
	VectorCopy( pparams->punchangle, cl.punchangle );
	VectorCopy( pparams->viewheight, cl.viewheight );
#ifndef SW_ENGINE
	r_refdef.vrect.x = pparams->viewport[0];
	r_refdef.vrect.y = pparams->viewport[1];
	r_refdef.vrect.width = pparams->viewport[2];
	r_refdef.vrect.height = pparams->viewport[3];
#endif
	r_refdef.onlyClientDraws = pparams->onlyClientDraw;
}

void V_RenderView( void )
{
	ref_params_t rp;
	cl_entity_t *view;
	int viewnum = 0;

	r_soundOrigin[0] = r_soundOrigin[1] = r_soundOrigin[2] = 0;
	r_playerViewportAngles[0] = r_playerViewportAngles[1] = r_playerViewportAngles[2] = 0;
	if ( con_forcedup || cls.state != ca_active || cls.signon != 2 )
		return;
	view = &cl.viewent;
	view->model = CL_GetModelByIndex( cl.stats[STAT_WEAPON] );
	view->curstate.modelindex = cl.stats[STAT_WEAPON];
	view->curstate.frame = 0;
	view->curstate.colormap = 0;
	view->index = cl.playernum + 1;
	V_SetRefParams( &rp );
	do
	{
		ClientDLL_CalcRefdef( &rp );
		if ( !viewnum )
		{
			if ( !cls.demoplayback )
				CL_SetDemoViewInfo( &rp, view->origin, cl.stats[STAT_WEAPON] );
			if ( cls.demoplayback && !cls.spectator )
			{
				vec3_t angles;
				CL_GetDemoViewInfo( &rp, view->origin, &cl.stats[STAT_WEAPON] );
				VectorCopy( rp.viewangles, angles );
				angles[0] = -angles[0];
				VectorCopy( angles, view->angles );
				VectorCopy( angles, view->curstate.angles );
				VectorCopy( angles, view->latched.prevangles );
				rp.nextView = 0;
			}
		}
		V_GetRefParams( &rp );
		if ( rp.intermission )
			view->model = NULL;
		else if ( !rp.paused && chase_active.value )
			Chase_Update();
		R_PushDlights();
#ifndef SW_ENGINE
		if ( !viewnum && r_refdef.onlyClientDraws )
		{
			qglClearColor( 0, 0, 0, 0 );
			qglClear( GL_COLOR_BUFFER_BIT );
		}

#endif
		if ( !lcd_x.value )
			R_RenderView();
		else
		{
			int i;
			vid.rowbytes <<= 1;
			vid.aspect *= 0.5;
			r_refdef.viewangles[1] -= lcd_yaw.value;
			for ( i = 0; i < 3; ++i )
				r_refdef.vieworg[i] -= rp.right[i] * lcd_x.value;
			R_RenderView();
			vid.buffer += vid.rowbytes >> 1;
			R_PushDlights();
			r_refdef.viewangles[1] += 2 * lcd_yaw.value;
			for ( i = 0; i < 3; ++i )
				r_refdef.vieworg[i] += 2 * rp.right[i] * lcd_x.value;
			R_RenderView();
			r_refdef.vrect.height <<= 1;
			vid.buffer -= vid.rowbytes >> 1;
			vid.rowbytes >>= 1;
			vid.aspect *= 2;
		}
		if ( !rp.onlyClientDraw )
		{
			VectorCopy( r_origin, r_soundOrigin );
			VectorCopy( rp.viewangles, r_playerViewportAngles );
		}
#ifdef SW_ENGINE
	} while ( 0 );
#else
		viewnum++;
	} while ( rp.nextView );
#endif
}

void V_CalcShake( void )
{
	float frametime;
	int i;
	float fraction, freq;

	RecEngV_CalcShake();
	if ( cl.time > gVShake.time || gVShake.duration <= 0 || gVShake.amplitude <= 0 || gVShake.frequency <= 0 )
	{
		if ( gVShake.time )
		{
			gVShake.time = 0;
			VectorClear( gVShake.appliedOffset );
			gVShake.appliedAngle = 0;
		}
		return;
	}
	frametime = cl.time - cl.oldtime;
	if ( cl.time > gVShake.nextShake )
	{
		gVShake.nextShake = cl.time + gVShake.duration / gVShake.frequency;
		for ( i = 0; i < 3; ++i )
			gVShake.offset[i] = RandomFloat( -gVShake.amplitude, gVShake.amplitude );
		gVShake.angle = RandomFloat( -gVShake.amplitude * 0.25, gVShake.amplitude * 0.25 );
	}
	fraction = (cl.time - gVShake.time) / gVShake.duration;
	if ( fraction )
		freq = gVShake.frequency / fraction * gVShake.frequency;
	else
		freq = 0;
	fraction *= fraction;
	fraction *= sin( cl.time * freq );
	for ( i = 0; i < 3; i++ )
		gVShake.appliedOffset[i] = gVShake.offset[i] * fraction;
	gVShake.appliedAngle = gVShake.angle * fraction;
	gVShake.amplitude -= frametime / (gVShake.duration * gVShake.frequency) * gVShake.amplitude;
}

void V_ApplyShake( float *origin, float *angles, float factor )
{
	RecEngV_ApplyShake( origin, angles, factor );
	if ( origin )
		VectorMA( origin, factor, gVShake.appliedOffset, origin );
	if ( angles )
		angles[2] += gVShake.appliedAngle * factor;
}

int V_ScreenShake( const char *pszName, int iSize, void *pbuf )
{
	ScreenShake *pShake = pbuf;
	float amplitude;
	gVShake.duration = pShake->duration * (1.0 / 4096);
	gVShake.time = cl.time + gVShake.duration;
	amplitude = pShake->amplitude * (1.0 / 4096);
	if ( amplitude > gVShake.amplitude )
		gVShake.amplitude = amplitude;
	gVShake.frequency = pShake->frequency * (1.0 / 256);
	gVShake.nextShake = 0;
	return 1;
}

int V_ScreenFade( const char *pszName, int iSize, void *pbuf )
{
	float flScale = 4096;
	ScreenFade *pFade = pbuf;

	if ( !pFade )
		return 1;
	if ( pFade->fadeFlags & FFADE_LONGFADE )
		flScale = 256;

	cl.sf.fadeEnd = pFade->duration * (1.0 / flScale);
	cl.sf.fadeReset = pFade->holdTime * (1.0 / flScale);
	cl.sf.fader = pFade->r;
	cl.sf.fadeg = pFade->g;
	cl.sf.fadeb = pFade->b;
	cl.sf.fadealpha = pFade->a;
	cl.sf.fadeFlags = pFade->fadeFlags;
	cl.sf.fadeSpeed = 0;
	if ( pFade->duration )
	{
		if ( pFade->fadeFlags & FFADE_OUT )
		{
			if ( cl.sf.fadeEnd )
				cl.sf.fadeSpeed = -(float)cl.sf.fadealpha / cl.sf.fadeEnd;
			cl.sf.fadeEnd += cl.time;
			cl.sf.fadeTotalEnd = cl.sf.fadeEnd;
			cl.sf.fadeReset += cl.sf.fadeEnd;
		}
		else
		{
			if ( cl.sf.fadeEnd )
				cl.sf.fadeSpeed = (float)cl.sf.fadealpha / cl.sf.fadeEnd;
			cl.sf.fadeReset += cl.time;
			cl.sf.fadeEnd += cl.sf.fadeReset;
		}
	}
	return 1;
}

int V_FadeAlpha( void )
{
	int alpha;

	if ( cl.time > cl.sf.fadeReset && cl.time > cl.sf.fadeEnd && !(cl.sf.fadeFlags & FFADE_STAYOUT) )
		return 0;
	if ( cl.sf.fadeFlags & FFADE_STAYOUT )
	{
		if ( (cl.sf.fadeFlags & FFADE_OUT) && cl.sf.fadeTotalEnd > cl.time )
			alpha = cl.sf.fadealpha + cl.sf.fadeSpeed * (cl.sf.fadeTotalEnd - cl.time);
		else
		{
			cl.sf.fadeEnd = cl.time + 0.1;
			alpha = cl.sf.fadealpha;
		}
	}
	else if ( cl.sf.fadeFlags & FFADE_OUT )
		alpha = cl.sf.fadealpha + cl.sf.fadeSpeed * (cl.sf.fadeEnd - cl.time);
	else
		alpha = cl.sf.fadeSpeed * (cl.sf.fadeEnd - cl.time);
	if ( alpha > cl.sf.fadealpha )
		alpha = cl.sf.fadealpha;
	else if ( alpha < 0 )
		alpha = 0;
	return alpha;
}

void V_Init( void )
{
	Cvar_RegisterVariable( &v_dark );
	Cvar_RegisterVariable( &crosshair );
	Cvar_RegisterVariable( &v_gamma );
	Cvar_RegisterVariable( &v_lightgamma );
	Cvar_RegisterVariable( &v_texgamma );
	Cvar_RegisterVariable( &v_brightness );
	Cvar_RegisterVariable( &v_lambert );
	Cvar_RegisterVariable( &v_direct );
	BuildGammaTable( 2.5 );
}

void V_InitLevel( void )
{
	Q_memset( &gVShake, 0, sizeof( gVShake ) );
	if ( v_dark.value )
	{
		cl.sf.fader = cl.sf.fadeg = cl.sf.fadeb = 0;
		cl.sf.fadeReset = cl.time + 5;
		cl.sf.fadealpha = 255;
		cl.sf.fadeFlags = 0;
		cl.sf.fadeSpeed = 51;
		cl.sf.fadeEnd = cl.sf.fadeReset + 5;
		Cvar_DirectSet( &v_dark, "0" );
	}
	else
	{
		cl.sf.fadeSpeed = 0;
		cl.sf.fadeEnd = 0;
		cl.sf.fadeReset = 0;
		cl.sf.fadealpha = 0;
		cl.sf.fader = cl.sf.fadeg = cl.sf.fadeb = 0;
		cl.sf.fadeFlags = 0;
	}
}
