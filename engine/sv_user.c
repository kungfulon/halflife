#include "quakedef.h"

#include "sv_pmove.h"

#define STUDIO_TRACE_HITBOX 0x200

typedef struct
{
	char *command;
} command_t;

command_t clcommands[] =
{
	{ "status" },
	{ "god" },
	{ "notarget" },
	{ "fly" },
	{ "name" },
	{ "noclip" },
	{ "kill" },
	{ "pause" },
	{ "spawn" },
	{ "new" },
	{ "sendres" },
	{ "dropclient" },
	{ "kick" },
	{ "ping" },
	{ "dlfile" },
	{ "nextdl" },
	{ "setinfo" },
	{ "showinfo" },
	{ "sendents" },
	{ "fullupdate" },
	{ "setpause" },
	{ "unpause" },
	{ NULL }
};

edict_t *sv_player;
cvar_t mp_consistency = { "mp_consistency", "1", FCVAR_SERVER };
cvar_t sv_footsteps = { "mp_footsteps", "1", FCVAR_SERVER };
cvar_t sv_edgefriction = { "edgefriction", "2", FCVAR_SERVER };
cvar_t sv_maxspeed = { "sv_maxspeed", "320", FCVAR_SERVER };
cvar_t sv_accelerate = { "sv_accelerate", "10", FCVAR_SERVER };
cvar_t sv_rollspeed = { "sv_rollspeed", "200" };
cvar_t sv_rollangle = { "sv_rollangle", "2.0" };
cvar_t sv_unlag = { "sv_unlag", "1" };
cvar_t sv_maxunlag = { "sv_maxunlag", "0.5" };
cvar_t sv_unlagpush = { "sv_unlagpush", "0.0" };
cvar_t sv_unlagsamples = { "sv_unlagsamples", "1" };
cvar_t sv_voicecodec = { "sv_voicecodec", "voice_speex" };
cvar_t sv_voiceenable = { "sv_voiceenable", "1", FCVAR_ARCHIVE | FCVAR_SERVER };
cvar_t sv_voicequality = { "sv_voicequality", "3" };

void SV_ParseConsistencyResponse( client_t *pSenderClient )
{
	int idx, value, c = 0, i;
	resource_t *r;
	int dropclient = 0;
	vec3_t mins, maxs, cmins, cmaxs;
	byte readbuffer[32], nullbuffer[32], resbuffer[32];
	FORCE_TYPE ft;
	int length;

	Q_memset( nullbuffer, 0, sizeof( nullbuffer ) );
	length = MSG_ReadShort();
	if ( length <= 0 || msg_readcount + length > net_message.cursize )
	{
		Con_Printf( "SV_ParseConsistencyResponse:  %s:%s sent invalid message length: %d\n",
			host_client->name, NET_AdrToString( host_client->netchan.remote_address ), length );
		SV_DropClient( host_client, false, "Invalid ParseConsistency message" );
		msg_badread = true;
		return;
	}

	COM_UnMunge( &net_message.data[msg_readcount], length, svs.spawncount );
	MSG_StartBitReading( &net_message );
	while ( MSG_ReadBits( 1 ) )
	{
		idx = MSG_ReadBits( 12 );
		if ( idx < 0 || idx >= sv.num_resources )
		{
			dropclient = -1;
			break;
		}
		r = &sv.resourcelist[idx];
		if ( !( r->ucFlags & RES_CHECKFILE ) )
		{
			dropclient = -1;
			break;
		}

		Q_memcpy( readbuffer, r->rguc_reserved, sizeof( readbuffer ) );
		if ( !Q_memcmp( readbuffer, nullbuffer, sizeof( readbuffer ) ) )
		{
			value = MSG_ReadBits( 32 );
			if ( value != *(int *)r->rgucMD5_hash )
				dropclient = idx + 1;
		}
		else
		{
			MSG_ReadBitData( cmins, sizeof( cmins ) );
			MSG_ReadBitData( cmaxs, sizeof( cmaxs ) );
			Q_memcpy( resbuffer, r->rguc_reserved, sizeof( resbuffer ) );
			COM_UnMunge( resbuffer, sizeof( resbuffer ), svs.spawncount );

			ft = (FORCE_TYPE)resbuffer[0];
			switch ( ft )
			{
			case force_model_samebounds:
				Q_memcpy( mins, &resbuffer[1], sizeof( mins ) );
				Q_memcpy( maxs, &resbuffer[13], sizeof( maxs ) );
				if ( !VectorCompare( cmins, mins ) || !VectorCompare( cmaxs, maxs ) )
					dropclient = idx + 1;
				break;

			case force_model_specifybounds:
				Q_memcpy( mins, &resbuffer[1], sizeof( mins ) );
				Q_memcpy( maxs, &resbuffer[13], sizeof( maxs ) );
				for ( i = 0; i < 3; i++ )
				{
					if ( cmins[i] < mins[i] || cmaxs[i] > maxs[i] )
					{
						dropclient = idx + 1;
						break;
					}
				}
				break;

			case force_model_specifybounds_if_avail:
				Q_memcpy( mins, &resbuffer[1], sizeof( mins ) );
				Q_memcpy( maxs, &resbuffer[13], sizeof( maxs ) );
				if ( !( cmins[0] == -1 && cmins[1] == -1 && cmins[2] == -1 &&
					    cmaxs[0] == -1 && cmaxs[1] == -1 && cmaxs[2] == -1 ) )
				{
					for ( i = 0; i < 3; i++ )
					{
						if ( cmins[i] < mins[i] || cmaxs[i] > maxs[i] )
						{
							dropclient = idx + 1;
							break;
						}
					}
				}
				break;

			default:
				msg_badread = true;
				dropclient = idx + 1;
				break;
			}
		}
		if ( msg_badread )
			break;
		c++;
	}
	MSG_EndBitReading( &net_message );
	if ( dropclient < 0 || c != sv.num_consistency )
	{
		msg_badread = true;
		Con_Printf( "SV_ParseConsistencyResponse:  %s:%s sent bad file data\n",
			host_client->name, NET_AdrToString( host_client->netchan.remote_address ) );
		SV_DropClient( host_client, false, "Bad file data" );
	}
	else if ( dropclient > 0 )
	{
		char dropmessage[256];
		dropmessage[0] = 0;
		if ( gEntityInterface.pfnInconsistentFile( host_client->edict, sv.resourcelist[dropclient - 1].szFileName, dropmessage ) )
		{
			if ( Q_strlen( dropmessage ) > 0 )
				SV_ClientPrintf( "%s", dropmessage );
			SV_DropClient( host_client, false, "Bad file %s", dropmessage );
		}
	}
	else
		host_client->has_force_unmodified = false;
}

qboolean SV_FileInConsistencyList( const char *filename, consistency_t **ppconsist )
{
	int i;

	for ( i = 0; sv.consistency_list[i].filename; i++ )
	{
		if ( !Q_stricmp( filename, sv.consistency_list[i].filename ) )
		{
			if ( ppconsist )
				*ppconsist = &sv.consistency_list[i];
			return true;
		}
	}
	return false;
}

int SV_TransferConsistencyInfo( void )
{
	int c = 0;
	int i;
	resource_t *r;
	char filename[260];
	consistency_t *pc;
	vec3_t mins, maxs;

	for ( i = 0; i < sv.num_resources; i++ )
	{
		r = &sv.resourcelist[i];
		if ( !r || ( r->ucFlags & RES_CHECKFILE ) )
			continue;
		if ( !SV_FileInConsistencyList( r->szFileName, &pc ) )
			continue;

		r->ucFlags |= RES_CHECKFILE;
		if ( r->type == t_sound )
			snprintf( filename, sizeof( filename ), "sound/%s", r->szFileName );
		else
		{
			Q_strncpy( filename, r->szFileName, sizeof( filename ) - 1 );
			filename[sizeof( filename ) - 1] = 0;
		}

		MD5_Hash_File( r->rgucMD5_hash, filename, false, false, NULL );
		if ( r->type == t_model )
		{
			switch ( pc->check_type )
			{
			case force_model_samebounds:
				if ( !R_GetStudioBounds( filename, mins, maxs ) )
				{
					Host_Error( "Server unable to get bounds for %s\n", filename );
					return 0;
				}
				Q_memcpy( &r->rguc_reserved[1], mins, sizeof( mins ) );
				Q_memcpy( &r->rguc_reserved[13], maxs, sizeof( maxs ) );
				r->rguc_reserved[0] = pc->check_type;
				COM_Munge( r->rguc_reserved, sizeof( r->rguc_reserved ), svs.spawncount );
				break;
			case force_model_specifybounds:
			case force_model_specifybounds_if_avail:
				Q_memcpy( &r->rguc_reserved[1], pc->mins, sizeof( mins ) );
				Q_memcpy( &r->rguc_reserved[13], pc->maxs, sizeof( maxs ) );
				r->rguc_reserved[0] = pc->check_type;
				COM_Munge( r->rguc_reserved, sizeof( r->rguc_reserved ), svs.spawncount );
				break;
			}
		}
		c++;
	}
	return c;
}

void SV_SendConsistencyList( sizebuf_t *msg )
{
	int i;
	resource_t *r;
	int lastcheck = 0, delta;

	host_client->has_force_unmodified = false;
	if ( svs.maxclients == 1 || !mp_consistency.value || !sv.num_consistency || host_client->proxy )
	{
		MSG_WriteBits( 0, 1 );
		return;
	}

	host_client->has_force_unmodified = true;
	MSG_WriteBits( 1, 1 );
	for ( i = 0; i < sv.num_resources; i++ )
	{
		r = &sv.resourcelist[i];
		if ( !r || !( r->ucFlags & RES_CHECKFILE ) )
			continue;
		delta = i - lastcheck;

		MSG_WriteBits( 1, 1 );
		if ( delta < 32 )
		{
			MSG_WriteBits( 1, 1 );
			MSG_WriteBits( delta, 5 );
		}
		else
		{
			MSG_WriteBits( 0, 1 );
			MSG_WriteBits( i, 10 );
		}
		lastcheck = i;
	}
	MSG_WriteBits( 0, 1 );
}

void SV_PreRunCmd( void )
{
}

void SV_CopyEdictToPhysent( physent_t *pe, int e, edict_t *check )
{
	pe->info = e;
	VectorCopy( check->v.origin, pe->origin );
	if ( e > 0 && e <= svs.maxclients )
	{
		SV_GetTrueOrigin( e - 1, pe->origin );
		pe->player = pe->info;
	}
	else
		pe->player = 0;

	VectorCopy( check->v.angles, pe->angles );
	pe->studiomodel = NULL;
	pe->rendermode = check->v.rendermode;
	if ( check->v.solid == SOLID_BSP )
	{
		pe->model = sv.models[check->v.modelindex];
		Q_strncpy( pe->name, pe->model->name, sizeof( pe->name ) );
		pe->name[sizeof( pe->name ) - 1] = 0;
	}
	else if ( check->v.solid == SOLID_NOT )
	{
		if ( check->v.modelindex )
		{
			pe->model = sv.models[check->v.modelindex];
			Q_strncpy( pe->name, pe->model->name, sizeof( pe->name ) );
			pe->name[sizeof( pe->name ) - 1] = 0;
		}
		else
			pe->model = NULL;
	}
	else if ( check->v.solid == SOLID_BBOX )
	{
		model_t *pModel;

		pe->model = NULL;
		if ( check->v.modelindex )
			pModel = sv.models[check->v.modelindex];
		else
			pModel = NULL;

		if ( pModel && ( pModel->flags & STUDIO_TRACE_HITBOX ) )
		{
			pe->studiomodel = pModel;

			Q_strncpy( pe->name, pe->studiomodel->name, sizeof( pe->name ) );
			pe->name[sizeof( pe->name ) - 1] = 0;
		}
		else if ( pModel )
		{
			Q_strncpy( pe->name, pModel->name, sizeof( pe->name ) );
			pe->name[sizeof( pe->name ) - 1] = 0;
		}

		VectorCopy( check->v.mins, pe->mins );
		VectorCopy( check->v.maxs, pe->maxs );
	}
	else
	{
		pe->model = NULL;
		VectorCopy( check->v.mins, pe->mins );
		VectorCopy( check->v.maxs, pe->maxs );

		if ( check->v.classname )
			Q_strncpy( pe->name, pr_strings + check->v.classname, sizeof( pe->name ) );
		else
			sprintf( pe->name, "?" );
		pe->name[sizeof( pe->name ) - 1] = 0;
	}

	pe->solid = check->v.solid;
	pe->skin = check->v.skin;
	pe->frame = check->v.frame;
	pe->sequence = check->v.sequence;
	Q_memcpy( pe->controller, check->v.controller, sizeof( pe->controller ) );
	Q_memcpy( pe->blending, check->v.blending, sizeof( pe->blending ) );
	pe->movetype = check->v.movetype;
	pe->takedamage = 0;
	pe->blooddecal = 0;
	pe->iuser1 = check->v.iuser1;
	pe->iuser2 = check->v.iuser2;
	pe->iuser3 = check->v.iuser3;
	pe->iuser4 = check->v.iuser4;
	pe->fuser1 = check->v.fuser1;
	pe->fuser2 = check->v.fuser2;
	pe->fuser3 = check->v.fuser3;
	pe->fuser4 = check->v.fuser4;
	VectorCopy( check->v.vuser1, pe->vuser1 );
	VectorCopy( check->v.vuser2, pe->vuser2 );
	VectorCopy( check->v.vuser3, pe->vuser3 );
	VectorCopy( check->v.vuser4, pe->vuser4 );
}

void SV_AddLinksToPM_( areanode_t *node, float *pmove_mins, float *pmove_maxs )
{
	link_t *l, *next;
	edict_t *check;
	int i;
	physent_t *pe, *ve;
	float *fmin, *fmax;
	int e;

	for ( l = node->solid_edicts.next; l != &node->solid_edicts; l = next )
	{
		next = l->next;
		check = EDICT_FROM_AREA( l );
		if ( check->v.groupinfo )
		{
			if ( g_groupop == 0 )
			{
				if ( !( check->v.groupinfo & sv_player->v.groupinfo ) )
					continue;
			}
			else if ( g_groupop == 1 )
			{
				if ( check->v.groupinfo & sv_player->v.groupinfo )
					continue;
			}
		}

		if ( check->v.owner == sv_player )
			continue;
		if ( check->v.solid != SOLID_BSP && check->v.solid != SOLID_BBOX &&
			 check->v.solid != SOLID_SLIDEBOX && check->v.solid != SOLID_NOT )
			continue;

		e = NUM_FOR_EDICT( check );
		ve = &pmove->visents[pmove->numvisent++];
		SV_CopyEdictToPhysent( ve, e, check );

		if ( check->v.solid == SOLID_NOT )
		{
			if ( !check->v.skin || !check->v.modelindex )
				continue;
		}
		if ( ( check->v.flags & FL_MONSTERCLIP ) && check->v.solid == SOLID_BSP )
			continue;
		if ( check == sv_player )
			continue;
		if ( ( check->v.flags & FL_CLIENT ) && check->v.health <= 0 )
			continue;
		if ( check->v.mins[2] == 0 && check->v.maxs[2] == 1 )
			continue;
		if ( !Length( check->v.size ) )
			continue;

		fmin = check->v.absmin;
		fmax = check->v.absmax;
		if ( check->v.flags & FL_CLIENT )
			SV_GetTrueMinMax( e - 1, &fmin, &fmax );

		for ( i = 0; i < 3; i++ )
			if ( fmin[i] > pmove_maxs[i] || fmax[i] < pmove_mins[i] )
				break;
		if ( i != 3 )
			continue;

		if ( check->v.solid == SOLID_NOT && check->v.skin == CONTENTS_LADDER )
		{
			if ( pmove->nummoveent >= MAX_MOVEENTS )
			{
				Con_DPrintf( "SV_AddLinksToPM:  pmove->nummoveent >= MAX_MOVEENTS\n" );
				continue;
			}
			pe = &pmove->moveents[pmove->nummoveent];
			pmove->nummoveent++;
		}
		else
		{
			if ( pmove->numphysent >= MAX_PHYSENTS )
			{
				Con_DPrintf( "SV_AddLinksToPM:  pmove->numphysent >= MAX_PHYSENTS\n" );
				return;
			}
			pe = &pmove->physents[pmove->numphysent];
			pmove->numphysent++;
		}
		*pe = *ve;
	}
	if ( node->axis == -1 )
		return;
	if ( pmove_maxs[node->axis] > node->dist )
		SV_AddLinksToPM_( node->children[0], pmove_mins, pmove_maxs );
	if ( pmove_mins[node->axis] < node->dist )
		SV_AddLinksToPM_( node->children[1], pmove_mins, pmove_maxs );
}

void SV_AddLinksToPM( areanode_t *node, vec_t *origin )
{
	int i;
	vec3_t pmove_mins, pmove_maxs;

	Q_memset( &pmove->physents[0], 0, sizeof( physent_t ) );
	Q_memset( &pmove->visents[0], 0, sizeof( physent_t ) );
	pmove->physents[0].model = sv.worldmodel;
	if ( sv.worldmodel )
	{
		Q_strncpy( pmove->physents[0].name, sv.worldmodel->name, sizeof( pmove->physents[0].name ) );
		pmove->physents[0].name[31] = 0;
	}
	pmove->physents[0].info = 0;
	VectorCopy( vec3_origin, pmove->physents[0].origin );
	pmove->physents[0].solid = SOLID_BSP;
	pmove->physents[0].movetype = MOVETYPE_NONE;
	pmove->physents[0].takedamage = DAMAGE_YES;
	pmove->physents[0].blooddecal = 0;
	pmove->numphysent = 1;
	pmove->numvisent = 1;
	pmove->visents[0] = pmove->physents[0];
	pmove->nummoveent = 0;

	for ( i = 0; i < 3; i++ )
	{
		pmove_mins[i] = origin[i] - 256;
		pmove_maxs[i] = origin[i] + 256;
	}
	SV_AddLinksToPM_( node, pmove_mins, pmove_maxs );
}

void SV_PlayerRunPreThink( edict_t *player, float time )
{
	gGlobalVariables.time = time;
	gEntityInterface.pfnPlayerPreThink( player );
}

qboolean SV_PlayerRunThink( edict_t *ent, float frametime, double clienttimebase )
{
	float thinktime;

	if ( !( ent->v.flags & FL_KILLME ) && !( ent->v.flags & FL_DORMANT ) )
	{
		thinktime = ent->v.nextthink;
		if ( thinktime <= 0 || thinktime > clienttimebase + frametime )
			return true;
		if ( thinktime < clienttimebase )
			thinktime = clienttimebase;
		ent->v.nextthink = 0;
		gGlobalVariables.time = thinktime;
		gEntityInterface.pfnThink( ent );
	}

	if ( ent->v.flags & FL_KILLME )
		ED_Free( ent );
	return !ent->free;
}

void SV_CheckMovingGround( edict_t *player, float frametime )
{
	edict_t *groundentity;

	if ( player->v.flags & FL_ONGROUND )
	{
		groundentity = player->v.groundentity;
		if ( groundentity && ( groundentity->v.flags & FL_CONVEYOR ) )
		{
			if ( player->v.flags & FL_BASEVELOCITY )
				VectorMA( player->v.basevelocity, groundentity->v.speed, groundentity->v.movedir, player->v.basevelocity );
			else
				VectorScale( groundentity->v.movedir, groundentity->v.speed, player->v.basevelocity );
			player->v.flags |= FL_BASEVELOCITY;
		}
	}
	if ( !( player->v.flags & FL_BASEVELOCITY ) )
	{
		VectorMA( player->v.velocity, 1.0 + frametime * 0.5, player->v.basevelocity, player->v.velocity );
		VectorClear( player->v.basevelocity );
	}
	player->v.flags &= ~FL_BASEVELOCITY;
}

void SV_ConvertPMTrace( trace_t *dest, pmtrace_t *src, edict_t *ent )
{
	dest->allsolid = src->allsolid;
	dest->startsolid = src->startsolid;
	dest->inopen = src->inopen;
	dest->inwater = src->inwater;
	dest->fraction = src->fraction;
	VectorCopy( src->endpos, dest->endpos );
	VectorCopy( src->plane.normal, dest->plane.normal );
	dest->plane.dist = src->plane.dist;
	dest->hitgroup = src->hitgroup;
	dest->ent = ent;
}

void SV_ForceFullClientsUpdate()
{
	int i;
	client_t *client;
	unsigned char data[9216];
	sizebuf_t msg;

	Q_memset( &msg, 0, sizeof( msg ) );
	msg.buffername = "Force Update";
	msg.data = data;
	msg.cursize = 0;
	msg.maxsize = sizeof( data );
	for ( i = 0, client = svs.clients; i < svs.maxclients; i++, client++ )
		if ( client == host_client || client->active || client->connected || client->spawned )
			SV_FullClientUpdate( client, &msg );

	Con_DPrintf( "Client %s started recording. Send full update.\n", host_client->name );
	Netchan_CreateFragments( true, &host_client->netchan, &msg );
	Netchan_FragSend( &host_client->netchan );
}

void SV_RunCmd( usercmd_t *ucmd, int random_seed )
{
	edict_t *ent;
	int i, n;
	trace_t trace;
	float frametime;
	usercmd_t cmd;

	cmd = *ucmd;
	if ( host_client->ignorecmdtime > realtime )
	{
		host_client->cmdtime += ucmd->msec / 1000.0;
		return;
	}
	host_client->ignorecmdtime = 0;

	if ( cmd.msec > 50.0 )
	{
		float oldmsec = ucmd->msec;
		cmd.msec = (int)( oldmsec * 0.5 );
		SV_RunCmd( &cmd, random_seed );
		cmd.msec = (int)( oldmsec * 0.5 );
		cmd.impulse = 0;
		SV_RunCmd( &cmd, random_seed );
		return;
	}

	if ( !host_client->fakeclient )
		SV_SetupMove( host_client );

	gEntityInterface.pfnCmdStart( sv_player, ucmd, random_seed );

	frametime = ucmd->msec * 0.001;
	host_client->svtimebase += frametime;
	host_client->cmdtime += ucmd->msec / 1000.0;

	if ( ucmd->impulse )
	{
		sv_player->v.impulse = ucmd->impulse;
		if ( ucmd->impulse == 204 )
			SV_FullUpdate_Internal();
	}

	VectorClear( sv_player->v.clbasevelocity );
	sv_player->v.button = ucmd->buttons;
	SV_CheckMovingGround( sv_player, frametime );
	VectorCopy( sv_player->v.v_angle, pmove->oldangles );
	if ( !sv_player->v.fixangle )
	{
		VectorCopy( ucmd->viewangles, sv_player->v.v_angle );
	}
	SV_PlayerRunPreThink( sv_player, host_client->svtimebase );
	SV_PlayerRunThink( sv_player, frametime, host_client->svtimebase );

	if ( Length( sv_player->v.basevelocity ) > 0 )
	{
		VectorCopy( sv_player->v.basevelocity, sv_player->v.clbasevelocity );
	}

	pmove->server = true;
	pmove->multiplayer = svs.maxclients > 1;
	pmove->time = host_client->svtimebase * 1000;
	pmove->usehull = ( sv_player->v.flags & FL_DUCKING ) ? 1 : 0;
	pmove->maxspeed = sv_maxspeed.value;
	pmove->clientmaxspeed = sv_player->v.maxspeed;
	pmove->flDuckTime = sv_player->v.flDuckTime;
	pmove->bInDuck = sv_player->v.bInDuck;
	pmove->flTimeStepSound = sv_player->v.flTimeStepSound;
	pmove->iStepLeft = sv_player->v.iStepLeft;
	pmove->flFallVelocity = sv_player->v.flFallVelocity;
	pmove->flSwimTime = sv_player->v.flSwimTime;
	pmove->oldbuttons = sv_player->v.oldbuttons;
	Q_strncpy( pmove->physinfo, host_client->physinfo, sizeof( pmove->physinfo ) - 1 );
	pmove->physinfo[sizeof( pmove->physinfo ) - 1] = 0;

	VectorCopy( sv_player->v.velocity, pmove->velocity );
	VectorCopy( sv_player->v.movedir, pmove->movedir );
	VectorCopy( sv_player->v.v_angle, pmove->angles );
	VectorCopy( sv_player->v.basevelocity, pmove->basevelocity );
	VectorCopy( sv_player->v.view_ofs, pmove->view_ofs );
	VectorCopy( sv_player->v.punchangle, pmove->punchangle );
	pmove->deadflag = sv_player->v.deadflag;
	pmove->effects = sv_player->v.effects;
	pmove->gravity = sv_player->v.gravity;
	pmove->friction = sv_player->v.friction;
	pmove->spectator = false;
	pmove->waterjumptime = sv_player->v.teleport_time;
	pmove->cmd = cmd;
	pmove->dead = sv_player->v.health <= 0;
	pmove->movetype = sv_player->v.movetype;
	pmove->flags = sv_player->v.flags;
	pmove->player_index = NUM_FOR_EDICT( sv_player ) - 1;

	pmove->iuser1 = sv_player->v.iuser1;
	pmove->iuser2 = sv_player->v.iuser2;
	pmove->iuser3 = sv_player->v.iuser3;
	pmove->iuser4 = sv_player->v.iuser4;
	pmove->fuser1 = sv_player->v.fuser1;
	pmove->fuser2 = sv_player->v.fuser2;
	pmove->fuser3 = sv_player->v.fuser3;
	pmove->fuser4 = sv_player->v.fuser4;
	VectorCopy( sv_player->v.vuser1, pmove->vuser1 );
	VectorCopy( sv_player->v.vuser2, pmove->vuser2 );
	VectorCopy( sv_player->v.vuser3, pmove->vuser3 );
	VectorCopy( sv_player->v.vuser4, pmove->vuser4 );
	VectorCopy( sv_player->v.origin, pmove->origin );
	SV_AddLinksToPM( sv_areanodes, pmove->origin );

	pmove->frametime = frametime;
	pmove->runfuncs = true;
	pmove->PM_PlaySound = PM_SV_PlaySound;
	pmove->PM_TraceTexture = PM_SV_TraceTexture;
	pmove->PM_PlaybackEventFull = PM_SV_PlaybackEventFull;

	gEntityInterface.pfnPM_Move( pmove, true );

	sv_player->v.deadflag = pmove->deadflag;
	sv_player->v.effects = pmove->effects;
	sv_player->v.teleport_time = pmove->waterjumptime;
	sv_player->v.waterlevel = pmove->waterlevel;
	sv_player->v.watertype = pmove->watertype;
	sv_player->v.flags = pmove->flags;
	sv_player->v.friction = pmove->friction;
	sv_player->v.movetype = pmove->movetype;
	sv_player->v.maxspeed = pmove->clientmaxspeed;
	sv_player->v.iStepLeft = pmove->iStepLeft;
	VectorCopy( pmove->view_ofs, sv_player->v.view_ofs );
	VectorCopy( pmove->movedir, sv_player->v.movedir );
	VectorCopy( pmove->punchangle, sv_player->v.punchangle );
	if ( pmove->onground != -1 )
	{
		sv_player->v.flags |= FL_ONGROUND;
		sv_player->v.groundentity = EDICT_NUM( pmove->physents[pmove->onground].info );
	}
	else
		sv_player->v.flags &= ~FL_ONGROUND;

	VectorCopy( pmove->origin, sv_player->v.origin );
	VectorCopy( pmove->velocity, sv_player->v.velocity );
	VectorCopy( pmove->basevelocity, sv_player->v.basevelocity );
	if ( !sv_player->v.fixangle )
	{
		VectorCopy( pmove->angles, sv_player->v.v_angle );
		VectorCopy( pmove->angles, sv_player->v.angles );
		sv_player->v.angles[0] = -pmove->angles[0] / 3.0;
	}

	sv_player->v.bInDuck = pmove->bInDuck;
	sv_player->v.flDuckTime = pmove->flDuckTime;
	sv_player->v.flTimeStepSound = pmove->flTimeStepSound;
	sv_player->v.flFallVelocity = pmove->flFallVelocity;
	sv_player->v.flSwimTime = pmove->flSwimTime;
	sv_player->v.oldbuttons = pmove->cmd.buttons;

	sv_player->v.iuser1 = pmove->iuser1;
	sv_player->v.iuser2 = pmove->iuser2;
	sv_player->v.iuser3 = pmove->iuser3;
	sv_player->v.iuser4 = pmove->iuser4;
	sv_player->v.fuser1 = pmove->fuser1;
	sv_player->v.fuser2 = pmove->fuser2;
	sv_player->v.fuser3 = pmove->fuser3;
	sv_player->v.fuser4 = pmove->fuser4;
	VectorCopy( pmove->vuser1, sv_player->v.vuser1 );
	VectorCopy( pmove->vuser2, sv_player->v.vuser2 );
	VectorCopy( pmove->vuser3, sv_player->v.vuser3 );
	VectorCopy( pmove->vuser4, sv_player->v.vuser4 );
	SetMinMaxSize( sv_player, player_mins[pmove->usehull], player_maxs[pmove->usehull], false );

	if ( host_client->edict->v.solid != SOLID_NOT )
	{
		pmtrace_t *tr;
		vec3_t vel;
		SV_LinkEdict( sv_player, true );
		VectorCopy( sv_player->v.velocity, vel );

		for ( i = 0; i < pmove->numtouch; i++ )
		{
			n = pmove->physents[pmove->touchindex[i].ent].info;
			ent = EDICT_NUM( n );
			tr = &pmove->touchindex[i];
			SV_ConvertPMTrace( &trace, tr, ent );
			VectorCopy( tr->deltavelocity, sv_player->v.velocity );
			SV_Impact( ent, sv_player, &trace );
		}
		VectorCopy( vel, sv_player->v.velocity );
	}

	gGlobalVariables.time = host_client->svtimebase;
	gGlobalVariables.frametime = frametime;
	gEntityInterface.pfnPlayerPostThink( sv_player );

	gEntityInterface.pfnCmdEnd( sv_player );
	if ( !host_client->fakeclient )
		SV_RestoreMove( host_client );
}

int SV_ValidateClientCommand( char *pszCommand )
{
	char *p;
	int i;

	p = COM_Parse( pszCommand );
	for ( i = 0; clcommands[i].command; i++ )
		if ( !Q_strcasecmp( com_token, clcommands[i].command ) )
			return 1;
	return 0;
}

float SV_CalcClientTime( client_t *cl )
{
	float ping;
	int i, count;
	float minping, maxping;
	client_frame_t *frame;
	int backtrack;

	ping = 0;
	count = 0;
	backtrack = (int)sv_unlagsamples.value;
	backtrack = backtrack < 1 ? 1 : backtrack;
	backtrack = backtrack < SV_UPDATE_BACKUP ? backtrack : SV_UPDATE_BACKUP;
	backtrack = backtrack < 16 ? backtrack : 16;

	for ( i = 0; i < backtrack; i++ )
	{
		frame = &cl->frames[( cl->netchan.incoming_acknowledged - i ) & SV_UPDATE_MASK];
		if ( frame->ping_time > 0 )
		{
			ping += frame->ping_time;
			count++;
		}
	}
	if ( !count )
		return 0;

	ping /= count;
	minping = 9999;
	maxping = -9999;

	for ( i = 0; i < ( SV_UPDATE_BACKUP < 4 ? SV_UPDATE_BACKUP : 4 ); i++ )
	{
		frame = &cl->frames[( cl->netchan.incoming_acknowledged - i ) & SV_UPDATE_MASK];
		if ( frame->ping_time > 0 )
		{
			if ( frame->ping_time < minping )
				minping = frame->ping_time;
			if ( frame->ping_time > maxping )
				maxping = frame->ping_time;
		}
	}

	if ( maxping >= minping )
	{
		if ( fabs( maxping - minping ) > 0.2 )
			return 0;
	}
	return ping;
}

void SV_ComputeLatency( client_t *cl )
{
	cl->latency = SV_CalcClientTime( cl );
}

int giSkip = 0;
qboolean nofind = false;

typedef struct
{
	int active;
	int needrelink;
	vec3_t neworg;
	vec3_t oldorg;
	vec3_t initial_correction_org;
	vec3_t oldabsmin;
	vec3_t oldabsmax;
	int deadflag;
	vec3_t temp_org;
	int temp_org_setflag;
} sv_adjusted_positions_t;

static sv_adjusted_positions_t truepositions[MAX_CLIENTS];

int SV_UnlagCheckTeleport( vec_t *v1, vec_t *v2 )
{
	int i;

	for ( i = 0; i < 3; i++ )
		if ( fabs( v1[i] - v2[i] ) > 128 )
			return 1;
	return 0;
}

void SV_GetTrueOrigin( int player, vec_t *origin )
{
	if ( !host_client->lw || !host_client->lc )
		return;
	if ( !sv_unlag.value || svs.maxclients <= 1 )
		return;

	if ( !host_client->active || player < 0 || player >= svs.maxclients ||
		 !truepositions[player].active || !truepositions[player].needrelink )
		return;

	VectorCopy( truepositions[player].oldorg, origin );
}

void SV_GetTrueMinMax( int player, float **fmin, float **fmax )
{
	if ( !host_client->lw || !host_client->lc )
		return;
	if ( !sv_unlag.value || svs.maxclients <= 1 )
		return;

	if ( !host_client->active || player < 0 || player >= svs.maxclients ||
		 !truepositions[player].active || !truepositions[player].needrelink )
		return;

	*fmin = truepositions[player].oldabsmin;
	*fmax = truepositions[player].oldabsmax;
}

entity_state_t *SV_FindEntInPack( int index, packet_entities_t *pack )
{
	int i;

	for ( i = 0; i < pack->num_entities; i++ )
		if ( pack->entities[i].number == index )
			return &pack->entities[i];
	return NULL;
}

void SV_SetupMove( client_t *host_client )
{
	int i, j, clindex;
	client_t *cl;
	float targettime, cl_interptime, correct;
	client_frame_t *frame = NULL, *pnext;
	int msg;
	packet_entities_t *ppack;
	float frac;
	entity_state_t *state, *pnextstate;
	vec3_t origin;
	sv_adjusted_positions_t *pos;

	Q_memset( truepositions, 0, sizeof( truepositions ) );
	nofind = true;
	if ( !gEntityInterface.pfnAllowLagCompensation() )
		return;
	if ( !sv_unlag.value || !host_client->lw || !host_client->lc ||
		 svs.maxclients <= 1 || !host_client->active )
		return;

	nofind = false;
	for ( i = 0; i < svs.maxclients; i++ )
	{
		cl = &svs.clients[i];
		if ( cl == host_client || !cl->active )
			continue;
		VectorCopy( cl->edict->v.origin, truepositions[i].oldorg );
		VectorCopy( cl->edict->v.absmin, truepositions[i].oldabsmin );
		VectorCopy( cl->edict->v.absmax, truepositions[i].oldabsmax );
		truepositions[i].active = true;
	}

	correct = 1.5f < host_client->latency ? 1.5f : host_client->latency;
	if ( sv_maxunlag.value )
	{
		if ( sv_maxunlag.value < 0 )
			Cvar_SetValue( "sv_maxunlag", 0 );

		correct = correct < sv_maxunlag.value ? correct : sv_maxunlag.value;
	}

	cl_interptime = host_client->lastcmd.lerp_msec / 1000.0f;
	cl_interptime = cl_interptime > 0.1f ? 0.1f : cl_interptime;
	cl_interptime = host_client->next_messageinterval > cl_interptime ? host_client->next_messageinterval : cl_interptime;

	targettime = realtime - correct - cl_interptime + sv_unlagpush.value;
	targettime = targettime > realtime ? realtime : targettime;

	pnext = NULL;
	for ( i = 0; i < SV_UPDATE_BACKUP; i++ )
	{
		msg = host_client->netchan.outgoing_sequence - 1 - i;
		frame = &host_client->frames[msg & SV_UPDATE_MASK];
		ppack = &frame->entities;
		for ( j = 0; j < ppack->num_entities; j++ )
		{
			state = &ppack->entities[j];
			if ( state->number <= 0 || state->number > svs.maxclients )
				continue;
			pos = &truepositions[state->number - 1];
			if ( pos->deadflag )
				continue;

			if ( state->health <= 0 )
				pos->deadflag = 1;

			if ( state->effects & EF_NOINTERP )
				pos->deadflag = 1;

			if ( !pos->temp_org_setflag )
			{
				pos->temp_org_setflag = 1;
			}
			else if ( SV_UnlagCheckTeleport( state->origin, pos->temp_org ) )
			{
				pos->deadflag = 1;
			}
			VectorCopy( state->origin, pos->temp_org );
		}

		if ( targettime > frame->senttime )
			break;
		pnext = frame;
	}

	if ( i >= SV_UPDATE_BACKUP )
	{
		Q_memset( truepositions, 0, sizeof( truepositions ) );
		nofind = true;
		return;
	}

	if ( targettime - frame->senttime > 1.0 )
	{
		Q_memset( truepositions, 0, sizeof( truepositions ) );
		nofind = true;
		return;
	}

	ppack = &frame->entities;
	if ( !pnext )
	{
		pnext = frame;
		frac = 0;
	}
	else
	{
		float dt = pnext->senttime - frame->senttime;
		if ( dt != 0 )
		{
			frac = ( targettime - frame->senttime ) / dt;
			if ( frac > 1.0 )
				frac = 1.0;
			if ( frac < 0.0 )
				frac = 0.0;
		}
		else
			frac = 0;
	}

	for ( i = 0; i < ppack->num_entities; i++ )
	{
		state = &ppack->entities[i];
		if ( state->number <= 0 || state->number > svs.maxclients )
			continue;

		cl = svs.clients + state->number - 1;
		clindex = state->number - 1;
		if ( cl == host_client )
			continue;
		if ( !cl->active )
			continue;

		pos = &truepositions[clindex];
		if ( pos->deadflag )
			continue;
		if ( !pos->active )
		{
			Con_DPrintf( "tried to store off position of bogus player %i/%s\n", i, cl->name );
			continue;
		}

		pnextstate = SV_FindEntInPack( state->number, &pnext->entities );
		if ( pnextstate )
		{
			vec3_t delta;
			VectorSubtract( pnextstate->origin, state->origin, delta );
			VectorMA( state->origin, frac, delta, origin );
		}
		else
		{
			VectorCopy( state->origin, origin );
		}
		VectorCopy( origin, pos->neworg );
		VectorCopy( origin, pos->initial_correction_org );

		if ( !VectorCompare( origin, cl->edict->v.origin ) )
		{
			VectorCopy( origin, cl->edict->v.origin );
			SV_LinkEdict( cl->edict, false );
			pos->needrelink = true;
		}
	}
}

void SV_RestoreMove( client_t *host_client )
{
	int i;
	client_t *cl;
	sv_adjusted_positions_t *pos;

	if ( nofind )
	{
		nofind = false;
		return;
	}
	if ( !gEntityInterface.pfnAllowLagCompensation() )
		return;
	if ( svs.maxclients <= 1 || !sv_unlag.value || !host_client->lw || !host_client->lc || !host_client->active )
		return;

	for ( i = 0; i < svs.maxclients; i++ )
	{
		cl = &svs.clients[i];
		if ( cl == host_client || !cl->active )
			continue;
		pos = &truepositions[i];
		if ( VectorCompare( pos->neworg, pos->oldorg ) || !pos->needrelink )
			continue;
		if ( !pos->active )
		{
			Con_DPrintf( "SV_RestoreMove:  Tried to restore 'inactive' player %i/%s\n", i, cl->name );
			continue;
		}

		if ( VectorCompare( pos->initial_correction_org, cl->edict->v.origin ) )
		{
			VectorCopy( pos->oldorg, cl->edict->v.origin );
			SV_LinkEdict( cl->edict, false );
		}
	}
}

void SV_ParseStringCommand( client_t *pSenderClient )
{
	char *s;
	int ret;

	s = MSG_ReadString();
	ret = SV_ValidateClientCommand( s );
	if ( ret )
		Cmd_ExecuteString( s, src_client );
	else
	{
		if ( Q_strlen( s ) > 127 )
			s[127] = 0;
		Cmd_TokenizeString( s );
		gEntityInterface.pfnClientCommand( sv_player );
	}
}

void SV_ParseDelta( client_t *pSenderClient )
{
	host_client->delta_sequence = MSG_ReadByte();
}

void SV_EstablishTimeBase( client_t *cl, usercmd_t *cmds, int dropped, int numbackup, int numcmds )
{
	int i;
	double runcmd_time, time_at_end;

	time_at_end = sv.time + host_frametime;
	runcmd_time = 0;
	if ( dropped < 24 )
	{
		while ( dropped > numbackup )
		{
			runcmd_time += (double)cl->lastcmd.msec / 1000.0;
			dropped--;
		}
		while ( dropped > 0 )
		{
			int cmdnum = numcmds + dropped - 1;
			runcmd_time += (double)cmds[cmdnum].msec / 1000.0;
			dropped--;
		}
	}
	for ( i = numcmds - 1; i >= 0; i-- )
		runcmd_time += (double)cmds[i].msec / 1000.0;
	cl->svtimebase = time_at_end - runcmd_time;
}

static qboolean g_balreadymoved;

#define CMD_MAXBACKUP 64

void SV_ParseMove( client_t *pSenderClient )
{
	usercmd_t cmds[CMD_MAXBACKUP];
	usercmd_t *from, *to;
	int numbackup, numcmds, totalcmds;
	float packet_loss;
	usercmd_t cmdNull;
	byte cbpktchecksum;
	client_frame_t *frame;
	int bits, i, placeholder;
	byte cbchecksum;
	int mlen, packetLossByte;

	if ( g_balreadymoved )
	{
		msg_badread = true;
		return;
	}
	g_balreadymoved = true;

	frame = &host_client->frames[host_client->netchan.incoming_acknowledged & SV_UPDATE_MASK];
	Q_memset( &cmdNull, 0, sizeof( cmdNull ) );
	placeholder = msg_readcount + 1;
	mlen = MSG_ReadByte();
	cbpktchecksum = MSG_ReadByte();
	if ( mlen <= 0 || placeholder + 1 + mlen > net_message.maxsize )
	{
		Con_Printf( "SV_ParseMove: invalid length: %d\n", mlen );
		SV_DropClient( host_client, false, "Invalid Move message" );
		msg_badread = true;
		return;
	}

	COM_UnMunge( &net_message.data[placeholder + 1], mlen, host_client->netchan.incoming_sequence );
	packetLossByte = MSG_ReadByte();
	pSenderClient->m_bLoopback = ( packetLossByte & 0x80 ) != 0;
	packet_loss = packetLossByte & ~0x80;

	numbackup = MSG_ReadByte();
	numcmds = MSG_ReadByte();
	totalcmds = numcmds + numbackup;
	net_drop -= numcmds - 1;
	if ( totalcmds < 0 || totalcmds >= CMD_MAXBACKUP - 1 )
	{
		Con_Printf( "SV_ReadClientMessage: too many cmds %i sent for %s/%s\n",
			totalcmds, host_client->name, NET_AdrToString( host_client->netchan.remote_address ) );
		SV_DropClient( host_client, false, "CMD_MAXBACKUP hit" );
		msg_badread = true;
		return;
	}

	from = &cmdNull;
	for ( i = totalcmds - 1; i >= 0; i-- )
	{
		to = &cmds[i];
		MSG_ReadUsercmd( to, from );
		from = to;
	}
	if ( !sv.active || ( !host_client->active && !host_client->spawned ) )
		return;

	if ( msg_badread )
	{
		Con_Printf( "Client %s:%s sent a bogus command packet\n", host_client->name,
			NET_AdrToString( host_client->netchan.remote_address ) );
		return;
	}

	cbchecksum = COM_BlockSequenceCRCByte( &net_message.data[placeholder + 1],
		msg_readcount - placeholder - 1, host_client->netchan.incoming_sequence );
	if ( cbchecksum != cbpktchecksum )
	{
		Con_DPrintf( "Failed command checksum for %s:%s\n", host_client->name,
			NET_AdrToString( host_client->netchan.remote_address ) );
		msg_badread = true;
		return;
	}

	host_client->packet_loss = packet_loss;
	if ( !sv.paused && ( svs.maxclients > 1 || key_dest == key_game ) && !( sv_player->v.flags & FL_FROZEN ) )
	{
		VectorCopy( cmds[0].viewangles, sv_player->v.v_angle );
	}
	else
	{
		for ( i = 0; i < numcmds; i++ )
		{
			cmds[i].msec = 0;
			cmds[i].forwardmove = 0;
			cmds[i].sidemove = 0;
			cmds[i].upmove = 0;
			cmds[i].buttons = 0;
			if ( sv_player->v.flags & FL_FROZEN )
				cmds[i].impulse = 0;
			VectorCopy( sv_player->v.v_angle, cmds[i].viewangles );
		}
		net_drop = 0;
	}

	sv_player->v.button = cmds[0].buttons;
	sv_player->v.light_level = cmds[0].lightlevel;
	SV_PreRunCmd();
	SV_EstablishTimeBase( host_client, cmds, net_drop, numbackup, numcmds );

	if ( net_drop < 24 )
	{
		while ( net_drop > numbackup )
		{
			SV_RunCmd( &host_client->lastcmd, 0 );
			net_drop--;
		}
		while ( net_drop > 0 )
		{
			int cmdnum = numcmds + net_drop - 1;
			SV_RunCmd( &cmds[cmdnum], host_client->netchan.incoming_sequence - cmdnum );
			net_drop--;
		}
	}

	for ( i = numcmds - 1; i >= 0; i-- )
		SV_RunCmd( &cmds[i], host_client->netchan.incoming_sequence - i );

	host_client->lastcmd = cmds[0];
	frame->ping_time -= (double)host_client->lastcmd.msec * 0.5 / 1000.0;
	if ( frame->ping_time < 0 )
		frame->ping_time = 0;
	if ( sv_player->v.animtime > sv.time + host_frametime )
		sv_player->v.animtime = sv.time + host_frametime;
}

void SV_ParseVoiceData( client_t *cl )
{
	int i, iClient, nDataLength;
	char chReceived[4096];
	client_t *pDestClient;

	iClient = cl - svs.clients;
	nDataLength = MSG_ReadShort();
	if ( nDataLength < 0 || nDataLength > sizeof( chReceived ) )
	{
		Con_DPrintf( "SV_ParseVoiceData: invalid incoming packet.\n" );
		SV_DropClient( cl, false, "Invalid voice data\n" );
		return;
	}

	MSG_ReadBuf( nDataLength, chReceived );
	cl->m_lastvoicetime = sv.time;
	if ( !sv_voiceenable.value )
		return;

	for ( i = 0; i < MAX_CLIENTS; i++ )
	{
		qboolean bLocal;
		int nSendLength;

		pDestClient = &svs.clients[i];
		bLocal = pDestClient == cl;
		if ( !( cl->m_VoiceStreams[i >> 5] & ( 1U << ( i & 31 ) ) ) && !bLocal )
			continue;
		if ( !pDestClient->active && !pDestClient->connected && !bLocal )
			continue;
		nSendLength = nDataLength;
		if ( bLocal && !cl->m_bLoopback )
			nSendLength = 0;

		if ( nDataLength + 6 + pDestClient->datagram.cursize < pDestClient->datagram.maxsize )
		{
			MSG_WriteByte( &pDestClient->datagram, svc_voicedata );
			MSG_WriteByte( &pDestClient->datagram, iClient & 0xff );
			MSG_WriteShort( &pDestClient->datagram, nSendLength );
			MSG_WriteBuf( &pDestClient->datagram, nSendLength, chReceived );
		}
	}
}

void SV_IgnoreHLTV( client_t *cl )
{
}

void SV_ParseCvarValue( client_t *cl )
{
	char *value = MSG_ReadString();
	if ( gNewDLLFunctions.pfnCvarValue )
		gNewDLLFunctions.pfnCvarValue( cl->edict, value );
	Con_DPrintf( "Cvar query response: name:%s, value:%s\n", cl->name, value );
}

void SV_ParseCvarValue2( client_t *cl )
{
	char *value, cvarName[255];
	int requestID;

	requestID = MSG_ReadLong();
	Q_strncpy( cvarName, MSG_ReadString(), sizeof( cvarName ) );
	cvarName[sizeof( cvarName ) - 1] = 0;
	value = MSG_ReadString();
	if ( gNewDLLFunctions.pfnCvarValue2 )
		gNewDLLFunctions.pfnCvarValue2( cl->edict, requestID, cvarName, value );
	Con_DPrintf( "Cvar query response: name:%s, request ID %d, cvar:%s, value:%s\n",
		cl->name, requestID, cvarName, value );
}

typedef struct clc_func_s
{
	unsigned char opcode;
	char *pszname;
	void (*pfnParse)(client_t *);
} clc_func_t;

static clc_func_t sv_clcfuncs[] =
{
	{ 0, "clc_bad", NULL },
	{ 1, "clc_nop", NULL },
	{ 2, "clc_move", SV_ParseMove },
	{ 3, "clc_stringcmd", SV_ParseStringCommand },
	{ 4, "clc_delta", SV_ParseDelta },
	{ 5, "clc_resourcelist", SV_ParseResourceList },
	{ 6, "clc_tmove", NULL },
	{ 7, "clc_fileconsistency", SV_ParseConsistencyResponse },
	{ 8, "clc_voicedata", SV_ParseVoiceData },
	{ 9, "clc_hltv", SV_IgnoreHLTV },
	{ 10, "clc_cvarvalue", SV_ParseCvarValue },
	{ 11, "clc_cvarvalue2", SV_ParseCvarValue2 },
	{ 255, "End of List", NULL }
};

void SV_ExecuteClientMessage( client_t *cl )
{
	int c;
	client_frame_t *frame;

	g_balreadymoved = false;
	frame = &cl->frames[cl->netchan.incoming_acknowledged & SV_UPDATE_MASK];
	frame->ping_time = realtime - frame->senttime - cl->next_messageinterval;
	if ( !frame->senttime )
		frame->ping_time = 0;
	if ( realtime - cl->connection_started < 2.0 && frame->ping_time > 0 )
		frame->ping_time = 0;

	SV_ComputeLatency( cl );
	host_client = cl;
	sv_player = cl->edict;
	cl->delta_sequence = -1;
	pmove = &g_svmove;

	while ( true )
	{
		if ( msg_badread )
		{
			Con_Printf( "SV_ReadClientMessage: badread\n" );
			return;
		}
		c = MSG_ReadByte();
		if ( c == -1 )
			return;
		if ( c < 0 || c >= (int)( sizeof( sv_clcfuncs ) / sizeof( sv_clcfuncs[0] ) ) - 1 )
		{
			Con_Printf( "SV_ReadClientMessage: unknown command char (%d)\n", c );
			SV_DropClient( cl, false, "Bad command character in client command" );
			return;
		}
		void (*func)( client_t * ) = sv_clcfuncs[c].pfnParse;
		if ( func )
			func( cl );
	}
}

qboolean SV_SetPlayer( int idnum )
{
	client_t *cl;
	int i;

	for ( i = 0, cl = svs.clients; i < MAX_CLIENTS; i++, cl++ )
	{
		if ( cl->spawned && cl->active && cl->connected && cl->userid == idnum )
		{
			host_client = cl;
			sv_player = cl->edict;
			return true;
		}
	}
	Con_Printf( "Userid %i is not on the server\n", idnum );
	return false;
}

void SV_ShowServerinfo_f( void )
{
	if ( cmd_source == src_command )
	{
		Cmd_ForwardToServer();
		return;
	}
	Info_Print( Info_Serverinfo() );
}

void SV_SendEnts_f( void )
{
	if ( cmd_source == src_command )
	{
		Cmd_ForwardToServer();
		return;
	}
	if ( host_client->active && host_client->spawned && host_client->connected )
		host_client->fully_connected = true;
}

static float s_LastFullUpdate[MAX_CLIENTS + 1];

void SV_FullUpdate_f( void )
{
	if ( cmd_source == src_command )
	{
		Cmd_ForwardToServer();
		return;
	}
	if ( !SV_FullUpdate_Internal() )
		return;
	gEntityInterface.pfnClientCommand( sv_player );
}

int SV_FullUpdate_Internal( void )
{
	if ( host_client->active )
	{
		int entIndex;
		float ltime;

		entIndex = IndexOfEdict( host_client->edict );
		if ( s_LastFullUpdate[entIndex] > sv.time )
			s_LastFullUpdate[entIndex] = 0;

		ltime = sv.time - s_LastFullUpdate[entIndex];
		if ( ltime <= 0 )
			ltime = 0;

		if ( ltime < 0.45 && sv.time > 0.45 )
		{
			Con_DPrintf( "%s is spamming fullupdate: (%f) (%f) (%f)\n", host_client->name,
				sv.time, s_LastFullUpdate[entIndex], ltime );
			return 0;
		}
		s_LastFullUpdate[entIndex] = sv.time;
	}
	else
	{
		Con_DPrintf( "%s is trying to fullupdate when not active at (%f)\n", host_client->name, sv.time );
		return 0;
	}

	SV_ForceFullClientsUpdate();
	return 1;
}
