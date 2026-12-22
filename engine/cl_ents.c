#include "engine_common.h"
#ifdef SW_ENGINE
#include "engine_color.h"
extern word *host_basepal;
#endif
#include "model.h"
#include "client.h"
#include "delta.h"
#ifdef SW_ENGINE
#include "d_iface.h"
extern cvar_t chase_active;
#else
#include "chase.h"
#endif
#include "pmove.h"
#include "host.h"
#include "mem.h"
#include "client_api.h"
#include "net_chan.h"
#include "cmd.h"
#include "conprint.h"
#include "sys.h"
#include "cvar.h"
#include "server.h"
#include "cl_extrap.h"
#include "cl_spectator.h"
#include "cl_pred.h"
#include "effects.h"
#include "con_nprint.h"
#include "entity_types.h"
#include "gl_cvars.h"

extern int g_bIsCZero;
extern int g_bIsCStrike;
extern cvar_t cl_needinstanced;
extern cvar_t cl_fixmodelinterpolationartifacts;
extern double parsecounttime;

cl_entity_t *CL_EntityNum( int num );
float RandomFloat( float flLow, float flHigh );
void Host_EndGame( char *message, ... );

#define clc_stringcmd 3

void R_UpdateLatchedVars( cl_entity_t *ent );
void R_ResetLatched( cl_entity_t *ent, qboolean full_reset );
void R_KillDeadBeams( int deadEntity );
extern int r_dlightchanged;

typedef struct predicted_player predicted_player;

struct predicted_player
{
	int movetype;
	int solid;
	int usehull;
	qboolean active;
	vec3_t origin;
	vec3_t angles;
};

double g_flLatency = 0.0;
static predicted_player predicted_players[32];

qboolean CL_EntityTeleported( cl_entity_t *ent )
{
	int i;
	vec3_t distance;

	VectorSubtract( ent->curstate.origin, ent->prevstate.origin, distance );
	for ( i = 0; i < 3; i++ )
	{
		if ( distance[i] > 128 )
			return true;
	}
	return false;
}

qboolean CL_CompareTimestamps( float t1, float t2 )
{
	int iTime1 = (int)(t1 * 1000.0);
	int iTime2 = (int)(t2 * 1000.0);
	if ( abs( iTime1 - iTime2 ) <= 1 )
		return true;
	return false;
}

qboolean CL_ParametricMove( cl_entity_t *ent )
{
	vec3_t delta;
	float frac, dt;

	if ( !ent->curstate.starttime || !ent->curstate.impacttime )
		return false;

	VectorSubtract( ent->curstate.endpos, ent->curstate.startpos, delta );

	dt = ent->curstate.impacttime - ent->curstate.starttime;
	if ( dt )
	{
		float t = cl.time;
		if ( ent->lastmove > cl.time )
			t = ent->lastmove;

		frac = (t - ent->curstate.starttime) / dt;
		if ( frac > 1 )
			frac = 1;
		else if ( frac < 0 )
			frac = 0;

		VectorMA( ent->curstate.startpos, frac, delta, ent->curstate.origin );
		ent->lastmove = t;
	}

	VectorCopy( ent->curstate.origin, ent->origin );
	VectorNormalize( delta );
	if ( Length( delta ) > 0 )
		VectorAngles( delta, ent->curstate.angles );
	return true;
}

void CL_ProcessEntityUpdate( cl_entity_t *ent )
{
	int i;

	ent->index = ent->curstate.number;
	ent->model = CL_GetModelByIndex( ent->curstate.modelindex );
	COM_NormalizeAngles( ent->curstate.angles );

	if ( ent->model && ent->model->name[0] == '*' )
	{
		ent->curstate.animtime = ent->curstate.msg_time;
	}
	else if ( ent->curstate.movetype != MOVETYPE_STEP &&
		ent->curstate.movetype != MOVETYPE_NONE &&
		ent->curstate.movetype != MOVETYPE_WALK &&
		ent->curstate.movetype != MOVETYPE_FLY &&
		!ent->curstate.starttime && !ent->curstate.impacttime )
	{
		ent->curstate.animtime = ent->curstate.msg_time;
	}

	if ( !CL_CompareTimestamps( ent->curstate.animtime, ent->prevstate.animtime ) ||
		ent->curstate.movetype == MOVETYPE_NONE )
	{
		R_UpdateLatchedVars( ent );
		CL_UpdatePositions( ent );
	}

	if ( ent->player )
		ent->curstate.angles[0] /= -3.0;

	VectorCopy( ent->curstate.origin, ent->origin );
	CL_ParametricMove( ent );
	VectorCopy( ent->curstate.angles, ent->angles );

	for ( i = 0; i < 4; i++ )
	{
		VectorCopy( ent->curstate.origin, ent->attachment[i] );
	}
}

int CL_ParseDeltaHeader( qboolean *remove, qboolean *custom, int *numbase, qboolean *newbl, int *newblindex, qboolean full, int *offset )
{
	int num, delta;
	qboolean isdelta, isnext;

	*custom = false;
	*newbl = false;

	if ( full )
	{
		*remove = false;
		isnext = MSG_ReadBits( 1 ) != 0;
	}
	else
	{
		isnext = false;
		*remove = MSG_ReadBits( 1 ) != 0;
	}

	if ( isnext )
		num = *numbase + 1;
	else
	{
		isdelta = MSG_ReadBits( 1 ) == 0;
		if ( isdelta )
		{
			delta = MSG_ReadBits( 6 );
			num = *numbase + delta;
		}
		else
			num = MSG_ReadBits( 11 );
	}

	*numbase = num;
	if ( !*remove )
	{
		*custom = MSG_ReadBits( 1 ) != 0;
		if ( cl.instanced_baseline_number )
		{
			*newbl = MSG_ReadBits( 1 ) != 0;
			if ( *newbl )
				*newblindex = MSG_ReadBits( 6 );
		}
		else
			*newbl = false;

		if ( full && !*newbl )
		{
			*offset = MSG_ReadBits( 1 );
			if ( *offset )
				*offset = MSG_ReadBits( 6 );
		}
		else
			*offset = 0;
	}
	return num;
}

void CL_FlushEntityPacket( qboolean needbitencodingframe )
{
	int num;
	entity_state_t olde, newe;
	unsigned int peeklong;
	qboolean remove = false, custom = false, newbl;
	int newblindex, numbase = 0, offset;
	con_nprint_t np;
	delta_t **ppentity, **ppcustom, **ppplayer;

	ppplayer = DELTA_LookupRegistration( "entity_state_player_t" );
	ppentity = DELTA_LookupRegistration( "entity_state_t" );
	ppcustom = DELTA_LookupRegistration( "custom_entity_state_t" );

	np.time_to_live = 1.0;
	np.index = 0;
	np.color[0] = 1;
	np.color[1] = 0.2;
	np.color[2] = 0;
	Con_NXPrintf( &np, "WARNING:  CL_FlushEntityPacket" );
	Q_memset( &olde, 0, sizeof( olde ) );

	cl.validsequence = 0;
	cl.frames[cl.parsecountmod].invalid = true;

	if ( needbitencodingframe )
		MSG_StartBitReading( &net_message );

	while ( 1 )
	{
		peeklong = MSG_PeekBits( 16 );
		if ( !peeklong )
			num = MSG_ReadBits( 16 );
		else
			num = CL_ParseDeltaHeader( &remove, &custom, &numbase, &newbl, &newblindex, false, &offset );

		if ( msg_badread )
		{
			Host_EndGame( "msg_badread in packetentities\n" );
			break;
		}

		if ( !num )
			break;

		if ( remove )
			continue;

		if ( custom )
			DELTA_ParseDelta( (byte *)&olde, (byte *)&newe, *ppcustom, sizeof( newe ) );
		else
			DELTA_ParseDelta( (byte *)&olde, (byte *)&newe, CL_IsPlayerIndex( num ) ? *ppplayer : *ppentity, sizeof( newe ) );
	}

	if ( needbitencodingframe )
		MSG_EndBitReading( &net_message );
}

void CL_ClearPacket( packet_entities_t *pPacket )
{
	if ( pPacket->entities )
		Mem_Free( pPacket->entities );
	pPacket->entities = NULL;
	pPacket->num_entities = 0;
}

int CL_InterpolateModel( cl_entity_t *e )
{
	int i;
	vec3_t delta;
	float frac, t, t1, t2;
	position_history_t *ph0, *ph1;
	qboolean extrapolate;
	vec3_t pos, angles;

	VectorCopy( e->curstate.origin, e->origin );
	VectorCopy( e->curstate.angles, e->angles );

	if ( cls.timedemo )
		return 1;
	if ( !e->model )
		return 1;
	if ( e->model->name[0] == '*' && !r_bmodelinterp.value )
		return 1;
	if ( cl.maxclients == 1 )
		return 1;
	if ( cl.moving && cl.onground == e->index )
		return 1;

	t = cl.time - ex_interp.value;
	extrapolate = CL_FindInterpolationUpdates( e, t, &ph0, &ph1, NULL );
	if ( !ph0 || !ph1 )
		return 0;

	t2 = ph1->animtime;
	t1 = ph0->animtime;

	if ( t - t2 < 0 )
		return 0;

	if ( !t2 || (VectorCompare( ph1->origin, vec3_origin ) && !VectorCompare( ph0->origin, vec3_origin )) )
	{
		VectorCopy( ph0->origin, e->origin );
		VectorCopy( ph0->angles, e->angles );
		return 0;
	}

	if ( t1 == t2 )
	{
		VectorCopy( ph0->origin, e->origin );
		VectorCopy( ph0->angles, e->angles );
		return 1;
	}

	VectorSubtract( ph0->origin, ph1->origin, delta );
	frac = (t - t2) / (t1 - t2);
	if ( frac < 0 )
		return 0;
	if ( frac > 1 )
		frac = 1;

	VectorMA( ph1->origin, frac, delta, pos );
	for ( i = 0; i < 3; i++ )
	{
		float ang1 = ph0->angles[i];
		float ang2 = ph1->angles[i];
		float d = ang1 - ang2;
		if ( d > 180 )
			d -= 360;
		else if ( d < -180 )
			d += 360;
		angles[i] = ang2 + frac * d;
	}
	COM_NormalizeAngles( angles );

	VectorCopy( pos, e->origin );
	VectorCopy( angles, e->angles );
	return 1;
}

void CL_ResetLatchedState( int pnum, packet_entities_t *pack, cl_entity_t *ent )
{
	int bytenum = pnum >> 3;
	int bitnum = 1 << (pnum & 7);

	if ( pack->flags[bytenum] & bitnum )
	{
		VectorCopy( ent->curstate.origin, ent->latched.prevorigin );
		VectorCopy( ent->curstate.angles, ent->latched.prevangles );

		R_ResetLatched( ent, true );
		CL_ResetPositions( ent );
		if ( ent->curstate.starttime && ent->curstate.impacttime )
			ent->lastmove = cl.time;
	}
}

void CL_ProcessPlayerState( int playerindex, entity_state_t *state )
{
	entity_state_t *ps = &cl.frames[cl.parsecountmod].playerstate[playerindex];

	ps->number = state->number;
	ps->messagenum = cl.parsecount;
	ps->msg_time = cl.mtime[0];

	ClientDLL_ProcessPlayerState( ps, state );
}

void CL_ProcessPacket( frame_t *frame )
{
	packet_entities_t *pPacket;
	cl_entity_t *ent;
	entity_state_t *state;
	int pnum;

	pPacket = &frame->packet_entities;

	for ( pnum = 0; pnum < pPacket->num_entities; pnum++ )
	{
		state = &pPacket->entities[pnum];
		state->messagenum = cl.parsecount;
		state->msg_time = cl.mtime[0];

		ent = &cl_entities[state->number];
		ent->player = state->number > 0 && state->number <= cl.maxclients;
		if ( state->number - 1 == cl.playernum )
			ClientDLL_TxferLocalOverrides( state, &frame->clientdata );

		ent->prevstate = ent->curstate;
		ent->curstate = *state;

		CL_ProcessEntityUpdate( ent );
		CL_ResetLatchedState( pnum, pPacket, ent );

		if ( ent->player )
		{
			int playerindex = state->number - 1;
			CL_ProcessPlayerState( playerindex, state );
			if ( playerindex == cl.playernum )
				CL_CheckPredictionError();
		}
	}
}

qboolean CL_IsPlayerIndex( int index )
{
	return index > 0 && index <= cl.maxclients;
}

void CL_SetPacketFlag( packet_entities_t *pack, int index, int flag )
{
	if ( flag )
		pack->flags[index >> 3] |= 1 << (index & 7);
	else
		pack->flags[index >> 3] &= ~(1 << (index & 7));
}

void CL_ResetFrameStats( frame_t *frame )
{
	frame->clientbytes = 0;
	frame->packetentitybytes = 0;
	frame->tentitybytes = 0;
	frame->playerinfobytes = 0;
	frame->soundbytes = 0;
	frame->usrbytes = 0;
	frame->eventbytes = 0;
	frame->voicebytes = 0;
	frame->msgbytes = 0;
}

void CL_ParseClientdata( void )
{
	int i, j;
	int command_ack;
	frame_t *frame;
	static int last_incoming_sequence;
	static int last_command_ack;
	int bits;
	clientdata_t baseline;
	clientdata_t *from, *to;
	int fromframe;
	delta_t **ppdelta = NULL;
	delta_t **ppweapon = NULL;

	ppdelta = DELTA_LookupRegistration( "clientdata_t" );
	ppweapon = DELTA_LookupRegistration( "weapon_data_t" );

	Q_memset( &baseline, 0, sizeof( baseline ) );

	command_ack = cls.netchan.incoming_acknowledged;
	i = cls.netchan.incoming_sequence;
	if ( i > last_incoming_sequence + 1 )
	{
		for ( j = last_incoming_sequence + 1; j < i; j++ )
		{
			frame = &cl.frames[j & CL_UPDATE_MASK];
			if ( frame->receivedtime >= 0 )
			{
				frame->receivedtime = -1;
				frame->latency = 0;
			}
		}
	}

	cl.parsecount = i;
	i = cl.parsecount & CL_UPDATE_MASK;
	cl.parsecountmod = i;
	cl.frames[i].time = cl.mtime[0];

	parsecounttime = cl.commands[command_ack & CL_UPDATE_MASK].senttime;
	cl.commands[command_ack & CL_UPDATE_MASK].receivedtime = realtime;

	cl.frames[i].receivedtime = realtime;
	CL_ResetFrameStats( &cl.frames[i] );

	if ( last_command_ack != -1 )
	{
		int last_predicted;
		entity_state_t *ps, *pps;
		clientdata_t *pcd, *ppcd;
		weapon_data_t *wd, *pwd;

		if ( cls.spectator )
		{
			ps = pps = &spectatorState.playerstate;
			pcd = ppcd = &spectatorState.client;
			wd = pwd = spectatorState.weapondata;
		}
		else
		{
			last_predicted = last_incoming_sequence + (command_ack - last_command_ack);
			last_predicted &= CL_UPDATE_MASK;

			ps = &cl.frames[i].playerstate[cl.playernum];
			pps = &cl.predicted_frames[last_predicted].playerstate;

			pcd = &cl.frames[i].clientdata;
			ppcd = &cl.predicted_frames[last_predicted].client;

			wd = cl.frames[i].weapondata;
			pwd = cl.predicted_frames[last_predicted].weapondata;
		}

		ClientDLL_TxferPredictionData( ps, pps, pcd, ppcd, wd, pwd );
	}

	last_command_ack = command_ack;
	last_incoming_sequence = cls.netchan.incoming_sequence;
	cl.frames[i].latency = realtime - parsecounttime;

	g_flLatency = cl.frames[i].latency;

	if ( cls.spectator )
	{
		cl.stats[STAT_HEALTH] = 1;
		return;
	}

	to = &cl.frames[i].clientdata;
	MSG_StartBitReading( &net_message );

	bits = MSG_ReadBits( 1 );
	if ( !bits )
		from = &baseline;
	else
	{
		fromframe = MSG_ReadBits( 8 );
		from = &cl.frames[fromframe & CL_UPDATE_MASK].clientdata;
	}

	DELTA_ParseDelta( (byte *)from, (byte *)to, *ppdelta, sizeof( *to ) );

	{
		int moreweapons = 1;
		int idx;
		weapon_data_t *fdata, *tdata;
		weapon_data_t wbaseline;

		Q_memset( &wbaseline, 0, sizeof( wbaseline ) );
		while ( moreweapons )
		{
			moreweapons = MSG_ReadBits( 1 );
			if ( !moreweapons )
				break;
			idx = MSG_ReadBits( 6 );

			if ( !bits )
				fdata = &wbaseline;
			else
				fdata = &cl.frames[fromframe & CL_UPDATE_MASK].weapondata[idx];
			tdata = &cl.frames[i].weapondata[idx];
			DELTA_ParseDelta( (byte *)fdata, (byte *)tdata, *ppweapon, sizeof( *tdata ) );
		}
	}

	MSG_EndBitReading( &net_message );

	Q_strncpy( cls.physinfo, to->physinfo, sizeof( cls.physinfo ) - 1 );
	cls.physinfo[sizeof( cls.physinfo ) - 1] = 0;

	cl.stats[STAT_HEALTH] = to->health;
	cl.weapons = to->weapons;
	cl.maxspeed = to->maxspeed;
	cl.pushmsec = to->pushmsec;
}

void CL_ParsePacketEntities( qboolean delta, int *playerbits )
{
	int oldpacket, newpacket;
	packet_entities_t *oldp, *newp;
	packet_entities_t dummy;
	int oldindex, newindex;
	int num, newnum, oldnum;
	qboolean full;
	byte from;
	unsigned int peeklong;
	int newp_number;
	int entsinpacket;
	qboolean berror = false;
	int backup;
	int parsed_bits;
	qboolean remove = false;
	qboolean custom = false;
	qboolean newbl = false;
	int newblindex = 0;
	int numbase = 0;
	int offset;
	delta_t **ppentity = NULL, **ppcustom = NULL, **ppplayer = NULL;

	ppentity = DELTA_LookupRegistration( "entity_state_t" );
	ppplayer = DELTA_LookupRegistration( "entity_state_player_t" );
	ppcustom = DELTA_LookupRegistration( "custom_entity_state_t" );

	if ( cls.signon == 1 )
	{
		cls.signon = 2;
		CL_SignonReply();
	}

	newpacket = cl.parsecountmod;
	cl.frames[newpacket].invalid = false;
	newp = &cl.frames[newpacket].packet_entities;

	newp_number = MSG_ReadShort();
	entsinpacket = newp_number > 0 ? newp_number : 1;

	if ( newp->entities )
		Mem_Free( newp->entities );

	newp->entities = Mem_ZeroMalloc( entsinpacket * sizeof( entity_state_t ) );
	newp->num_entities = newp_number;
	Q_memset( newp->flags, 0, sizeof( newp->flags ) );

	if ( delta )
	{
		from = MSG_ReadByte();
		oldpacket = from;
	}
	else
	{
		oldpacket = -1;
		if ( cls.demowaiting )
		{
			cls.demowaiting = false;
			MSG_WriteChar( &cls.netchan.message, clc_stringcmd );
			MSG_WriteString( &cls.netchan.message, "fullupdate" );
		}
	}

	full = false;

	if ( !cl.max_edicts )
	{
		CL_FlushEntityPacket( true );
		CL_ClearPacket( newp );
		return;
	}

	if ( oldpacket != -1 )
	{
		backup = (cls.netchan.incoming_sequence - oldpacket) & 255;
		if ( backup >= CL_UPDATE_MASK )
		{
			CL_FlushEntityPacket( true );
			CL_ClearPacket( newp );
			return;
		}

		oldp = &cl.frames[oldpacket & CL_UPDATE_MASK].packet_entities;
	}
	else
	{
		Q_memset( &dummy, 0, sizeof( dummy ) );
		oldp = &dummy;
		oldp->num_entities = 0;
		full = true;
	}

	cl.validsequence = cls.netchan.incoming_sequence;

	oldindex = newindex = 0;
	MSG_StartBitReading( &net_message );

	while ( 1 )
	{
		peeklong = MSG_PeekBits( 16 );
		if ( !peeklong )
			num = MSG_ReadBits( 16 );
		else
			num = CL_ParseDeltaHeader( &remove, &custom, &numbase, &newbl, &newblindex, full, &offset );

		newnum = num;
		if ( !newnum )
		{
			while ( oldindex < oldp->num_entities )
			{
				if ( newindex >= MAX_PACKET_ENTITIES )
					Host_EndGame( "CL_ParsePacketEntities: newindex == MAX_PACKET_ENTITIES" );
				newp->entities[newindex] = oldp->entities[oldindex];
				newindex++;
				oldindex++;
			}
			break;
		}

		oldnum = oldindex >= oldp->num_entities ? 9999 : oldp->entities[oldindex].number;
		while ( newnum > oldnum )
		{
			if ( full )
			{
				Con_Printf( "WARNING: oldcopy invalid on non-delta compressed update\n" );
				CL_FlushEntityPacket( false );
				berror = true;
				CL_ClearPacket( newp );
				break;
			}

			if ( newindex >= MAX_PACKET_ENTITIES )
				Host_EndGame( "CL_ParsePacketEntities: newindex == MAX_PACKET_ENTITIES" );
			newp->entities[newindex] = oldp->entities[oldindex];
			newindex++;
			oldindex++;
			oldnum = oldindex >= oldp->num_entities ? 9999 : oldp->entities[oldindex].number;
		}

		if ( newnum < oldnum )
		{
			entity_state_t *baseline;
			if ( remove )
			{
				if ( full )
				{
					Con_Printf( "WARNING: remove invalid on non-delta compressed update\n" );
					CL_FlushEntityPacket( false );
					CL_ClearPacket( newp );
					break;
				}
				continue;
			}

			if ( newindex >= MAX_PACKET_ENTITIES )
				Host_EndGame( "CL_ParsePacketEntities: newindex == MAX_PACKET_ENTITIES" );

			if ( newbl )
				baseline = &cl.instanced_baseline[newblindex];
			else if ( offset )
				baseline = &newp->entities[newindex - offset];
			else
				baseline = &cl_entities[newnum].baseline;

			CL_EntityNum( newnum );
			if ( custom )
			{
				DELTA_ParseDelta( (byte *)baseline, (byte *)&newp->entities[newindex], *ppcustom, sizeof( entity_state_t ) );
				newp->entities[newindex].entityType = ENTITY_BEAM;
			}
			else
			{
				parsed_bits = DELTA_ParseDelta( (byte *)baseline, (byte *)&newp->entities[newindex],
					CL_IsPlayerIndex( newnum ) ? *ppplayer : *ppentity, sizeof( entity_state_t ) );
				newp->entities[newindex].entityType = ENTITY_NORMAL;
				if ( CL_IsPlayerIndex( newnum ) && playerbits )
					*playerbits += parsed_bits;
			}
			newp->entities[newindex].number = newnum;

			if ( cl_needinstanced.value && newnum > cl.highentity && !newbl )
			{
				Con_DPrintf( "Non-instanced %i %s without baseline\n", newnum,
					newp->entities[newindex].modelindex ? cl.model_precache[newp->entities[newindex].modelindex]->name : "?" );
			}
			if ( !full || !cls.passive )
				CL_SetPacketFlag( newp, newindex, 1 );

			newindex++;
			continue;
		}

		if ( newnum == oldnum )
		{
			if ( full )
			{
				cl.validsequence = 0;
				Con_Printf( "WARNING: delta on full update" );
			}
			if ( remove )
			{
				R_KillDeadBeams( newnum );
				oldindex++;
				continue;
			}
			if ( custom )
			{
				DELTA_ParseDelta( (byte *)&oldp->entities[oldindex], (byte *)&newp->entities[newindex],
					*ppcustom, sizeof( entity_state_t ) );
				newp->entities[newindex].entityType = ENTITY_BEAM;
			}
			else
			{
				parsed_bits = DELTA_ParseDelta( (byte *)&oldp->entities[oldindex], (byte *)&newp->entities[newindex],
					CL_IsPlayerIndex( newnum ) ? *ppplayer : *ppentity, sizeof( entity_state_t ) );
				newp->entities[newindex].entityType = ENTITY_NORMAL;
				if ( CL_IsPlayerIndex( newnum ) && playerbits )
					*playerbits += parsed_bits;
			}

			newp->entities[newindex].number = newnum;
			newindex++;
			oldindex++;
		}
	}

	MSG_EndBitReading( &net_message );

	if ( msg_badread )
	{
		Host_EndGame( "msg_badread in packetentities\n" );
		return;
	}
	CL_ProcessPacket( &cl.frames[newpacket] );
}

void CL_PrintEntity( cl_entity_t *ent )
{
}

void CL_Particle( vec_t *origin, int color, float life, int zpos, int zvel )
{
	extern particle_t *active_particles, *free_particles;
	particle_t *p;

	p = free_particles;
	if ( !p )
		return;

	free_particles = p->next;
	p->next = active_particles;
	active_particles = p;

	p->die = cl.time + life;
	p->color = color;
#ifdef SW_ENGINE
	p->packedColor = hlRGB( host_basepal, p->color );
#else
	p->packedColor = 0;
#endif
	p->type = pt_static;
	VectorCopy( vec3_origin, p->vel );
	p->vel[2] += zvel;
	VectorCopy( origin, p->org );
	p->org[2] += zpos;
}

void CL_TouchLight( dlight_t *dl )
{
	int i;

	i = dl - cl_dlights;
	if ( i >= 0 && i < MAX_DLIGHTS )
		r_dlightchanged |= 1 << i;
}

extern vec3_t r_playerViewportAngles;

void CL_PlayerFlashlight( void )
{
	cl_entity_t *ent;
	dlight_t *dl;

	ent = &cl_entities[cl.playernum+1];

	if ( (ent->curstate.effects & (EF_DIMLIGHT | EF_BRIGHTLIGHT)) && cl.worldmodel )
	{
		dl = cl.pLight;
		if ( !dl || dl->key != 1 )
			dl = efx.CL_AllocDlight( 1 );

		if ( ent->curstate.effects & EF_BRIGHTLIGHT )
		{
			dl->color.r = dl->color.g = dl->color.b = 250;
			dl->radius = 400;
			VectorCopy( ent->origin, dl->origin );
			dl->origin[2] += 16;
		}
		else
		{
			pmtrace_t trace;
			vec3_t end;
			float falloff;
			vec3_t vecForward;

			AngleVectors( r_playerViewportAngles, vecForward, NULL, NULL );

			VectorCopy( ent->origin, dl->origin );
			VectorAdd( dl->origin, cl.viewheight, dl->origin );
			VectorMA( dl->origin, 2000, vecForward, end );

			pmove->usehull = 2;
			trace = PM_PlayerTrace( dl->origin, end, PM_STUDIO_BOX, -1 );

			if ( trace.ent > 0 && pmove->physents[trace.ent].studiomodel )
			{
				VectorCopy( pmove->physents[trace.ent].origin, trace.endpos );
			}

			VectorCopy( trace.endpos, dl->origin );
			falloff = 2000 * trace.fraction;

			if ( falloff < 500 )
				falloff = 255;
			else
				falloff = 500 / falloff * (500 / falloff) * 255;

			dl->radius = 80;
			dl->color.r = dl->color.g = dl->color.b = falloff;
		}

		cl.pLight = dl;
		dl->die = cl.time + 0.2;
		CL_TouchLight( dl );
	}
	else
	{
		if ( cl.pLight && cl.pLight->key == 1 )
			cl.pLight->die = cl.time;
		cl.pLight = NULL;
	}

	if ( cl_entities[cl.viewentity].curstate.effects & EF_MUZZLEFLASH )
		cl.viewent.curstate.effects |= EF_MUZZLEFLASH;
}

void CL_AddModelEffects( int keynum, cl_entity_t *ent, model_t *model )
{
	vec3_t oldorigin;
	dlight_t *dl;

	if ( !model )
		return;

	VectorCopy( ent->latched.prevorigin, oldorigin );
	if ( ent->model->flags & EF_GIB )
		efx.R_RocketTrail( oldorigin, ent->origin, 2 );
	else if ( ent->model->flags & EF_ZOMGIB )
		efx.R_RocketTrail( oldorigin, ent->origin, 4 );
	else if ( ent->model->flags & EF_TRACER )
		efx.R_RocketTrail( oldorigin, ent->origin, 3 );
	else if ( ent->model->flags & EF_TRACER2 )
		efx.R_RocketTrail( oldorigin, ent->origin, 5 );
	else if ( ent->model->flags & EF_ROCKET )
	{
		efx.R_RocketTrail( oldorigin, ent->origin, 0 );
		dl = efx.CL_AllocDlight( keynum );
		VectorCopy( ent->origin, dl->origin );
		dl->radius = 200;
		dl->color.r = dl->color.g = dl->color.b = 200;
		dl->die = cl.time + 0.01;
	}
	else if ( ent->model->flags & EF_GRENADE )
		efx.R_RocketTrail( oldorigin, ent->origin, 1 );
	else if ( ent->model->flags & EF_TRACER3 )
		efx.R_RocketTrail( oldorigin, ent->origin, 6 );
}

void CL_LinkCustomEntity( cl_entity_t *ent, entity_state_t *state )
{
	ent->curstate.movetype = state->modelindex;
	if ( ent->model->type != mod_sprite )
		Sys_Error( "Bad model on beam ( not sprite ) " );

	ent->prevstate = ent->curstate;
	ent->latched.prevsequence = ent->curstate.sequence;
	VectorCopy( ent->origin, ent->latched.prevorigin );
	VectorCopy( ent->angles, ent->latched.prevangles );

	if ( !ClientDLL_AddEntity( ET_BEAM, &cl_entities[ent->index] ) )
		Con_DPrintf( "Overflow beam entity list!\n" );
}

void CL_LinkPacketEntities( void )
{
	cl_entity_t *ent;
	packet_entities_t *pack;
	entity_state_t *state;
	float f;
	dlight_t *dl;
	int pnum;
	float saveTime;
	int i;
	qboolean parametric;

	pack = &cl.frames[cl.parsecountmod].packet_entities;

	for ( pnum = 0; pnum < pack->num_entities; pnum++ )
	{
		state = &pack->entities[pnum];

		if ( state->number > 0 && state->number <= cl.maxclients )
			continue;
		if ( !state->modelindex || (state->effects & EF_NODRAW) )
			continue;

		ent = &cl_entities[state->number];
		ent->curstate = *state;

		if ( !ent->model )
		{
			Con_Printf( "Tried to link edict %i without model\n", ent->index );
			continue;
		}

		parametric = ent->curstate.impacttime && ent->curstate.starttime;
		if ( !parametric )
		{
			if ( ent->curstate.animtime == ent->prevstate.animtime &&
				!VectorCompare( ent->curstate.origin, ent->prevstate.origin ) )
				ent->lastmove = cl.time + 0.2;

			if ( (ent->curstate.eflags & EFLAG_SLERP) && ent->curstate.animtime &&
				ent->model->type == mod_studio )
			{
				if ( cl.time > ent->lastmove )
					ent->curstate.movetype = MOVETYPE_STEP;
				else
				{
					float animtime = ent->curstate.animtime;
					ent->curstate.movetype = MOVETYPE_NONE;
					R_ResetLatched( ent, true );
					if ( cl_fixmodelinterpolationartifacts.value >= 1 )
					{
						ent->curstate.animtime = animtime;
						ent->latched.prevanimtime = animtime;
					}
					VectorCopy( ent->curstate.origin, ent->latched.prevorigin );
					VectorCopy( ent->curstate.angles, ent->latched.prevangles );
				}
			}
		}

		if ( ent->model->name[0] == '*' )
		{
			CL_InterpolateModel( ent );
		}
		else if ( parametric )
		{
			CL_ParametricMove( ent );
			VectorCopy( ent->curstate.origin, ent->origin );
			VectorCopy( ent->curstate.angles, ent->angles );
		}
		else if ( ent->curstate.movetype != MOVETYPE_WALK && ent->curstate.movetype != MOVETYPE_NONE &&
			ent->curstate.movetype != MOVETYPE_STEP && ent->curstate.movetype != MOVETYPE_FLY )
		{
			if ( !CL_InterpolateModel( ent ) )
				continue;
		}
		else if ( (g_bIsCStrike || g_bIsCZero) && ent->curstate.movetype == MOVETYPE_STEP && cls.netchan.remote_address.type != NA_LOOPBACK )
		{
			if ( !CL_InterpolateModel( ent ) )
				continue;
		}
		else
		{
			VectorCopy( ent->curstate.origin, ent->origin );
			VectorCopy( ent->curstate.angles, ent->angles );
		}

		if ( !(state->entityType & ENTITY_NORMAL) )
		{
			CL_LinkCustomEntity( ent, state );
			continue;
		}

		if ( cl_numvisedicts == MAX_VISEDICTS )
			return;
		if ( ent->curstate.aiment )
			ent->curstate.movetype = MOVETYPE_FOLLOW;

		if ( ent->curstate.effects & EF_NOINTERP )
			R_ResetLatched( ent, false );

		if ( CL_EntityTeleported( ent ) )
		{
			VectorCopy( ent->curstate.origin, ent->latched.prevorigin );
			VectorCopy( ent->curstate.angles, ent->latched.prevangles );
			CL_ResetPositions( ent );
		}

		if ( ent->curstate.effects & EF_BRIGHTFIELD )
			efx.R_EntityParticles( ent );

		if ( ent->index != 1 )
		{
			if ( ent->curstate.effects & EF_BRIGHTLIGHT )
			{
				dl = efx.CL_AllocDlight( ent->index );
				VectorCopy( ent->origin, dl->origin );
				dl->origin[2] += 16;
				dl->color.r = dl->color.g = dl->color.b = 250;
				dl->radius = RandomFloat( 400, 431 );
				dl->die = cl.time + 0.001;
			}
			if ( ent->curstate.effects & EF_DIMLIGHT )
			{
				dl = efx.CL_AllocDlight( ent->index );
				VectorCopy( ent->origin, dl->origin );
				dl->color.r = dl->color.g = dl->color.b = 100;
				dl->radius = RandomFloat( 200, 231 );
				dl->die = cl.time + 0.001;
			}
		}
		if ( ent->curstate.effects & EF_LIGHT )
		{
#ifndef SW_ENGINE
			dlight_t *dl = efx.CL_AllocDlight( state->number );
			VectorCopy( ent->origin, dl->origin );
			dl->radius = 200;
			dl->color.r = dl->color.g = dl->color.b = 100;
			dl->die = cl.time + 0.001;
#endif
			efx.R_RocketFlare( ent->origin );
		}

		CL_AddModelEffects( state->number, ent, ent->model );
		for ( i = 0; i < 4; i++ )
		{
			VectorCopy( ent->origin, ent->attachment[i] );
		}
		ClientDLL_AddEntity( ET_NORMAL, ent );
	}
}

void CL_LinkPlayers( void )
{
	int i, j;
	entity_state_t *state;
	cl_entity_t *ent;
	frame_t *frame;
	dlight_t *dl;

	frame = &cl.frames[cl.parsecountmod];
	state = frame->playerstate;
	for ( i = 0; i < MAX_CLIENTS; i++, state++ )
	{
		if ( state->messagenum != cl.parsecount )
			continue;
		if ( !ClientDLL_IsThirdPerson() && cl.viewentity - 1 == i && !chase_active.value )
			continue;
		if ( !state->modelindex || (state->effects & EF_NODRAW) )
			continue;

		if ( cl_numvisedicts >= MAX_VISEDICTS )
			break;

		ent = &cl_entities[i+1];
		if ( ent->index != i + 1 )
			ent->index = i + 1;
		if ( i == cl.playernum )
		{
			VectorCopy( state->origin, ent->origin );
			VectorCopy( ent->origin, ent->curstate.origin );
			VectorCopy( ent->origin, ent->prevstate.origin );
			VectorCopy( ent->curstate.angles, ent->angles );
		}

		if ( ent->curstate.effects & EF_NOINTERP )
			R_ResetLatched( ent, false );

		if ( CL_EntityTeleported( ent ) )
		{
			VectorCopy( ent->curstate.origin, ent->latched.prevorigin );
			VectorCopy( ent->curstate.angles, ent->latched.prevangles );
			CL_ResetPositions( ent );
		}

		if ( i == cl.playernum )
		{
			VectorCopy( cl.simorg, ent->origin );
		}
		else
		{
			VectorCopy( ent->curstate.origin, ent->origin );
			VectorCopy( ent->curstate.angles, ent->angles );
			CL_ComputePlayerOrigin( ent );
		}

		if ( i != cl.viewentity - 1 )
		{
			if ( ent->curstate.effects & EF_BRIGHTLIGHT )
			{
				dl = efx.CL_AllocDlight( 4 );
				VectorCopy( ent->origin, dl->origin );
				dl->origin[2] += 16;
				dl->color.r = dl->color.g = dl->color.b = 250;
				dl->radius = RandomFloat( 400, 431 );
				dl->die = cl.time + 0.001;
			}
			if ( ent->curstate.effects & EF_DIMLIGHT )
			{
				dl = efx.CL_AllocDlight( 4 );
				VectorCopy( ent->origin, dl->origin );
				dl->color.r = dl->color.g = dl->color.b = 100;
				dl->radius = RandomFloat( 200, 231 );
				dl->die = cl.time + 0.001;
			}
		}

		for ( j = 0; j < 4; j++ )
		{
			VectorCopy( ent->origin, ent->attachment[j] );
		}
		ClientDLL_AddEntity( ET_PLAYER, ent );
	}
	CL_PlayerFlashlight();
}

void CL_AddStateToEntlist( physent_t *pe, entity_state_t *state )
{
	pe->info = state->number;
	if ( pe->info > 0 && pe->info <= cl.maxclients )
		pe->player = pe->info;

	VectorCopy( state->origin, pe->origin );
	VectorCopy( state->angles, pe->angles );
	VectorCopy( state->mins, pe->mins );
	VectorCopy( state->maxs, pe->maxs );

	pe->frame = state->frame;
	pe->sequence = state->sequence;
	pe->rendermode = state->rendermode;
	pe->skin = state->skin;
	pe->solid = state->solid;

	Q_memcpy( pe->controller, state->controller, sizeof( pe->controller ) );
	Q_memcpy( pe->blending, state->blending, sizeof( pe->blending ) );
	pe->movetype = state->movetype;
	pe->takedamage = DAMAGE_NO;
	pe->blooddecal = 0;

	if ( pe->solid == SOLID_BSP )
	{
		pe->model = CL_GetModelByIndex( state->modelindex );
		pe->studiomodel = NULL;
		Q_strncpy( pe->name, pe->model->name, sizeof( pe->name ) );
		pe->name[sizeof( pe->name ) - 1] = 0;
	}
	else if ( pe->solid == SOLID_BBOX )
	{
		model_t *pModel;
		pe->model = NULL;
		pe->studiomodel = NULL;
		pModel = CL_GetModelByIndex( state->modelindex );
		Q_strncpy( pe->name, pModel->name, sizeof( pe->name ) );
		pe->name[sizeof( pe->name ) - 1] = 0;
		if ( pModel->flags & 0x200 )
			pe->studiomodel = pModel;
	}
	else if ( CL_GetModelByIndex( state->modelindex )->type == mod_studio )
	{
		pe->model = NULL;
		pe->studiomodel = CL_GetModelByIndex( state->modelindex );
		Q_strncpy( pe->name, pe->studiomodel->name, sizeof( pe->name ) );
		pe->name[sizeof( pe->name ) - 1] = 0;
	}
	else
	{
		pe->model = CL_GetModelByIndex( state->modelindex );
		pe->studiomodel = NULL;
		Q_strncpy( pe->name, pe->model->name, sizeof( pe->name ) );
		pe->name[sizeof( pe->name ) - 1] = 0;
	}

	pe->iuser1 = state->iuser1;
	pe->iuser2 = state->iuser2;
	pe->iuser3 = state->iuser3;
	pe->iuser4 = state->iuser4;
	pe->fuser1 = state->fuser1;
	pe->fuser2 = state->fuser2;
	pe->fuser3 = state->fuser3;
	pe->fuser4 = state->fuser4;
	VectorCopy( state->vuser1, pe->vuser1 );
	VectorCopy( state->vuser2, pe->vuser2 );
	VectorCopy( state->vuser3, pe->vuser3 );
	VectorCopy( state->vuser4, pe->vuser4 );
	pe->blending[0] = state->blending[0];
	pe->blending[1] = state->blending[1];
	pe->controller[0] = state->controller[0];
	pe->controller[1] = state->controller[1];
	pe->controller[2] = state->controller[2];
	pe->controller[3] = state->controller[3];
	pe->rendermode = state->rendermode;
	pe->sequence = state->sequence;
	pe->team = state->team;
	pe->classnumber = state->playerclass;
}

void CL_SetSolidEntities( void )
{
	int i;
	frame_t *frame;
	packet_entities_t *pak;
	entity_state_t *state;
	physent_t *pe, *ve;
	vec3_t delta;
	model_t *model;

	pmove = &g_clmove;
	Q_memset( &pmove->physents[0], 0, sizeof( physent_t ) );
	Q_memset( &pmove->visents[0], 0, sizeof( physent_t ) );

	pmove->physents[0].model = cl.worldmodel;
	if ( cl.worldmodel )
	{
		Q_strncpy( pmove->physents[0].name, cl.worldmodel->name, sizeof( pmove->physents[0].name ) );
		pmove->physents[0].name[sizeof( pmove->physents[0].name ) - 1] = 0;
	}

	VectorCopy( vec3_origin, pmove->physents[0].origin );
	pmove->physents[0].info = 0;
	pmove->physents[0].solid = SOLID_BSP;
	pmove->physents[0].movetype = MOVETYPE_NONE;
	pmove->physents[0].takedamage = DAMAGE_YES;
	pmove->physents[0].blooddecal = 0;
	pmove->numphysent = 1;

	pmove->numvisent = 1;
	pmove->visents[0] = pmove->physents[0];
	pmove->nummoveent = 0;

	frame = &cl.frames[cl.parsecountmod];
	pak = &frame->packet_entities;
	for ( i = 0; i < pak->num_entities; i++ )
	{
		state = &pak->entities[i];
		if ( state->number > 0 && state->number <= cl.maxclients )
			continue;
		if ( !state->modelindex )
			continue;

		model = CL_GetModelByIndex( state->modelindex );
		if ( !model )
			continue;
		if ( state->owner && state->owner - 1 == cl.playernum )
			continue;

		if ( model->hulls[1].firstclipnode || model->type == mod_studio )
		{
			ve = &pmove->visents[pmove->numvisent++];
			CL_AddStateToEntlist( ve, state );
		}

		if ( state->solid == SOLID_TRIGGER ||
			(state->solid == SOLID_NOT && state->skin >= CONTENTS_EMPTY) )
			continue;
		if ( state->mins[2] == 0 && state->maxs[2] == 1 )
			continue;
		VectorSubtract( state->maxs, state->mins, delta );
		if ( !Length( delta ) )
			continue;
		if ( !model->hulls[1].firstclipnode && model->type != mod_studio )
			continue;

		if ( state->solid == SOLID_NOT && state->skin == CONTENTS_LADDER )
		{
			if ( pmove->nummoveent >= MAX_MOVEENTS )
			{
				Con_DPrintf( "CL_SetSolidEntities:  pmove->nummoveent >= MAX_MOVEENTS\n" );
				continue;
			}
			pe = &pmove->moveents[pmove->nummoveent];
			pmove->nummoveent++;
		}
		else
		{
			if ( pmove->numphysent >= MAX_PHYSENTS )
			{
				Con_DPrintf( "CL_SetSolidEntities:  pmove->numphysent >= MAX_PHYSENTS\n" );
				continue;
			}
			pe = &pmove->physents[pmove->numphysent];
			pmove->numphysent++;
		}
		CL_AddStateToEntlist( pe, state );
	}
}

void CL_SetUpPlayerPrediction( qboolean dopred, qboolean bIncludeLocalClient )
{
	int j;
	entity_state_t *state;
	frame_t *frame;
	predicted_player *pplayer;
	cl_entity_t *ent;

	pmove = &g_clmove;
	frame = &cl.frames[cl.parsecountmod];
	pplayer = predicted_players;
	state = frame->playerstate;
	for ( j = 0; j < MAX_CLIENTS; j++, state++, pplayer++ )
	{
		pplayer->active = false;

		if ( state->messagenum != cl.parsecount )
			continue;
		if ( !state->modelindex )
			continue;
		if ( (state->effects & EF_NODRAW) && !bIncludeLocalClient && cl.playernum == j )
			continue;

		pplayer->active = true;
		pplayer->movetype = state->movetype;
		pplayer->solid = state->solid;
		pplayer->usehull = state->usehull;
		if ( j == cl.playernum )
		{
			VectorCopy( cl.frames[cl.parsecountmod].playerstate[j].origin, pplayer->origin );
			VectorCopy( cl.frames[cl.parsecountmod].playerstate[j].angles, pplayer->angles );
		}
		else
		{
			ent = &cl_entities[j+1];
			CL_ComputePlayerOrigin( ent );
			VectorCopy( ent->origin, pplayer->origin );
			VectorCopy( ent->angles, pplayer->angles );
		}
	}
}

void CL_SetSolidPlayers( int playernum )
{
	int j;
	predicted_player *pplayer;
	physent_t *pent;
	entity_state_t *state;
	frame_t *frame;

	if ( !cl_solid_players.value )
		return;

	pent = &pmove->physents[pmove->numphysent];
	frame = &cl.frames[cl.parsecountmod];
	pplayer = predicted_players;
	state = frame->playerstate;
	for ( j = 0; j < MAX_CLIENTS; j++, state++, pplayer++ )
	{
		if ( playernum == -1 )
		{
			if ( j != cl.playernum && !pplayer->active )
				continue;
		}
		else if ( !pplayer->active )
			continue;

		// Only exclude a specific player. Scout combines the sentinel tests.
		if ( playernum != -1 && j == playernum )
			continue;
		if ( !pplayer->solid )
			continue;

		Q_memset( pent, 0, sizeof( *pent ) );
		pent->player = 1;
		pent->model = NULL;
		VectorCopy( pplayer->origin, pent->origin );
		VectorCopy( player_mins[pplayer->usehull], pent->mins );
		VectorCopy( player_maxs[pplayer->usehull], pent->maxs );

		snprintf( pent->name, sizeof( pent->name ), "player %i", j );
		pent->solid = pplayer->solid;
		pent->skin = 0;
		pent->info = j + 1;
		pent->movetype = pplayer->movetype;
		pent->blooddecal = 0;
		pent->takedamage = DAMAGE_YES;
		VectorCopy( pplayer->angles, pent->angles );

		pent->iuser1 = state->iuser1;
		pent->iuser2 = state->iuser2;
		pent->iuser3 = state->iuser3;
		pent->iuser4 = state->iuser4;
		pent->fuser1 = state->fuser1;
		pent->fuser2 = state->fuser2;
		pent->fuser3 = state->fuser3;
		pent->fuser4 = state->fuser4;
		VectorCopy( state->vuser1, pent->vuser1 );
		VectorCopy( state->vuser2, pent->vuser2 );
		VectorCopy( state->vuser3, pent->vuser3 );
		VectorCopy( state->vuser4, pent->vuser4 );
		pent->blending[0] = state->blending[0];
		pent->blending[1] = state->blending[1];
		pent->controller[0] = state->controller[0];
		pent->controller[1] = state->controller[1];
		pent->controller[2] = state->controller[2];
		pent->controller[3] = state->controller[3];
		pent->frame = state->frame;
		pent->rendermode = state->rendermode;
		pent->sequence = state->sequence;
		pent->team = state->team;
		pent->classnumber = state->playerclass;

		pmove->numphysent++;
		pent++;
	}
}

void CL_MoveAiments( void )
{
	cl_entity_t *ent;
	int i;

	for ( i = 0; i < cl_numvisedicts; i++ )
	{
		ent = cl_visedicts[i];
		if ( ent->curstate.aiment && ent->curstate.movetype == MOVETYPE_FOLLOW )
		{
			VectorCopy( cl_entities[ent->curstate.aiment].origin, ent->origin );
		}
	}
}

float CL_LerpPoint( void )
{
	double f, frac;

	f = cl.mtime[0] - cl.mtime[1];
	if ( !f || cls.timedemo )
	{
		float fgap = cl.time - cl.oldtime;
		cl.time = cl.mtime[0];
		if ( cls.demoplayback )
			cl.oldtime = cl.time - fgap;
		return 1;
	}

	if ( ex_interp.value > 0.001 )
		frac = (cl.time - cl.mtime[0]) / ex_interp.value;
	else
		frac = 1;
	return frac;
}

extern mleaf_t *r_oldviewleaf;
void PVSMark( model_t *pmodel, byte *ppvs );
void R_MarkLeaves( void );

void CL_EmitEntities( void )
{
	mleaf_t *pleaf;
	byte *ppvs;

	cl_numvisedicts = 0;
	cl_numbeamentities = 0;
	if ( cls.state != ca_active || !cl.validsequence || cl.frames[cl.parsecountmod].invalid )
		return;

	cl.commands[(cls.netchan.outgoing_sequence - 1) & CL_UPDATE_MASK].frame_lerp = CL_LerpPoint();

	if ( cls.spectator )
	{
		pleaf = Mod_PointInLeaf( cl.simorg, cl.worldmodel );
		ppvs = Mod_LeafPVS( pleaf, cl.worldmodel );
		PVSMark( cl.worldmodel, ppvs );
	}

	CL_LinkPlayers();
	CL_LinkPacketEntities();
	CL_MoveAiments();
	ClientDLL_CreateEntities();
	CL_TempEntUpdate();

	if ( cls.spectator )
	{
		r_oldviewleaf = NULL;
		R_MarkLeaves();
	}

	CL_FireEvents();
}
