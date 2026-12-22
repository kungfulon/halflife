#include "engine_common.h"
#include "model.h"
#include "client.h"
#include "r_local.h"
#include "d_iface.h"
#include "vid.h"
#include "render.h"
#include "view.h"
#include "host.h"
#include "cvar.h"
#include "conprint.h"
#include "sys.h"
#include "screen.h"
#include "chase.h"
#include "water.h"
#include "shake.h"
#include "sound.h"
#include "engine_files.h"
#include "d_local.h"

extern cvar_t r_aliasstats;
extern cvar_t snd_show;
extern cvar_t d_spriteskip;
extern cvar_t sv_cheats;

void Show( void );

void R_CheckVariables( void )
{
	static float oldbright, oldmap, oldstyle;
	static float oldFilterMode, oldFilterColorRed, oldFilterColorGreen, oldFilterColorBlue, oldFilterBrightness;

	if ( r_fullbright.value != oldbright || r_lightmap.value != oldmap || r_lightstyle.value != oldstyle )
	{
		oldbright = r_fullbright.value;
		oldmap = r_lightmap.value;
		oldstyle = r_lightstyle.value;
		D_FlushCaches();
	}

	if ( filterMode != oldFilterMode || filterColorRed != oldFilterColorRed || filterColorGreen != oldFilterColorGreen ||
		 filterColorBlue != oldFilterColorBlue || filterBrightness != oldFilterBrightness )
	{
		R_FilterSkyBox();
		oldFilterMode = filterMode;
		oldFilterColorRed = filterColorRed;
		oldFilterColorGreen = filterColorGreen;
		oldFilterColorBlue = filterColorBlue;
		oldFilterBrightness = filterBrightness;
		D_FlushCaches();
	}
}

void R_TimeRefresh_f( void );

void Show( void )
{
	VID_FlipScreen();
}

void R_TimeRefresh_f( void )
{
	int i;
	float start, stop, time;
	int startangle;

	if ( !cl.worldmodel )
	{
		Con_Printf("No map loaded\n");
		return;
	}
	if ( !sv_cheats.value )
	{
		Con_Printf("sv_cheats not enabled\n");
		return;
	}

	startangle = r_refdef.viewangles[1];
	start = Sys_FloatTime();
	for ( i = 0; i < 128; i++ )
	{
		r_refdef.viewangles[1] = i / 128.0 * 360.0;
		R_RenderView();
		VID_FlipScreen();
	}
	stop = Sys_FloatTime();
	time = stop - start;
	Con_Printf("%f seconds (%f fps)\n", time, 128 / time);
	r_refdef.viewangles[1] = startangle;
}

void R_LineGraph( int x, int y, int h )
{
	int i;
	unsigned short *dest;
	int s;

	dest = (unsigned short *)(vid.buffer + (r_refdef.vrect.y + y) * vid.rowbytes) + r_refdef.vrect.x + x;
	s = r_graphheight.value;
	if ( h > s )
		h = s;
	for ( i = 0; i < h; i++ )
	{
		dest[0] = 0xffff;
		dest[-(vid.rowbytes >> 1)] = 0x30;
		dest -= vid.rowbytes;
	}
	for ( ; i < s; i++ )
	{
		dest[0] = 0x30;
		dest[-(vid.rowbytes >> 1)] = 0x30;
		dest -= vid.rowbytes;
	}
}

void R_TimeGraph( void )
{
	static int timex;
	int a;
	static float r_time2;
	static byte r_timings[100];
	int x;

	a = (int)((r_time1 - r_time2) / 0.01);
	r_time2 = r_time1;
	r_timings[timex] = a;
	a = timex;

	if ( r_refdef.vrect.width <= 100 )
		x = r_refdef.vrect.width - 1;
	else
		x = r_refdef.vrect.width - (r_refdef.vrect.width - 100) / 2;
	do
	{
		R_LineGraph(x, r_refdef.vrect.height - 2, r_timings[a]);
		if ( x == 0 )
			break;
		x--;
		a--;
		if ( a == -1 )
			a = 99;
	} while ( a != timex );

	timex = (timex + 1) % 100;
}

void R_PrintTimes( void )
{
	float r_time2;
	float ms;

	r_time2 = Sys_FloatTime();
	ms = (r_time2 - r_time1) * 1000;
	if ( r_speeds.value > 1 )
	{
		static float s_ms;
		s_ms = (1.0 - 1.0 / r_speeds.value) * s_ms + (1.0 / r_speeds.value) * ms;
		ms = s_ms;
	}
	Con_DPrintf("%5.1f ms %3i/%3i/%3i poly %3i surf\n", ms, c_faceclip, r_polycount, r_drawnpolycount, c_surf);
	c_surf = 0;
}

void R_PrintDSpeeds( void )
{
	float ms, dp_time, r_time2, rw_time, db_time, se_time, de_time, dv_time;

	r_time2 = Sys_FloatTime();
	ms = (r_time2 - r_time1) * 1000;
	dp_time = (dp_time2 - dp_time1) * 1000;
	rw_time = (rw_time2 - rw_time1) * 1000;
	db_time = (db_time2 - db_time1) * 1000;
	se_time = (se_time2 - se_time1) * 1000;
	de_time = (de_time2 - de_time1) * 1000;
	dv_time = (dv_time2 - dv_time1) * 1000;
	Con_DPrintf("%3i %4.1fp %3iw %4.1fb %3is %4.1fe %4.1fv\n",
		(int)ms, dp_time, (int)rw_time, db_time, (int)se_time, de_time, dv_time);
}

void R_ScreenLuminance( void )
{
	float r = 0, g = 0, b = 0, a;
	unsigned short i, j;
	int count = 0;
	pixel_t *d_viewbuffer = vid.buffer;
	unsigned short *pScr;
	float scale[32];

	for ( i = 0; i < 32; i++ )
		scale[i] = pow(i / 31.0, v_gamma.value / 1.8);

	if ( d_viewbuffer )
	{
		int ha, wa;
		int min = 999999;
		int max = 0;
		unsigned short *pZ = (unsigned short *)d_pzbuffer;

		pScr = (unsigned short *)d_viewbuffer;
		for ( i = 0; i < vid.height; i++ )
		{
			for ( j = 0; j < vid.width; j++ )
			{
				if ( *pZ < 0x8000 )
				{
					if ( *pZ < min )
						min = *pZ;
					if ( *pZ > max )
						max = *pZ;
				}
				*pScr++ = *pZ++;
			}
		}
		Con_DPrintf("min %d max %d\n", min, max);
	}
}

void R_PrintAliasStats( void )
{
	Con_Printf("%3i polygon model drawn\n", r_amodels_drawn);
}

void R_TransformFrustum( void )
{
	int i;
	vec3_t v, v2;

	for ( i = 0; i < 4; i++ )
	{
		v[2] = screenedge[i].normal[2];
		v[0] = -screenedge[i].normal[0];
		v[1] = screenedge[i].normal[1];

		v2[0] = vright[0] * v[0] + vup[0] * v[1] + vpn[0] * v[2];
		v2[1] = vright[1] * v[0] + vup[1] * v[1] + vpn[1] * v[2];
		v2[2] = vright[2] * v[0] + vup[2] * v[1] + vpn[2] * v[2];

		VectorCopy(v2, view_clipplanes[i].normal);
		view_clipplanes[i].dist = DotProduct(modelorg, v2);
	}
}

void TransformVector( vec_t *in, vec_t *out )
{
	out[0] = DotProduct(in, vright);
	out[1] = DotProduct(in, vup);
	out[2] = DotProduct(in, vpn);
}

void R_SetUpFrustumIndexes( void )
{
	int i, j, *pindex;

	pindex = r_frustum_indexes;
	for ( i = 0; i < 4; i++ )
	{
		for ( j = 0; j < 3; j++ )
		{
			if ( view_clipplanes[i].normal[j] < 0 )
			{
				pindex[j] = j;
				pindex[j+3] = j+3;
			}
			else
			{
				pindex[j] = j+3;
				pindex[j+3] = j;
			}
		}
		pfrustum_indexes[i] = pindex;
		pindex += 6;
	}
}

void R_ForceCVars( qboolean mp )
{
	if ( !mp || g_bIsDedicatedServer )
		return;

	if ( r_lightmap.value != -1 )
		Cvar_DirectSet(&r_lightmap, "-1");
	if ( r_draworder.value )
		Cvar_DirectSet(&r_draworder, "0");
	if ( r_fullbright.value )
		Cvar_DirectSet(&r_fullbright, "0");
	if ( r_ambient_r.value )
		Cvar_DirectSet(&r_ambient_r, "0");
	if ( r_ambient_g.value )
		Cvar_DirectSet(&r_ambient_g, "0");
	if ( r_ambient_b.value )
		Cvar_DirectSet(&r_ambient_b, "0");
	if ( r_drawflat.value )
		Cvar_DirectSet(&r_drawflat, "0");
	if ( r_aliasstats.value )
		Cvar_DirectSet(&r_aliasstats, "0");
	if ( snd_show.value )
		Cvar_DirectSet(&snd_show, "0");
	if ( chase_active.value )
		Cvar_DirectSet(&chase_active, "0");
	if ( v_lambert.value != 1.5 )
		Cvar_DirectSet(&v_lambert, "1.5");
	if ( r_luminance.value )
		Cvar_DirectSet(&r_luminance, "0");
	if ( d_spriteskip.value )
		Cvar_DirectSet(&d_spriteskip, "0");
	if ( !sv_cheats.value && r_drawentities.value != 1 )
		Cvar_DirectSet(&r_drawentities, "1.0");
}

void R_SetupFrame( void )
{
	int edgecount, alpha;
	vrect_t vrect;
	float w, h;

	R_ForceCVars(cl.maxclients > 1);

	if ( r_numsurfs.value )
	{
		if ( surface_p - surfaces > r_maxsurfsseen )
			r_maxsurfsseen = surface_p - surfaces;
		Con_Printf("Used %d of %d surfs; %d max\n", surface_p - surfaces, surf_max - surfaces, r_maxsurfsseen);
	}

	if ( r_numedges.value )
	{
		edgecount = edge_p - r_edges;
		if ( edgecount > r_maxedgesseen )
			r_maxedgesseen = edgecount;
		Con_Printf("Used %d of %d edges; %d max\n", edgecount, r_numallocatededges, r_maxedgesseen);
	}

	r_refdef.ambientlight.r = r_ambient_r.value > 0 ? (int)r_ambient_r.value : 0;
	r_refdef.ambientlight.g = r_ambient_g.value > 0 ? (int)r_ambient_g.value : 0;
	r_refdef.ambientlight.b = r_ambient_b.value > 0 ? (int)r_ambient_b.value : 0;
	if ( !Host_IsServerActive() )
		r_draworder.value = 0;

	R_CheckVariables();
	R_AnimateLight();
	r_framecount++;
	numbtofpolys = 0;

	VectorCopy(r_refdef.vieworg, modelorg);
	VectorCopy(r_refdef.vieworg, r_origin);
	AngleVectors(r_refdef.viewangles, vpn, vright, vup);

	r_oldviewleaf = r_viewleaf;
	r_viewleaf = Mod_PointInLeaf(r_origin, cl.worldmodel);
	r_dowarpold = r_dowarp;
	r_dowarp = false;
	if ( r_waterwarp.value )
	{
		if ( r_viewleaf->contents <= CONTENTS_WATER && r_viewleaf->contents != CONTENTS_TRANSLUCENT )
			r_dowarp = true;
		if ( cl.waterlevel > 2 )
			r_dowarp = true;
	}

	alpha = V_FadeAlpha();
	if ( alpha )
	{
		r_dowarp = true;
		D_SetScreenFade(cl.sf.fader, cl.sf.fadeg, cl.sf.fadeb, alpha, !(cl.sf.fadeFlags & FFADE_MODULATE));
	}

	if ( r_dowarp != r_dowarpold || r_viewchanged || lcd_x.value )
	{
		if ( r_dowarp )
		{
			if ( vid.width <= vid.maxwarpwidth && vid.height <= vid.maxwarpheight )
			{
				vrect.x = 0;
				vrect.y = 0;
				vrect.width = vid.width;
				vrect.height = vid.height;
				R_ViewChanged(&vrect, sb_lines, vid.aspect);
			}
			else
			{
				w = vid.width;
				h = vid.height;
				if ( w > vid.maxwarpwidth )
				{
					h *= vid.maxwarpwidth / w;
					w = vid.maxwarpwidth;
				}
				if ( h > vid.maxwarpheight )
				{
					// The original assigns the height before computing this ratio.
					h = vid.maxwarpheight;
					w *= vid.maxwarpheight / h;
				}
				vrect.x = 0;
				vrect.y = 0;
				vrect.width = w;
				vrect.height = h;
				R_ViewChanged(&vrect, sb_lines * (h / vid.height), vid.aspect * (h / w) * ((float)vid.width / vid.height));
			}
		}
		else
		{
			vrect.x = 0;
			vrect.y = 0;
			vrect.width = vid.width;
			vrect.height = vid.height;
			R_ViewChanged(&vrect, sb_lines, vid.aspect);
		}
		r_viewchanged = false;
	}

	R_TransformFrustum();
	VectorCopy(vpn, base_vpn);
	VectorCopy(vright, base_vright);
	VectorCopy(vup, base_vup);
	VectorCopy(modelorg, base_modelorg);
	R_SetUpFrustumIndexes();

	r_cache_thrash = false;
	c_faceclip = 0;
	d_spanpixcount = 0;
	r_polycount = 0;
	r_drawnpolycount = 0;
	r_wholepolycount = 0;
	r_amodels_drawn = 0;
	r_outofsurfaces = 0;
	r_outofedges = 0;
	D_SetupFrame();
}
