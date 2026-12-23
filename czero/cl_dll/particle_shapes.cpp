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
#include "../../common/compiler.h"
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

#include "triangleeffect.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define GLOBE_RINGS 6
#define GLOBE_SEGMENTS 12
#define GLOBE_VERTICES ( GLOBE_RINGS * GLOBE_SEGMENTS + 2 )
#define GLOBE_FACES ( GLOBE_RINGS * GLOBE_SEGMENTS * 2 )

static Vector gGlobePoints[GLOBE_VERTICES + 1];
static Vector gGlobeTexPoints[GLOBE_VERTICES + 1];
static int gGlobeIndices[GLOBE_FACES * 3 + 1];
static bool gGlobeInitialized;

static void GenerateSphereVertices()
{
	float di, dj;
	int i, j;
	Vector *vPoint;
	int v, ind;

	if ( gGlobeInitialized )
		return;

	di = 2 * M_PI / GLOBE_SEGMENTS;
	dj = M_PI / (GLOBE_RINGS + 1);

	gGlobePoints[0] = Vector( 0, 1, 0 );
	gGlobePoints[1] = Vector( 0, -1, 0 );
	for ( j = 0; j < GLOBE_RINGS; j++ )
	{
		for ( i = 0; i < GLOBE_SEGMENTS; i++ )
		{
			v = 2 + j * GLOBE_SEGMENTS + i;
			vPoint = &gGlobePoints[v];
			vPoint->y = cos( (double)((j + 1) * dj) );
			vPoint->x = sin( (double)((j + 1) * dj) ) * sin( (double)(i * di) );
			vPoint->z = sin( (double)((j + 1) * dj) ) * cos( (double)(i * di) );

			gGlobeTexPoints[v].x = 1.0 - (vPoint->x + 1.0) * 0.5;
			gGlobeTexPoints[v].y = 1.0 - (vPoint->y + 1.0) * 0.5;
			gGlobeTexPoints[v].z = 1.0 - (vPoint->z + 1.0) * 0.5;
		}
	}

	// Pole fans and the two triangles in each cell between adjacent rings.
	for ( i = 0; i < GLOBE_SEGMENTS; i++ )
	{
		gGlobeIndices[i * 3] = 0;
		gGlobeIndices[i * 3 + 1] = 2 + i;
		gGlobeIndices[i * 3 + 2] = 2 + i + 1;
	}
	gGlobeIndices[3 * GLOBE_SEGMENTS - 1] = 2;

	// Inferred Scout prediction for the vectorized strip between rings.
	for ( j = 0; HLSDK_LIKELY( j < GLOBE_RINGS - 1 ); j++ )
	{
		v = 2 + GLOBE_SEGMENTS * j;
		ind = GLOBE_SEGMENTS * 3 + GLOBE_SEGMENTS * 6 * j;
		for ( i = 0; i < GLOBE_SEGMENTS; i++ )
		{
			gGlobeIndices[ind + i * 6] = v + i;
			gGlobeIndices[ind + i * 6 + 1] = v + GLOBE_SEGMENTS + i;
			gGlobeIndices[ind + i * 6 + 2] = v + (i + 1) % GLOBE_SEGMENTS;

			gGlobeIndices[ind + i * 6 + 3] = v + GLOBE_SEGMENTS + i;
			gGlobeIndices[ind + i * 6 + 4] = v + GLOBE_SEGMENTS + (i + 1) % GLOBE_SEGMENTS;
			gGlobeIndices[ind + i * 6 + 5] = v + (i + 1) % GLOBE_SEGMENTS;
		}
	}

	v = 2 + GLOBE_SEGMENTS * (GLOBE_RINGS - 1);
	for ( i = 0; i < GLOBE_SEGMENTS; i++ )
	{
		gGlobeIndices[(GLOBE_FACES - GLOBE_SEGMENTS + i) * 3] = 1;
		gGlobeIndices[(GLOBE_FACES - GLOBE_SEGMENTS + i) * 3 + 1] = v + i + 1;
		gGlobeIndices[(GLOBE_FACES - GLOBE_SEGMENTS + i) * 3 + 2] = v + i;
	}
	gGlobeIndices[GLOBE_FACES * 3 - 2] = v;
	gGlobeInitialized = true;
}

void R_BeamSphere( model_s *pSprite, const Vector &vOrigin, float flRadius, float flRotation,
	const Vector &vColor, float flBrightness, int rendermode, int frame )
{
	long iCount, iVertexCnt;
	Vector *vTexPoint;
	Vector vUsePoint;
	int iVertex;

	if ( flRadius <= 0 )
		return;

	gEngfuncs.pTriAPI->RenderMode( rendermode );
	gEngfuncs.pTriAPI->CullFace( TRI_NONE );
	gEngfuncs.pTriAPI->SpriteTexture( pSprite, frame );
	gEngfuncs.pTriAPI->Begin( TRI_TRIANGLES );
	gEngfuncs.pTriAPI->Color4fRendermode( 100.0 / 255, 100.0 / 255, 100.0 / 255, 100.0 / 255, rendermode );

	for ( iCount = 0; iCount < GLOBE_FACES; iCount++ )
	{
		// Count down the remaining corners while visiting indices in forward order.
		for ( iVertexCnt = 3; iVertexCnt > 0; iVertexCnt-- )
		{
			iVertex = gGlobeIndices[iCount * 3 + (3 - iVertexCnt)];
			vUsePoint = gGlobePoints[iVertex];
			vTexPoint = &gGlobeTexPoints[iVertex];

			gEngfuncs.pTriAPI->TexCoord2f( vTexPoint->x, vTexPoint->z );
			gEngfuncs.pTriAPI->Vertex3fv( vOrigin + vUsePoint * flRadius );
		}
	}
	gEngfuncs.pTriAPI->End();
	gEngfuncs.pTriAPI->RenderMode( kRenderNormal );
}

void TriSphere::Draw()
{
	GenerateSphereVertices();
	R_BeamSphere( m_pTexture, m_vOrigin, m_flSize, m_vAngles.z, m_vColor, m_flBrightness, m_iRendermode, m_iFrame );
}

void TriSphere::InitializeSphere( Vector org, model_s *sprite, float size, float brightness )
{
	VectorCopy( org, m_vOrigin );
	VectorCopy( org, m_vPrevOrigin );
	m_flSize = m_flOriginalSize = size;
	m_flBrightness = m_flOriginalBrightness = brightness;
	m_pTexture = sprite;
	m_iFrame = 0;
}

void Draw_BeamCylinder( Vector &vOrigin, Vector &angles, float flWidth, float flHeight,
	int iSegments, float brightness, model_s *pSprite, int rendermode, int frame, Vector vColor )
{
	Vector vPositions[2];
	long iPoint;
	float flSegmentSize, flFraction;

	if ( iSegments < 3 )
		return;

	gEngfuncs.pTriAPI->RenderMode( rendermode );
	gEngfuncs.pTriAPI->CullFace( TRI_NONE );
	gEngfuncs.pTriAPI->SpriteTexture( pSprite, frame );
	gEngfuncs.pTriAPI->Begin( TRI_QUAD_STRIP );
	gEngfuncs.pTriAPI->Color4fRendermode( vColor.x / 255, vColor.y / 255, vColor.z / 255, brightness / 255, rendermode );

	flSegmentSize = 1.0f / iSegments;
	for ( iPoint = 0; iPoint <= iSegments; iPoint++ )
	{
		flFraction = iPoint * flSegmentSize;
		Vector vForward, vUp, vRight;
		Vector vAngles;
		vAngles = angles;

		vAngles.z = fmod( vAngles.z + flFraction * 360, 360 );
		AngleVectors( vAngles, vForward, vUp, vRight );

		vPositions[0].x = vOrigin.x + (-vRight.x) * flWidth + flHeight * vForward.x;
		vPositions[0].y = vOrigin.y + (-vRight.y) * flWidth + flHeight * vForward.y;
		vPositions[0].z = vOrigin.z + vRight.z * flWidth + (-vForward.z) * flHeight;

		vPositions[1].x = vOrigin.x + (-vRight.x) * flWidth;
		vPositions[1].y = vOrigin.y + (-vRight.y) * flWidth;
		vPositions[1].z = vOrigin.z + vRight.z * flWidth;

		gEngfuncs.pTriAPI->TexCoord2f( 0, flFraction );
		gEngfuncs.pTriAPI->Vertex3fv( vPositions[0] );
		gEngfuncs.pTriAPI->TexCoord2f( 1, flFraction );
		gEngfuncs.pTriAPI->Vertex3fv( vPositions[1] );
	}
	gEngfuncs.pTriAPI->End();
	gEngfuncs.pTriAPI->RenderMode( kRenderNormal );
}

void TriCylinder::Draw()
{
	Draw_BeamCylinder( m_vOrigin, m_vAngles, m_flSize, m_flSize * 0.5, 12,
		m_flBrightness, m_pTexture, m_iRendermode, m_iFrame, m_vColor );
}

void Draw_BeamDisk( Vector &vOrigin, Vector &angles, float flWidth,
	int iSegments, float brightness, model_s *pSprite, int rendermode, int frame, Vector vColor )
{
	Vector vLastPosition, vPosition;
	long iPoint;
	float flSegmentSize, flFraction, flLastFraction;

	if ( iSegments < 2 )
		return;

	gEngfuncs.pTriAPI->RenderMode( rendermode );
	gEngfuncs.pTriAPI->CullFace( TRI_NONE );
	gEngfuncs.pTriAPI->SpriteTexture( pSprite, frame );
	gEngfuncs.pTriAPI->Begin( TRI_TRIANGLE_FAN );
	gEngfuncs.pTriAPI->Color4fRendermode( vColor.x / 255, vColor.y / 255, vColor.z / 255, brightness / 255, rendermode );

	flSegmentSize = 1.0f / iSegments;
	for ( iPoint = 0; iPoint <= iSegments; iPoint++ )
	{
		flFraction = iPoint * flSegmentSize;
		Vector vForward, vUp, vRight;
		Vector vAngles = angles;

		vAngles.z = fmod( vAngles.z + flFraction * 360, 360 );
		AngleVectors( vAngles, vForward, vUp, vRight );

		vPosition.x = vOrigin.x + flWidth * vRight.x;
		vPosition.y = vOrigin.y + flWidth * vRight.y;
		vPosition.z = vOrigin.z + flWidth * vRight.z;

		if ( iPoint )
		{
			gEngfuncs.pTriAPI->TexCoord2f( 0, flFraction );
			gEngfuncs.pTriAPI->Vertex3fv( vOrigin );
			gEngfuncs.pTriAPI->TexCoord2f( 1, flLastFraction );
			gEngfuncs.pTriAPI->Vertex3fv( vLastPosition );
			gEngfuncs.pTriAPI->TexCoord2f( 1, flFraction );
			gEngfuncs.pTriAPI->Vertex3fv( vPosition );
		}
		vLastPosition = vPosition;
		flLastFraction = flFraction;
	}
	gEngfuncs.pTriAPI->End();
	gEngfuncs.pTriAPI->RenderMode( kRenderNormal );
}

void TriDisk::Draw()
{
	Draw_BeamDisk( m_vOrigin, m_vAngles, m_flSize, 12,
		m_flBrightness, m_pTexture, m_iRendermode, m_iFrame, m_vColor );
}

void Draw_BeamCone( Vector &vOrigin, Vector &angles, float flWidth, float flDepth,
	int iSegments, float brightness, model_s *pSprite, int rendermode, int frame, Vector vColor )
{
	Vector vLastPosition, vPosition;
	long iPoint;
	float flSegmentSize, flFraction, flLastFraction;

	if ( iSegments < 2 )
		return;

	gEngfuncs.pTriAPI->RenderMode( rendermode );
	gEngfuncs.pTriAPI->CullFace( TRI_NONE );
	gEngfuncs.pTriAPI->SpriteTexture( pSprite, frame );
	gEngfuncs.pTriAPI->Begin( TRI_TRIANGLE_FAN );
	gEngfuncs.pTriAPI->Color4fRendermode( vColor.x / 255, vColor.y / 255, vColor.z / 255, brightness / 255, rendermode );

	flSegmentSize = 1.0f / iSegments;
	for ( iPoint = 0; iPoint <= iSegments; iPoint++ )
	{
		flFraction = iPoint * flSegmentSize;
		Vector vForward, vUp, vRight;
		Vector vAngles = angles;

		vAngles.z = fmod( vAngles.z + flFraction * 360, 360 );
		AngleVectors( vAngles, vForward, vUp, vRight );

		vPosition.x = vOrigin.x + flWidth * vRight.x;
		vPosition.y = vOrigin.y + flWidth * vRight.y;
		vPosition.z = vOrigin.z + flWidth * vRight.z;
		Vector vDepth;
		vDepth.x = vOrigin.x + flDepth * vForward.x;
		vDepth.y = vOrigin.y + flDepth * vForward.y;
		vDepth.z = vOrigin.z + flDepth * vForward.z;

		if ( iPoint )
		{
			gEngfuncs.pTriAPI->TexCoord2f( 0, flFraction );
			gEngfuncs.pTriAPI->Vertex3fv( vDepth );
			gEngfuncs.pTriAPI->TexCoord2f( 1, flLastFraction );
			gEngfuncs.pTriAPI->Vertex3fv( vLastPosition );
			gEngfuncs.pTriAPI->TexCoord2f( 1, flFraction );
			gEngfuncs.pTriAPI->Vertex3fv( vPosition );
		}
		vLastPosition = vPosition;
		flLastFraction = flFraction;
	}
	gEngfuncs.pTriAPI->End();
	gEngfuncs.pTriAPI->RenderMode( kRenderNormal );
}

void TriCone::Draw()
{
	Draw_BeamCone( m_vOrigin, m_vAngles, m_flSize, m_flSize, 12,
		m_flBrightness, m_pTexture, m_iRendermode, m_iFrame, m_vColor );
}
