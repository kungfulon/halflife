#include "quakedef.h"
#ifdef SW_ENGINE
#include "d_iface.h"
#include "r_part.h"
#include "pr_dlls.h"
#else
#include "GLQUAKE.H"
#include "gl_cvars.h"
#endif
#include "r_triangle.h"
#include "cl_tent.h"
#include "vgui2/text_draw.h"

extern int gD3DMode;

BOOL g_bUserFogOn;
BOOL g_bFogSkybox = true;
float flFinalFogColor[4];
float flFogDensity;
float flFogStart;
float flFogEnd;
#ifndef SW_ENGINE
static int gRenderMode;
float gGlR;
float gGlG;
float gGlB;
float gGlW;
int g_GL_Modes[7] =
{
	GL_TRIANGLES, GL_TRIANGLE_FAN, GL_QUADS, GL_POLYGON,
	GL_LINES, GL_TRIANGLE_STRIP, GL_QUAD_STRIP
};

void R_RenderFinalFog( void )
{
	if ( gD3DMode == 1 )
		return;

	R_SetFogEnabled( true );
	R_SetFogMode( GL_EXP2 );
	qglFogf( GL_FOG_DENSITY, flFogDensity );
	qglHint( GL_FOG_HINT, GL_NICEST );
	qglFogfv( GL_FOG_COLOR, flFinalFogColor );
	qglFogf( GL_FOG_START, flFogStart );
	qglFogf( GL_FOG_END, flFogEnd );
}

void R_FogParams( float flDensity, int iFogSkybox )
{
	flFogDensity = flDensity;
	g_bFogSkybox = iFogSkybox;
}

void R_RenderFog( float *flFogColor, float flStart, float flEnd, BOOL bOn )
{
	g_bUserFogOn = bOn && gl_fog.value > 0;
	if ( !g_bUserFogOn )
		return;

	flFinalFogColor[0] = flFogColor[0] / 255.0;
	flFinalFogColor[1] = flFogColor[1] / 255.0;
	flFinalFogColor[2] = flFogColor[2] / 255.0;
	flFinalFogColor[3] = 1;
	flFogStart = flStart;
	flFogEnd = flEnd;
}

void tri_GL_Begin( int primitiveCode )
{
	VGUI2_ResetCurrentTexture();
	qglBegin( g_GL_Modes[primitiveCode] );
}

void tri_GL_End( void )
{
	qglEnd();
}

void tri_GL_TexCoord2f( float u, float v )
{
	qglTexCoord2f( u, v );
}

void tri_GL_Vertex3fv( float *worldPnt )
{
	qglVertex3fv( worldPnt );
}

void tri_GL_Vertex3f( float x, float y, float z )
{
	qglVertex3f( x, y, z );
}

void tri_GL_Color4f( float x, float y, float z, float w )
{
	if ( gRenderMode == kRenderTransAlpha )
	{
		float alpha = w * 255.0f;
		qglColor4ub( x * 255.9f, y * 255.9f, z * 255.9f, alpha );
	}
	else
	{
		qglColor4f( x * w, y * w, z * w, 1 );
	}
	gGlR = x;
	gGlG = y;
	gGlB = z;
	gGlW = w;
}

void tri_GL_Color4fRendermode( float x, float y, float z, float w, int rendermode )
{
	if ( rendermode == kRenderTransAlpha )
	{
		gGlW = w * (1.0 / 255.0);
		qglColor4f( x, y, z, w );
	}
	else
	{
		qglColor4f( x * w, y * w, z * w, 1 );
	}
}

void tri_GL_Color4ub( byte r, byte g, byte b, byte a )
{
	gGlR = r * (1.0 / 255.0);
	gGlG = g * (1.0 / 255.0);
	gGlB = b * (1.0 / 255.0);
	gGlW = a * (1.0 / 255.0);
	qglColor4f( gGlR, gGlG, gGlB, 1 );
}

void tri_GL_Brightness( float x )
{
	qglColor4f( gGlR * x * gGlW, gGlG * x * gGlW, gGlB * x * gGlW, 1 );
}

void tri_GL_RenderMode( int mode )
{
	switch ( mode )
	{
	case kRenderNormal:
		qglDisable( GL_BLEND );
		qglDepthMask( GL_TRUE );
		qglShadeModel( GL_FLAT );
		break;
	case kRenderTransColor:
	case kRenderTransTexture:
		qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
		qglEnable( GL_BLEND );
		qglShadeModel( GL_SMOOTH );
		break;
	case kRenderTransAdd:
		qglBlendFunc( GL_ONE, GL_ONE );
		qglEnable( GL_BLEND );
		qglDepthMask( GL_FALSE );
		qglShadeModel( GL_SMOOTH );
		break;
case kRenderTransAlpha:
		qglEnable( GL_BLEND );
		qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
		qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
		qglShadeModel( GL_SMOOTH );
		qglDepthMask( GL_FALSE );
		break;
		}
	gRenderMode = mode;
}

void tri_GL_CullFace( TRICULLSTYLE style )
{
	switch ( style )
	{
	case TRI_FRONT:
		qglEnable( GL_CULL_FACE );
		qglCullFace( GL_FRONT );
		break;
	case TRI_NONE:
		qglDisable( GL_CULL_FACE );
		break;
	}
}

int R_TriangleSpriteTexture( model_t *pSpriteModel, int frame )
{
	mspriteframe_t *pSpriteFrame;

	VGUI2_ResetCurrentTexture();
	pSpriteFrame = R_GetSpriteFrame( (msprite_t *)pSpriteModel->cache.data, frame );
	if ( !pSpriteFrame )
		return 0;
	GL_Bind( pSpriteFrame->gl_texturenum );
	return 1;
}

void tri_GetMatrix( const int pname, float *matrix )
{
	qglGetFloatv( pname, matrix );
}

#else
extern int r_anumverts;
extern word *r_palette;
extern colorVec r_icolormix;

static int gPrimitiveCode;
static int gRenderMode;
static TRICULLSTYLE gFaceRule;

void R_FogParams( float flDensity, int iFogSkybox ) {}
void R_RenderFog( float *flFogColor, float flStart, float flEnd, BOOL bOn ) {}
void R_RenderFinalFog( void ) {}

void tri_Soft_Begin( int primitiveCode )
{
	r_affinetridesc.numtriangles = 0;
	r_anumverts = 0;
	R_StudioVertBuffer();
	gPrimitiveCode = primitiveCode;
	pfinalverts[0].v[2] = 0;
	pfinalverts[0].v[3] = 0;
	pfinalverts[0].v[4] = 0xffff;
}

void tri_Soft_CullFace( TRICULLSTYLE style )
{
	gFaceRule = style;
}

void tri_Soft_Color4f( float r, float g, float b, float a )
{
	if ( r_fullbright.value == 1 )
	{
		r = g = b = 1;
	}
	else if ( filterMode )
	{
		r = filterColorRed * filterBrightness;
		g = filterColorGreen * filterBrightness;
		b = filterColorBlue * filterBrightness;
	}

	r_icolormix.r = (int)(r * 0xc080) & 0xff00;
	r_icolormix.g = (int)(g * 0xc080) & 0xff00;
	r_icolormix.b = (int)(b * 0xc080) & 0xff00;
	r_blend = a * 255;
}

void tri_Soft_Color4fRendermode( float r, float g, float b, float a, int rendermode )
{
	if ( r_fullbright.value == 1 )
	{
		r = g = b = 1;
	}
	else if ( filterMode )
	{
		r = filterColorRed;
		g = filterColorGreen;
		b = filterColorBlue;
	}

	r_icolormix.r = (int)(r * 0xc080) & 0xff00;
	r_icolormix.g = (int)(g * 0xc080) & 0xff00;
	r_icolormix.b = (int)(b * 0xc080) & 0xff00;
	r_blend = a * 255;
}

void tri_Soft_Color4ub( byte r, byte g, byte b, byte a )
{
	r_icolormix.r = (r * 192) & 0xff00;
	r_icolormix.g = (g * 192) & 0xff00;
	r_icolormix.b = (b * 192) & 0xff00;
	r_blend = a;
}

void tri_Soft_RenderMode( int mode )
{
	switch ( mode )
	{
	case kRenderNormal:
		polysetdraw = D_PolysetDrawSpans8;
		break;
	case kRenderTransColor:
	case kRenderTransTexture:
		polysetdraw = D_PolysetDrawSpansTrans;
		break;
	case kRenderTransAlpha:
		polysetdraw = D_PolysetDrawHole;
		break;
	case kRenderTransAdd:
		polysetdraw = D_PolysetDrawSpansTransAdd;
		break;
	}
	gRenderMode = mode;
}

void tri_Soft_TexCoord2f( float u, float v )
{
	if ( u < 0 || v < 0 )
		Con_DPrintf( "Underflow: %f %f\n", u, v );
	pfinalverts[r_anumverts].v[2] = u * (r_affinetridesc.skinwidth - 1) * 65536;
	pfinalverts[r_anumverts].v[3] = v * (r_affinetridesc.skinheight - 1) * 65536;
}

void tri_Soft_Brightness( float brightness )
{
	int i;

	if ( filterMode )
		pfinalverts[r_anumverts].v[4] = filterBrightness * 0xc080;
	else if ( r_fullbright.value == 1 )
		pfinalverts[r_anumverts].v[4] = 0xc080;
	else
	{
		i = brightness * 0xc080;
		if ( i > 0xffff )
			i = 0xffff;
		pfinalverts[r_anumverts].v[4] = i;
	}
}

void tri_Soft_Vertex3fv( float *worldPnt )
{
	finalvert_t *fv;
	vec3_t aa;
	vec3_t localPnt;

	VectorSubtract( worldPnt, r_origin, aa );
	TransformVector( aa, localPnt );

	fv = &pfinalverts[r_anumverts];
	fv->flags = 0;

	if ( localPnt[2] < ALIAS_Z_CLIP_PLANE )
		fv->flags |= ALIAS_Z_CLIP;
	else
	{
		R_TriangleProjectFinalVert( fv, localPnt );
		if ( fv->v[0] < r_refdef.aliasvrect.x )
			fv->flags |= ALIAS_LEFT_CLIP;
		if ( fv->v[1] < r_refdef.aliasvrect.y )
			fv->flags |= ALIAS_TOP_CLIP;
		if ( fv->v[0] > r_refdef.aliasvrectright )
			fv->flags |= ALIAS_RIGHT_CLIP;
		if ( fv->v[1] > r_refdef.aliasvrectbottom )
			fv->flags |= ALIAS_BOTTOM_CLIP;
	}

	r_anumverts++;

	if ( gPrimitiveCode == TRI_QUADS && !(r_anumverts & 3) )
	{
		// The original tests the current point and the last three slots.
		if ( !(fv->flags & ALIAS_Z_CLIP) &&
			 !(pfinalverts[r_anumverts-1].flags & ALIAS_Z_CLIP) &&
			 !(pfinalverts[r_anumverts-2].flags & ALIAS_Z_CLIP) &&
			 !(pfinalverts[r_anumverts-3].flags & ALIAS_Z_CLIP) )
		{
			if ( pfinalverts[r_anumverts-1].v[3] >= (r_affinetridesc.skinheight - 1) << 16 )
			{
				int i;
				float s, t;
				int vmax = (r_affinetridesc.skinheight - 1) << 16;

				// Split the quad where the texture wraps to its first row.
				pfinalverts[r_anumverts+3] = pfinalverts[r_anumverts-1];
				pfinalverts[r_anumverts+2] = pfinalverts[r_anumverts-2];

				s = (float)(vmax - pfinalverts[r_anumverts-4].v[3]) /
					(pfinalverts[r_anumverts-1].v[3] - pfinalverts[r_anumverts-4].v[3]);
				t = 1 - s;
				for ( i = 0; i < 6; ++i )
				{
					pfinalverts[r_anumverts].v[i] = pfinalverts[r_anumverts-4].v[i] * t + pfinalverts[r_anumverts-1].v[i] * s;
					pfinalverts[r_anumverts+1].v[i] = pfinalverts[r_anumverts-3].v[i] * t + pfinalverts[r_anumverts-2].v[i] * s;
				}

				pfinalverts[r_anumverts-1] = pfinalverts[r_anumverts];
				pfinalverts[r_anumverts-2] = pfinalverts[r_anumverts+1];

				for ( i = -2; i < 2; ++i )
				{
					fv = &pfinalverts[r_anumverts+i];
					fv->flags = 0;
					if ( fv->v[0] < r_refdef.aliasvrect.x )
						fv->flags |= ALIAS_LEFT_CLIP;
					if ( fv->v[1] < r_refdef.aliasvrect.y )
						fv->flags |= ALIAS_TOP_CLIP;
					if ( fv->v[0] > r_refdef.aliasvrectright )
						fv->flags |= ALIAS_RIGHT_CLIP;
					if ( fv->v[1] > r_refdef.aliasvrectbottom )
						fv->flags |= ALIAS_BOTTOM_CLIP;
				}

				pfinalverts[r_anumverts+3].v[3] -= vmax;
				pfinalverts[r_anumverts+2].v[3] -= vmax;
				pfinalverts[r_anumverts+3].v[3] &= 0xffff0000;
				pfinalverts[r_anumverts+2].v[3] &= 0xffff0000;
				pfinalverts[r_anumverts+1].v[3] = 0;
				pfinalverts[r_anumverts].v[3] = 0;
				pfinalverts[r_anumverts-1].v[3] = vmax - 1;
				pfinalverts[r_anumverts-2].v[3] = vmax - 1;

				r_anumverts += 4;
			}
		}
	}

	pfinalverts[r_anumverts].v[2] = pfinalverts[r_anumverts-1].v[2];
	pfinalverts[r_anumverts].v[3] = pfinalverts[r_anumverts-1].v[3];
	pfinalverts[r_anumverts].v[4] = pfinalverts[r_anumverts-1].v[4];
}

void tri_Soft_Vertex3f( float x, float y, float z )
{
	vec3_t tmp;
	tmp[0] = x;
	tmp[1] = y;
	tmp[2] = z;
	tri_Soft_Vertex3fv( tmp );
}

void tri_Soft_End( void )
{
	int i;
	switch ( gPrimitiveCode )
	{
	case TRI_TRIANGLES:
		for ( i = 0; i < r_anumverts; i += 3 )
			R_TriangleDraw( i, i+1, i+2 );
		break;
	case TRI_TRIANGLE_FAN:
		for ( i = 0; i < r_anumverts; i += 2 )
			R_TriangleDraw( 0, i, i+1 );
		break;
	case TRI_TRIANGLE_STRIP:
		{
			int last1 = 0, last2 = 1;
			for ( i = 2; i < r_anumverts; ++i )
			{
				R_TriangleDraw( i, last2, last1 );
				if ( i < r_anumverts - 1 )
				{
					last1 = i;
					++i;
					R_TriangleDraw( i, last2, last1 );
					last2 = i;
				}
			}
		}
		break;
	case TRI_POLYGON:
	case TRI_LINES:
		break;
	case TRI_QUAD_STRIP:
		for ( i = 2; i < r_anumverts; i += 2 )
		{
			R_TriangleDraw( i-2, i-1, i );
			R_TriangleDraw( i-1, i+1, i );
		}
		break;
	case TRI_QUADS:
		for ( i = 0; i < r_anumverts; i += 4 )
		{
			R_TriangleDraw( i, i+1, i+2 );
			R_TriangleDraw( i, i+2, i+3 );
		}
		break;
	}
	r_anumverts = 0;
}

void R_TriangleSetTexture( byte *pTexture, short width, short height, word *pPalette )
{
	r_affinetridesc.pskindesc = NULL;
	r_affinetridesc.pskin = pTexture;
	r_affinetridesc.skinwidth = width;
	r_affinetridesc.seamfixupX16 = (width >> 1) << 16;
	r_affinetridesc.skinheight = height;
	r_palette = pPalette;
	D_PolysetUpdateTables();
}

int R_TriangleSpriteTexture( model_t *pSpriteModel, int frame )
{
	msprite_t *pSprite;
	mspriteframe_t *pSpriteFrame;

	pSprite = (msprite_t *)pSpriteModel->cache.data;
	pSpriteFrame = R_GetSpriteFrame( pSprite, frame );
	if ( !pSpriteFrame )
		return 0;
	R_TriangleSetTexture( pSpriteFrame->pixels, pSpriteFrame->width, pSpriteFrame->height,
		(word *)((byte *)pSprite + pSprite->paloffset) );
	return 1;
}

void R_TriangleProjectFinalVert( finalvert_t *fv, vec_t *av )
{
	float zi;

	if ( av[2] == 0 )
		zi = 0;
	else
		zi = 1.0 / av[2];
	fv->v[5] = zi * 32768 * 65536;
	fv->v[0] = av[0] * xscale * zi + xcenter;
	fv->v[1] = ycenter - av[1] * yscale * zi;
}

void R_TriangleDraw( int i0, int i1, int i2 )
{
	mtriangle_t tri;
	int flags;

	flags = pfinalverts[i0].flags & pfinalverts[i1].flags & pfinalverts[i2].flags & ALIAS_CLIP_MASK;
	if ( flags )
		return;
	if ( (pfinalverts[i0].flags | pfinalverts[i1].flags | pfinalverts[i2].flags) & ALIAS_Z_CLIP )
		return;

	r_affinetridesc.numtriangles = 1;
	tri.facesfront = 1;

	if ( gFaceRule == TRI_NONE &&
		(pfinalverts[i0].v[1] - pfinalverts[i1].v[1]) * (pfinalverts[i0].v[0] - pfinalverts[i2].v[0]) -
		(pfinalverts[i0].v[0] - pfinalverts[i1].v[0]) * (pfinalverts[i0].v[1] - pfinalverts[i2].v[1]) >= 0 )
	{
		tri.vertindex[0] = i2;
		tri.vertindex[1] = i1;
		tri.vertindex[2] = i0;
	}
	else
	{
		tri.vertindex[0] = i0;
		tri.vertindex[1] = i1;
		tri.vertindex[2] = i2;
	}
	if ( !((pfinalverts[i0].flags | pfinalverts[i1].flags | pfinalverts[i2].flags) & ALIAS_CLIP_MASK) )
	{
		r_affinetridesc.pfinalverts = pfinalverts;
		r_affinetridesc.ptriangles = &tri;
		D_PolysetDraw();
	}
	else
	{
		R_AliasClipTriangle( &tri );
	}
}

void tri_GetMatrix( const int pname, float *matrix )
{
}
#endif // SW_ENGINE

int tri_ScreenTransform( float *world, float *screen )
{
	return ScreenTransform( world, screen );
}

void tri_WorldTransform( float *screen, float *world )
{
	WorldTransform( screen, world );
}

int tri_BoxinPVS( float *mins, float *maxs )
{
	return PVSNode( cl.worldmodel->nodes, mins, maxs ) != NULL;
}

void tri_LightAtPoint( float *vPos, float *value )
{
	colorVec vLightColor = R_LightPoint( vPos );
	value[0] = vLightColor.r;
	value[1] = vLightColor.g;
	value[2] = vLightColor.b;
}

#ifdef SW_ENGINE
triangleapi_t tri =
{
	TRI_API_VERSION,
	tri_Soft_RenderMode,
	tri_Soft_Begin,
	tri_Soft_End,
	tri_Soft_Color4f,
	tri_Soft_Color4ub,
	tri_Soft_TexCoord2f,
	tri_Soft_Vertex3fv,
	tri_Soft_Vertex3f,
	tri_Soft_Brightness,
	tri_Soft_CullFace,
	R_TriangleSpriteTexture,
	tri_ScreenTransform,
	R_RenderFog,
	tri_WorldTransform,
	tri_GetMatrix,
	tri_BoxinPVS,
	tri_LightAtPoint,
	tri_Soft_Color4fRendermode,
	R_FogParams,
};
#else
triangleapi_t tri =
{
	TRI_API_VERSION,
	tri_GL_RenderMode,
	tri_GL_Begin,
	tri_GL_End,
	tri_GL_Color4f,
	tri_GL_Color4ub,
	tri_GL_TexCoord2f,
	tri_GL_Vertex3fv,
	tri_GL_Vertex3f,
	tri_GL_Brightness,
	tri_GL_CullFace,
	R_TriangleSpriteTexture,
	tri_ScreenTransform,
	R_RenderFog,
	tri_WorldTransform,
	tri_GetMatrix,
	tri_BoxinPVS,
	tri_LightAtPoint,
	tri_GL_Color4fRendermode,
	R_FogParams,
};
#endif
