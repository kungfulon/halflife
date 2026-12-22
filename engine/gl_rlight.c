#include "quakedef.h"
#include "GLQUAKE.H"
#include "gl_cvars.h"
#include "render.h"
#include "view.h"
#include <math.h>

int r_dlightframecount;
int r_dlightchanged;
int r_dlightactive;
mplane_t *lightplane;
vec3_t lightspot;

void R_AnimateLight( void )
{
	int i, j, k;
	i = cl.time * 10;
	for ( j = 0; j < MAX_LIGHTSTYLES; j++ )
	{
		if ( !cl_lightstyle[j].length )
		{
			d_lightstylevalue[j] = 256;
			continue;
		}
		k = i % cl_lightstyle[j].length;
		k = cl_lightstyle[j].map[k] - 'a';
		d_lightstylevalue[j] = k * 22;
	}
}

void AddLightBlend( float r, float g, float b, float a2 )
{
	float a;
	v_blend[3] = a = v_blend[3] + a2 * (1 - v_blend[3]);
	a2 /= a;
	// The original uses the previous green value for both of the first two channels.
	v_blend[0] = v_blend[1] * (1 - a2) + r * a2;
	v_blend[1] = v_blend[1] * (1 - a2) + g * a2;
	v_blend[2] = v_blend[2] * (1 - a2) + b * a2;
}

void R_RenderDlight( dlight_t *light )
{
	int i, j;
	float a;
	vec3_t v;
	float rad;

	rad = light->radius * 0.35;
	VectorSubtract( light->origin, r_origin, v );
	if ( Length( v ) < rad )
	{
		AddLightBlend( 1, 0.5, 0, light->radius * 0.0003 );
		return;
	}
	qglBegin( GL_TRIANGLE_FAN );
	qglColor3f( 0.2, 0.1, 0 );
	for ( i = 0; i < 3; i++ )
		v[i] = light->origin[i] - vpn[i] * rad;
	qglVertex3fv( v );
	qglColor3f( 0, 0, 0 );
	for ( i = 16; i >= 0; i-- )
	{
		a = i / 16.0 * M_PI * 2;
		for ( j = 0; j < 3; j++ )
			v[j] = light->origin[j] + cos( a ) * vright[j] * rad + sin( a ) * vup[j] * rad;
		qglVertex3fv( v );
	}
	qglEnd();
}

void R_RenderDlights( void )
{
	int i;
	dlight_t *l;
	if ( !gl_flashblend.value )
		return;
	r_dlightframecount = r_framecount + 1;
	qglDepthMask( GL_FALSE );
	qglDisable( GL_TEXTURE_2D );
	qglShadeModel( GL_SMOOTH );
	qglEnable( GL_BLEND );
	qglBlendFunc( GL_ONE, GL_ONE );
	for ( i = 0, l = cl_dlights; i < MAX_DLIGHTS; i++, l++ )
	{
		if ( l->die < cl.time || !l->radius )
			continue;
		R_RenderDlight( l );
	}
	qglColor3f( 1, 1, 1 );
	qglDisable( GL_BLEND );
	qglEnable( GL_TEXTURE_2D );
	qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
	qglDepthMask( GL_TRUE );
}

void R_MarkLights( dlight_t *light, int bit, mnode_t *node )
{
	mplane_t *splitplane;
	float dist;
	msurface_t *surf;
	int i;

	if ( node->contents < 0 )
		return;
	splitplane = node->plane;
	dist = DotProduct( light->origin, splitplane->normal ) - splitplane->dist;
	if ( dist > light->radius )
	{
		R_MarkLights( light, bit, node->children[0] );
		return;
	}
	if ( dist < -light->radius )
	{
		R_MarkLights( light, bit, node->children[1] );
		return;
	}

	surf = cl.worldmodel->surfaces + node->firstsurface;
	for ( i = 0; i < node->numsurfaces; i++, surf++ )
	{
		float rad, minlight;
		int s, t, delta, smax, tmax;
		mtexinfo_t *tex;

		rad = light->radius - fabs( dist );
		minlight = light->minlight;
		if ( rad < minlight )
			continue;
		minlight = rad - minlight;
		tex = surf->texinfo;
		s = DotProduct( light->origin, tex->vecs[0] ) + tex->vecs[0][3] - surf->texturemins[0];
		t = DotProduct( light->origin, tex->vecs[1] ) + tex->vecs[1][3] - surf->texturemins[1];
		delta = minlight;
		smax = surf->extents[0] + delta;
		tmax = surf->extents[1] + delta;
		if ( s <= -delta || t <= -delta || s > smax || t > tmax )
			continue;
		if ( surf->dlightframe != r_dlightframecount )
			surf->dlightframe = r_dlightframecount;
		surf->dlightbits |= bit;
	}
	R_MarkLights( light, bit, node->children[0] );
	R_MarkLights( light, bit, node->children[1] );
}

void R_PushDlights( void )
{
	int i;
	dlight_t *l;
	if ( gl_flashblend.value )
		return;
	r_dlightframecount = r_framecount + 1;
	for ( i = 0, l = cl_dlights; i < MAX_DLIGHTS; i++, l++ )
	{
		if ( l->die < cl.time || !l->radius )
			continue;
		R_MarkLights( l, 1u << i, cl.worldmodel->nodes );
	}
}

colorVec RecursiveLightPoint( mnode_t *node, vec_t *start, vec_t *end )
{
	colorVec c = { 0 };
	float front, back, frac;
	int side;
	mplane_t *plane;
	vec3_t mid;
	msurface_t *surf;
	int s, t, ds, dt;
	int i;
	mtexinfo_t *tex;
	color24 *lightmap;
	unsigned int scale;
	int maps;

	if ( node->contents < 0 )
		return c;
	plane = node->plane;
	front = DotProduct( start, plane->normal ) - plane->dist;
	back = DotProduct( end, plane->normal ) - plane->dist;
	side = front < 0;
	if ( (back < 0) == side )
		return RecursiveLightPoint( node->children[side], start, end );
	frac = front / (front - back);
	mid[0] = start[0] + (end[0] - start[0]) * frac;
	mid[1] = start[1] + (end[1] - start[1]) * frac;
	mid[2] = start[2] + (end[2] - start[2]) * frac;

	c = RecursiveLightPoint( node->children[side], start, mid );
	if ( c.r || c.g || c.b )
		return c;

	// Retain the second side test after the recursive call. GCC folds it away.
	if ( (back < 0) == side )
		return c;

	VectorCopy( mid, lightspot );
	lightplane = plane;
	surf = cl.worldmodel->surfaces + node->firstsurface;
	for ( i = 0; i < node->numsurfaces; i++, surf++ )
	{
		if ( surf->flags & SURF_DRAWTILED )
			continue;
		tex = surf->texinfo;
		s = DotProduct( mid, tex->vecs[0] ) + tex->vecs[0][3];
		t = DotProduct( mid, tex->vecs[1] ) + tex->vecs[1][3];
		if ( s < surf->texturemins[0] || t < surf->texturemins[1] )
			continue;
		ds = s - surf->texturemins[0];
		dt = t - surf->texturemins[1];
		if ( ds > surf->extents[0] || dt > surf->extents[1] )
			continue;
		if ( !surf->samples )
			return c;
		ds >>= 4;
		dt >>= 4;
		lightmap = surf->samples + dt * ((surf->extents[0] >> 4) + 1) + ds;
		for ( maps = 0; maps < MAXLIGHTMAPS && surf->styles[maps] != 255; maps++ )
		{
			scale = d_lightstylevalue[surf->styles[maps]];
			c.r += lightmap->r * scale;
			c.g += lightmap->g * scale;
			c.b += lightmap->b * scale;
			lightmap += ((surf->extents[0] >> 4) + 1) * ((surf->extents[1] >> 4) + 1);
		}
		c.r >>= 8;
		c.g >>= 8;
		c.b >>= 8;
		if ( !c.r )
			c.r = 1;
		return c;
	}
	return RecursiveLightPoint( node->children[!side], mid, end );
}

colorVec R_LightVec( vec_t *start, vec_t *end )
{
	colorVec c = { 0 };
	if ( !cl.worldmodel->lightdata )
	{
		c.r = c.g = c.b = 255;
		return c;
	}
	c = RecursiveLightPoint( cl.worldmodel->nodes, start, end );
	c.r += r_refdef.ambientlight.r;
	c.g += r_refdef.ambientlight.g;
	c.b += r_refdef.ambientlight.b;
	if ( c.r > 255 )
		c.r = 255;
	if ( c.g > 255 )
		c.g = 255;
	if ( c.b > 255 )
		c.b = 255;
	return c;
}

colorVec R_LightPoint( vec_t *p )
{
	vec3_t end;
	VectorCopy( p, end );
	end[2] -= 2048;
	return R_LightVec( p, end );
}
