#include "quakedef.h"
#include "d_iface.h"
#include "vid.h"
#include "render.h"
#include "client_api.h"
#include "pr_dlls.h"
#include "cvar.h"
#include "sys.h"
#include "conprint.h"
#include "zone.h"
#include "mem.h"
#include "sound.h"
#include "view.h"
#include "screen.h"
#include "r_triangle.h"
#include "r_part.h"
#include "r_trans.h"
#include "cl_tent.h"
#include "chase.h"
#include "cl_spectator.h"
#include "cshift.h"
#include "r_studio.h"
#include "cmd.h"
#include "engine_color.h"
#include "water.h"

extern BOOL gHasMMXTechnology;
void R_DrawInitLut( void );
void R_TimeRefresh_f( void );
void LoadBMP8( FileHandle_t hFile, byte **pPalette, int *nPalette, byte **pImage, int *nWidth, int *nHeight );
void ClientDLL_DrawNormalTriangles( void );
int ClientDLL_IsThirdPerson( void );

void *colormap;
vec3_t viewlightvec;
alight_t r_viewlighting;
float r_time1;
int r_numallocatededges;
qboolean r_drawpolys;
qboolean r_drawculledpolys;
qboolean r_worldpolysbacktofront;
qboolean r_recursiveaffinetriangles = true;
int r_pixbytes = 1;
float r_aliasuvscale = 1;
int r_outofsurfaces;
int r_outofedges;
qboolean r_dowarp;
qboolean r_dowarpold;
qboolean r_viewchanged;
int numbtofpolys;
btofpoly_t *pbtofpolys;
mvertex_t *r_pcurrentvertbase;
int c_surf;
int r_maxsurfsseen;
int r_maxedgesseen;
int r_cnumsurfs;
qboolean r_surfsonstack;
int r_clipflags;
byte *r_warpbuffer = NULL;
byte *r_stack_start;
qboolean r_fov_greater_than_90;
vec3_t vup;
vec3_t base_vup;
vec3_t vpn;
vec3_t base_vpn;
vec3_t vright;
vec3_t base_vright;
vec3_t r_origin;
refdef_t r_refdef;
float xcenter;
float ycenter;
float xscale;
float yscale;
float xscaleinv;
float yscaleinv;
float xscaleshrink;
float yscaleshrink;
float aliasxscale;
float aliasyscale;
float aliasxcenter;
float aliasycenter;
int screenwidth;
float pixelAspect;
float screenAspect;
float verticalFieldOfView;
float xOrigin;
float yOrigin;
mplane_t screenedge[4];
int r_framecount = 1;
int r_visframecount;
int d_spanpixcount;
int r_polycount;
int r_drawnpolycount;
int r_wholepolycount;
char viewmodname[257];
int modcount;
int *pfrustum_indexes[4];
int r_frustum_indexes[24];
mleaf_t *r_viewleaf;
mleaf_t *r_oldviewleaf;
texture_t *r_notexture_mip;
float r_aliastransition;
float r_resfudge;
int d_lightstylevalue[256];
float dp_time1;
float dp_time2;
float db_time1;
float db_time2;
float rw_time1;
float rw_time2;
float se_time1;
float se_time2;
float de_time1;
float de_time2;
float dv_time1;
float dv_time2;
extern cvar_t r_cachestudio;
extern cvar_t r_cullsequencebox;
cvar_t r_bmodelinterp = { "r_bmodelinterp", "1" };
cvar_t r_draworder = { "r_draworder", "0", 64 };
cvar_t r_speeds = { "r_speeds", "0" };
cvar_t r_timegraph = { "r_timegraph", "0" };
cvar_t r_graphheight = { "r_graphheight", "10" };
cvar_t r_luminance = { "r_luminance", "0" };
cvar_t r_waterwarp = { "r_waterwarp", "1" };
cvar_t r_fullbright = { "r_fullbright", "0", 64 };
cvar_t r_decals = { "r_decals", "4096" };
cvar_t sp_decals = { "sp_decals", "4096", 1 };
cvar_t mp_decals = { "mp_decals", "300", 1 };
cvar_t r_lightmap = { "r_lightmap", "-1" };
cvar_t r_lightstyle = { "r_lightstyle", "-1" };
cvar_t r_drawentities = { "r_drawentities", "1" };
cvar_t r_drawviewmodel = { "r_drawviewmodel", "1" };
cvar_t r_aliasstats = { "r_polymodelstats", "0", 64 };
cvar_t r_dspeeds = { "r_dspeeds", "0" };
cvar_t r_drawflat = { "r_drawflat", "0", 64 };
cvar_t r_ambient_r = { "r_ambient_r", "0", 64 };
cvar_t r_ambient_g = { "r_ambient_g", "0", 64 };
cvar_t r_ambient_b = { "r_ambient_b", "0", 64 };
cvar_t r_reportsurfout = { "r_reportsurfout", "1" };
cvar_t r_reportedgeout = { "r_reportedgeout", "1" };
cvar_t r_maxsurfs = { "r_maxsurfs", "0" };
cvar_t r_numsurfs = { "r_numsurfs", "0" };
cvar_t r_maxedges = { "r_maxedges", "0" };
cvar_t r_numedges = { "r_numedges", "0" };
cvar_t r_aliastransbase = { "r_aliastransbase", "200" };
cvar_t r_aliastransadj = { "r_aliastransadj", "100" };
cvar_t r_mmx = { "r_mmx", "0" };
cvar_t r_traceglow = { "r_traceglow", "0" };
cvar_t r_wadtextures = { "r_wadtextures", "0" };
cvar_t r_glowshellfreq = { "r_glowshellfreq", "2.2" };
cvar_t gl_widescreen_yfov = { "gl_widescreen_yfov", "1", 1 };
cvar_t r_prefertexturefiltering = { "r_prefertexturefiltering", "1", 1 };
cvar_t gl_use_shaders = { "gl_use_shaders", "1", 1 };
cvar_t gl_lowlatency = { "gl_lowlatency", "0", 1 };
cvar_t gl_lowlatency_minslop_ms = { "gl_lowlatency_minslop_ms", "2", 1 };
cvar_t gl_lowlatency_maxslop_ms = { "gl_lowlatency_maxslop_ms", "5", 1 };
qboolean filterMode = false;
float filterColorRed = 1;
float filterColorGreen = 1;
float filterColorBlue = 1;
float filterBrightness = 1;
extern float scr_fov_value;

void R_InitTextures( void )
{
	int x, y, m;
	byte *dest;

	// A checkerboard at each mip level for missing textures.
	r_notexture_mip = Hunk_AllocName( sizeof( texture_t ) + 16*16 + 8*8 + 4*4 + 2*2, "notexture" );
	r_notexture_mip->width = r_notexture_mip->height = 16;
	r_notexture_mip->offsets[0] = sizeof( texture_t );
	r_notexture_mip->offsets[1] = sizeof( texture_t ) + 16*16;
	r_notexture_mip->offsets[2] = sizeof( texture_t ) + 16*16 + 8*8;
	r_notexture_mip->offsets[3] = sizeof( texture_t ) + 16*16 + 8*8 + 4*4;

	for ( m = 0; m < 4; m++ )
	{
		dest = (byte *)r_notexture_mip + r_notexture_mip->offsets[m];
		for ( y = 0; y < ( 16 >> m ); y++ )
			for ( x = 0; x < ( 16 >> m ); x++ )
				if ( ( y < ( 8 >> m ) ) ^ ( x < ( 8 >> m ) ) )
					*dest++ = 0;
				else
					*dest++ = 255;
	}
}


void R_Init( void )
{
	int dummy;

	r_stack_start = (byte *)&dummy;
	Cmd_AddCommandWithFlags( "timerefresh", R_TimeRefresh_f, 16 );
	Cmd_AddCommand( "pointfile", R_ReadPointFile_f );
	Cvar_RegisterVariable( &r_luminance );
	Cvar_RegisterVariable( &r_ambient_r );
	Cvar_RegisterVariable( &r_ambient_b );
	Cvar_RegisterVariable( &r_ambient_g );
	Cvar_RegisterVariable( &r_aliastransbase );
	Cvar_RegisterVariable( &r_aliastransadj );
	Cvar_RegisterVariable( &r_mmx );
	Cvar_RegisterVariable( &r_cachestudio );
	Cvar_RegisterVariable( &r_cullsequencebox );
	Cvar_RegisterVariable( &r_traceglow );
	Cvar_RegisterVariable( &r_maxsurfs );
	Cvar_RegisterVariable( &r_numsurfs );
	Cvar_RegisterVariable( &r_maxedges );
	Cvar_RegisterVariable( &r_numedges );
	Cvar_RegisterVariable( &r_bmodelinterp );
	Cvar_RegisterVariable( &r_draworder );
	Cvar_RegisterVariable( &r_waterwarp );
	Cvar_RegisterVariable( &r_fullbright );
	Cvar_RegisterVariable( &r_decals );
	Cvar_RegisterVariable( &sp_decals );
	Cvar_RegisterVariable( &mp_decals );
	Cvar_SetValue( "r_decals", 4096.0 );
	Cvar_RegisterVariable( &r_lightmap );
	Cvar_RegisterVariable( &r_lightstyle );
	Cvar_RegisterVariable( &r_drawentities );
	Cvar_RegisterVariable( &r_drawviewmodel );
	Cvar_RegisterVariable( &r_speeds );
	Cvar_RegisterVariable( &r_timegraph );
	Cvar_RegisterVariable( &r_graphheight );
	Cvar_RegisterVariable( &r_drawflat );
	Cvar_RegisterVariable( &r_aliasstats );
	Cvar_RegisterVariable( &r_dspeeds );
	Cvar_RegisterVariable( &r_reportsurfout );
	Cvar_RegisterVariable( &r_reportedgeout );
	Cvar_RegisterVariable( &r_wadtextures );
	Cvar_RegisterVariable( &r_glowshellfreq );
	Cvar_RegisterVariable( &gl_widescreen_yfov );
	Cvar_RegisterVariable( &r_prefertexturefiltering );
	Cvar_RegisterVariable( &gl_use_shaders );
	Cvar_RegisterVariable( &gl_lowlatency );
	Cvar_RegisterVariable( &gl_lowlatency_minslop_ms );
	Cvar_RegisterVariable( &gl_lowlatency_maxslop_ms );
	Cvar_SetValue( "r_mmx", gHasMMXTechnology );
	Cvar_SetValue( "r_maxedges", NUMSTACKEDGES );
	Cvar_SetValue( "r_maxsurfs", NUMSTACKSURFACES );

	view_clipplanes[0].leftedge = 1;
	view_clipplanes[1].rightedge = 1;
	view_clipplanes[1].leftedge = view_clipplanes[2].leftedge = view_clipplanes[3].leftedge = 0;
	view_clipplanes[0].rightedge = view_clipplanes[2].rightedge = view_clipplanes[3].rightedge = 0;
	r_refdef.xOrigin = 0.5;
	r_refdef.yOrigin = 0.5;
	R_InitParticles();
	D_Init();
	R_DrawInitLut();
}

void R_NewMap( void )
{
	int i;

	for ( i = 0; i < cl.worldmodel->numleafs; i++ )
		cl.worldmodel->leafs[i].efrags = NULL;
	r_viewleaf = NULL;
	R_ClearParticles();
	R_DecalInit();
	V_InitLevel();

	r_cnumsurfs = r_maxsurfs.value;
	if ( r_cnumsurfs <= NUMSTACKSURFACES )
		r_cnumsurfs = NUMSTACKSURFACES;
	if ( r_cnumsurfs > NUMSTACKSURFACES )
	{
		surfaces = Hunk_AllocName( r_cnumsurfs * sizeof( surf_t ), "surfaces" );
		surface_p = surfaces;
		surf_max = &surfaces[r_cnumsurfs];
		r_surfsonstack = false;
		surfaces--;
	}
	else
	{
		r_surfsonstack = true;
	}
	r_maxedgesseen = 0;
	r_maxsurfsseen = 0;

	r_numallocatededges = r_maxedges.value;
	if ( r_numallocatededges < NUMSTACKEDGES )
		r_numallocatededges = NUMSTACKEDGES;
	if ( r_numallocatededges <= NUMSTACKEDGES )
		auxedges = NULL;
	else
		auxedges = Hunk_AllocName( r_numallocatededges * sizeof( edge_t ), "edges" );
	r_dowarpold = false;
	r_viewchanged = false;
	{
		vrect_t vrect;
		vrect.x = 0;
		vrect.y = 0;
		vrect.width = vid.width;
		vrect.height = vid.height;
		R_ViewChanged( &vrect, sb_lines, vid.aspect );
	}
	R_LoadSkys();
}

void R_SetVrect( vrect_t *pvrectin, vrect_t *pvrect, int lineadj )
{
	int h;
	float size;

	size = scr_viewsize.value;
	if ( size > 100 )
		size = 100;
	if ( cl.intermission )
	{
		size = 100;
		lineadj = 0;
	}
	size /= 100;
	h = pvrectin->height - lineadj;
	pvrect->width = pvrectin->width * size;
	if ( pvrect->width < 96 )
	{
		size = 96.0 / pvrectin->width;
		pvrect->width = 96;
	}
	pvrect->width &= ~7;
	pvrect->height = pvrectin->height * size;
	if ( pvrect->height > pvrectin->height - lineadj )
		pvrect->height = pvrectin->height - lineadj;
	pvrect->height &= ~1;
	pvrect->x = (pvrectin->width - pvrect->width) / 2;
	pvrect->y = (h - pvrect->height) / 2;
	if ( lcd_x.value )
	{
		pvrect->y >>= 1;
		pvrect->height >>= 1;
	}
}

float ScaleFOVByWidthRatio( float fovDegrees, float ratio )
{
	float halfAngleRadians, retDegrees, t;
	halfAngleRadians = fovDegrees * (M_PI / 360.0);
	ratio *= 0.75f;
	t = tan( halfAngleRadians ) * ratio;
	retDegrees = atan( t ) * (180.0 / M_PI);
	return retDegrees * 2;
}

void R_ViewChanged( vrect_t *pvrect, int lineadj, float aspect )
{
	int i;
	float res_scale;

	r_viewchanged = true;
	R_SetVrect( pvrect, &r_refdef.vrect, lineadj );
	pixelAspect = aspect;
	screenAspect = r_refdef.vrect.width * pixelAspect / r_refdef.vrect.height;
	r_refdef.horizontalFieldOfView = 2 * tan( scr_fov_value / 360.0f * M_PI );
	if ( gl_widescreen_yfov.value && screenAspect > 1.5 )
		r_refdef.horizontalFieldOfView = 2 * ScaleFOVByWidthRatio( r_refdef.horizontalFieldOfView * 0.5, screenAspect );

	r_refdef.fvrectx = r_refdef.vrect.x;
	r_refdef.fvrectx_adj = r_refdef.fvrectx - 0.5;
	r_refdef.vrect_x_adj_shift20 = (r_refdef.vrect.x << 20) + (1 << 19) - 1;
	r_refdef.fvrecty = r_refdef.vrect.y;
	r_refdef.fvrecty_adj = r_refdef.fvrecty - 0.5;
	r_refdef.vrectright = r_refdef.vrect.x + r_refdef.vrect.width;
	r_refdef.vrectright_adj_shift20 = (r_refdef.vrectright << 20) + (1 << 19) - 1;
	r_refdef.fvrectright = r_refdef.vrectright;
	r_refdef.fvrectright_adj = r_refdef.fvrectright - 0.5;
	r_refdef.vrectrightedge = r_refdef.fvrectright - 0.99;
	r_refdef.vrectbottom = r_refdef.vrect.y + r_refdef.vrect.height;
	r_refdef.fvrectbottom = r_refdef.vrectbottom;
	r_refdef.fvrectbottom_adj = r_refdef.fvrectbottom - 0.5;

	r_refdef.aliasvrect.x = r_refdef.vrect.x * r_aliasuvscale;
	r_refdef.aliasvrect.y = r_refdef.vrect.y * r_aliasuvscale;
	r_refdef.aliasvrect.width = r_refdef.vrect.width * r_aliasuvscale;
	r_refdef.aliasvrect.height = r_refdef.vrect.height * r_aliasuvscale;
	r_refdef.aliasvrectright = r_refdef.aliasvrect.x + r_refdef.aliasvrect.width;
	r_refdef.aliasvrectbottom = r_refdef.aliasvrect.y + r_refdef.aliasvrect.height;

	xOrigin = r_refdef.xOrigin;
	yOrigin = r_refdef.yOrigin;
	verticalFieldOfView = r_refdef.horizontalFieldOfView / screenAspect;
	xcenter = (float)r_refdef.vrect.width * 0.5 + r_refdef.vrect.x - 0.5;
	aliasxcenter = xcenter * r_aliasuvscale;
	ycenter = (float)r_refdef.vrect.height * 0.5 + r_refdef.vrect.y - 0.5;
	aliasycenter = ycenter * r_aliasuvscale;
	xscale = r_refdef.vrect.width / r_refdef.horizontalFieldOfView;
	aliasxscale = xscale * r_aliasuvscale;
	xscaleinv = 1.0 / xscale;
	yscale = xscale * pixelAspect;
	aliasyscale = yscale * r_aliasuvscale;
	yscaleinv = 1.0 / yscale;
	xscaleshrink = (r_refdef.vrect.width - 6) / r_refdef.horizontalFieldOfView;
	yscaleshrink = xscaleshrink * pixelAspect;

	screenedge[0].normal[0] = -1.0 / (xOrigin * r_refdef.horizontalFieldOfView);
	screenedge[0].normal[1] = 0;
	screenedge[0].normal[2] = 1;
	screenedge[0].type = 5;
	screenedge[1].normal[0] = 1.0 / ((1.0 - xOrigin) * r_refdef.horizontalFieldOfView);
	screenedge[1].normal[1] = 0;
	screenedge[1].normal[2] = 1;
	screenedge[1].type = 5;
	screenedge[2].normal[0] = 0;
	screenedge[2].normal[1] = -1.0 / (yOrigin * verticalFieldOfView);
	screenedge[2].normal[2] = 1;
	screenedge[2].type = 5;
	screenedge[3].normal[0] = 0;
	screenedge[3].normal[1] = 1.0 / ((1.0 - yOrigin) * verticalFieldOfView);
	screenedge[3].normal[2] = 1;
	screenedge[3].type = 5;

	for ( i = 0; i < 4; i++ )
		VectorNormalize( screenedge[i].normal );
	res_scale = sqrt( (r_refdef.vrect.width * r_refdef.vrect.height) / (320.0 * 152) ) *
				(2.0 / r_refdef.horizontalFieldOfView);
	r_aliastransition = r_aliastransbase.value * res_scale;
	r_resfudge = r_aliastransadj.value * res_scale;
	r_fov_greater_than_90 = scr_fov_value <= 90.0 ? false : true;
	D_ViewChanged();
}

void R_MarkLeaves( void )
{
	byte *vis;
	mnode_t *node;
	int i;

	if ( r_oldviewleaf == r_viewleaf )
		return;
	r_visframecount++;
	r_oldviewleaf = r_viewleaf;
	vis = Mod_LeafPVS( r_viewleaf, cl.worldmodel );
	for ( i = 0; i < cl.worldmodel->numleafs; i++ )
	{
		if ( vis[i >> 3] & (1 << (i & 7)) )
		{
			node = (mnode_t *)&cl.worldmodel->leafs[i + 1];
			do
			{
				if ( node->visframe == r_visframecount )
					break;
				node->visframe = r_visframecount;
				node = node->parent;
			} while ( node );
		}
	}
}

void R_DrawEntitiesOnList( void )
{
	int i, j;
	vec3_t oldorigin;

	if ( !r_drawentities.value )
		return;
	VectorCopy( modelorg, oldorigin );
	spritedraw = D_SpriteDrawSpans;
	for ( i = 0; i < cl_numvisedicts; ++i )
	{
		currententity = cl_visedicts[i];
		if ( currententity->curstate.rendermode != kRenderNormal )
		{
			continue;
		}
		switch ( currententity->model->type )
		{
		case mod_sprite:
			VectorCopy( currententity->origin, r_entorigin );
			VectorSubtract( r_origin, r_entorigin, modelorg );
			R_DrawSprite();
			break;
		case mod_studio:
			if ( currententity->player )
			{
				pStudioAPI->StudioDrawPlayer( STUDIO_RENDER | STUDIO_EVENTS,
					&cl.frames[cl.parsecount & CL_UPDATE_MASK].playerstate[currententity->index - 1] );
			}
			else if ( currententity->curstate.movetype == MOVETYPE_FOLLOW )
			{
				for ( j = 0; j < cl_numvisedicts; ++j )
				{
					if ( cl_visedicts[j]->index == currententity->curstate.aiment )
					{
						currententity = cl_visedicts[j];
						if ( currententity->player )
							pStudioAPI->StudioDrawPlayer( 0, &cl.frames[cl.parsecount & CL_UPDATE_MASK].playerstate[currententity->index - 1] );
						else
							pStudioAPI->StudioDrawModel( 0 );
						currententity = cl_visedicts[i];
						pStudioAPI->StudioDrawModel( STUDIO_RENDER | STUDIO_EVENTS );
						break;
					}
				}
			}
			else
				pStudioAPI->StudioDrawModel( STUDIO_RENDER | STUDIO_EVENTS );
			break;
		default:
			break;
		}
	}
	VectorCopy( oldorigin, modelorg );
}

void R_DrawViewModel( void )
{
	int j;
	colorVec c;

	currententity = &cl.viewent;
	if ( !r_drawviewmodel.value || ClientDLL_IsThirdPerson() || chase_active.value ||
		!r_drawentities.value || cl.stats[STAT_HEALTH] <= 0 || !currententity->model ||
		r_fov_greater_than_90 || cl.viewentity > cl.maxclients )
	{
		c = R_LightPoint( currententity->origin );
		cl.light_level = (c.r + c.g + c.b) / 3;
		for ( j = 0; j < 4; j++ )
		{
			VectorCopy( currententity->origin, cl_entities[cl.viewentity].attachment[j] );
		}
		return;
	}
	if ( currententity->model->type == mod_studio )
	{
		if ( !cl.weaponstarttime )
			cl.weaponstarttime = cl.time;
		currententity->curstate.sequence = cl.weaponsequence;
		currententity->curstate.frame = 0;
		currententity->curstate.framerate = 1;
		currententity->curstate.animtime = cl.weaponstarttime;
		currententity->curstate.colormap = cl.players[cl.playernum].topcolor & 0xff;
		currententity->curstate.colormap |= (cl.players[cl.playernum].bottomcolor & 0xff) << 8;
		if ( currententity->curstate.rendermode == kRenderTransAlpha )
			polysetdraw = D_PolysetDrawHole;
		pStudioAPI->StudioDrawModel( STUDIO_RENDER );
	}
}

void R_PreDrawViewModel( void )
{
	currententity = &cl.viewent;
	if ( !r_drawviewmodel.value || ClientDLL_IsThirdPerson() || chase_active.value ||
		!r_drawentities.value || cl.stats[STAT_HEALTH] <= 0 || !currententity->model ||
		r_fov_greater_than_90 || cl.viewentity > cl.maxclients )
		return;
	if ( currententity->model->type == mod_studio )
	{
		if ( !cl.weaponstarttime )
			cl.weaponstarttime = cl.time;
		currententity->curstate.sequence = cl.weaponsequence;
		currententity->curstate.frame = 0;
		currententity->curstate.framerate = 1;
		currententity->curstate.animtime = cl.weaponstarttime;
		pStudioAPI->StudioDrawModel( STUDIO_EVENTS );
	}
}


int R_BmodelCheckBBox( model_t *clmodel, float *minmaxs )
{
	int i, *pindex, clipflags;
	vec3_t acceptpt, rejectpt;
	double d;

	clipflags = 0;
	if ( currententity->angles[0] || currententity->angles[1] || currententity->angles[2] )
	{
		for ( i = 0; i < 4; i++ )
		{
			d = DotProduct( currententity->origin, view_clipplanes[i].normal );
			d -= view_clipplanes[i].dist;
			if ( d <= -clmodel->radius )
				return BMODEL_FULLY_CLIPPED;
			if ( d <= clmodel->radius )
				clipflags |= 1 << i;
		}
	}
	else
	{
		for ( i = 0; i < 4; i++ )
		{
			pindex = pfrustum_indexes[i];
			rejectpt[0] = minmaxs[pindex[0]];
			rejectpt[1] = minmaxs[pindex[1]];
			rejectpt[2] = minmaxs[pindex[2]];
			d = DotProduct( rejectpt, view_clipplanes[i].normal );
			d -= view_clipplanes[i].dist;
			if ( d <= 0 )
				return BMODEL_FULLY_CLIPPED;

			acceptpt[0] = minmaxs[pindex[3]];
			acceptpt[1] = minmaxs[pindex[4]];
			acceptpt[2] = minmaxs[pindex[5]];
			d = DotProduct( acceptpt, view_clipplanes[i].normal );
			d -= view_clipplanes[i].dist;
			if ( d <= 0 )
				clipflags |= 1 << i;
		}
	}
	return clipflags;
}

qboolean R_CullBox( vec_t *mins, vec_t *maxs )
{
	int i, *pindex;
	vec3_t rejectpt;
	double d;

	for ( i = 0; i < 4; i++ )
	{
		pindex = pfrustum_indexes[i];
		rejectpt[0] = pindex[0] >= 3 ? maxs[pindex[0] - 3] : mins[pindex[0]];
		rejectpt[1] = pindex[1] >= 3 ? maxs[pindex[1] - 3] : mins[pindex[1]];
		rejectpt[2] = pindex[2] >= 3 ? maxs[pindex[2] - 3] : mins[pindex[2]];
		d = DotProduct( rejectpt, view_clipplanes[i].normal );
		d -= view_clipplanes[i].dist;
		if ( d <= 0 )
			return true;
	}
	return false;
}

void R_DrawBEntitiesOnList( void )
{
	int i, j, k, clipflags;
	vec3_t oldorigin;
	model_t *clmodel;
	float minmaxs[6];

	if ( !r_drawentities.value )
		return;

	VectorCopy( modelorg, oldorigin );
	insubmodel = true;
	r_dlightframecount = r_framecount;
	for ( i = 0; i < cl_numvisedicts; i++ )
	{
		currententity = cl_visedicts[i];
		if ( currententity->curstate.rendermode != kRenderNormal )
		{
			AddTEntity( currententity );
			continue;
		}

		clmodel = currententity->model;
		if ( clmodel->type != mod_brush )
			continue;

		RotatedBBox( clmodel->mins, clmodel->maxs, currententity->angles, minmaxs, minmaxs + 3 );
		VectorAdd( minmaxs, currententity->origin, minmaxs );
		VectorAdd( (minmaxs + 3), currententity->origin, (minmaxs + 3) );
		clipflags = R_BmodelCheckBBox( clmodel, minmaxs );
		if ( clipflags == BMODEL_FULLY_CLIPPED )
			continue;

		VectorCopy( currententity->origin, r_entorigin );
		VectorSubtract( r_origin, r_entorigin, modelorg );
		VectorCopy( modelorg, r_worldmodelorg );
		r_pcurrentvertbase = clmodel->vertexes;
		R_RotateBmodel();
		if ( clmodel->firstmodelsurface )
		{
			for ( k = 0; k < MAX_DLIGHTS; k++ )
			{
				vec3_t saveOrigin;
				if ( cl_dlights[k].die < cl.time || !cl_dlights[k].radius )
					continue;
				VectorCopy( cl_dlights[k].origin, saveOrigin );
				VectorSubtract( cl_dlights[k].origin, currententity->origin, cl_dlights[k].origin );
				R_MarkLights( &cl_dlights[k], 1u << k, clmodel->nodes + clmodel->hulls[0].firstclipnode );
				VectorCopy( saveOrigin, cl_dlights[k].origin );
			}
		}

		if ( r_drawpolys | r_drawculledpolys )
			R_ZDrawSubmodelPolys( clmodel );
		else
		{
			r_pefragtopnode = NULL;
			for ( j = 0; j < 3; j++ )
			{
				r_emins[j] = minmaxs[j];
				r_emaxs[j] = minmaxs[j+3];
			}
			R_SplitEntityOnNode2( cl.worldmodel->nodes );
			if ( r_pefragtopnode )
			{
				currententity->topnode = r_pefragtopnode;
				if ( r_pefragtopnode->contents >= 0 )
				{
					r_clipflags = clipflags;
					R_DrawSolidClippedSubmodelPolygons( clmodel );
				}
				else
					R_DrawSubmodelPolygons( clmodel, clipflags );
				currententity->topnode = NULL;
			}
		}

		VectorCopy( base_vpn, vpn );
		VectorCopy( base_vup, vup );
		VectorCopy( base_vright, vright );
		VectorCopy( oldorigin, modelorg );
		R_TransformFrustum();
	}
	insubmodel = false;
}

void R_EdgeDrawing( void )
{
	edge_t ledges[NUMSTACKEDGES + 1];
	surf_t lsurfs[NUMSTACKSURFACES + 1];

	if ( auxedges )
		r_edges = auxedges;
	else
		r_edges = (edge_t *)(((int)ledges + CACHE_SIZE - 1) & ~(CACHE_SIZE - 1));
	if ( r_surfsonstack )
	{
		surfaces = (surf_t *)(((int)lsurfs + CACHE_SIZE - 1) & ~(CACHE_SIZE - 1));
		surf_max = &surfaces[r_cnumsurfs];
		surfaces--;
	}

	R_BeginEdgeFrame();
	if ( r_dspeeds.value )
		rw_time1 = Sys_FloatTime();
	if ( !r_refdef.onlyClientDraws )
		R_RenderWorld();
	if ( r_drawculledpolys )
		R_ScanEdges();
	D_TurnZOn();
	if ( r_dspeeds.value )
		db_time1 = rw_time2 = Sys_FloatTime();

	if ( !r_refdef.onlyClientDraws )
		R_DrawBEntitiesOnList();
	if ( r_dspeeds.value )
		se_time1 = db_time2 = Sys_FloatTime();
	else
		S_ExtraUpdate();

	if ( !(r_drawpolys | r_drawculledpolys) )
		R_ScanEdges();
}

void R_RenderView_( void )
{
	byte warpbuffer[320 * 200 * 2];

	r_warpbuffer = warpbuffer;
	if ( r_timegraph.value || r_speeds.value || r_dspeeds.value )
		r_time1 = Sys_FloatTime();

	R_SetupFrame();
	R_MarkLeaves();
	if ( !cl_entities[0].model || !cl.worldmodel )
		Sys_Error( "R_RenderView: NULL worldmodel" );
	if ( !r_dspeeds.value )
		S_ExtraUpdate();
	R_EdgeDrawing();
	if ( !r_dspeeds.value )
		S_ExtraUpdate();
	else
	{
		se_time2 = Sys_FloatTime();
		de_time1 = se_time2;
	}

	if ( !r_refdef.onlyClientDraws )
	{
		R_PreDrawViewModel();
		R_DrawEntitiesOnList();
		if ( !r_dspeeds.value )
			S_ExtraUpdate();
	}
	ClientDLL_DrawNormalTriangles();
	R_DrawTEntitiesOnList( r_refdef.onlyClientDraws );
	if ( !r_dspeeds.value )
		S_ExtraUpdate();
	else
	{
		de_time2 = Sys_FloatTime();
		dv_time1 = de_time2;
	}
	if ( !r_refdef.onlyClientDraws )
		R_DrawViewModel();
	if ( r_dspeeds.value )
	{
		dv_time2 = Sys_FloatTime();
		dp_time1 = Sys_FloatTime();
	}
	else
		S_ExtraUpdate();

	if ( !r_refdef.onlyClientDraws )
	{
		R_DrawParticles();
		if ( r_dspeeds.value )
			dp_time2 = Sys_FloatTime();
		if ( r_dowarp )
			D_WarpScreen();
	}

	if ( r_timegraph.value )
		R_TimeGraph();
	if ( r_aliasstats.value )
		R_PrintAliasStats();
	if ( r_speeds.value )
		R_PrintTimes();
	if ( r_dspeeds.value )
		R_PrintDSpeeds();
	if ( r_luminance.value )
		R_ScreenLuminance();
	if ( r_reportsurfout.value && r_outofsurfaces )
		Con_DPrintf( "Short %d surfaces\n", r_outofsurfaces );
	if ( r_reportedgeout.value && r_outofedges )
		Con_DPrintf( "Short roughly %d edges\n", 2 * r_outofedges / 3 );
	currententity = NULL;
	r_warpbuffer = NULL;
}

void R_SetStackBase( void )
{
	int dummy;
	r_stack_start = (byte *)&dummy;
}

void R_RenderView( void )
{
	int dummy;
	int delta;
	delta = (byte *)&dummy - r_stack_start;
	if ( delta > 10000 || delta < -10000 )
		Sys_Error( "R_RenderView: called without enough stack" );
	if ( Hunk_LowMark() & 3 )
		Sys_Error( "Hunk is missaligned" );
	R_RenderView_();
}

void R_LoadOverviewSpriteModel( model_t *mod, byte *pdata, byte *packPalette, int XTiles, int yTiles )
{
	mspriteframe_t *pspriteframe;
	int width = 128, height = 128;
	int origin[2] = { 0, 0 };
	unsigned short *paldest;
	int numframes = XTiles * yTiles;
	int size, i;
	int palsize = 2 + 256 * 8;
	msprite_t *psprite;

	size = sizeof( msprite_t ) + (numframes - 1) * sizeof( mspriteframedesc_t );
	psprite = Hunk_AllocName( size + palsize, mod->name );
	mod->cache.data = psprite;
	psprite->maxwidth = width;
	psprite->maxheight = height;
	psprite->type = SPR_VP_PARALLEL_ORIENTED;
	psprite->texFormat = SPR_ALPHTEST;
	psprite->beamlength = 0;
	mod->synctype = ST_SYNC;
	psprite->numframes = numframes;
	mod->mins[0] = mod->mins[1] = -psprite->maxwidth / 2;
	mod->maxs[0] = mod->maxs[1] = psprite->maxwidth / 2;
	mod->mins[2] = -psprite->maxheight / 2;
	mod->maxs[2] = psprite->maxheight / 2;

	psprite->paloffset = size + 2;
	paldest = (unsigned short *)((byte *)psprite + size);
	*paldest++ = 256;
	for ( i = 0; i < 256; i++ )
	{
		paldest[i * 4 + 0] = packPalette[i * 3 + 0];
		paldest[i * 4 + 1] = packPalette[i * 3 + 1];
		paldest[i * 4 + 2] = packPalette[i * 3 + 2];
		paldest[i * 4 + 3] = 0;
	}

	mod->numframes = numframes;
	mod->flags = 0;
	for ( i = 0; i < numframes; i++ )
	{
		psprite->frames[i].type = SPR_SINGLE;
		pspriteframe = Hunk_AllocName( sizeof( mspriteframe_t ) + width * height * r_pixbytes, mod->name );
		Q_memset( pspriteframe, 0, sizeof( mspriteframe_t ) + width * height * r_pixbytes );
		psprite->frames[i].frameptr = pspriteframe;
		pspriteframe->width = width;
		pspriteframe->height = height;
		pspriteframe->up = origin[1];
		pspriteframe->down = origin[1] - height;
		pspriteframe->left = origin[0];
		pspriteframe->right = origin[0] + width;
		if ( r_pixbytes == 1 )
			Q_memcpy( pspriteframe->pixels, pdata, width * height );
		else
			Sys_Error( "R_LoadOverviewSpriteModel: driver set invalid r_pixbytes: %d\n", r_pixbytes );
		pdata += width * height;
	}
	mod->type = mod_sprite;
}

model_t *R_LoadMapSprite( const char *szFilename )
{
	FileHandle_t hFile;
	char fileNameBMP[260];
	int i, x, y;
	int xStep, yStep;
	byte *yStart1, *yStart2;
	int palCount, bmpWidth, bmpHeight;
	byte *packPalette;
	model_t *mod;
	byte *buffer1 = NULL;
	byte *buffer2 = Mem_Malloc( 1024 * 768 );

	Q_strncpy( fileNameBMP, szFilename, sizeof( fileNameBMP ) - 1 );
	fileNameBMP[sizeof( fileNameBMP ) - 1] = 0;
	Q_strlwr( fileNameBMP );
	if ( Q_strcmp( "bmp", fileNameBMP + Q_strlen( fileNameBMP ) - 3 ) )
	{
		Con_Printf( "Software Mode only accepts 8 Bit BMP files as map images\n", fileNameBMP );
		Mem_Free( buffer2 );
		return NULL;
	}
	hFile = FS_Open( fileNameBMP, "rb" );
	if ( !hFile )
	{
		Con_Printf( "Couldn't open %s\n", fileNameBMP );
		Mem_Free( buffer2 );
		return NULL;
	}
	mod = Mod_FindName( false, fileNameBMP );
	mod->needload = NL_PRESENT;
	LoadBMP8( hFile, &packPalette, &palCount, &buffer1, &bmpWidth, &bmpHeight );
	if ( bmpWidth * bmpHeight == 0 || bmpWidth % 128 || bmpHeight % 128 )
	{
		Con_Printf( "Wrong image dimesions/color depth in %s\n", fileNameBMP );
		Mem_Free( packPalette );
		Mem_Free( buffer1 );
		Mem_Free( buffer2 );
		return NULL;
	}
	for ( i = 0; i < 256; i++ )
	{
		if ( !packPalette[3*i] && packPalette[3*i+1] == 255 && !packPalette[3*i+2] )
		{
			packPalette[3*i] = 0;
			packPalette[3*i+1] = 0;
			packPalette[3*i+2] = 0;
		}
	}

	yStart2 = buffer2;
	for ( yStep = 0; yStep < bmpHeight; yStep += 128 )
	{
		for ( xStep = 0; xStep < bmpWidth; xStep += 128 )
		{
			yStart1 = buffer1 + yStep * bmpWidth + xStep;
			for ( y = 0; y < 128; ++y )
			{
				for ( x = 0; x < 128; x++ )
					*yStart2++ = *yStart1++;
				yStart1 += bmpWidth - 128;
			}
		}
	}
	R_LoadOverviewSpriteModel( mod, buffer2, packPalette, bmpWidth / 128, bmpHeight / 128 );
	Mem_Free( packPalette );
	Mem_Free( buffer1 );
	Mem_Free( buffer2 );
	return mod;
}

void AllowFog( int allowed )
{
}
