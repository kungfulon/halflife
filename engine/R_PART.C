#include "engine_common.h"
#include "../common/compiler.h"
#ifdef SW_ENGINE
#include "client.h"
#include "model.h"
#include "mem.h"
#include "zone.h"
#include "host.h"
#include "Random.h"
#include "server.h"
#include "pr_dlls.h"
#include "conprint.h"
#include "customentity.h"
#else
#include "server_internal.h"
#include "pmove.h"
#include "r_studio.h"
#endif
#include "client_api.h"
#include "r_part.h"
#include "cl_tent.h"
#include "cl_main.h"
#include "r_trans.h"
#include "r_triangle.h"
#ifdef SW_ENGINE
#include "engine_color.h"
#include "r_shared.h"
#include "d_iface.h"
#define PARTICLE_PACKED_COLOR( c ) hlRGB( host_basepal, (c) )
#else
#include "GLQUAKE.H"
#define PARTICLE_PACKED_COLOR( c ) 0
#endif
#include "pm_movevars.h"
#include <math.h>
#include <stdlib.h>

extern qboolean filterMode;
extern float filterColorRed;
extern float filterColorGreen;
extern float filterColorBlue;
extern float filterBrightness;
extern cvar_t tracerRed;
extern cvar_t tracerGreen;
extern cvar_t tracerAlpha;
extern cvar_t tracerBlue;
extern model_t *cl_sprite_dot;
extern cvar_t egon_amplitude;
#ifndef SW_ENGINE
extern float gWorldToScreen[16];
#endif
cl_entity_t *ClientDLL_GetUserEntity( int index );
mnode_t *PVSNode( mnode_t *node, vec_t *emins, vec_t *emaxs );
qboolean R_CullBox( vec_t *mins, vec_t *maxs );
int ModelFrameCount( model_t *model );
void VectorMatrix( vec_t *forward, vec_t *right, vec_t *up );
extern vec3_t r_origin;
extern cvar_t tracerLength;
extern float r_avertexnormals[162][3];
extern word *host_basepal;
#ifndef SW_ENGINE
void *Hunk_AllocName( int size, char *name );
#endif
void COM_StripExtension( char *in, char *out );
void COM_FixSlashes( char *pname );

#define MAX_BEAMS 128
#define NUMVERTEXNORMALS 162
#define NOISE_DIVISIONS 128

int ramp1[8] = { 111, 109, 107, 105, 103, 101, 99, 97 };
int ramp2[8] = { 111, 110, 109, 108, 107, 106, 104, 102 };
int ramp3[8] = { 109, 107, 6, 5, 4, 3, 0, 0 };
int gSparkRamp[9] = { 254, 253, 252, 111, 110, 109, 108, 103, 96 };
color24 gTracerColors[12] =
{
	{ 255, 255, 255 },
	{ 255, 0, 0 },
	{ 0, 255, 0 },
	{ 0, 0, 255 },
	{ 0, 0, 0 },
	{ 255, 167, 17 },
	{ 255, 130, 90 },
	{ 55, 60, 144 },
	{ 255, 130, 90 },
	{ 255, 140, 90 },
	{ 200, 130, 90 },
	{ 255, 120, 70 }
};
particle_t *active_particles;
particle_t *free_particles;
particle_t *gpActiveTracers;
particle_t *particles;
int r_numparticles;
int cl_numbeamentities;
cl_entity_t *cl_beamentities[64];
vec3_t r_pright;
vec3_t r_pup;
vec3_t r_ppn;
static BEAM *gBeams;
static BEAM *gpActiveBeams;
static BEAM *gpFreeBeams;
static int gBeamsIndex = 0;
vec_t avelocities[162][3];
float beamlength = 16;
vec3_t avelocity = { 23, 7, 3 };
float partstep = 0.01f;
float timescale = 0.01f;
static float gTracerSize[10] = { 1.5, 0.5, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0 };
float gNoise[129];

static void R_TracerDraw( void );

void R_BeamInit( void )
{
	gBeams = Hunk_AllocName( MAX_BEAMS * sizeof( BEAM ), "lightning" );
}

void R_BeamClear( void )
{
	int i;
	gpFreeBeams = gBeams;
	gpActiveBeams = NULL;
	Q_memset( gBeams, 0, MAX_BEAMS * sizeof( BEAM ) );
	for ( i = 0; i < MAX_BEAMS; ++i )
		gBeams[i].next = &gBeams[i + 1];
	gBeams[MAX_BEAMS - 1].next = NULL;
}

void R_InitParticles( void )
{
	int i = COM_CheckParm( "-particles" );
	if ( i )
	{
		r_numparticles = Q_atoi( com_argv[i+1] );
		if ( r_numparticles < 512 )
			r_numparticles = 512;
	}
	else
		r_numparticles = 2048;
	particles = Hunk_AllocName( r_numparticles * sizeof( particle_t ), "particles" );
	R_BeamInit();
}

void R_EntityParticles( struct cl_entity_s *ent )
{
	int count = NUMVERTEXNORMALS;
	int i;
	particle_t *p;
	float angle, sr, sp, sy, cr, cp, cy;
	vec3_t forward;
	float dist = 64;

	if ( !avelocities[0][0] )
	{
		for ( i = 0; i < NUMVERTEXNORMALS * 3; ++i )
			*(vec_t *)((byte *)&avelocities + i * sizeof( vec_t )) = RandomFloat( 0, 2.55 );
	}
	for ( i = 0; i < count; ++i )
	{
		angle = cl.time * avelocities[i][0];
		sy = sin( angle );
		cy = cos( angle );
		angle = cl.time * avelocities[i][1];
		sp = sin( angle );
		cp = cos( angle );

		forward[0] = cp * cy;
		forward[1] = cp * sy;
		forward[2] = -sp;

		if ( !free_particles )
			return;
		p = free_particles;
		free_particles = p->next;
		p->next = active_particles;
		active_particles = p;
		p->die = cl.time + 0.01;
		p->color = 0x6f;
		p->packedColor = PARTICLE_PACKED_COLOR( p->color );
		p->type = pt_explode;
		p->org[0] = ent->origin[0] + r_avertexnormals[i][0] * dist + forward[0] * beamlength;
		p->org[1] = ent->origin[1] + r_avertexnormals[i][1] * dist + forward[1] * beamlength;
		p->org[2] = ent->origin[2] + r_avertexnormals[i][2] * dist + forward[2] * beamlength;
	}
}

void R_ClearParticles( void )
{
	int i;

	active_particles = NULL;
	gpActiveTracers = NULL;
	free_particles = particles;
	for ( i = 0; i < r_numparticles; ++i )
		particles[i].next = &particles[i+1];
	particles[r_numparticles-1].next = NULL;
	R_BeamClear();
}

void R_FreeDeadParticles( particle_t **ppparticles )
{
	particle_t *kill, *p;
	while ( 1 )
	{
		kill = *ppparticles;
		if ( kill && kill->die < cl.time )
		{
			if ( kill->deathfunc )
				kill->deathfunc( kill );
			kill->deathfunc = NULL;
			*ppparticles = kill->next;
			kill->next = free_particles;
			free_particles = kill;
			continue;
		}
		break;
	}
	for ( p = *ppparticles; p; p = p->next )
	{
		while ( 1 )
		{
			kill = p->next;
			if ( kill && kill->die < cl.time )
			{
				if ( kill->deathfunc )
					kill->deathfunc( kill );
				kill->deathfunc = NULL;
				p->next = kill->next;
				kill->next = free_particles;
				free_particles = kill;
				continue;
			}
			break;
		}
	}
}

void R_ReadPointFile_f( void )
{
	FILE *f;
	vec3_t org;
	int r, c;
	particle_t *p;
	char name[260], base[256];

	if ( !cl.worldmodel )
		return;
	COM_StripExtension( cl.worldmodel->name, base );
	snprintf( name, sizeof( name ), "%s.pts", base );
	name[sizeof( name ) - 1] = 0;
	COM_FixSlashes( name );
	f = fopen( name, "rb" );
	if ( f == FILESYSTEM_INVALID_HANDLE )
	{
		Con_Printf( "couldn't open %s\n", name );
		return;
	}
	Con_Printf( "Reading %s...\n", name );
	c = 0;
	for ( ;; )
	{
		r = fscanf( f, "%f %f %f\n", &org[0], &org[1], &org[2] );
		if ( r != 3 )
			break;
		++c;
		if ( !free_particles )
		{
			Con_Printf( "Not enough free particles\n" );
			break;
		}
		p = free_particles;
		free_particles = p->next;
		p->next = active_particles;
		active_particles = p;
		p->die = 99999;
		p->color = (-c) & 15;
		p->packedColor = PARTICLE_PACKED_COLOR( p->color );
		p->type = pt_static;
		VectorCopy( vec3_origin, p->vel );
		VectorCopy( org, p->org );
	}
	fclose( f );
	Con_Printf( "%i points read\n", c );
}

void R_RunParticleEffect( vec_t *org, vec_t *dir, int color, int count )
{
	int i, j;
	particle_t *p;

	for ( i = 0; i < count; i++ )
	{
		if ( !free_particles )
			return;
		p = free_particles;
		free_particles = p->next;
		p->next = active_particles;
		active_particles = p;
		if ( count == 1024 )
		{
			p->die = cl.time + 5;
			p->color = ramp1[0];
			p->packedColor = PARTICLE_PACKED_COLOR( p->color );
			p->ramp = RandomLong( 0, 3 );
			if ( i & 1 )
			{
				p->type = pt_explode;
				for ( j = 0; j < 3; j++ )
				{
					p->org[j] = org[j] + RandomFloat( -16, 16 );
					p->vel[j] = RandomFloat( -256, 256 );
				}
			}
			else
			{
				p->type = pt_explode2;
				for ( j = 0; j < 3; j++ )
				{
					p->org[j] = org[j] + RandomFloat( -16, 16 );
					p->vel[j] = RandomFloat( -256, 256 );
				}
			}
		}
		else
		{
			p->die = cl.time + RandomFloat( 0, 0.4 );
			p->color = (color & ~7) + RandomLong( 0, 7 );
			p->packedColor = PARTICLE_PACKED_COLOR( p->color );
			p->type = pt_slowgrav;
			for ( j = 0; j < 3; ++j )
			{
				p->org[j] = org[j] + RandomFloat( -8, 8 );
				p->vel[j] = dir[j] * 15;
			}
		}
	}
}

void R_ParseParticleEffect( void )
{
	vec3_t org, dir;
	int i, count, msgcount, color;

	for ( i = 0; i < 3; ++i )
		org[i] = MSG_ReadCoord( &net_message );
	for ( i = 0; i < 3; ++i )
		dir[i] = MSG_ReadChar() * (1.0 / 16);
	msgcount = MSG_ReadByte();
	color = MSG_ReadByte();
	count = msgcount == 255 ? 1024 : msgcount;
	R_RunParticleEffect( org, dir, color, count );
}

void R_ParticleExplosion( vec_t *org )
{
	int i, j;
	particle_t *p;

	for ( i = 0; i < 1024; ++i )
	{
		if ( !free_particles )
			return;
		p = free_particles;
		free_particles = p->next;
		p->next = active_particles;
		active_particles = p;
		p->die = cl.time + 5;
		p->color = ramp1[0];
		p->packedColor = PARTICLE_PACKED_COLOR( p->color );
		p->ramp = RandomLong( 0, 3 );
		p->type = (i & 1) ? pt_explode : pt_explode2;
		do
		{
			for ( j = 0; j < 3; ++j )
				p->vel[j] = RandomFloat( -512, 512 );
		} while ( DotProduct( p->vel, p->vel ) > 512 * 512 );
		for ( j = 0; j < 3; j++ )
			p->org[j] = org[j] + p->vel[j] * 0.25f;
	}
}

void R_ParticleExplosion2( vec_t *org, int colorStart, int colorLength )
{
	int i, j;
	particle_t *p;
	int colorMod = 0;

	for ( i = 0; i < 512; ++i )
	{
		if ( !free_particles )
			return;
		p = free_particles;
		free_particles = p->next;
		p->next = active_particles;
		active_particles = p;
		p->die = cl.time + 0.3;
		p->color = colorStart + colorMod % colorLength;
		colorMod++;
		p->packedColor = PARTICLE_PACKED_COLOR( p->color );
		p->type = pt_blob;
		for ( j = 0; j < 3; j++ )
		{
			p->org[j] = org[j] + RandomFloat( -16, 16 );
			p->vel[j] = RandomFloat( -256, 256 );
		}
	}
}

void R_BlobExplosion( vec_t *org )
{
	int i, j;
	particle_t *p;

	for ( i = 0; i < 1024; ++i )
	{
		if ( !free_particles )
			return;
		p = free_particles;
		free_particles = p->next;
		p->next = active_particles;
		active_particles = p;
		p->die = cl.time + RandomFloat( 1, 1.4 );
		if ( i & 1 )
		{
			p->type = pt_blob;
			p->color = RandomLong( 66, 71 );
			p->packedColor = PARTICLE_PACKED_COLOR( p->color );
			for ( j = 0; j < 3; j++ )
			{
				p->org[j] = org[j] + RandomFloat( -16, 16 );
				p->vel[j] = RandomFloat( -256, 256 );
			}
		}
		else
		{
			p->type = pt_blob2;
			p->color = RandomLong( 150, 155 );
			p->packedColor = PARTICLE_PACKED_COLOR( p->color );
			for ( j = 0; j < 3; j++ )
			{
				p->org[j] = org[j] + RandomFloat( -16, 16 );
				p->vel[j] = RandomFloat( -256, 256 );
			}
		}
	}
}

particle_t *R_TracerParticles( vec_t *org, vec_t *vel, float life )
{
	int i;
	particle_t *p;

	if ( !free_particles )
		return NULL;
	p = free_particles;
	free_particles = p->next;
	p->next = gpActiveTracers;
	gpActiveTracers = p;
	p->die = cl.time + life;
	p->color = 4;
	p->packedColor = 255;
	p->type = pt_static;
	p->ramp = tracerLength.value;
	for ( i = 0; i < 3; ++i )
	{
		p->org[i] = org[i];
		p->vel[i] = vel[i];
	}
	return p;
}

void R_UserTracerParticle(vec_t *org, vec_t *vel, float life, int colorIndex, float length, unsigned char context, void (*deathfunc)(struct particle_s *))
{
	int i;
	particle_t *p;

	if ( colorIndex < 0 )
	{
		Con_Printf( "UserTracer with color < 0\n" );
		return;
	}
	if ( colorIndex > 12 )
	{
		Con_Printf( "UserTracer with color > %d\n", 12 );
		return;
	}
	if ( !free_particles )
		return;
	p = free_particles;
	free_particles = p->next;
	p->next = gpActiveTracers;
	gpActiveTracers = p;
	p->die = cl.time + life;
	p->color = colorIndex;
	p->packedColor = 255;
	p->type = pt_static;
	p->ramp = length;
	for ( i = 0; i < 3; ++i )
	{
		p->org[i] = org[i];
		p->vel[i] = vel[i];
	}
	p->deathfunc = deathfunc;
	p->context = context;
}

void R_SparkStreaks( vec_t *pos, int count, int velocityMin, int velocityMax )
{
	int i, j;
	particle_t *p;

	for ( i = 0; i < count; ++i )
	{
		if ( !free_particles )
			return;
		p = free_particles;
		free_particles = p->next;
		p->next = gpActiveTracers;
		gpActiveTracers = p;
		p->die = cl.time + RandomFloat( 0.1, 0.5 );
		p->color = 5;
		p->packedColor = 255;
		p->type = pt_grav;
		p->ramp = 0.5;
		for ( j = 0; j < 3; ++j )
		{
			p->org[j] = pos[j];
			p->vel[j] = RandomFloat( velocityMin, velocityMax );
		}
	}
}

void R_BulletImpactParticles( vec_t *pos )
{
	int i, quantity, color;
	float dist;
	particle_t *p;
	vec3_t dir;

	VectorSubtract( pos, r_origin, dir );
	dist = Length( dir );
	if ( dist > 1000 )
		quantity = 0;
	else
		quantity = (1000 - dist) / 100;
	if ( !quantity )
		quantity = 1;
	color = 3 - (30 * quantity) / 100;
	quantity *= 4;
	R_SparkStreaks( pos, 2, -200, 200 );
	for ( i = 0; i < quantity; ++i )
	{
		if ( !free_particles )
			return;
		p = free_particles;
		free_particles = p->next;
		p->next = active_particles;
		active_particles = p;
		VectorCopy( pos, p->org );
		dir[0] = RandomFloat( -1, 1 );
		dir[1] = RandomFloat( -1, 1 );
		dir[2] = RandomFloat( -1, 1 );
		VectorCopy( dir, p->vel );
		VectorScale( p->vel, RandomFloat( 50, 100 ), p->vel );
		p->color = 3 - color;
		p->packedColor = PARTICLE_PACKED_COLOR( p->color + RandomLong( 0, 5 ) );
		p->type = pt_grav;
		p->die = cl.time + 0.5;
	}
}

void R_FlickerParticles( vec_t *org )
{
	int i, j;
	particle_t *p;

	for ( i = 0; i < 15; ++i )
	{
		if ( !free_particles )
			return;
		p = free_particles;
		free_particles = p->next;
		p->next = active_particles;
		active_particles = p;
		for ( j = 0; j < 3; ++j )
		{
			p->org[j] = org[j];
			p->vel[j] = RandomFloat( -32, 32 );
		}
		p->vel[2] = RandomFloat( 80, 143 );
		p->die = cl.time + 2;
		p->ramp = 0;
		p->color = 254;
		p->packedColor = PARTICLE_PACKED_COLOR( p->color );
		p->type = pt_blob2;
	}
}

void R_StreakSplash( vec_t *pos, vec_t *dir, int color, int count, float speed, int velocityMin, int velocityMax )
{
	int i, j;
	particle_t *p;
	vec3_t initialVelocity;

	VectorScale( dir, speed, initialVelocity );
	for ( i = 0; i < count; ++i )
	{
		if ( !free_particles )
			return;
		p = free_particles;
		free_particles = p->next;
		p->next = gpActiveTracers;
		gpActiveTracers = p;
		p->die = cl.time + RandomFloat( 0.1, 0.5 );
		p->color = color;
		p->packedColor = 255;
		p->type = pt_grav;
		p->ramp = 1;
		for ( j = 0; j < 3; ++j )
		{
			p->org[j] = pos[j];
			p->vel[j] = initialVelocity[j] + RandomFloat( velocityMin, velocityMax );
		}
	}
}

void R_ParticleBurst( vec_t *pos, int size, int color, float life )
{
	int i, j, k;
	particle_t *p;
	vec3_t dir, dest;
	float velocity, dist;

	for ( i = -16; i < 16; ++i )
	{
		for ( j = -16; j < 16; ++j )
		{
			if ( !free_particles )
				return;
			p = free_particles;
			free_particles = p->next;
			p->next = active_particles;
			active_particles = p;
			p->color = color + RandomLong( 0, 10 );
			p->packedColor = PARTICLE_PACKED_COLOR( p->color );
			p->type = pt_static;
			VectorCopy( pos, p->org );
			dest[0] = pos[0] + RandomFloat( -size, size );
			dest[1] = pos[1] + RandomFloat( -size, size );
			dest[2] = pos[2] + RandomFloat( -size, size );
			VectorSubtract( dest, p->org, dir );
			dist = VectorNormalize( dir );
			velocity = dist / life;
			p->die = cl.time + life + RandomFloat( -0.5, 0.5 );
			VectorScale( dir, velocity, p->vel );
		}
	}
}

void R_LavaSplash( vec_t *org )
{
	int i, j, k;
	particle_t *p;
	float vel;
	vec3_t dir;

	for ( i = -16; i < 16; i++ )
	{
		for ( j = -16; j < 16; j++ )
		{
			for ( k = 0; k < 1; ++k )
			{
				if ( !free_particles )
					return;
				p = free_particles;
				free_particles = p->next;
				p->next = active_particles;
				active_particles = p;
				p->die = cl.time + RandomFloat( 2, 2.62 );
				p->color = RandomLong( 224, 231 );
				p->packedColor = PARTICLE_PACKED_COLOR( p->color );
				p->type = pt_slowgrav;
				dir[0] = j * 8 + RandomFloat( 0, 7 );
				dir[1] = i * 8 + RandomFloat( 0, 7 );
				dir[2] = 256;
				p->org[0] = org[0] + dir[0];
				p->org[1] = org[1] + dir[1];
				p->org[2] = org[2] + RandomFloat( 0, 63 );
				VectorNormalize( dir );
				vel = RandomFloat( 50, 113 );
				VectorScale( dir, vel, p->vel );
			}
		}
	}
}

void R_LargeFunnel( vec_t *org, int reverse )
{
	int i, j;
	particle_t *p;
	float vel;
	vec3_t dir, dest;
	float flDist;

	for ( i = -256; i <= 256; i += 32 )
	{
		for ( j = -256; j <= 256; j += 32 )
		{
			if ( !free_particles )
				return;
			p = free_particles;
			free_particles = p->next;
			p->next = active_particles;
			active_particles = p;
			if ( reverse )
			{
				VectorCopy( org, p->org );
				dest[0] = org[0] + i;
				dest[1] = org[1] + j;
				dest[2] = org[2] + RandomFloat( 100, 800 );
				VectorSubtract( dest, p->org, dir );
				vel = dest[2] / 8;
			}
			else
			{
				p->org[0] = org[0] + i;
				p->org[1] = org[1] + j;
				p->org[2] = org[2] + RandomFloat( 100, 800 );
				VectorSubtract( org, p->org, dir );
				vel = p->org[2] / 8;
			}
			p->color = 244;
			p->packedColor = PARTICLE_PACKED_COLOR( p->color );
			p->type = pt_static;
			flDist = VectorNormalize( dir );
			if ( vel < 64 )
				vel = 64;
			vel += RandomFloat( 64, 128 );
			VectorScale( dir, vel, p->vel );
			p->die = cl.time + flDist / vel;
		}
	}
}

void R_TeleportSplash( vec_t *org )
{
	int i, j, k;
	particle_t *p;
	float vel;
	vec3_t dir;

	for ( i = -16; i < 16; i += 4 )
	{
		for ( j = -16; j < 16; j += 4 )
		{
			for ( k = -24; k < 32; k += 4 )
			{
				if ( !free_particles )
					return;
				p = free_particles;
				free_particles = p->next;
				p->next = active_particles;
				active_particles = p;
				p->die = cl.time + RandomFloat( 0.2, 0.34 );
				p->color = RandomLong( 7, 14 );
				p->packedColor = PARTICLE_PACKED_COLOR( p->color );
				p->type = pt_slowgrav;
				dir[0] = j * 8;
				dir[1] = i * 8;
				dir[2] = k * 8;
				p->org[0] = org[0] + i + RandomFloat( 0, 3 );
				p->org[1] = org[1] + j + RandomFloat( 0, 3 );
				p->org[2] = org[2] + k + RandomFloat( 0, 3 );
				VectorNormalize( dir );
				vel = RandomFloat( 50, 113 );
				VectorScale( dir, vel, p->vel );
			}
		}
	}
}

void R_ShowLine( vec_t *start, vec_t *end )
{
	vec3_t vec;
	float len;
	particle_t *p;
	int dec = 5;
	int tracercount; // Recorded in DWARF. No use survives in this build.

	VectorSubtract( end, start, vec );
	len = VectorNormalize( vec );
	VectorScale( vec, dec, vec );
	while ( len > 0 )
	{
		len -= dec;
		if ( !free_particles )
			return;
		p = free_particles;
		free_particles = p->next;
		p->next = active_particles;
		active_particles = p;
		VectorCopy( vec3_origin, p->vel );
		p->die = cl.time + 30;
		p->color = 75;
		p->packedColor = PARTICLE_PACKED_COLOR( p->color );
		p->type = pt_static;
		VectorCopy( start, p->org );
		VectorAdd( start, vec, start );
	}
}

void R_BloodStream( vec_t *org, vec_t *dir, int pcolor, int speed )
{
	vec3_t dirCopy;
	float arc;
	int count, count2;
	particle_t *p;
	float num;
	int speedCopy;

	VectorNormalize( dir );
	speedCopy = speed;
	arc = 0.05f;
	for ( count = 0; count < 100; ++count )
	{
		if ( !free_particles )
			return;
		p = free_particles;
		free_particles = p->next;
		p->next = active_particles;
		active_particles = p;
		p->die = cl.time + 2;
		p->color = pcolor + RandomLong( 0, 9 );
		p->packedColor = PARTICLE_PACKED_COLOR( p->color );
		p->type = pt_vox_grav;
		VectorCopy( org, p->org );
		VectorCopy( dir, dirCopy );
		dirCopy[2] -= arc;
		arc -= 0.005;
		VectorScale( dirCopy, speedCopy, p->vel );
		speedCopy -= 0.00001;
	}

	arc = 0.075f;
	for ( count = 0; count < speed / 5; count++ )
	{
		if ( !free_particles )
			return;
		p = free_particles;
		free_particles = p->next;
		p->next = active_particles;
		active_particles = p;
		p->die = cl.time + 3;
		p->color = pcolor + RandomLong( 0, 9 );
		p->packedColor = PARTICLE_PACKED_COLOR( p->color );
		p->type = pt_vox_slowgrav;
		VectorCopy( org, p->org );
		VectorCopy( dir, dirCopy );
		dirCopy[2] -= arc;
		arc -= 0.005;
		num = RandomFloat( 0, 1 );
		VectorScale( dirCopy, num * 1.7, dirCopy );
		speedCopy = speed * num;
		VectorScale( dirCopy, speedCopy, p->vel );
		for ( count2 = 0; count2 < 2; ++count2 )
		{
			if ( !free_particles )
				return;
			p = free_particles;
			free_particles = p->next;
			p->next = active_particles;
			active_particles = p;
			p->die = cl.time + 3;
			p->color = pcolor + RandomLong( 0, 9 );
			p->packedColor = PARTICLE_PACKED_COLOR( p->color );
			p->type = pt_vox_slowgrav;
			p->org[0] = org[0] + RandomFloat( -1, 1 );
			p->org[1] = org[1] + RandomFloat( -1, 1 );
			p->org[2] = org[2] + RandomFloat( -1, 1 );
			VectorCopy( dir, dirCopy );
			dirCopy[2] -= arc;
			VectorScale( dirCopy, num * 1.7, dirCopy );
			VectorScale( dirCopy, speedCopy, p->vel );
		}
	}
}

void R_Blood( vec_t *org, vec_t *dir, int pcolor, int speed )
{
	vec3_t dirCopy, orgCopy;
	float arc;
	int count, count2;
	particle_t *p;
	int pspeed = 3 * speed;

	VectorNormalize( dir );
	for ( count = 0; count < speed / 2; ++count )
	{
		orgCopy[0] = org[0] + RandomFloat( -3, 3 );
		orgCopy[1] = org[1] + RandomFloat( -3, 3 );
		orgCopy[2] = org[2] + RandomFloat( -3, 3 );
		dirCopy[0] = dir[0] + RandomFloat( -0.06, 0.06 );
		dirCopy[1] = dir[1] + RandomFloat( -0.06, 0.06 );
		dirCopy[2] = dir[2] + RandomFloat( -0.06, 0.06 );
		for ( count2 = 0; count2 < 8; ++count2 )
		{
			if ( !free_particles )
				return;
			p = free_particles;
			free_particles = p->next;
			p->next = active_particles;
			active_particles = p;
			p->die = cl.time + 1.5;
			p->color = pcolor + RandomLong( 0, 9 );
			p->packedColor = PARTICLE_PACKED_COLOR( p->color );
			p->type = pt_vox_grav;
			p->org[0] = orgCopy[0] + RandomFloat( -1, 1 );
			p->org[1] = orgCopy[1] + RandomFloat( -1, 1 );
			p->org[2] = orgCopy[2] + RandomFloat( -1, 1 );
			VectorScale( dirCopy, pspeed, p->vel );
		}
		pspeed -= speed;
	}
}

void R_RocketTrail( vec_t *start, vec_t *end, int type )
{
	vec3_t vec, right, up;
	float len;
	int j;
#ifdef SW_ENGINE
	static int tracercount;
	particle_t *p;
	int dec;
#else
	particle_t *p;
	int dec;
	static int tracercount;
#endif

	VectorSubtract( end, start, vec );
	len = VectorNormalize( vec );
	if ( type == 7 )
	{
		VectorMatrix( vec, right, up );
		dec = 1;
	}
	else if ( type < 128 )
		dec = 3;
	else
	{
		dec = 1;
		type -= 128;
	}
	VectorScale( vec, dec, vec );
	while ( len > 0 )
	{
		len -= dec;
		if ( !free_particles )
			return;
		p = free_particles;
		free_particles = p->next;
		p->next = active_particles;
		active_particles = p;
		VectorCopy( vec3_origin, p->vel );
		p->die = cl.time + 2;
		switch ( type )
		{
		case 0:
			p->ramp = RandomLong( 0, 3 );
			p->color = ramp3[(int)p->ramp];
			p->type = pt_fire;
			for ( j = 0; j < 3; ++j )
				p->org[j] = start[j] + RandomFloat( -3, 3 );
			break;
		case 1:
			p->ramp = RandomLong( 2, 5 );
			p->color = ramp3[(int)p->ramp];
			p->type = pt_fire;
			for ( j = 0; j < 3; ++j )
				p->org[j] = start[j] + RandomFloat( -3, 3 );
			break;
		case 2:
			p->type = pt_grav;
			p->color = RandomLong( 67, 74 );
			for ( j = 0; j < 3; ++j )
				p->org[j] = start[j] + RandomFloat( -3, 3 );
			break;
		case 3:
		case 5:
			p->die = cl.time + 0.5;
			p->type = pt_static;
			if ( type == 3 )
				p->color = 52 + ((tracercount & 4) << 1);
			else
				p->color = 230 + ((tracercount & 4) << 1);
			tracercount++;
			VectorCopy( start, p->org );
			if ( tracercount & 1 )
			{
				p->vel[0] = vec[1] * 30;
				p->vel[1] = -vec[0] * 30;
			}
			else
			{
				p->vel[0] = -vec[1] * 30;
				p->vel[1] = vec[0] * 30;
			}
			break;
		case 4:
			p->type = pt_grav;
			p->color = RandomLong( 67, 70 );
			for ( j = 0; j < 3; ++j )
				p->org[j] = start[j] + RandomFloat( -3, 3 );
			len -= 3;
			break;
		case 6:
			p->ramp = RandomLong( 0, 3 );
			p->type = pt_fire;
			p->color = ramp3[(int)p->ramp];
			VectorCopy( start, p->org );
			break;
		case 7:
			{
				float s, c, x, y;
				s = RandomLong( 0, 65535 );
				c = RandomLong( 8, 16 );
				x = sin( s ) * c;
				y = cos( s ) * c;
				for ( j = 0; j < 3; ++j )
					p->org[j] = start[j] + x * right[j] + y * up[j];
				VectorSubtract( start, p->org, p->vel );
				VectorScale( p->vel, 2, p->vel );
				VectorMA( p->vel, RandomFloat( 96, 111 ), vec, p->vel );
				p->die = cl.time + 2;
				p->type = pt_explode2;
				p->ramp = RandomLong( 0, 3 );
				p->color = ramp3[(int)p->ramp];
			}
			break;
		}
		p->packedColor = PARTICLE_PACKED_COLOR( p->color );
		VectorAdd( start, vec, start );
	}
}

void R_DrawParticles( void )
{
	particle_t *p;
	float grav;
	int i;
	float time2, time3, time1, dvel, frametime;
#ifdef SW_ENGINE
	D_StartParticles();
	VectorScale( vright, xscaleshrink, r_pright );
	VectorScale( vup, yscaleshrink, r_pup );
	VectorCopy( vpn, r_ppn );
#else
	vec3_t up, right;
	float scale;

	GL_Bind( particletexture );
	qglEnable( GL_ALPHA_TEST );
	qglEnable( GL_BLEND );
	qglTexEnvf( GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE );
	qglBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
	qglBegin( GL_TRIANGLES );

	VectorScale( vup, 1.5, up );
	VectorScale( vright, 1.5, right );
#endif
	frametime = cl.time - cl.oldtime;
	time3 = frametime * 15;
	time2 = frametime * 10;
	time1 = frametime * 5;
	grav = frametime * movevars.gravity * 0.05;
	dvel = 4 * frametime;

	R_FreeDeadParticles( &active_particles );
	for ( p = active_particles; p; p = p->next )
	{
		if ( p->type != pt_blob )
#ifdef SW_ENGINE
			D_DrawParticle( p );
#else
		{
			scale = (p->org[0] - r_origin[0]) * vpn[0] + (p->org[1] - r_origin[1]) * vpn[1]
				+ (p->org[2] - r_origin[2]) * vpn[2];
			if ( scale < 20 )
				scale = 1;
			else
				scale = 1 + scale * 0.004;

			word *pb = &host_basepal[p->color * 4];
			byte rgba[4];
			if ( filterMode )
			{
				rgba[0] = (unsigned int)pb[2] * filterColorRed * filterBrightness;
				rgba[1] = (unsigned int)pb[1] * filterColorGreen * filterBrightness;
				rgba[2] = (unsigned int)pb[0] * filterColorBlue * filterBrightness;
				rgba[3] = 255 * filterBrightness * filterBrightness;
			}
			else
			{
				rgba[0] = pb[2];
				rgba[1] = pb[1];
				rgba[2] = pb[0];
				rgba[3] = 255;
			}
			qglColor3ubv( rgba );
			qglTexCoord2f( 0, 0 );
			qglVertex3fv( p->org );
			qglTexCoord2f( 1, 0 );
			qglVertex3f( p->org[0] + up[0] * scale, p->org[1] + up[1] * scale, p->org[2] + up[2] * scale );
			qglTexCoord2f( 0, 1 );
			qglVertex3f( p->org[0] + right[0] * scale, p->org[1] + right[1] * scale, p->org[2] + right[2] * scale );
		}

#endif
		if ( p->type != pt_clientcustom )
		{
			p->org[0] += p->vel[0] * frametime;
			p->org[1] += p->vel[1] * frametime;
			p->org[2] += p->vel[2] * frametime;
		}

		switch ( p->type )
		{
		case pt_static:
			break;
		case pt_fire:
			p->ramp += time1;
			if ( p->ramp >= 6 )
				p->die = -1;
			else
			{
				p->color = ramp3[(int)p->ramp];
				p->packedColor = PARTICLE_PACKED_COLOR( p->color );
			}
			p->vel[2] += grav;
			break;
		case pt_explode:
			p->ramp += time2;
			if ( p->ramp >= 8 )
				p->die = -1;
			else
			{
				p->color = ramp1[(int)p->ramp];
				p->packedColor = PARTICLE_PACKED_COLOR( p->color );
			}
			for ( i = 0; i < 3; ++i )
				p->vel[i] += p->vel[i] * dvel;
			p->vel[2] -= grav;
			break;
		case pt_explode2:
			p->ramp += time3;
			if ( p->ramp >= 8 )
				p->die = -1;
			else
			{
				p->color = ramp2[(int)p->ramp];
				p->packedColor = PARTICLE_PACKED_COLOR( p->color );
			}
			for ( i = 0; i < 3; ++i )
				p->vel[i] -= p->vel[i] * frametime;
			p->vel[2] -= grav;
			break;
		case pt_blob:
		case pt_blob2:
			p->ramp += time2;
			if ( p->ramp >= 9 )
				p->ramp = 0;
			p->color = gSparkRamp[(int)p->ramp];
			p->packedColor = PARTICLE_PACKED_COLOR( p->color );
			p->vel[0] -= p->vel[0] * 0.5 * frametime;
			p->vel[1] -= p->vel[1] * 0.5 * frametime;
			p->vel[2] -= grav * 5;
			p->type = RandomLong( 0, 3 ) ? pt_blob : pt_blob2;
			break;
		case pt_grav:
			p->vel[2] -= grav * 20;
			break;
		case pt_slowgrav:
			p->vel[2] = grav;
			break;
		case pt_vox_grav:
			p->vel[2] -= grav * 8;
			break;
		case pt_vox_slowgrav:
			p->vel[2] -= grav * 4;
			break;
		case pt_clientcustom:
			if ( p->callback )
				p->callback( p, frametime );
			break;
		}
	}
#ifndef SW_ENGINE
	qglEnd();
#endif
	R_TracerDraw();
	R_BeamDrawList();
#ifdef SW_ENGINE
	D_EndParticles();
#else
	qglDisable( GL_BLEND );
	qglDisable( GL_ALPHA_TEST );
#endif
}

static void R_TracerDraw( void )
{
	float scale, attenuation, frametime, clipDist, gravity, size;
	vec3_t up, right, start, end;
	particle_t *p;
	vec3_t screenLast, screen, tmp, normal;
	int clip;
	qboolean draw;

	if ( !gpActiveTracers )
		return;
	gTracerColors[4].r = tracerRed.value * tracerAlpha.value * 255;
	gTracerColors[4].g = tracerGreen.value * tracerAlpha.value * 255;
	gTracerColors[4].b = tracerBlue.value * tracerAlpha.value * 255;
	R_FreeDeadParticles( &gpActiveTracers );

	frametime = cl.time - cl.oldtime;
	VectorScale( vup, 1.5, up );
	VectorScale( vright, 1.5, right );
	if ( !tri.SpriteTexture( cl_sprite_dot, 0 ) )
		return;
	gravity = movevars.gravity * frametime;
	clipDist = DotProduct( r_origin, vpn );
	attenuation = 1.0 - frametime * 0.9;
	if ( attenuation < 0 )
		attenuation = 0;
	tri.RenderMode( kRenderTransAdd );
	tri.CullFace( TRI_NONE );

	for ( p = gpActiveTracers; p; p = p->next )
	{
		draw = true;
		color24 *pColor = gTracerColors + p->color;
		if ( p->die - 0.1 > cl.time )
			scale = 0.1 * p->ramp;
		else
			scale = (p->die - cl.time) * p->ramp;
		end[0] = p->org[0] + p->vel[0] * scale;
		end[1] = p->org[1] + p->vel[1] * scale;
		end[2] = p->org[2] + p->vel[2] * scale;
		VectorCopy( p->org, start );
		clip = ScreenTransform( start, screenLast );
		if ( !clip )
			clip = ScreenTransform( end, screen );
		if ( clip )
		{
			float fraction, dist1, dist2;
			dist1 = DotProduct( start, vpn ) - clipDist;
			dist2 = DotProduct( end, vpn ) - clipDist;
			if ( dist1 <= 0 && dist2 <= 0 )
			{
				draw = false;
			}
			else
			{
				fraction = dist2 - dist1;
				if ( fraction < 0.01 )
				{
					draw = false;
				}
				else
				{
					fraction = dist1 / fraction;
					if ( dist1 <= 0 )
					{
						start[0] += (end[0] - start[0]) * fraction;
						start[1] += (end[1] - start[1]) * fraction;
						start[2] += (end[2] - start[2]) * fraction;
					}
					else
					{
						end[0] = start[0] + (end[0] - start[0]) * fraction;
						end[1] = start[1] + (end[1] - start[1]) * fraction;
						end[2] = start[2] + (end[2] - start[2]) * fraction;
					}
					ScreenTransform( start, screenLast );
					ScreenTransform( end, screen );
				}
			}
		}
		if ( draw )
		{
			ScreenTransform( start, screenLast );
			ScreenTransform( end, screen );
			VectorSubtract( screen, screenLast, tmp );
			size = gTracerSize[p->type];
			tmp[2] = 0;
			VectorNormalize( tmp );
			VectorScale( vup, size * tmp[0], normal );
			VectorMA( normal, -tmp[1] * size, vright, normal );

			tri.Begin( TRI_QUADS );
			tri.Color4ub( pColor->r, pColor->g, pColor->b, p->packedColor );
			tri.Brightness( 0 );
			tri.TexCoord2f( 0, 0 );
			tri.Vertex3f( start[0] + normal[0], start[1] + normal[1], start[2] + normal[2] );
			tri.Brightness( 1 );
			tri.TexCoord2f( 0, 1 );
			tri.Vertex3f( end[0] + normal[0], end[1] + normal[1], end[2] + normal[2] );
			tri.Brightness( 1 );
			tri.TexCoord2f( 1, 1 );
			tri.Vertex3f( end[0] - normal[0], end[1] - normal[1], end[2] - normal[2] );
			tri.Brightness( 0 );
			tri.TexCoord2f( 1, 0 );
			tri.Vertex3f( start[0] - normal[0], start[1] - normal[1], start[2] - normal[2] );
			tri.End();
		}
		p->org[0] += frametime * p->vel[0];
		p->org[1] += frametime * p->vel[1];
		p->org[2] += frametime * p->vel[2];
		switch ( p->type )
		{
		case pt_grav:
			p->vel[2] -= gravity;
			p->vel[0] *= attenuation;
			p->vel[1] *= attenuation;
			p->packedColor = (p->die - cl.time) * 2 * 255;
			if ( p->packedColor > 255 )
				p->packedColor = 255;
			break;
		case pt_slowgrav:
			p->vel[2] = 0.05 * gravity;
			break;
		default:
			break;
		}
	}
	tri.CullFace( TRI_FRONT );
	tri.RenderMode( kRenderNormal );
}

#ifndef SW_ENGINE
#include "customentity.h"
#endif

BEAM *R_BeamAlloc( void )
{
	BEAM *pbeam;
	if ( !gpFreeBeams )
		return NULL;
	pbeam = gpFreeBeams;
	gpFreeBeams = gpFreeBeams->next;
	pbeam->next = gpActiveBeams;
	gpActiveBeams = pbeam;
	return pbeam;
}

BEAM *R_BeamLightning( vec_t *start, vec_t *end, int modelIndex, float life, float width, float amplitude, float brightness, float speed )
{
	BEAM *pbeam;

	pbeam = R_BeamAlloc();
	if ( !pbeam )
		return NULL;
	pbeam->die = cl.time;
	if ( modelIndex < 0 )
		return NULL;

	R_BeamSetup( pbeam, start, end, modelIndex, life, width, amplitude, brightness, speed );
	return pbeam;
}

void R_BeamSetup( BEAM *pbeam, vec_t *start, vec_t *end, int modelIndex, float life, float width, float amplitude, float brightness, float speed )
{
	model_t *sprite = CL_GetModelByIndex( modelIndex );
	if ( !sprite )
		return;

	pbeam->type = TE_BEAMPOINTS;
	pbeam->modelIndex = modelIndex;
	pbeam->frame = 0;
	pbeam->frameRate = 0;
	pbeam->frameCount = ModelFrameCount( sprite );
	VectorCopy( start, pbeam->source );
	VectorCopy( end, pbeam->target );
	VectorSubtract( end, start, pbeam->delta );
	pbeam->freq = cl.time * speed;
	pbeam->die = cl.time + life;
	pbeam->width = width;
	pbeam->amplitude = amplitude;
	pbeam->brightness = brightness;
	pbeam->speed = speed;
	if ( amplitude >= 0.5 )
		pbeam->segments = Length( pbeam->delta ) * 0.25 + 3;
	else
		pbeam->segments = Length( pbeam->delta ) * 0.075 + 3;
	pbeam->flags = 0;
	pbeam->pFollowModel = NULL;
}

void SetBeamAttributes( BEAM *pbeam, float r, float g, float b, float framerate, int startFrame )
{
	pbeam->frame = startFrame;
	pbeam->frameRate = framerate;
	pbeam->r = r;
	pbeam->g = g;
	pbeam->b = b;
}

void R_DrawBeamEntList( float frametime )
{
	BEAM beam;
	int i, beamType;
	cl_entity_t *ent;

	for ( i = 0; i < cl_numbeamentities; i++ )
	{
		ent = cl_beamentities[i];
		beamType = ent->curstate.rendermode & 15;
		R_BeamSetup( &beam, ent->origin, ent->curstate.angles, ent->curstate.movetype,
			0, ent->curstate.scale, ent->curstate.body * 0.01, CL_FxBlend( ent ) * (1.0 / 255), ent->curstate.animtime );
		SetBeamAttributes( &beam, ent->curstate.rendercolor.r * (1.0 / 255),
			ent->curstate.rendercolor.g * (1.0 / 255), ent->curstate.rendercolor.b * (1.0 / 255),
			0, (int)ent->curstate.frame );

		switch ( beamType )
		{
		case BEAM_ENTS:
			beam.type = TE_BEAMPOINTS;
			beam.flags = FBEAM_STARTENTITY | FBEAM_ENDENTITY;
			beam.startEntity = ent->curstate.sequence;
			beam.endEntity = ent->curstate.skin;
			break;
		case BEAM_ENTPOINT:
			beam.type = TE_BEAMPOINTS;
			beam.flags = FBEAM_ENDENTITY;
			beam.startEntity = 0;
			beam.endEntity = ent->curstate.skin;
			break;
		}
		if ( ent->curstate.rendermode & FBEAM_SINENOISE )
			beam.flags |= FBEAM_SINENOISE;
		if ( ent->curstate.rendermode & FBEAM_SOLID )
			beam.flags |= FBEAM_SOLID;
		if ( ent->curstate.rendermode & FBEAM_SHADEIN )
			beam.flags |= FBEAM_SHADEIN;
		if ( ent->curstate.rendermode & FBEAM_SHADEOUT )
			beam.flags |= FBEAM_SHADEOUT;
		beam.pFollowModel = NULL;
		R_BeamDraw( &beam, frametime );
	}
}

cl_entity_t *R_GetBeamAttachmentEntity( int index )
{
	if ( index < 0 )
	{
		int client_index = (-index) & 0xfff;
		return ClientDLL_GetUserEntity( client_index );
	}
	return &cl_entities[index & 0xfff];
}

float *R_BeamGetAttachmentPoint( cl_entity_t *ent, int attachment )
{
	int attach;
	if ( attachment >= 0 )
		attach = (attachment >> 12) & 15;
	else
		attach = (-attachment >> 12) & 15;
	if ( attach )
		return ent->attachment[attach - 1];
	if ( ent->index == cl.playernum + 1 )
		return cl.simorg;
	return ent->origin;
}

BEAM *R_BeamEnts( int startEnt, int endEnt, int modelIndex, float life, float width, float amplitude, float brightness, float speed, int startFrame, float framerate, float r, float g, float b )
{
	BEAM *pbeam;
	cl_entity_t *start, *end;

	start = R_GetBeamAttachmentEntity( startEnt );
	end = R_GetBeamAttachmentEntity( endEnt );
	if ( !start || !end )
		return NULL;
	if ( life && (!start->model || !end->model) )
		return NULL;
	pbeam = R_BeamLightning( vec3_origin, vec3_origin, modelIndex, life, width, amplitude, brightness, speed );
	if ( !pbeam )
		return NULL;
	pbeam->type = TE_BEAMPOINTS;
	pbeam->flags = FBEAM_STARTENTITY | FBEAM_ENDENTITY;
	if ( !life )
		pbeam->flags |= FBEAM_FOREVER;
	pbeam->startEntity = startEnt;
	pbeam->endEntity = endEnt;
	SetBeamAttributes( pbeam, r, g, b, framerate, startFrame );
	return pbeam;
}

BEAM *R_BeamEntPoint( int startEnt, vec_t *end, int modelIndex, float life, float width, float amplitude, float brightness, float speed, int startFrame, float framerate, float r, float g, float b )
{
	BEAM *pbeam;
	cl_entity_t *start;

	start = R_GetBeamAttachmentEntity( startEnt );
	if ( !start )
		return NULL;
	if ( life && !start->model )
		return NULL;
	pbeam = R_BeamLightning( vec3_origin, end, modelIndex, life, width, amplitude, brightness, speed );
	if ( !pbeam )
		return NULL;
	pbeam->type = TE_BEAMPOINTS;
	pbeam->flags = FBEAM_STARTENTITY;
	if ( !life )
		pbeam->flags |= FBEAM_FOREVER;
	pbeam->startEntity = startEnt;
	pbeam->endEntity = 0;
	SetBeamAttributes( pbeam, r, g, b, framerate, startFrame );
	return pbeam;
}

BEAM *R_BeamPoints( vec_t *start, vec_t *end, int modelIndex, float life, float width, float amplitude, float brightness, float speed, int startFrame, float framerate, float r, float g, float b )
{
	BEAM *pbeam;
	if ( life && !R_BeamCull( start, end, true ) )
		return NULL;
	pbeam = R_BeamLightning( start, end, modelIndex, life, width, amplitude, brightness, speed );
	if ( !pbeam )
		return NULL;
	if ( !life )
		pbeam->flags |= FBEAM_FOREVER;
	SetBeamAttributes( pbeam, r, g, b, framerate, startFrame );
	return pbeam;
}

BEAM *R_BeamCirclePoints( int type, vec_t *start, vec_t *end, int modelIndex, float life, float width, float amplitude, float brightness, float speed, int startFrame, float framerate, float r, float g, float b )
{
	BEAM *pbeam;
	pbeam = R_BeamLightning( start, end, modelIndex, life, width, amplitude, brightness, speed );
	if ( !pbeam )
		return NULL;
	pbeam->type = type;
	if ( !life )
		pbeam->flags |= FBEAM_FOREVER;
	SetBeamAttributes( pbeam, r, g, b, framerate, startFrame );
	return pbeam;
}

BEAM *R_BeamFollow( int startEnt, int modelIndex, float life, float width, float r, float g, float b, float brightness )
{
	BEAM *pbeam;
	pbeam = R_BeamLightning( vec3_origin, vec3_origin, modelIndex, life, width, life, brightness, 1 );
	if ( !pbeam )
		return NULL;
	pbeam->type = TE_BEAMFOLLOW;
	pbeam->flags = FBEAM_STARTENTITY;
	pbeam->startEntity = startEnt;
	SetBeamAttributes( pbeam, r, g, b, 1, 0 );
	return pbeam;
}

BEAM *R_BeamRing( int startEnt, int endEnt, int modelIndex, float life, float width, float amplitude, float brightness, float speed, int startFrame, float framerate, float r, float g, float b )
{
	BEAM *pbeam;
	cl_entity_t *start, *end;

	start = R_GetBeamAttachmentEntity( startEnt );
	end = R_GetBeamAttachmentEntity( endEnt );
	if ( !start || !end )
		return NULL;
	if ( life && (!start->model || !end->model) )
		return NULL;
	pbeam = R_BeamLightning( vec3_origin, vec3_origin, modelIndex, life, width, amplitude, brightness, speed );
	if ( !pbeam )
		return NULL;
	pbeam->type = TE_BEAMRING;
	pbeam->flags = FBEAM_STARTENTITY | FBEAM_ENDENTITY;
	if ( !life )
		pbeam->flags |= FBEAM_FOREVER;
	pbeam->startEntity = startEnt;
	pbeam->endEntity = endEnt;
	SetBeamAttributes( pbeam, r, g, b, framerate, startFrame );
	return pbeam;
}

void R_KillDeadBeams( int deadEntity )
{
	BEAM *pbeam, *pnewlist = NULL, *pnext;
	particle_t *pHead;

	for ( pbeam = gpActiveBeams; pbeam; pbeam = pnext )
	{
		pnext = pbeam->next;
		if ( pbeam->startEntity == deadEntity )
		{
			pbeam->flags &= ~(FBEAM_STARTENTITY | FBEAM_ENDENTITY);
			if ( pbeam->type != TE_BEAMFOLLOW )
			{
				pbeam->die = cl.time - 0.1;
				for ( pHead = pbeam->particles; pHead; pHead = pHead->next )
					pHead->die = cl.time - 0.1;
				R_FreeDeadParticles( &pbeam->particles );
				Q_memset( pbeam, 0, sizeof( *pbeam ) );
				pbeam->next = gpFreeBeams;
				gpFreeBeams = pbeam;
				continue;
			}
		}
		pbeam->next = pnewlist;
		pnewlist = pbeam;
	}
	gpActiveBeams = pnewlist;
}

void R_BeamKill( int deadEntity )
{
	BEAM *pbeam;
	for ( pbeam = gpActiveBeams; pbeam; pbeam = pbeam->next )
	{
		if ( (pbeam->flags & FBEAM_STARTENTITY) && pbeam->startEntity == deadEntity )
		{
			pbeam->flags &= ~(FBEAM_STARTENTITY | FBEAM_FOREVER);
			if ( pbeam->type != TE_BEAMFOLLOW )
				pbeam->die = cl.time;
		}
		if ( (pbeam->flags & FBEAM_ENDENTITY) && pbeam->endEntity == deadEntity )
		{
			pbeam->flags &= ~(FBEAM_ENDENTITY | FBEAM_FOREVER);
			pbeam->die = cl.time;
		}
	}
}

void R_Implosion( vec_t *end, float radius, int count, float life )
{
	int i;
	vec3_t start, temp, vel;

	radius /= 100.0;
	for ( i = 0; i < count; ++i )
	{
		temp[0] = RandomFloat( -100, 100 ) * radius;
		temp[1] = RandomFloat( -100, 100 ) * radius;
		temp[2] = RandomFloat( 0, 100 ) * radius;
		VectorAdd( end, temp, start );
		VectorScale( temp, -1.0 / life, vel );
		R_TracerParticles( start, vel, life );
	}
}

void Noise( float *noise, int divs )
{
	int div2 = divs >> 1;
	if ( divs < 2 )
		return;
	noise[div2] = (noise[0] + noise[divs]) * 0.5 + RandomFloat( -0.125, 0.125 ) * divs;
	if ( div2 > 1 )
	{
		Noise( noise + div2, div2 );
		Noise( noise, div2 );
	}
}

void SineNoise( float *noise, int divs )
{
	int i;
	float freq = 0;
	float freq2;
	float step = M_PI / (float)divs;
	for ( i = 0; i < divs; ++i )
	{
		noise[i] = sin( freq );
		freq += step;
	}
}

int ScreenTransform( vec_t *point, vec_t *screen )
{
	float w;
#ifdef SW_ENGINE
	vec3_t local;
	VectorSubtract( point, r_origin, local );
	TransformVector( local, screen );
	w = screen[2];
#else
	screen[0] = gWorldToScreen[0] * point[0] + gWorldToScreen[4] * point[1] + gWorldToScreen[8] * point[2] + gWorldToScreen[12];
	screen[1] = gWorldToScreen[1] * point[0] + gWorldToScreen[5] * point[1] + gWorldToScreen[9] * point[2] + gWorldToScreen[13];
	w = gWorldToScreen[3] * point[0] + gWorldToScreen[7] * point[1] + gWorldToScreen[11] * point[2] + gWorldToScreen[15];
#endif
	if ( w )
	{
		w = 1.0 / w;
		screen[0] *= w;
		screen[1] *= w;
	}
	if ( w <= 0 )
		return 1;
	return 0;
}

void WorldTransform( vec_t *screen, vec_t *point )
{
#ifndef SW_ENGINE
	float w;
	point[0] = gScreenToWorld[0] * screen[0] + gScreenToWorld[4] * screen[1] + gScreenToWorld[8] * screen[2] + gScreenToWorld[12];
	point[1] = gScreenToWorld[1] * screen[0] + gScreenToWorld[5] * screen[1] + gScreenToWorld[9] * screen[2] + gScreenToWorld[13];
	point[2] = gScreenToWorld[2] * screen[0] + gScreenToWorld[6] * screen[1] + gScreenToWorld[10] * screen[2] + gScreenToWorld[14];
	w = gScreenToWorld[3] * screen[0] + gScreenToWorld[7] * screen[1] + gScreenToWorld[11] * screen[2] + gScreenToWorld[15];
	if ( w )
	{
		w = 1.0 / w;
		point[0] *= w;
		point[1] *= w;
		point[2] *= w;
	}
#endif
}

void R_DrawSegs( vec_t *source, vec_t *delta, float width, float scale, float freq, float speed, int segments, int flags )
{
	int i, noiseIndex, noiseStep;
	float div, length, fraction, factor, vLast, vStep, brightness;
	vec3_t last1, last2, point;
	vec3_t screen, screenLast, tmp, normal;

	if ( segments < 2 )
		return;
	if ( segments > NOISE_DIVISIONS )
		segments = NOISE_DIVISIONS;

	length = Length( delta ) * 0.01;
	if ( length < 0.5 )
		length = 0.5;
	div = 1.0 / (segments - 1);
	vStep = length * div;
	vLast = fmod( freq * speed, 1 );
	if ( flags & FBEAM_SINENOISE )
	{
		if ( segments < 16 )
			segments = 16;
		length = segments * 0.1;
		scale *= 100;
	}
	else
		scale *= length;

	ScreenTransform( source, screenLast );
	VectorMA( source, div, delta, point );
	ScreenTransform( point, screen );
	VectorSubtract( screen, screenLast, tmp );
	tmp[2] = 0;
	VectorNormalize( tmp );
	VectorScale( vup, tmp[0], normal );
	VectorMA( normal, -tmp[1], vright, normal );
	VectorMA( source, width, normal, last1 );
	VectorMA( source, -width, normal, last2 );

	noiseStep = div * NOISE_DIVISIONS * 65536.0;
	noiseIndex = (flags & FBEAM_SINENOISE) ? 0 : noiseStep;
	brightness = (flags & FBEAM_SHADEIN) ? 0 : 1;
	for ( i = 1; i < segments; i++ )
	{
		fraction = i * div;
		tri.Brightness( brightness );
		tri.TexCoord2f( 0, vLast );
		tri.Vertex3fv( last1 );
		tri.Brightness( brightness );
		tri.TexCoord2f( 1, vLast );
		tri.Vertex3fv( last2 );
		if ( flags & FBEAM_SHADEIN )
			brightness = fraction;
		else if ( flags & FBEAM_SHADEOUT )
			brightness = 1 - fraction;

		VectorMA( source, fraction, delta, point );
		if ( scale )
		{
			factor = gNoise[(noiseIndex >> 16) & (NOISE_DIVISIONS - 1)] * scale;
			if ( flags & FBEAM_SINENOISE )
			{
				VectorMA( point, factor * sin( fraction * M_PI * length + freq ), vup, point );
				VectorMA( point, factor * cos( fraction * M_PI * length + freq ), vright, point );
			}
			else
			{
				VectorMA( point, factor, vup, point );
				factor = gNoise[(noiseIndex >> 16) & (NOISE_DIVISIONS - 1)] * scale * cos( fraction * M_PI * 3 + freq );
				VectorMA( point, factor, vright, point );
			}
		}
		ScreenTransform( point, screen );
		VectorSubtract( screen, screenLast, tmp );
		tmp[2] = 0;
		VectorNormalize( tmp );
		VectorScale( vup, tmp[0], normal );
		VectorMA( normal, -tmp[1], vright, normal );
		VectorMA( point, width, normal, last1 );
		VectorMA( point, -width, normal, last2 );
		vLast += vStep;
		tri.Brightness( brightness );
		tri.TexCoord2f( 1, vLast );
		tri.Vertex3fv( last2 );
		tri.Brightness( brightness );
		tri.TexCoord2f( 0, vLast );
		tri.Vertex3fv( last1 );
		VectorCopy( screen, screenLast );
		vLast = fmod( vLast, 1 );
		noiseIndex += noiseStep;
	}
}

void R_DrawTorus( vec_t *source, vec_t *delta, float width, float scale, float freq, float speed, int segments )
{
	int i, noiseIndex, noiseStep;
	float div, length, fraction, factor, vLast, vStep;
	vec3_t last1, last2, point;
	vec3_t screen, screenLast, tmp, normal;

	if ( segments < 2 )
		return;
	if ( segments > NOISE_DIVISIONS )
		segments = NOISE_DIVISIONS;

	length = Length( delta ) * 0.01;
	if ( length < 0.5 )
		length = 0.5;
	div = 1.0 / (segments - 1);
	vStep = length * div;
	vLast = fmod( freq * speed, 1 );
	scale *= length;
	noiseStep = div * NOISE_DIVISIONS * 65536.0;
	noiseIndex = 0;
	for ( i = 0; i <= segments; ++i )
	{
		fraction = i * div;
		point[0] = source[0] + sin( fraction * 2 * M_PI ) * freq * delta[2];
		point[1] = source[1] + cos( fraction * 2 * M_PI ) * freq * delta[2];
		point[2] = source[2];
		factor = gNoise[(noiseIndex >> 16) & (NOISE_DIVISIONS - 1)] * scale;
		VectorMA( point, factor, vup, point );
		factor = gNoise[(noiseIndex >> 16) & (NOISE_DIVISIONS - 1)] * scale * cos( fraction * M_PI * 3 + freq );
		VectorMA( point, factor, vright, point );
		ScreenTransform( point, screen );
		if ( i )
		{
			VectorSubtract( screen, screenLast, tmp );
			tmp[2] = 0;
			VectorNormalize( tmp );
			VectorScale( vup, tmp[0], normal );
			VectorMA( normal, -tmp[1], vright, normal );
			VectorMA( point, width, normal, last1 );
			VectorMA( point, -width, normal, last2 );
			vLast += vStep;
			tri.TexCoord2f( 1, vLast );
			tri.Vertex3fv( last2 );
			tri.TexCoord2f( 0, vLast );
			tri.Vertex3fv( last1 );
		}
		VectorCopy( screen, screenLast );
		vLast = fmod( vLast, 1 );
		noiseIndex += noiseStep;
	}
}

void R_DrawDisk( vec_t *source, vec_t *delta, float width, float scale, float freq, float speed, int segments )
{
	int i;
	float div, length, fraction, vLast, vStep;
	vec3_t point;
	float w;

	if ( segments < 2 )
		return;
	if ( segments > NOISE_DIVISIONS )
		segments = NOISE_DIVISIONS;

	length = Length( delta ) * 0.01;
	if ( length < 0.5 )
		length = 0.5;
	div = 1.0 / (segments - 1);
	vStep = length * div;
	vLast = fmod( freq * speed, 1 );
	w = freq * delta[2];
	for ( i = 0; i < segments; ++i )
	{
		fraction = i * div;
		VectorCopy( source, point );
		tri.Brightness( 1 );
		tri.TexCoord2f( 1, vLast );
		tri.Vertex3fv( point );
		point[0] = source[0] + sin( fraction * 2 * M_PI ) * w;
		point[1] = source[1] + cos( fraction * 2 * M_PI ) * w;
		point[2] = source[2];
		tri.Brightness( 1 );
		tri.TexCoord2f( 0, vLast );
		tri.Vertex3fv( point );
		vLast = fmod( vLast + vStep, 1 );
	}
}

void R_DrawCylinder( vec_t *source, vec_t *delta, float width, float scale, float freq, float speed, int segments )
{
	int i;
	float div, length, fraction, vLast, vStep;
	vec3_t point;

	if ( segments < 2 )
		return;
	if ( segments > NOISE_DIVISIONS )
		segments = NOISE_DIVISIONS;

	length = Length( delta ) * 0.01;
	if ( length < 0.5 )
		length = 0.5;
	div = 1.0 / (segments - 1);
	vStep = length * div;
	vLast = fmod( freq * speed, 1 );
	for ( i = 0; i < segments; ++i )
	{
		fraction = i * div;
		point[0] = source[0] + sin( fraction * 2 * M_PI ) * freq * delta[2];
		point[1] = source[1] + cos( fraction * 2 * M_PI ) * freq * delta[2];
		point[2] = source[2] + width;
		tri.Brightness( 0 );
		tri.TexCoord2f( 1, vLast );
		tri.Vertex3fv( point );
		point[0] = source[0] + sin( fraction * 2 * M_PI ) * freq * (delta[2] + width);
		point[1] = source[1] + cos( fraction * 2 * M_PI ) * freq * (delta[2] + width);
		point[2] = source[2] - width;
		tri.Brightness( 1 );
		tri.TexCoord2f( 0, vLast );
		tri.Vertex3fv( point );
		vLast = fmod( vLast + vStep, 1 );
	}
}

// Inferred Scout setting. Keep the Z component of each subtraction
// through tree optimization. Both results are discarded before drawing.
#if !defined(SW_ENGINE) && defined(__i386__) && defined(__GNUC__) && __GNUC__ == 5 && __GNUC_MINOR__ == 4
HLSDK_GCC_OPTIMIZE("no-tree-dse")
#endif
void R_DrawBeamFollow( BEAM *pbeam )
{
	particle_t *pNew;
	particle_t *pHead;
	vec3_t delta;
	float fraction, div, vLast, vStep;
	vec3_t last1, last2, screen, screenLast, tmp, normal;

	R_FreeDeadParticles( &pbeam->particles );
	pHead = pbeam->particles;
	pNew = NULL;
	div = 0;
	if ( pbeam->flags & FBEAM_STARTENTITY )
	{
		if ( pHead )
		{
			VectorSubtract( pHead->org, pbeam->source, delta );
			div = Length( delta );
			if ( div >= 32 && free_particles )
				pNew = free_particles;
		}
		else if ( free_particles )
			pNew = free_particles;
	}
	if ( pNew )
	{
		free_particles = pNew->next;
		VectorCopy( pbeam->source, pNew->org );
		pNew->die = cl.time + pbeam->amplitude;
		VectorClear( pNew->vel );
		pbeam->die = cl.time + pbeam->amplitude;
		pNew->next = pHead;
		pHead = pbeam->particles = pNew;
	}
	vLast = 0;
	vStep = 1;
#ifdef SW_ENGINE
	// Inferred software check. A new particle is already the list head.
	if ( !pNew && !pHead )
#else
	if ( !pHead )
#endif
		return;
	if ( !pNew && div != 0 )
	{
		VectorCopy( pbeam->source, delta );
		ScreenTransform( pbeam->source, screenLast );
		ScreenTransform( pHead->org, screen );
	}
	else
	{
		if ( !pHead->next )
			return;
		VectorCopy( pHead->org, delta );
		ScreenTransform( pHead->org, screenLast );
		ScreenTransform( pHead->next->org, screen );
		pHead = pHead->next;
	}
	VectorSubtract( screen, screenLast, tmp );
	tmp[2] = 0;
	VectorNormalize( tmp );
	VectorScale( vup, tmp[0], normal );
	VectorMA( normal, -tmp[1], vright, normal );
	VectorMA( delta, pbeam->width, normal, last1 );
	VectorMA( delta, -pbeam->width, normal, last2 );
	div = 1.0 / pbeam->amplitude;
	fraction = (pbeam->die - cl.time) * div;
	while ( pHead )
	{
		tri.Brightness( fraction );
		tri.TexCoord2f( 0, 0 );
		tri.Vertex3fv( last1 );
		tri.Brightness( fraction );
		tri.TexCoord2f( 1, 0 );
		tri.Vertex3fv( last2 );
		ScreenTransform( pHead->org, screen );
		VectorSubtract( screen, screenLast, tmp );
		tmp[2] = 0;
		VectorNormalize( tmp );
		VectorScale( vup, tmp[0], normal );
		VectorMA( normal, -tmp[1], vright, normal );
		VectorMA( pHead->org, pbeam->width, normal, last1 );
		VectorMA( pHead->org, -pbeam->width, normal, last2 );
		vLast += vStep;
		if ( pHead->next )
			fraction = (pHead->die - cl.time) * div;
		else
			fraction = 0;
		tri.Brightness( fraction );
		tri.TexCoord2f( 1, 1 );
		tri.Vertex3fv( last2 );
		tri.Brightness( fraction );
		tri.TexCoord2f( 0, 1 );
		tri.Vertex3fv( last1 );
		VectorCopy( screen, screenLast );
		vLast = fmod( vLast, 1 );
		pHead = pHead->next;
	}

	pHead = pbeam->particles;
	fraction = cl.time - cl.oldtime;
	while ( pHead )
	{
		VectorMA( pHead->org, fraction, pHead->vel, pHead->org );
		pHead = pHead->next;
	}
}

void R_DrawRing( vec_t *source, vec_t *delta, float width, float amplitude, float freq, float speed, int segments )
{
	int i, j, noiseIndex, noiseStep;
	float div, length, fraction, factor, vLast, vStep;
	vec3_t last1, last2, point;
	vec3_t screen, screenLast, tmp, normal;
	vec3_t center, xaxis, yaxis, zaxis;
	float radius, x, y, scale;

	if ( segments < 2 )
		return;
	segments *= M_PI;
	if ( segments > NOISE_DIVISIONS * 8 )
		segments = NOISE_DIVISIONS * 8;
	length = Length( delta ) * 0.01 * M_PI;
	if ( length < 0.5 )
		length = 0.5;
	div = 1.0 / (segments - 1);
	vStep = length * div / 8;
	vLast = fmod( freq * speed, 1 );
	scale = length * amplitude / 8;
	noiseIndex = 0;
	noiseStep = (int)(div * NOISE_DIVISIONS * 65536.0) * 8;
	VectorScale( delta, 0.5, delta );
	VectorAdd( source, delta, center );
	VectorCopy( delta, xaxis );
	radius = Length( xaxis );
	last1[0] = radius;
	last1[1] = radius;
	last1[2] = scale;
	VectorAdd( center, last1, tmp );
	VectorSubtract( center, last1, screen );
	if ( !cl.worldmodel || !PVSNode( cl.worldmodel->nodes, screen, tmp ) || R_CullBox( screen, tmp ) )
		return;

	yaxis[0] = xaxis[1];
	yaxis[1] = -xaxis[0];
	yaxis[2] = 0;
	VectorNormalize( yaxis );
	VectorScale( yaxis, radius, yaxis );
	j = segments / 8;
	for ( i = 0; i <= segments; ++i )
	{
		fraction = i * div;
		x = sin( fraction * 2 * M_PI );
		y = cos( fraction * 2 * M_PI );
		point[0] = xaxis[0] * x + yaxis[0] * y + center[0];
		point[1] = xaxis[1] * x + yaxis[1] * y + center[1];
		point[2] = xaxis[2] * x + yaxis[2] * y + center[2];
		factor = gNoise[(noiseIndex >> 16) & (NOISE_DIVISIONS - 1)] * scale;
		VectorMA( point, factor, vup, point );
		factor = gNoise[(noiseIndex >> 16) & (NOISE_DIVISIONS - 1)] * scale * cos( fraction * M_PI * 3 * 8 + freq );
		VectorMA( point, factor, vright, point );
		ScreenTransform( point, screen );
		if ( i )
		{
			VectorSubtract( screen, screenLast, tmp );
			tmp[2] = 0;
			VectorNormalize( tmp );
			VectorScale( vup, tmp[0], normal );
			VectorMA( normal, -tmp[1], vright, normal );
			VectorMA( point, width, normal, last1 );
			VectorMA( point, -width, normal, last2 );
			vLast += vStep;
			tri.TexCoord2f( 1, vLast );
			tri.Vertex3fv( last2 );
			tri.TexCoord2f( 0, vLast );
			tri.Vertex3fv( last1 );
		}
		VectorCopy( screen, screenLast );
		vLast = fmod( vLast, 1 );
		noiseIndex += noiseStep;
		--j;
		if ( !j && amplitude )
		{
			j = segments / 8;
			Noise( gNoise, NOISE_DIVISIONS );
		}
	}
}

void ParticleLine( float x1, float y1, float z1, float x2, float y2, float z2 )
{
	vec3_t start, end;
	start[0] = x1;
	start[1] = y1;
	start[2] = z1;
	end[0] = x2;
	end[1] = y2;
	end[2] = z2;
	R_ShowLine( start, end );
}

void ParticleBox( vec_t *mins, vec_t *maxs )
{
	ParticleLine( mins[0], mins[1], mins[2], mins[0], maxs[1], mins[2] );
	ParticleLine( maxs[0], mins[1], mins[2], maxs[0], maxs[1], mins[2] );
	ParticleLine( mins[0], mins[1], mins[2], maxs[0], mins[1], mins[2] );
	ParticleLine( mins[0], maxs[1], mins[2], maxs[0], maxs[1], mins[2] );
	ParticleLine( mins[0], mins[1], maxs[2], mins[0], maxs[1], maxs[2] );
	ParticleLine( maxs[0], mins[1], maxs[2], maxs[0], maxs[1], maxs[2] );
	ParticleLine( mins[0], mins[1], maxs[2], maxs[0], mins[1], maxs[2] );
	ParticleLine( mins[0], maxs[1], maxs[2], maxs[0], maxs[1], maxs[2] );
	ParticleLine( mins[0], mins[1], mins[2], mins[0], mins[1], maxs[2] );
	ParticleLine( mins[0], maxs[1], mins[2], mins[0], maxs[1], maxs[2] );
	ParticleLine( maxs[0], maxs[1], mins[2], maxs[0], maxs[1], maxs[2] );
	ParticleLine( maxs[0], mins[1], mins[2], maxs[0], mins[1], maxs[2] );
}

#ifdef SW_ENGINE
int R_TriangleFakeTexture( float r, float g, float b, float a )
{
	static byte fakeTex;
	static word fakePal[4] = { 128, 128, 128, 128 };

	fakePal[0] = (byte)(b * a * 255);
	fakePal[1] = (byte)(g * a * 255);
	fakePal[2] = (byte)(r * a * 255);
	fakePal[3] = 0;
	R_TriangleSetTexture( &fakeTex, 1, 1, fakePal );
	return 1;
}
#endif

int R_BeamCull( vec_t *start, vec_t *end, int pvsOnly )
{
	vec3_t mins, maxs;
	int i;

	if ( !cl.worldmodel )
		return 0;
	for ( i = 0; i < 3; ++i )
	{
		if ( start[i] < end[i] )
		{
			mins[i] = start[i];
			maxs[i] = end[i];
		}
		else
		{
			mins[i] = end[i];
			maxs[i] = start[i];
		}
		if ( mins[i] == maxs[i] )
			maxs[i] += 1;
	}
	if ( !PVSNode( cl.worldmodel->nodes, mins, maxs ) )
		return 0;
	if ( !pvsOnly && R_CullBox( mins, maxs ) )
		return 0;
	return 1;
}

void R_BeamDraw( BEAM *pbeam, float frametime )
{
	model_t *sprite;
	vec3_t difference;

	if ( pbeam->modelIndex < 0 )
	{
		pbeam->die = cl.time;
		return;
	}
	sprite = CL_GetModelByIndex( pbeam->modelIndex );
	if ( !sprite )
		return;

	if ( pbeam->flags & FBEAM_SOLID )
		tri.RenderMode( kRenderNormal );
	else
		tri.RenderMode( kRenderTransAdd );
	pbeam->freq += frametime;
	gNoise[0] = 0;
	gNoise[NOISE_DIVISIONS] = 0;
	if ( pbeam->amplitude )
	{
		if ( pbeam->flags & FBEAM_SINENOISE )
			SineNoise( gNoise, NOISE_DIVISIONS );
		else
			Noise( gNoise, NOISE_DIVISIONS );
	}

	if ( pbeam->flags & (FBEAM_STARTENTITY | FBEAM_ENDENTITY) )
	{
		if ( pbeam->flags & FBEAM_STARTENTITY )
		{
			cl_entity_t *start = R_GetBeamAttachmentEntity( pbeam->startEntity );
			if ( !start )
				return;
			if ( start->model && (!pbeam->pFollowModel || start->model == pbeam->pFollowModel) )
			{
				float *attachmentPoint = R_BeamGetAttachmentPoint( start, pbeam->startEntity );
				VectorCopy( attachmentPoint, pbeam->source );
				pbeam->flags |= FBEAM_STARTVISIBLE;
				if ( !pbeam->pFollowModel )
					pbeam->pFollowModel = start->model;
			}
			else if ( !(pbeam->flags & FBEAM_FOREVER) )
				pbeam->flags &= ~FBEAM_STARTENTITY;
		}
		if ( pbeam->flags & FBEAM_ENDENTITY )
		{
			cl_entity_t *end = R_GetBeamAttachmentEntity( pbeam->endEntity );
			if ( !end )
				return;
			if ( end->model )
			{
				float *attachmentPoint = R_BeamGetAttachmentPoint( end, pbeam->endEntity );
				VectorCopy( attachmentPoint, pbeam->target );
				pbeam->flags |= FBEAM_ENDVISIBLE;
			}
			else
			{
				if ( !(pbeam->flags & FBEAM_FOREVER) )
				{
					pbeam->flags &= ~FBEAM_ENDENTITY;
					pbeam->die = cl.time;
				}
				return;
			}
		}
		if ( (pbeam->flags & FBEAM_STARTENTITY) && !(pbeam->flags & FBEAM_STARTVISIBLE) )
			return;
		VectorSubtract( pbeam->target, pbeam->source, difference );
		if ( Length( difference ) > 0.0000001 )
		{
			VectorCopy( difference, pbeam->delta );
		}
		if ( pbeam->amplitude >= 0.5 )
			pbeam->segments = Length( pbeam->delta ) * 0.25 + 3;
		else
			pbeam->segments = Length( pbeam->delta ) * 0.075 + 3;
	}

	if ( pbeam->type == TE_BEAMPOINTS && !R_BeamCull( pbeam->source, pbeam->target, false ) )
		return;
	if ( !tri.SpriteTexture( sprite, (int)(cl.time * pbeam->frameRate + pbeam->frame) % pbeam->frameCount ) )
		return;
	if ( (pbeam->flags & FBEAM_SINENOISE) && egon_amplitude.value > 0 )
	{
		particle_t *p;
		vec3_t org, speed;
		float length;
		VectorMA( pbeam->target, sin( 10.0 * pbeam->freq ) * (egon_amplitude.value * pbeam->amplitude), vup, org );
		VectorMA( org, cos( 10 * pbeam->freq ) * (egon_amplitude.value * pbeam->amplitude), vright, org );
		VectorSubtract( pbeam->source, org, speed );
		length = Length( speed );
		if ( length )
			VectorScale( speed, 1000.0 / length, speed );
		p = R_TracerParticles( org, speed, length * 0.001 );
		if ( p )
			p->color = 7;
	}

	pbeam->t = pbeam->die - cl.time + pbeam->freq;
	if ( pbeam->t )
		pbeam->t = 1 - pbeam->freq / pbeam->t;
	if ( pbeam->flags & FBEAM_FADEIN )
		tri.Color4f( pbeam->r, pbeam->g, pbeam->b, pbeam->t * pbeam->brightness );
	else if ( pbeam->flags & FBEAM_FADEOUT )
		tri.Color4f( pbeam->r, pbeam->g, pbeam->b, (1.0 - pbeam->t) * pbeam->brightness );
	else
		tri.Color4f( pbeam->r, pbeam->g, pbeam->b, pbeam->brightness );

	switch ( pbeam->type )
	{
	case TE_BEAMTORUS:
		tri.Begin( TRI_QUAD_STRIP );
		R_DrawTorus( pbeam->source, pbeam->delta, pbeam->width, pbeam->amplitude,
			pbeam->freq, pbeam->speed, pbeam->segments );
		tri.End();
		break;
	case TE_BEAMDISK:
		tri.Begin( TRI_QUAD_STRIP );
		R_DrawDisk( pbeam->source, pbeam->delta, pbeam->width, pbeam->amplitude,
			pbeam->freq, pbeam->speed, pbeam->segments );
		tri.End();
		break;
	case TE_BEAMCYLINDER:
		tri.Begin( TRI_QUAD_STRIP );
		R_DrawCylinder( pbeam->source, pbeam->delta, pbeam->width, pbeam->amplitude,
			pbeam->freq, pbeam->speed, pbeam->segments );
		tri.End();
		break;
	case TE_BEAMPOINTS:
		tri.Begin( TRI_QUADS );
		R_DrawSegs( pbeam->source, pbeam->delta, pbeam->width, pbeam->amplitude,
			pbeam->freq, pbeam->speed, pbeam->segments, pbeam->flags );
		tri.End();
		break;
	case TE_BEAMFOLLOW:
		tri.Begin( TRI_QUADS );
		R_DrawBeamFollow( pbeam );
		tri.End();
		break;
	case TE_BEAMRING:
		tri.Begin( TRI_QUAD_STRIP );
		R_DrawRing( pbeam->source, pbeam->delta, pbeam->width, pbeam->amplitude,
			pbeam->freq, pbeam->speed, pbeam->segments );
		tri.End();
		break;
	}
}

void R_BeamDrawList( void )
{
	float frametime;
	BEAM *pbeam, *pkill;
	if ( !gpActiveBeams && !cl_numbeamentities )
		return;
	frametime = cl.time - cl.oldtime;
#ifndef SW_ENGINE
	qglDisable( GL_ALPHA_TEST );
	qglDepthMask( GL_FALSE );
#endif
	tri.CullFace( TRI_NONE );

	if ( gpActiveBeams )
	{
		while ( 1 )
		{
			pkill = gpActiveBeams;
			if ( pkill && !(pkill->flags & FBEAM_FOREVER) && pkill->die < cl.time )
			{
				gpActiveBeams = pkill->next;
				pkill->next = gpFreeBeams;
				gpFreeBeams = pkill;
				continue;
			}
			break;
		}

		for ( pbeam = gpActiveBeams; pbeam; pbeam = pbeam->next )
		{
			// Later beams expire on equality as well.
			while ( 1 )
			{
				pkill = pbeam->next;
				if ( pkill && !(pkill->flags & FBEAM_FOREVER) && pkill->die <= cl.time )
				{
					pbeam->next = pkill->next;
					pkill->next = gpFreeBeams;
					gpFreeBeams = pkill;
					continue;
				}
				break;
			}
			R_BeamDraw( pbeam, frametime );
		}
	}
	R_DrawBeamEntList( frametime );
#ifndef SW_ENGINE
	qglDepthMask( GL_TRUE );
#endif
	tri.CullFace( TRI_FRONT );
	tri.RenderMode( kRenderNormal );
}

struct particle_s *R_AllocParticle(void (*callback)(struct particle_s *, float))
{
	particle_t *p;
	if ( !free_particles )
	{
		Con_Printf( "Not enough free particles\n" );
		return NULL;
	}
	p = free_particles;
	free_particles = p->next;
	p->next = active_particles;
	active_particles = p;
	p->type = pt_clientcustom;
	p->die = cl.time;
	p->color = 0;
	p->callback = callback;
	p->deathfunc = NULL;
	p->ramp = 0;
	VectorCopy( vec3_origin, p->org );
	VectorCopy( vec3_origin, p->vel );
	p->packedColor = 0;
	return p;
}

void R_GetPackedColor( short *packed, short color )
{
	if ( !packed )
	{
		Con_Printf( "R_GetPackedColor called without packed!\n" );
		return;
	}
	*packed = PARTICLE_PACKED_COLOR( color );
}

short R_LookupColor( unsigned char r, unsigned char g, unsigned char b )
{
	int i, best = -1;
	float diff, bestdiff = 999999;
	float rf, gf, bf;

	for ( i = 0; i < 256; ++i )
	{
		rf = r - host_basepal[i*4+2];
		gf = g - host_basepal[i*4+1];
		bf = b - host_basepal[i*4];
		diff = 0.3f * rf * rf + 0.5f * gf * gf + 0.2f * bf * bf;
		if ( diff < bestdiff )
		{
			bestdiff = diff;
			best = i;
		}
	}
	return best;
}
