#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "cs_bot.h"
#include "nav_node.h"

CNavNode *CCSBot::AddNode( const Vector *destPos, const Vector *normal, NavDirType dir, CNavNode *source )
{
	CNavNode *node = const_cast<CNavNode *>( CNavNode::GetNode( destPos ) );

	bool useNew = false;
	if ( !node )
	{
		node = new CNavNode( destPos, normal, source );
		useNew = true;
	}

	source->ConnectTo( node, dir );

	const float zTolerance = 10.0f;
	if ( ABS( source->GetPosition()->z - destPos->z ) < zTolerance )
	{
		node->ConnectTo( source, OppositeDirection( dir ) );
		node->MarkAsVisited( OppositeDirection( dir ) );
	}

	if ( useNew )
		m_currentNode = node;

	TraceResult result;
	Vector floor, ceiling;
	bool crouch = false;
	for ( float y = -HalfHumanWidth; !crouch && y <= HalfHumanWidth; y += HalfHumanWidth )
	{
		for ( float x = -HalfHumanWidth; x <= HalfHumanWidth; x += HalfHumanWidth )
		{
			floor.x = destPos->x + x;
			floor.y = destPos->y + y;
			floor.z = destPos->z + 5.0f;
			ceiling.x = floor.x;
			ceiling.y = floor.y;
			ceiling.z = destPos->z + HumanHeight - 0.1f;

			UTIL_TraceLine( floor, ceiling, ignore_monsters, dont_ignore_glass, ENT( pev ), &result );
			if ( result.flFraction != 1.0f )
			{
				crouch = true;
				break;
			}
		}
	}

	if ( crouch )
		node->SetAttributes( NAV_CROUCH );

	return node;
}

inline CNavNode *LadderEndSearch( CBaseEntity *entity, const Vector *pos, NavDirType mountDir )
{
	Vector center = *pos;
	AddDirectionVector( &center, mountDir, HalfHumanWidth );

	for ( int d = -1; d < 2 * NUM_DIRECTIONS; ++d )
	{
		Vector tryPos = center;
		if ( d >= NUM_DIRECTIONS )
			AddDirectionVector( &tryPos, (NavDirType)( d - NUM_DIRECTIONS ), 2.0f * GenerationStepSize );
		else if ( d >= 0 )
			AddDirectionVector( &tryPos, (NavDirType)d, GenerationStepSize );

		tryPos.z += GenerationStepSize;
		SnapToGrid( &tryPos );

		Vector tryNormal;
		if ( GetGroundHeight( &tryPos, &tryPos.z, &tryNormal ) )
		{
			const float fudge = 2.0f;
			TraceResult result;
			UTIL_TraceLine( center + Vector( 0, 0, fudge ), tryPos + Vector( 0, 0, fudge ),
				ignore_monsters, dont_ignore_glass, ENT( entity->pev ), &result );
			if ( result.flFraction == 1.0f )
			{
				if ( !CNavNode::GetNode( &tryPos ) )
					return new CNavNode( &tryPos, &tryNormal );
			}
		}
	}

	return NULL;
}

static int navAreaCount;
static int currentIndex;
constexpr float updateTimesliceDuration = 0.5f;
extern int gmsgBotProgress;

static void drawProgressMeter( float progress, char *title )
{
	MESSAGE_BEGIN( MSG_ALL, gmsgBotProgress );
		WRITE_BYTE( 0 );
		WRITE_BYTE( (int)(progress * 100.0f) );
		WRITE_STRING( title );
	MESSAGE_END();
}

static void startProgressMeter( const char *title )
{
	MESSAGE_BEGIN( MSG_ALL, gmsgBotProgress );
		WRITE_BYTE( 1 );
		WRITE_STRING( title );
	MESSAGE_END();
}

static void hideProgressMeter( void )
{
	MESSAGE_BEGIN( MSG_ALL, gmsgBotProgress );
		WRITE_BYTE( 2 );
	MESSAGE_END();
}

void CCSBot::StartLearnProcess( void )
{
	startProgressMeter( "#CZero_LearningMap" );
	drawProgressMeter( 0.0f, "#CZero_LearningMap" );

	BuildLadders();

	Vector pos = pev->origin;
	SnapToGrid( &pos );

	Vector normal;
	if ( !GetGroundHeight( &pos, &pos.z, &normal ) )
	{
		CONSOLE_ECHO( "ERROR: Start position invalid\n\n" );
		StartNormalProcess();
		return;
	}

	m_currentNode = new CNavNode( &pos, &normal );
	m_goalPosition = pev->origin;
	m_processMode = PROCESS_LEARN;
}

bool CCSBot::LearnStep( void )
{
	for ( ;; )
	{
		if ( !m_currentNode )
		{
			for ( NavLadderList::iterator iter = TheNavLadderList.begin(); iter != TheNavLadderList.end(); ++iter )
			{
				CNavLadder *ladder = *iter;
				m_currentNode = LadderEndSearch( ladder->m_entity, &ladder->m_bottom, ladder->m_dir );
				if ( m_currentNode )
					break;

				m_currentNode = LadderEndSearch( ladder->m_entity, &ladder->m_top, ladder->m_dir );
				if ( m_currentNode )
					break;
			}

			if ( !m_currentNode )
			{
				GenerateNavigationAreaMesh();
				return false;
			}
		}

		for ( int dir = 0; dir < NUM_DIRECTIONS; ++dir )
		{
			if ( !m_currentNode->HasVisited( (NavDirType)dir ) )
			{
				float feetOffset = pev->origin.z - GetFeetZ();
				Vector pos = *m_currentNode->GetPosition();

				int cx = pos.x / GenerationStepSize;
				int cy = pos.y / GenerationStepSize;

				switch ( dir )
				{
				case NORTH:	--cy; break;
				case SOUTH:	++cy; break;
				case EAST:	++cx; break;
				case WEST:	--cx; break;
				}

				pos.x = cx * GenerationStepSize;
				pos.y = cy * GenerationStepSize;

				m_generationDir = (NavDirType)dir;
				m_currentNode->MarkAsVisited( m_generationDir );

				TraceResult result;
				Vector from, to;
				to.x = pos.x;
				to.y = pos.y;
				Vector toNormal;
				if ( !GetGroundHeight( &pos, &to.z, &toNormal ) )
					return true;

				UTIL_SetOrigin( pev, to + Vector( 0, 0, feetOffset ) );

				from = *m_currentNode->GetPosition();
				Vector fromOrigin = from + Vector( 0, 0, feetOffset );
				Vector toOrigin = to + Vector( 0, 0, feetOffset );
				UTIL_TraceLine( fromOrigin, toOrigin, ignore_monsters, dont_ignore_glass, ENT( pev ), &result );

				bool walkable = false;
				if ( result.flFraction == 1.0f && !result.fStartSolid )
				{
					float toGround = to.z;
					float fromGround = from.z;
					float epsilon = 0.1f;
					if ( toGround - fromGround > JumpCrouchHeight + epsilon || fromGround - toGround > DeathDrop )
					{
						walkable = false;
					}
					else
					{
						walkable = true;
						Vector delta = to - from;
						const float inc = 2.0f;
						float along = inc;
						bool done = false;
						float ground;
						Vector normal;

						while ( !done )
						{
							Vector p;
							if ( along >= GenerationStepSize )
							{
								p = to;
								done = true;
							}
							else
								p = from + delta * (along / GenerationStepSize);

							if ( !GetGroundHeight( &p, &ground, &normal ) )
								return true;
							if ( normal.z < MaxUnitZSlope )
								walkable = false;

							along += inc;
						}
					}
				}
				else if ( IsEntityWalkable( VARS( result.pHit ), WALK_THRU_DOORS | WALK_THRU_BREAKABLES ) )
					walkable = true;

				if ( walkable )
				{
					CNavNode *newNode = AddNode( &to, &toNormal, m_generationDir, m_currentNode );
				}

				return true;
			}
		}

		m_currentNode = m_currentNode->GetParent();
	}
}

void CCSBot::UpdateLearnProcess( void )
{
	float startTime = g_engfuncs.pfnTime();
	while ( g_engfuncs.pfnTime() - startTime < updateTimesliceDuration )
	{
		if ( !LearnStep() )
		{
			StartAnalyzeAlphaProcess();
			return;
		}
	}
}

void CCSBot::StartAnalyzeAlphaProcess( void )
{
	m_processMode = PROCESS_ANALYZE_ALPHA;
	m_analyzeIter = TheNavAreaList.begin();
	navAreaCount = TheNavAreaList.size();
	currentIndex = 0;

	ApproachAreaAnalysisPrep();
	DestroyHidingSpots();

	startProgressMeter( "#CZero_AnalyzingHidingSpots" );
	drawProgressMeter( 0.0f, "#CZero_AnalyzingHidingSpots" );
}

inline bool CCSBot::AnalyzeAlphaStep( void )
{
	++currentIndex;
	if ( m_analyzeIter == TheNavAreaList.end() )
		return false;

	CNavArea *area = *m_analyzeIter;
	area->ComputeHidingSpots();
	area->ComputeApproachAreas();
	++m_analyzeIter;
	return true;
}

void CCSBot::UpdateAnalyzeAlphaProcess( void )
{
	float startTime = g_engfuncs.pfnTime();
	while ( g_engfuncs.pfnTime() - startTime < updateTimesliceDuration )
	{
		if ( !AnalyzeAlphaStep() )
		{
			drawProgressMeter( 0.5f, "#CZero_AnalyzingHidingSpots" );
			CleanupApproachAreaAnalysisPrep();
			StartAnalyzeBetaProcess();
			return;
		}
	}

	float progress = 0.5f * ((float)currentIndex / navAreaCount);
	drawProgressMeter( progress, "#CZero_AnalyzingHidingSpots" );
}

void CCSBot::StartAnalyzeBetaProcess( void )
{
	m_processMode = PROCESS_ANALYZE_BETA;
	m_analyzeIter = TheNavAreaList.begin();
	navAreaCount = TheNavAreaList.size();
	currentIndex = 0;
}

inline bool CCSBot::AnalyzeBetaStep( void )
{
	++currentIndex;
	if ( m_analyzeIter == TheNavAreaList.end() )
		return false;

	CNavArea *area = *m_analyzeIter;
	area->ComputeSpotEncounters();
	area->ComputeSniperSpots();
	++m_analyzeIter;
	return true;
}

void CCSBot::UpdateAnalyzeBetaProcess( void )
{
	float startTime = g_engfuncs.pfnTime();
	while ( g_engfuncs.pfnTime() - startTime < updateTimesliceDuration )
	{
		if ( !AnalyzeBetaStep() )
		{
			drawProgressMeter( 1.0f, "#CZero_AnalyzingApproachPoints" );
			StartSaveProcess();
			return;
		}
	}

	float progress = 0.5f + 0.5f * ((float)currentIndex / navAreaCount);
	drawProgressMeter( progress, "#CZero_AnalyzingApproachPoints" );
}

void CCSBot::StartSaveProcess( void )
{
	m_processMode = PROCESS_SAVE;
}

void CCSBot::UpdateSaveProcess( void )
{
	char filename[256];
	GET_GAME_DIR( filename );
	strcat( filename, "\\" );
	strcat( filename, TheBots->GetNavMapFilename() );

	HintMessageToAllPlayers( "Saving..." );
	SaveNavigationMap( filename );

	char msg[256];
	sprintf( msg, "Navigation file '%s' saved.", filename );
	HintMessageToAllPlayers( msg );

	hideProgressMeter();
	StartNormalProcess();

	char cmd[128];
	sprintf( cmd, "map %s\n", STRING( gpGlobals->mapname ) );
	SERVER_COMMAND( cmd );
}

void CCSBot::StartNormalProcess( void )
{
	m_processMode = PROCESS_NORMAL;
}
