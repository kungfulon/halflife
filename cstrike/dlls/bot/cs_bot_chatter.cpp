#include "extdll.h"
#include "util.h"
#include "cbase.h"
#include "weapons.h"
#include "player.h"
#include "gamerules.h"
#include "cs_bot.h"
#include "shared_util.h"

const Vector *GetRandomSpotAtPlace( Place place )
{
	int count = 0;
	NavAreaList::iterator iter;
	for ( iter = TheNavAreaList.begin(); iter != TheNavAreaList.end(); ++iter )
	{
		CNavArea *area = *iter;
		if ( area->GetPlace() == place )
			++count;
	}

	if ( count == 0 )
		return NULL;

	int which = RANDOM_LONG( 0, count - 1 );
	for ( iter = TheNavAreaList.begin(); iter != TheNavAreaList.end(); ++iter )
	{
		CNavArea *area = *iter;
		// The server tests the original draw on every iteration.
		if ( area->GetPlace() == place && which == 0 )
			return area->GetCenter();
	}

	return NULL;
}

void BotMeme::Transmit( CCSBot *sender ) const
{
	for ( int i = 1; i <= gpGlobals->maxClients; ++i )
	{
		CBasePlayer *player = static_cast<CBasePlayer *>( UTIL_PlayerByIndex( i ) );
		if ( !player )
			continue;
		if ( FNullEnt( player->pev ) )
			continue;
		if ( FStrEq( STRING( player->pev->netname ), "" ) )
			continue;
		if ( player == sender )
			continue;

		if ( !player->IsBot() && !player->IsAlive() )
			continue;
		if ( sender->m_iTeam != player->m_iTeam )
			continue;

		if ( player->IsBot() )
		{
			CCSBot *bot = static_cast<CCSBot *>( player );
			Interpret( sender, bot );
		}
	}
}

void BotHelpMeme::Interpret( CCSBot *sender, CCSBot *receiver ) const
{
	receiver->RespondToHelpRequest( sender, m_place, 3000.0f );
}

void BotBombsiteStatusMeme::Interpret( CCSBot *sender, CCSBot *receiver ) const
{
	if ( m_status == CLEAR )
		receiver->GetGameState()->ClearBombsite( m_zoneIndex );
	else
		receiver->GetGameState()->MarkBombsiteAsPlanted( m_zoneIndex );

	if ( receiver->GetTask() == CCSBot::FIND_TICKING_BOMB )
	{
		receiver->Idle();
		receiver->GetChatter()->Affirmative();
	}
}

void BotBombStatusMeme::Interpret( CCSBot *sender, CCSBot *receiver ) const
{
	switch ( m_state )
	{
	case CSGameState::MOVING:
		receiver->GetGameState()->UpdateBomber( &m_pos );
		if ( !receiver->IsRogue() && receiver->IsHunting() && !receiver->GetNearbyEnemyCount() )
			receiver->RespondToHelpRequest( sender, TheNavAreaGrid.GetPlace( &m_pos ), -1.0f );
		break;

	case CSGameState::LOOSE:
		receiver->GetGameState()->UpdateLooseBomb( &m_pos );
		if ( receiver->GetTask() == CCSBot::GUARD_BOMB_ZONE )
		{
			receiver->Idle();
			receiver->GetChatter()->Affirmative();
		}
		break;
	}
}

void BotFollowMeme::Interpret( CCSBot *sender, CCSBot *receiver ) const
{
	if ( receiver->IsRogue() )
		return;

	if ( receiver->IsBusy() )
		return;

	PathCost pathCost( receiver, SAFEST_ROUTE );
	float travelDistance = NavAreaTravelDistance( receiver->GetLastKnownArea(),
		TheNavAreaGrid.GetNearestNavArea( &sender->pev->origin ), pathCost );
	if ( travelDistance < 0.0f )
		return;

	const float tooFar = 1000.0f;
	if ( travelDistance > tooFar )
		return;

	receiver->Follow( sender );
	receiver->GetChatter()->Say( "CoveringFriend" );
}

void BotDefendHereMeme::Interpret( CCSBot *sender, CCSBot *receiver ) const
{
	if ( receiver->IsRogue() )
		return;

	if ( receiver->IsBusy() )
		return;

	Place place = TheNavAreaGrid.GetPlace( &m_pos );
	if ( place != UNDEFINED_PLACE )
	{
		const Vector *spot = FindRandomHidingSpot( receiver, place, receiver->IsSniper() );
		if ( spot )
		{
			receiver->SetTask( CCSBot::HOLD_POSITION );
			receiver->Hide( spot );
			return;
		}
	}

	receiver->SetTask( CCSBot::HOLD_POSITION );
	receiver->Hide( TheNavAreaGrid.GetNearestNavArea( &m_pos ) );
	receiver->GetChatter()->Say( "Affirmative" );
}

void BotWhereBombMeme::Interpret( CCSBot *sender, CCSBot *receiver ) const
{
	int zoneIndex = receiver->GetGameState()->GetPlantedBombsite();
	if ( zoneIndex != CSGameState::UNKNOWN )
		receiver->GetChatter()->FoundPlantedBomb( zoneIndex );
}

void BotRequestReportMeme::Interpret( CCSBot *sender, CCSBot *receiver ) const
{
	receiver->GetChatter()->ReportingIn();
}

void BotAllHostagesGoneMeme::Interpret( CCSBot *sender, CCSBot *receiver ) const
{
	receiver->GetGameState()->AllHostagesGone();
	receiver->GetChatter()->Say( "Affirmative" );
}

void BotHostageBeingTakenMeme::Interpret( CCSBot *sender, CCSBot *receiver ) const
{
	receiver->GetGameState()->HostageWasTaken();
	if ( !receiver->IsBusy() )
	{
		receiver->Idle();
		receiver->GetChatter()->Say( "Affirmative" );
	}
}

BotSpeakable::BotSpeakable( void )
{
	m_phrase = NULL;
}

BotSpeakable::~BotSpeakable( void )
{
	delete [] m_phrase;
}

BotPhrase::BotPhrase( Place id, bool isPlace )
{
	m_id = id;
	m_isPlace = isPlace;
	m_radioEvent = EVENT_INVALID;
	m_isImportant = false;
	ClearCriteria();
	m_numVoiceBanks = 0;
	InitVoiceBank( 0 );
}

BotPhrase::~BotPhrase( void )
{
	for ( int bank = 0; bank < m_voiceBank.size(); ++bank )
	{
		for ( int speakable = 0; speakable < m_voiceBank[bank]->size(); ++speakable )
			delete m_voiceBank[bank]->begin()[speakable];
		delete m_voiceBank[bank];
	}
}

void BotPhrase::InitVoiceBank( int bankIndex )
{
	while ( m_numVoiceBanks <= bankIndex )
	{
		m_count.push_back( 0 );
		m_index.push_back( 0 );
		m_voiceBank.push_back( new BotSpeakableVector );
		++m_numVoiceBanks;
	}
}

char *BotPhrase::GetSpeakable( int bankIndex, float *duration ) const
{
	if ( bankIndex < 0 || bankIndex >= m_numVoiceBanks || !m_count[bankIndex] )
	{
		if ( duration )
			*duration = 0;
		return NULL;
	}

	int start = m_index[bankIndex];
	do
	{
		BotSpeakableVector *speakables = m_voiceBank[bankIndex];
		int &index = m_index[bankIndex];
		const BotSpeakable *speak = speakables->begin()[index++];
		if ( m_index[bankIndex] >= m_count[bankIndex] )
			m_index[bankIndex] = 0;
		if ( speak->m_place != ANY_PLACE )
		{
			if ( speak->m_place != m_placeCriteria )
				continue;
		}

		if ( speak->m_count != ANY_COUNT && speak->m_count != min( m_countCriteria, (CountCriteria)4 ) )
			continue;

		if ( duration )
			*duration = speak->m_duration;
		return speak->m_phrase;
	}
	while ( start != m_index[bankIndex] );

	if ( duration )
		*duration = 0;
	return NULL;
}

void BotPhrase::Randomize( void )
{
	for ( int i = 0; i < m_voiceBank.size(); ++i )
		std::random_shuffle( m_voiceBank[i]->begin(), m_voiceBank[i]->end() );
}

BotPhraseManager *TheBotPhrases = NULL;

BotPhraseManager::BotPhraseManager( void )
{
	m_placeCount = 0;
}

void BotPhraseManager::OnMapChange( void )
{
	m_placeCount = 0;
}

void BotPhraseManager::OnRoundRestart( void )
{
	m_placeCount = 0;
	BotPhraseList::const_iterator iter;
	for ( iter = m_placeList.begin(); iter != m_placeList.end(); ++iter )
		(*iter)->Randomize();
	for ( iter = m_list.begin(); iter != m_list.end(); ++iter )
		(*iter)->Randomize();
}

bool BotPhraseManager::Initialize( const char *filename, int bankIndex )
{
	bool isDefault = ( bankIndex == 0 );
	int phraseDataLength;
	char *phraseDataFile = (char *)LOAD_FILE_FOR_ME( (char *)filename, &phraseDataLength );
	char *phraseData = phraseDataFile;

	if ( !phraseData )
	{
		if ( UTIL_IsGame( "czero" ) )
			CONSOLE_ECHO( "WARNING: Cannot access bot phrase database '%s'\n", filename );
		return false;
	}

	unsigned int nextID = 1;

	const int RadioPathLen = 128;
	char baseDir[RadioPathLen] = "";
	char compositeFilename[RadioPathLen];
	while ( true )
	{
		phraseData = MP_COM_Parse( phraseData );
		if ( !phraseData )
			break;

		char *token = MP_COM_GetToken();
		if ( !stricmp( token, "BaseDir" ) )
		{
			phraseData = MP_COM_Parse( phraseData );
			if ( !phraseData )
			{
				CONSOLE_ECHO( "Error parsing '%s' - expected identifier\n", filename );
				FREE_FILE( phraseDataFile );
				return false;
			}

			char *token = MP_COM_GetToken();
			strncpy( baseDir, token, RadioPathLen );
			baseDir[RadioPathLen-1] = '\0';
		}
		else if ( !stricmp( token, "Place" ) || !stricmp( token, "Chatter" ) )
		{
			bool isPlace = !stricmp( token, "Place" );

			BotPhrase *phrase = NULL;
			if ( isDefault )
				phrase = new BotPhrase( nextID++, isPlace );

			phraseData = MP_COM_Parse( phraseData );
			if ( !phraseData )
			{
				CONSOLE_ECHO( "Error parsing '%s' - expected identifier\n", filename );
				FREE_FILE( phraseDataFile );
				return false;
			}

			if ( isDefault )
			{
				phrase->m_name = CloneString( MP_COM_GetToken() );
			}
			else
			{
				if ( isPlace )
					phrase = const_cast<BotPhrase *>( GetPlace( MP_COM_GetToken() ) );
				else
					phrase = const_cast<BotPhrase *>( GetPhrase( MP_COM_GetToken() ) );

				if ( !phrase )
				{
					CONSOLE_ECHO( "Error parsing '%s' - phrase '%s' is invalid\n", filename, MP_COM_GetToken() );
					FREE_FILE( phraseDataFile );
					return false;
				}
			}

			phrase->InitVoiceBank( bankIndex );

			PlaceCriteria placeCriteria = ANY_PLACE;
			CountCriteria countCriteria = ANY_COUNT;
			GameEventType radioEvent = EVENT_INVALID;
			bool isImportant = false;

			for ( ;; )
			{
				phraseData = MP_COM_Parse( phraseData );
				if ( !phraseData )
				{
					CONSOLE_ECHO( "Error parsing %s - expected 'End'\n", filename );
					FREE_FILE( phraseDataFile );
					return false;
				}
				token = MP_COM_GetToken();

				if ( !stricmp( token, "Place" ) )
				{
					phraseData = MP_COM_Parse( phraseData );
					if ( !phraseData )
					{
						CONSOLE_ECHO( "Error parsing %s - expected Place name\n", filename );
						FREE_FILE( phraseDataFile );
						return false;
					}

					token = MP_COM_GetToken();
					if ( !stricmp( "ANY", token ) )
						placeCriteria = ANY_PLACE;
					else if ( !stricmp( "UNDEFINED", token ) )
						placeCriteria = UNDEFINED_PLACE;
					else
						placeCriteria = TheBotPhrases->NameToID( token );
				}
				else if ( !stricmp( token, "Count" ) )
				{
					phraseData = MP_COM_Parse( phraseData );
					if ( !phraseData )
					{
						CONSOLE_ECHO( "Error parsing %s - expected Count value\n", filename );
						FREE_FILE( phraseDataFile );
						return false;
					}

					token = MP_COM_GetToken();
					if ( !stricmp( token, "Many" ) )
						countCriteria = 4;
					else
						countCriteria = atoi( token );
				}
				else if ( !stricmp( token, "Radio" ) )
				{
					phraseData = MP_COM_Parse( phraseData );
					if ( !phraseData )
					{
						CONSOLE_ECHO( "Error parsing %s - expected radio event\n", filename );
						FREE_FILE( phraseDataFile );
						return false;
					}

					token = MP_COM_GetToken();
					GameEventType event = NameToGameEvent( token );
					if ( event <= EVENT_START_RADIO_1 || event >= EVENT_END_RADIO )
					{
						CONSOLE_ECHO( "Error parsing %s - invalid radio event '%s'\n", filename, token );
						FREE_FILE( phraseDataFile );
						return false;
					}
					radioEvent = event;
				}
				else if ( !stricmp( token, "Important" ) )
					isImportant = true;
				else if ( !stricmp( token, "End" ) )
					break;
				else
				{
					BotSpeakable *speak = new BotSpeakable;
					if ( baseDir[0] )
					{
						snprintf( compositeFilename, RadioPathLen, "%s%s", baseDir, token );
						speak->m_phrase = CloneString( compositeFilename );
					}
					else
						speak->m_phrase = CloneString( token );

					speak->m_place = placeCriteria;
					speak->m_count = countCriteria;
					snprintf( compositeFilename, RadioPathLen, "sound\\%s", speak->m_phrase );
					speak->m_duration = g_engfuncs.pfnGetApproxWavePlayLen( compositeFilename ) / 1000.0f;
					if ( speak->m_duration <= 0.0f )
					{
						CONSOLE_ECHO( "Warning: Couldn't get duration of phrase '%s'\n", compositeFilename );
						speak->m_duration = 1.0f;
					}

					BotSpeakableVector *speakables = phrase->m_voiceBank[bankIndex];
					speakables->push_back( speak );
					++phrase->m_count[bankIndex];
				}
			}

			if ( isDefault )
			{
				phrase->m_radioEvent = radioEvent;
				phrase->m_isImportant = isImportant;
			}

			// The server appends entries for additional voice banks too.
			if ( isPlace )
				m_placeList.push_back( phrase );
			else
				m_list.push_back( phrase );
		}
	}

	FREE_FILE( phraseDataFile );
	return true;
}

BotPhraseManager::~BotPhraseManager( void )
{
	BotPhraseList::iterator iter;
	for ( iter = m_list.begin(); iter != m_list.end(); ++iter )
		delete *iter;
	for ( iter = m_placeList.begin(); iter != m_placeList.end(); ++iter )
		delete *iter;
	m_list.clear();
	m_placeList.clear();
}

unsigned int BotPhraseManager::NameToID( const char *name ) const
{
	BotPhraseList::const_iterator iter;
	for ( iter = m_placeList.begin(); iter != m_placeList.end(); ++iter )
	{
		const BotPhrase *phrase = *iter;
		if ( !stricmp( phrase->m_name, name ) )
			return phrase->m_id;
	}
	for ( iter = m_list.begin(); iter != m_list.end(); ++iter )
	{
		const BotPhrase *phrase = *iter;
		if ( !stricmp( phrase->m_name, name ) )
			return phrase->m_id;
	}
	return UNDEFINED_PLACE;
}

const char *BotPhraseManager::IDToName( unsigned int id ) const
{
	BotPhraseList::const_iterator iter;
	for ( iter = m_placeList.begin(); iter != m_placeList.end(); ++iter )
	{
		const BotPhrase *phrase = *iter;
		if ( phrase->m_id == id )
			return phrase->m_name;
	}
	for ( iter = m_list.begin(); iter != m_list.end(); ++iter )
	{
		const BotPhrase *phrase = *iter;
		if ( phrase->m_id == id )
			return phrase->m_name;
	}
	return NULL;
}

const BotPhrase *BotPhraseManager::GetPhrase( const char *name ) const
{
	BotPhraseList::const_iterator iter;
	for ( iter = m_list.begin(); iter != m_list.end(); ++iter )
	{
		const BotPhrase *phrase = *iter;
		if ( !stricmp( phrase->m_name, name ) )
			return phrase;
	}
	return NULL;
}

const BotPhrase *BotPhraseManager::GetPlace( const char *name ) const
{
	if ( !name )
		return NULL;

	BotPhraseList::const_iterator iter;
	for ( iter = m_placeList.begin(); iter != m_placeList.end(); ++iter )
	{
		const BotPhrase *phrase = *iter;
		if ( !stricmp( phrase->m_name, name ) )
			return phrase;
	}
	return NULL;
}

const BotPhrase *BotPhraseManager::GetPlace( PlaceCriteria place ) const
{
	if ( place == UNDEFINED_PLACE )
		return NULL;

	BotPhraseList::const_iterator iter;
	for ( iter = m_placeList.begin(); iter != m_placeList.end(); ++iter )
	{
		const BotPhrase *phrase = *iter;
		if ( phrase->GetID() == place )
			return phrase;
	}
	return NULL;
}

BotStatement::BotStatement( BotChatterInterface *chatter, BotStatementType type, float expireDuration )
{
	m_chatter = chatter;
	m_next = NULL;
	m_prev = NULL;
	m_timestamp = gpGlobals->time;
	m_speakTimestamp = 0;

	m_type = type;
	m_subject = -1;
	m_place = UNDEFINED_PLACE;
	m_meme = NULL;

	m_startTime = gpGlobals->time;
	m_expireTime = gpGlobals->time + expireDuration;
	m_isSpeaking = false;
	m_nextTime = 0;
	m_index = -1;
	m_count = 0;
	m_conditionCount = 0;
}

BotStatement::~BotStatement( void )
{
	if ( m_meme )
		delete m_meme;
}

CCSBot *BotStatement::GetOwner( void ) const
{
	return GetChatter()->GetOwner();
}

void BotStatement::AttachMeme( BotMeme *meme )
{
	m_meme = meme;
}

void BotStatement::AddCondition( ConditionType condition )
{
	if ( m_conditionCount < MAX_CONDITIONS )
		m_condition[m_conditionCount++] = condition;
}

bool BotStatement::IsImportant( void ) const
{
	for ( int i = 0; i < m_count; ++i )
	{
		if ( m_statement[i].isPhrase && m_statement[i].phrase->IsImportant() )
			return true;

		if ( !m_statement[i].isPhrase && m_statement[i].context == CURRENT_ENEMY_COUNT )
			return true;
	}
	return false;
}

bool BotStatement::IsValid( void ) const
{
	for ( int i = 0; i < m_conditionCount; ++i )
	{
		switch ( m_condition[i] )
		{
		case IS_IN_COMBAT:
			if ( !GetOwner()->IsAttacking() )
				return false;
			break;
		case ENEMIES_REMAINING:
			if ( !GetOwner()->GetEnemiesRemaining() )
				return false;
			break;
		}
	}

	return true;
}

bool BotStatement::IsRedundant( const BotStatement *say ) const
{
	if ( GetType() == REPORT_MY_PLAN ||
		 GetType() == REPORT_REQUEST_HELP ||
		 GetType() == REPORT_CRITICAL_EVENT ||
		 GetType() == REPORT_ACKNOWLEDGE )
		return false;

	if ( GetType() != say->GetType() )
		return false;

	if ( !say->HasPlace() && !HasPlace() && !say->HasSubject() && !HasSubject() )
		return true;

	if ( say->HasPlace() && HasPlace() && say->GetPlace() == GetPlace() )
		return true;

	if ( say->HasSubject() && HasSubject() && say->GetSubject() == GetSubject() )
		return true;

	return false;
}

bool BotStatement::IsObsolete( void ) const
{
	if ( GetOwner()->GetGameState()->IsRoundOver() )
	{
		if ( GetType() != REPORT_EMOTE )
			return true;
	}
	return gpGlobals->time > m_expireTime;
}

void BotStatement::Convert( const BotStatement *say )
{
	if ( m_type == REPORT_MY_PLAN && say->m_type == REPORT_MY_PLAN )
	{
		static const BotPhrase *meToo = TheBotPhrases->GetPhrase( "AgreeWithPlan" );
		if ( m_statement[0].phrase != meToo )
		{
			if ( m_statement[0].phrase == say->m_statement[0].phrase )
			{
				if ( m_place == say->m_place )
				{
					m_statement[0].phrase = meToo;
					m_startTime = gpGlobals->time + RANDOM_FLOAT( 0.5f, 1.0f );
				}
				else
					m_startTime = gpGlobals->time + RANDOM_FLOAT( 3.0f, 4.0f );
			}
		}
	}
}

void BotStatement::AppendPhrase( const BotPhrase *phrase )
{
	if ( !phrase )
		return;

	if ( m_count < MAX_PHRASES )
	{
		m_statement[m_count].isPhrase = true;
		m_statement[m_count++].phrase = phrase;
	}
}

void BotStatement::AppendPhrase( ContextType contextPhrase )
{
	if ( m_count < MAX_PHRASES )
	{
		m_statement[m_count].isPhrase = false;
		m_statement[m_count++].context = contextPhrase;
	}
}

bool BotStatement::Update( void )
{
	CCSBot *me = GetOwner();
	if ( !me->GetFriendsRemaining() && m_type != REPORT_EMOTE )
		return false;

	if ( !m_isSpeaking )
	{
		m_isSpeaking = true;
		m_speakTimestamp = gpGlobals->time;
	}

	if ( m_index >= 0 && m_statement[m_index].context == ACCUMULATE_ENEMIES_DELAY )
	{
		const float reportTime = 2.0f;
		if ( me->GetNearbyEnemyCount() >= 4 || gpGlobals->time - m_speakTimestamp > reportTime )
			m_nextTime = 0.0f;
	}

	if ( gpGlobals->time > m_nextTime )
	{
		if ( ++m_index == m_count )
		{
			if ( m_meme )
				m_meme->Transmit( me );
			return false;
		}

		// As in cs.so, radio-only chatter assumes a valid radio equivalent.
		float duration;
		const BotPhrase *phrase = NULL;
		if ( m_statement[m_index].isPhrase )
			phrase = m_statement[m_index].phrase;
		else
		{
			switch ( m_statement[m_index].context )
			{
			case CURRENT_ENEMY_COUNT:
				{
					int enemyCount = me->GetNearbyEnemyCount();
					if ( enemyCount - 1 > me->GetNearbyFriendCount() )
					{
						phrase = TheBotPhrases->GetPhrase( "Help" );
						AttachMeme( new BotHelpMeme( UNDEFINED_PLACE ) );
					}
					else if ( enemyCount > 1 )
					{
						phrase = TheBotPhrases->GetPhrase( "EnemySpotted" );
						phrase->SetCountCriteria( enemyCount );
					}
					break;
				}
			case REMAINING_ENEMY_COUNT:
				{
					static const char *const speak[] = { "NoEnemiesLeft", "OneEnemyLeft", "TwoEnemiesLeft", "ThreeEnemiesLeft" };
					int enemyCount = me->GetEnemiesRemaining();
					if ( enemyCount < ARRAYSIZE( speak ) )
						phrase = TheBotPhrases->GetPhrase( speak[enemyCount] );
					break;
				}
			case SHORT_DELAY:
				m_nextTime = gpGlobals->time + RANDOM_FLOAT( 0.1f, 0.5f );
				return true;
			case LONG_DELAY:
				m_nextTime = gpGlobals->time + RANDOM_FLOAT( 1.0f, 2.0f );
				return true;
			case ACCUMULATE_ENEMIES_DELAY:
				m_nextTime = 1.0e8f;
				return true;
			}
		}

		if ( !phrase )
			m_nextTime = 0.0f;
		else
		{
			if ( me->GetChatter()->GetVerbosity() == BotChatterInterface::RADIO )
			{
				GameEventType radioEvent = phrase->GetRadioEquivalent();
				if ( radioEvent == EVENT_INVALID )
					m_nextTime = 0.0f;
				else
				{
					me->GetChatter()->ResetRadioSilenceDuration();
					me->SendRadioMessage( radioEvent );
					duration = 2.0f;
				}
			}
			else
			{
				phrase->SetPlaceCriteria( m_place );
				const char *filename = phrase->GetSpeakable( me->GetProfile()->GetVoiceBank(), &duration );
				bool sayIt = true;
				if ( phrase->IsPlace() )
				{
					float timeSince = TheBotPhrases->GetPlaceStatementInterval( phrase->GetID() );
					const float minRepeatTime = 20.0f;
					if ( timeSince < minRepeatTime )
						sayIt = false;
					else
						TheBotPhrases->ResetPlaceStatementInterval( phrase->GetID() );
				}

				if ( sayIt )
				{
					if ( !filename )
					{
						GameEventType radioEvent = phrase->GetRadioEquivalent();
						if ( radioEvent == EVENT_INVALID )
							m_nextTime = 0.0f;
						else
						{
							me->SendRadioMessage( radioEvent );
							me->GetChatter()->ResetRadioSilenceDuration();
							duration = 2.0f;
						}
					}
					else
					{
						me->Radio( filename, NULL, me->GetProfile()->GetVoicePitch(), false );
						me->GetChatter()->ResetRadioSilenceDuration();
						me->StartVoiceFeedback( duration + 1.0f );
					}
				}
			}

			const float gap = 0.1f;
			m_nextTime = gpGlobals->time + duration + gap;
		}
	}
	return true;
}

Place BotStatement::GetPlace( void ) const
{
	if ( m_place != UNDEFINED_PLACE )
		return m_place;

	for ( int i = 0; i < m_count; ++i )
		if ( m_statement[i].isPhrase && m_statement[i].phrase->IsPlace() )
			return m_statement[i].phrase->GetID();
	return UNDEFINED_PLACE;
}

bool BotStatement::HasCount( void ) const
{
	for ( int i = 0; i < m_count; ++i )
		if ( !m_statement[i].isPhrase && m_statement[i].context == CURRENT_ENEMY_COUNT )
			return true;

	return false;
}

CountdownTimer BotChatterInterface::m_encourageTimer;
IntervalTimer BotChatterInterface::m_radioSilenceInterval[2];

static int nextPitch = 0;

BotChatterInterface::BotChatterInterface( CCSBot *me )
{
	m_me = me;
	m_statementList = NULL;
	switch ( nextPitch )
	{
	case 0: m_pitch = RANDOM_LONG( 105, 110 ); break;
	case 1: m_pitch = RANDOM_LONG( 95, 105 ); break;
	case 2: m_pitch = RANDOM_LONG( 85, 95 ); break;
	}

	nextPitch = (nextPitch + 1) % 3;
	Reset();
}

BotChatterInterface::~BotChatterInterface( void )
{
	// The server reads the next link after deleting the current statement.
	for ( BotStatement *msg = m_statementList; msg; msg = msg->m_next )
		delete msg;
}

void BotChatterInterface::Reset( void )
{
	BotStatement *msg, *nextMsg;
	for ( msg = m_statementList; msg; msg = nextMsg )
	{
		nextMsg = msg->m_next;
		if ( msg->GetType() != REPORT_ROUND_END )
			RemoveStatement( msg );
	}

	m_seeAtLeastOneEnemy = false;
	m_timeWhenSawFirstEnemy = 0.0f;
	m_reportedEnemies = false;
	m_requestedBombLocation = false;
	ResetRadioSilenceDuration();

	m_needBackupInterval.Invalidate();
	m_spottedBomberInterval.Invalidate();
	m_spottedLooseBombTimer.Invalidate();
	m_heardNoiseTimer.Invalidate();
	m_scaredInterval.Invalidate();
	m_planInterval.Invalidate();
	m_encourageTimer.Invalidate();
	m_escortingHostageTimer.Invalidate();
}

void BotChatterInterface::AddStatement( BotStatement *statement, bool mustAdd )
{
	if ( GetVerbosity() == OFF )
		return;
	if ( GetVerbosity() == MINIMAL && !statement->IsImportant() )
		return;

	if ( !m_me->IsAlive() && !mustAdd )
		return;

	if ( !statement->m_count )
	{
		delete statement;
		return;
	}

	BotStatement *s;
	for ( s = m_statementList; s; s = s->m_next )
	{
		if ( statement->IsRedundant( s ) )
		{
			m_me->PrintIfWatched( "I tried to say something I'm already saying.\n" );
			delete statement;
			return;
		}
	}

	if ( !m_statementList )
	{
		statement->m_next = NULL;
		statement->m_prev = NULL;
		m_statementList = statement;
		return;
	}

	BotStatement *earlier = NULL;
	for ( s = m_statementList; s; s = s->m_next )
	{
		if ( s->GetStartTime() > statement->GetStartTime() )
			break;
		earlier = s;
	}

	if ( earlier )
	{
		if ( earlier->m_next )
			earlier->m_next->m_prev = statement;
		statement->m_next = earlier->m_next;
		earlier->m_next = statement;
		statement->m_prev = earlier;
	}
	else
	{
		statement->m_prev = NULL;
		statement->m_next = m_statementList;
		m_statementList->m_prev = statement;
		m_statementList = statement;
	}
}

void BotChatterInterface::RemoveStatement( BotStatement *statement )
{
	if ( statement->m_next )
		statement->m_next->m_prev = statement->m_prev;

	if ( statement->m_prev )
		statement->m_prev->m_next = statement->m_next;
	else
		m_statementList = statement->m_next;
	delete statement;
}

void BotChatterInterface::ReportEnemies( void )
{
	if ( !m_me->IsAlive() )
		return;

	if ( !m_me->GetNearbyEnemyCount() )
	{
		m_seeAtLeastOneEnemy = false;
		m_reportedEnemies = false;
	}
	else if ( !m_seeAtLeastOneEnemy )
	{
		m_seeAtLeastOneEnemy = true;
		m_timeWhenSawFirstEnemy = gpGlobals->time;
	}

	if ( !m_reportedEnemies && m_seeAtLeastOneEnemy )
	{
		if ( m_me->IsOutnumbered() && NeedBackup() )
		{
			m_reportedEnemies = true;
			return;
		}

		m_me->GetChatter()->EnemySpotted();
		m_reportedEnemies = true;
	}
}

void BotChatterInterface::OnEvent( GameEventType event, CBaseEntity *entity, CBaseEntity *other )
{
}

void BotChatterInterface::OnDeath( void )
{
	if ( IsTalking() && GetVerbosity() != RADIO && GetVerbosity() != OFF )
	{
		static const BotPhrase *pain = TheBotPhrases->GetPhrase( "pain" );
		if ( pain )
		{
			m_me->Radio( pain->GetSpeakable( m_me->GetProfile()->GetVoiceBank(), NULL ),
						 NULL, m_me->GetProfile()->GetVoicePitch(), true );
			m_me->GetChatter()->ResetRadioSilenceDuration();
		}
	}

	Reset();
}

void BotChatterInterface::Update( void )
{
	ReportEnemies();

	if ( ShouldSpeak() )
	{
		const float longTime = 30.0f;
		if ( m_me->GetEnemiesRemaining() > 0 && GetRadioSilenceDuration() > longTime )
			ReportIn();
	}

	BotStatement *say = GetActiveStatement();
	if ( say )
	{
		if ( m_me == say->GetOwner() )
		{
			if ( !say->Update() )
				RemoveStatement( say );
		}
	}

	const BotStatement *friendSay = GetActiveStatement();
	if ( friendSay )
	{
		if ( m_me == friendSay->GetOwner() )
			friendSay = NULL;
	}

	BotStatement *nextSay;
	for ( say = m_statementList; say; say = nextSay )
	{
		nextSay = say->m_next;
		if ( !say->IsValid() )
		{
			RemoveStatement( say );
			continue;
		}

		if ( say->IsSpeaking() )
			continue;

		if ( say->IsObsolete() )
		{
			m_me->PrintIfWatched( "Statement obsolete - removing.\n" );
			RemoveStatement( say );
			continue;
		}

		if ( friendSay )
		{
			say->Convert( friendSay );
			if ( say->IsRedundant( friendSay ) )
			{
				m_me->PrintIfWatched( "Teammate said what I was going to say - shutting up.\n" );
				RemoveStatement( say );
			}
		}
	}
}

BotStatement *BotChatterInterface::GetActiveStatement( void )
{
	BotStatement *earliest = NULL;
	float earlyTime = 1.0e9f;

	for ( int i = 1; i <= gpGlobals->maxClients; ++i )
	{
		CBasePlayer *player = static_cast<CBasePlayer *>( UTIL_PlayerByIndex( i ) );
		if ( !player )
			continue;
		if ( FNullEnt( player->pev ) )
			continue;
		if ( FStrEq( STRING( player->pev->netname ), "" ) )
			continue;
		if ( !player->IsBot() && !player->IsAlive() )
			continue;
		if ( m_me->m_iTeam != player->m_iTeam )
			continue;
		if ( !player->IsBot() )
			continue;

		CCSBot *bot = static_cast<CCSBot *>( player );
		for ( BotStatement *say = bot->GetChatter()->m_statementList; say; say = say->m_next )
		{
			if ( say->IsSpeaking() )
				return say;
			if ( earlyTime > say->GetStartTime() )
			{
				earliest = say;
				earlyTime = say->GetTimestamp();
			}
		}
	}

	if ( earliest && earliest->GetStartTime() > gpGlobals->time )
		return NULL;
	return earliest;
}

bool BotChatterInterface::ShouldSpeak( void ) const
{
	if ( !m_me->GetFriendsRemaining() )
		return false;
	return m_me->GetNearbyFriendCount() != m_me->GetFriendsRemaining();
}

float BotChatterInterface::GetRadioSilenceDuration( void )
{
	return m_radioSilenceInterval[m_me->m_iTeam - 1].GetElapsedTime();
}

void BotChatterInterface::ResetRadioSilenceDuration( void )
{
	m_radioSilenceInterval[m_me->m_iTeam - 1].Reset();
}

inline void SayWhere( BotStatement *say, Place place )
{
	say->AppendPhrase( TheBotPhrases->GetPlace( place ) );
}

void BotChatterInterface::EnemySpotted( void )
{
	Place place = m_me->GetEnemyPlace();

	BotStatement *say = new BotStatement( this, REPORT_VISIBLE_ENEMIES, 10.0f );
	say->AppendPhrase( TheBotPhrases->GetPlace( place ) );
	say->AppendPhrase( BotStatement::ACCUMULATE_ENEMIES_DELAY );
	say->AppendPhrase( BotStatement::CURRENT_ENEMY_COUNT );
	say->AddCondition( BotStatement::IS_IN_COMBAT );
	AddStatement( say );
}

void BotChatterInterface::Clear( Place place )
{
	BotStatement *say = new BotStatement( this, REPORT_INFORMATION, 10.0f );
	SayWhere( say, place );
	say->AppendPhrase( TheBotPhrases->GetPhrase( "Clear" ) );
	AddStatement( say );
}

void BotChatterInterface::ReportIn( void )
{
	BotStatement *say = new BotStatement( this, REPORT_REQUEST_INFORMATION, 10.0f );
	say->AppendPhrase( TheBotPhrases->GetPhrase( "RequestReport" ) );
	say->AddCondition( BotStatement::RADIO_SILENCE );
	say->AttachMeme( new BotRequestReportMeme );
	AddStatement( say );
}

void BotChatterInterface::ReportingIn( void )
{
	CCSBotManager *ctrl = TheCSBots();

	BotStatement *say = new BotStatement( this, REPORT_INFORMATION, 10.0f );
	Place place = m_me->GetPlace();
	SayWhere( say, place );

	switch ( m_me->GetTask() )
	{
	case CCSBot::PLANT_BOMB:
		m_me->GetChatter()->GoingToPlantTheBomb( UNDEFINED_PLACE );
		break;

	case CCSBot::DEFUSE_BOMB:
		m_me->GetChatter()->Say( "DefusingBomb" );
		break;

	case CCSBot::GUARD_LOOSE_BOMB:
		if ( ctrl->GetLooseBomb() )
		{
			say->AppendPhrase( TheBotPhrases->GetPhrase( "GuardingLooseBomb" ) );
			say->AttachMeme( new BotBombStatusMeme( CSGameState::LOOSE, &ctrl->GetLooseBomb()->pev->origin ) );
		}
		break;

	case CCSBot::GUARD_HOSTAGES:
		m_me->GetChatter()->GuardingHostages( UNDEFINED_PLACE, !m_me->IsAtHidingSpot() );
		break;

	case CCSBot::GUARD_HOSTAGE_RESCUE_ZONE:
		m_me->GetChatter()->GuardingHostageEscapeZone( !m_me->IsAtHidingSpot() );
		break;

	case CCSBot::COLLECT_HOSTAGES:
		break;

	case CCSBot::RESCUE_HOSTAGES:
		m_me->GetChatter()->EscortingHostages();
		break;

	case CCSBot::GUARD_BOMB_ZONE:
		break;
	}

	if ( m_me->IsAttacking() )
	{
		if ( m_me->IsOutnumbered() )
		{
			say->AppendPhrase( TheBotPhrases->GetPhrase( "Help" ) );
			say->AttachMeme( new BotHelpMeme( place ) );
		}
		else
		{
			say->AppendPhrase( TheBotPhrases->GetPhrase( "InCombat" ) );
		}
	}
	else
	{
		say->SetStartTime( gpGlobals->time + 2.0f );

		const float recentTime = 10.0f;
		if ( m_me->GetEnemyDeathTimestamp() < recentTime &&
			 m_me->GetEnemyDeathTimestamp() >= m_me->GetTimeSinceLastSawEnemy() + 0.5f )
		{
			say->AppendPhrase( TheBotPhrases->GetPhrase( "EnemyDown" ) );
		}
		else if ( m_me->GetTimeSinceLastSawEnemy() < recentTime )
		{
			say->AppendPhrase( TheBotPhrases->GetPhrase( "EnemySpotted" ) );
		}
		else
		{
			say->AppendPhrase( TheBotPhrases->GetPhrase( "Clear" ) );
		}
	}
	AddStatement( say );
}

bool BotChatterInterface::NeedBackup( void )
{
	const float minRequestInterval = 10.0f;
	if ( m_needBackupInterval.IsLessThen( minRequestInterval ) )
		return false;

	m_needBackupInterval.Reset();
	if ( !m_me->GetFriendsRemaining() )
	{
		Scared();
		return true;
	}

	BotStatement *say = new BotStatement( this, REPORT_REQUEST_HELP, 10.0f );
	Place place = m_me->GetPlace();
	SayWhere( say, place );
	say->AppendPhrase( TheBotPhrases->GetPhrase( "Help" ) );
	say->AttachMeme( new BotHelpMeme( place ) );
	AddStatement( say );
	return true;
}

void BotChatterInterface::PinnedDown( void )
{
	const float minRequestInterval = 10.0f;
	if ( m_needBackupInterval.IsLessThen( minRequestInterval ) )
		return;
	m_needBackupInterval.Reset();

	BotStatement *say = new BotStatement( this, REPORT_REQUEST_HELP, 10.0f );
	Place place = m_me->GetPlace();
	SayWhere( say, place );
	say->AppendPhrase( TheBotPhrases->GetPhrase( "PinnedDown" ) );
	say->AttachMeme( new BotHelpMeme( place ) );
	say->AddCondition( BotStatement::IS_IN_COMBAT );
	AddStatement( say );
}

void BotChatterInterface::HeardNoise( const Vector *pos )
{
	CCSBotManager *ctrl = TheCSBots();
	if ( ctrl->IsRoundOver() )
		return;

	if ( !m_heardNoiseTimer.IsElapsed() )
		return;
	m_heardNoiseTimer.Start( 20.0f );

	if ( RANDOM_FLOAT( 0, 100 ) < 33.0f )
	{
		BotStatement *say = new BotStatement( this, REPORT_INFORMATION, 5.0f );
		say->AppendPhrase( TheBotPhrases->GetPhrase( "HeardNoise" ) );
		say->SetPlace( TheNavAreaGrid.GetPlace( pos ) );
		AddStatement( say );
	}
}

void BotChatterInterface::KilledMyEnemy( int victimID )
{
	if ( m_me->GetNearbyEnemyCount() <= 1 )
		return;

	BotStatement *say = new BotStatement( this, REPORT_ENEMY_ACTION, 3.0f );
	say->AppendPhrase( TheBotPhrases->GetPhrase( "KilledMyEnemy" ) );
	say->SetSubject( victimID );
	AddStatement( say );
}

void BotChatterInterface::EnemiesRemaining( void )
{
	if ( m_me->GetNearbyEnemyCount() > 1 )
		return;

	BotStatement *say = new BotStatement( this, REPORT_ENEMIES_REMAINING, 5.0f );
	say->AppendPhrase( BotStatement::REMAINING_ENEMY_COUNT );
	say->SetStartTime( gpGlobals->time + RANDOM_FLOAT( 2.0f, 4.0f ) );
	AddStatement( say );
}

void BotChatterInterface::Affirmative( void )
{
	BotStatement *say = new BotStatement( this, REPORT_ACKNOWLEDGE, 3.0f );
	say->AppendPhrase( TheBotPhrases->GetPhrase( "Affirmative" ) );
	AddStatement( say );
}

void BotChatterInterface::Negative( void )
{
	BotStatement *say = new BotStatement( this, REPORT_ACKNOWLEDGE, 3.0f );
	say->AppendPhrase( TheBotPhrases->GetPhrase( "Negative" ) );
	AddStatement( say );
}

void BotChatterInterface::GoingToPlantTheBomb( Place place )
{
	CCSBotManager *ctrl = TheCSBots();
	if ( ctrl->IsRoundOver() )
		return;

	const float minInterval = 10.0f;
	if ( m_planInterval.IsLessThen( minInterval ) )
		return;

	m_planInterval.Reset();

	BotStatement *say = new BotStatement( this, REPORT_CRITICAL_EVENT, 10.0f );
	say->AppendPhrase( TheBotPhrases->GetPhrase( "GoingToPlantBomb" ) );
	say->SetPlace( place );
	say->AttachMeme( new BotFollowMeme );
	AddStatement( say );
}

void BotChatterInterface::PlantingTheBomb( Place place )
{
	CCSBotManager *ctrl = TheCSBots();
	if ( ctrl->IsRoundOver() )
		return;

	BotStatement *say = new BotStatement( this, REPORT_CRITICAL_EVENT, 10.0f );
	say->AppendPhrase( TheBotPhrases->GetPhrase( "PlantingBomb" ) );
	say->SetPlace( place );
	say->AttachMeme( new BotDefendHereMeme( &m_me->pev->origin ) );
	AddStatement( say );
}

void BotChatterInterface::TheyPickedUpTheBomb( void )
{
	CCSBotManager *ctrl = TheCSBots();
	if ( ctrl->IsRoundOver() )
		return;

	if ( !m_me->GetGameState()->IsBombLoose() )
		return;

	m_me->GetGameState()->UpdateBomber( &m_me->pev->origin );

	BotStatement *say = new BotStatement( this, REPORT_INFORMATION, 10.0f );
	say->AppendPhrase( TheBotPhrases->GetPhrase( "TheyPickedUpTheBomb" ) );
	say->AttachMeme( new BotBombStatusMeme( CSGameState::MOVING, &m_me->pev->origin ) );
	AddStatement( say );
}

void BotChatterInterface::SpottedBomber( CBasePlayer *bomber )
{
	if ( m_me->GetGameState()->IsBombMoving() )
	{
		const Vector *bomberPos = m_me->GetGameState()->GetBombPosition();
		const float closeRangeSq = 1000.0f * 1000.0f;
		if ( bomberPos && (bomber->pev->origin - *bomberPos).LengthSquared() < closeRangeSq )
			return;
	}

	m_me->GetGameState()->UpdateBomber( &bomber->pev->origin );

	BotStatement *say = new BotStatement( this, REPORT_INFORMATION, 10.0f );
	Place place = TheNavAreaGrid.GetPlace( &bomber->pev->origin );
	SayWhere( say, place );
	say->AppendPhrase( TheBotPhrases->GetPhrase( "SpottedBomber" ) );
	say->SetSubject( bomber->entindex() );
	say->AttachMeme( new BotBombStatusMeme( CSGameState::MOVING, &bomber->pev->origin ) );
	AddStatement( say );
}

void BotChatterInterface::SpottedLooseBomb( CBaseEntity *bomb )
{
	CCSBotManager *ctrl = TheCSBots();
	if ( ctrl->IsRoundOver() )
		return;

	if ( m_me->GetGameState()->IsBombLoose() )
		return;

	m_me->GetGameState()->UpdateLooseBomb( &bomb->pev->origin );
	if ( !m_spottedLooseBombTimer.IsElapsed() )
		return;

	m_spottedLooseBombTimer.Start( 10.0f );

	BotStatement *say = new BotStatement( this, REPORT_INFORMATION, 10.0f );
	Place place = TheNavAreaGrid.GetPlace( &bomb->pev->origin );
	SayWhere( say, place );
	say->AppendPhrase( TheBotPhrases->GetPhrase( "SpottedLooseBomb" ) );
	if ( ctrl->GetLooseBomb() )
		say->AttachMeme( new BotBombStatusMeme( CSGameState::LOOSE, &bomb->pev->origin ) );
	AddStatement( say );
}

void BotChatterInterface::GuardingLooseBomb( CBaseEntity *bomb )
{
	CCSBotManager *ctrl = TheCSBots();
	if ( ctrl->IsRoundOver() )
		return;

	m_me->GetGameState()->UpdateLooseBomb( &bomb->pev->origin );

	BotStatement *say = new BotStatement( this, REPORT_INFORMATION, 10.0f );
	Place place = TheNavAreaGrid.GetPlace( &bomb->pev->origin );
	SayWhere( say, place );
	say->AppendPhrase( TheBotPhrases->GetPhrase( "GuardingLooseBomb" ) );
	if ( ctrl->GetLooseBomb() )
		say->AttachMeme( new BotBombStatusMeme( CSGameState::LOOSE, &bomb->pev->origin ) );
	AddStatement( say );
}

void BotChatterInterface::RequestBombLocation( void )
{
	if ( m_requestedBombLocation )
		return;

	m_requestedBombLocation = true;

	BotStatement *say = new BotStatement( this, REPORT_REQUEST_INFORMATION, 10.0f );
	say->AppendPhrase( TheBotPhrases->GetPhrase( "WhereIsTheBomb" ) );
	say->AttachMeme( new BotWhereBombMeme );
	AddStatement( say );
}

void BotChatterInterface::BombsiteClear( int zoneIndex )
{
	CCSBotManager *ctrl = TheCSBots();
	const CCSBotManager::Zone *zone = ctrl->GetZone( zoneIndex );
	if ( !zone )
		return;

	BotStatement *say = new BotStatement( this, REPORT_INFORMATION, 10.0f );
	SayWhere( say, TheNavAreaGrid.GetPlace( &zone->m_center ) );
	say->AppendPhrase( TheBotPhrases->GetPhrase( "BombsiteClear" ) );
	say->AttachMeme( new BotBombsiteStatusMeme( zoneIndex, BotBombsiteStatusMeme::CLEAR ) );
	AddStatement( say );
}

void BotChatterInterface::FoundPlantedBomb( int zoneIndex )
{
	CCSBotManager *ctrl = TheCSBots();
	const CCSBotManager::Zone *zone = ctrl->GetZone( zoneIndex );
	if ( !zone )
		return;

	BotStatement *say = new BotStatement( this, REPORT_INFORMATION, 3.0f );
	say->AppendPhrase( TheBotPhrases->GetPhrase( "PlantedBombPlace" ) );
	say->SetPlace( TheNavAreaGrid.GetPlace( &zone->m_center ) );
	say->AttachMeme( new BotBombsiteStatusMeme( zoneIndex, BotBombsiteStatusMeme::PLANTED ) );
	AddStatement( say );
}

void BotChatterInterface::Scared( void )
{
	const float minInterval = 10.0f;
	if ( m_scaredInterval.IsLessThen( minInterval ) )
		return;

	m_scaredInterval.Reset();

	BotStatement *say = new BotStatement( this, REPORT_EMOTE, 1.0f );
	say->AppendPhrase( TheBotPhrases->GetPhrase( "ScaredEmote" ) );
	say->AddCondition( BotStatement::IS_IN_COMBAT );
	AddStatement( say );
}

void BotChatterInterface::CelebrateWin( void )
{
	BotStatement *say = new BotStatement( this, REPORT_EMOTE, 15.0f );
	say->SetStartTime( gpGlobals->time + RANDOM_FLOAT( 2.0f, 5.0f ) );

	const float quickRound = 45.0f;
	CCSBotManager *ctrl = TheCSBots();

	if ( !m_me->GetFriendsRemaining() )
	{
		if ( ctrl->GetElapsedRoundTime() < quickRound )
			say->AppendPhrase( TheBotPhrases->GetPhrase( "WonRoundQuickly" ) );
		else if ( RANDOM_FLOAT( 0, 100 ) < 33.3f )
			say->AppendPhrase( TheBotPhrases->GetPhrase( "LastManStanding" ) );
	}
	else
	{
		if ( ctrl->GetElapsedRoundTime() < quickRound )
		{
			if ( RANDOM_FLOAT( 0, 100 ) < 33.3f )
				say->AppendPhrase( TheBotPhrases->GetPhrase( "WonRoundQuickly" ) );
		}
		else if ( RANDOM_FLOAT( 0, 100 ) < 10.0f )
		{
			say->AppendPhrase( TheBotPhrases->GetPhrase( "WonRound" ) );
		}
	}

	AddStatement( say );
}

void BotChatterInterface::AnnouncePlan( const char *phraseName, Place place )
{
	CCSBotManager *ctrl = TheCSBots();
	if ( ctrl->IsRoundOver() )
		return;

	BotStatement *say = new BotStatement( this, REPORT_MY_PLAN, 10.0f );
	say->AppendPhrase( TheBotPhrases->GetPhrase( phraseName ) );
	say->SetPlace( place );
	say->SetStartTime( ctrl->GetRoundStartTime() + RANDOM_FLOAT( 2.0f, 3.0f ) );
	AddStatement( say );
}

void BotChatterInterface::GuardingHostages( Place place, bool isPlan )
{
	CCSBotManager *ctrl = TheCSBots();
	if ( ctrl->IsRoundOver() )
		return;

	const float minInterval = 20.0f;
	if ( m_planInterval.IsLessThen( minInterval ) )
		return;

	if ( isPlan )
		AnnouncePlan( "GoingToGuardHostages", place );
	else
		Say( "GuardingHostages" );
}

void BotChatterInterface::GuardingHostageEscapeZone( bool isPlan )
{
	CCSBotManager *ctrl = TheCSBots();
	if ( ctrl->IsRoundOver() )
		return;

	const float minInterval = 20.0f;
	if ( m_planInterval.IsLessThen( minInterval ) )
		return;

	if ( isPlan )
		AnnouncePlan( "GoingToGuardHostageEscapeZone", UNDEFINED_PLACE );
	else
		Say( "GuardingHostageEscapeZone" );
}

void BotChatterInterface::HostagesBeingTaken( void )
{
	CCSBotManager *ctrl = TheCSBots();
	if ( ctrl->IsRoundOver() )
		return;

	BotStatement *say = new BotStatement( this, REPORT_INFORMATION, 3.0f );
	say->AppendPhrase( TheBotPhrases->GetPhrase( "HostagesBeingTaken" ) );
	say->AttachMeme( new BotHostageBeingTakenMeme );
	AddStatement( say );
}

void BotChatterInterface::HostagesTaken( void )
{
	CCSBotManager *ctrl = TheCSBots();
	if ( ctrl->IsRoundOver() )
		return;

	BotStatement *say = new BotStatement( this, REPORT_INFORMATION, 3.0f );
	say->AppendPhrase( TheBotPhrases->GetPhrase( "HostagesTaken" ) );
	AddStatement( say );
}

void BotChatterInterface::TalkingToHostages( void )
{
}

void BotChatterInterface::EscortingHostages( void )
{
	CCSBotManager *ctrl = TheCSBots();
	if ( ctrl->IsRoundOver() )
		return;

	if ( !m_escortingHostageTimer.IsElapsed() )
		return;
	m_escortingHostageTimer.Start( 10.0f );

	BotStatement *say = new BotStatement( this, REPORT_MY_PLAN, 5.0f );
	say->AppendPhrase( TheBotPhrases->GetPhrase( "EscortingHostages" ) );
	AddStatement( say );
}

void BotChatterInterface::HostageDown( void )
{
	CCSBotManager *ctrl = TheCSBots();
	if ( ctrl->IsRoundOver() )
		return;

	BotStatement *say = new BotStatement( this, REPORT_INFORMATION, 3.0f );
	say->AppendPhrase( TheBotPhrases->GetPhrase( "HostageDown" ) );
	AddStatement( say );
}

void BotChatterInterface::Encourage( const char *phraseName, float repeatInterval, float lifetime )
{
	if ( m_encourageTimer.IsElapsed() )
	{
		Say( phraseName, lifetime );
		m_encourageTimer.Start( repeatInterval );
	}
}

void BotChatterInterface::KilledFriend( void )
{
	BotStatement *say = new BotStatement( this, REPORT_KILLED_FRIEND, 2.0f );
	say->AppendPhrase( TheBotPhrases->GetPhrase( "KilledFriend" ) );
	say->SetStartTime( gpGlobals->time + RANDOM_FLOAT( 0.5f, 1.0f ) );
	AddStatement( say );
}

void BotChatterInterface::FriendlyFire( void )
{
	BotStatement *say = new BotStatement( this, REPORT_FRIENDLY_FIRE, 1.0f );
	say->AppendPhrase( TheBotPhrases->GetPhrase( "FriendlyFire" ) );
	say->SetStartTime( gpGlobals->time + RANDOM_FLOAT( 0.3f, 0.5f ) );
	AddStatement( say );
}
