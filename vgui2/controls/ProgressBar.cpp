#include "vgui_controls/ProgressBar.h"
#include "vgui_controls/Controls.h"
#include "vgui/IScheme.h"
#include "vgui/ISurface.h"
#include "vgui/ILocalize.h"
#include "vgui/KeyValues.h"
#include <stdio.h>
#include <string.h>

using namespace vgui2;

ProgressBar::ProgressBar( Panel *parent, const char *panelName )
	: Panel( parent, panelName )
{
	_progress = 0.0f;
	m_pszDialogVar = NULL;
	SetSegmentInfo( GetProportionalScaledValue( 4 ), GetProportionalScaledValue( 8 ) );
	SetBarInset( GetProportionalScaledValue( 4 ) );
}

ProgressBar::~ProgressBar()
{
	delete [] m_pszDialogVar;
}

void ProgressBar::SetSegmentInfo( int gap, int width )
{
	_segmentGap = gap;
	_segmentWide = width;
}

void ProgressBar::PaintBackground()
{
	int wide, tall;
	GetSize( wide, tall );
	surface()->DrawSetColor( GetBgColor() );
	surface()->DrawFilledRect( 0, 0, wide, tall );
	int segmentTotal = wide / ( _segmentGap + _segmentWide );
	int segmentsDrawn = (int)( segmentTotal * _progress );
	surface()->DrawSetColor( GetFgColor() );
	int x = 0, y = m_iBarInset;
	for ( int i = 0; i < segmentsDrawn; ++i )
	{
		x += _segmentGap;
		surface()->DrawFilledRect( x, y, x + _segmentWide, y + tall - 2 * y );
		x += _segmentWide;
	}
}

void ProgressBar::SetProgress( float progress )
{
	if ( _progress != progress )
	{
		if ( progress < 0.0f ) progress = 0.0f;
		if ( progress > 1.0f ) progress = 1.0f;
		_progress = progress;
		Repaint();
	}
}

float ProgressBar::GetProgress()
{
	return _progress;
}

void ProgressBar::ApplySchemeSettings( IScheme *pScheme )
{
	Panel::ApplySchemeSettings( pScheme );
	SetFgColor( GetSchemeColor( "BrightControlText", pScheme ) );
	SetBgColor( GetSchemeColor( "WindowBgColor", pScheme ) );
	SetBorder( pScheme->GetBorder( "ButtonDepressedBorder" ) );
}

bool ProgressBar::ConstructTimeRemainingString( wchar_t *output, int outputBufferSizeInBytes,
	float startTime, float currentTime, float currentProgress, float lastProgressUpdateTime,
	bool addRemainingSuffix )
{
	output[0] = 0;
	float timeElapsed = lastProgressUpdateTime - startTime;
	float totalTime = timeElapsed / currentProgress;
	int secondsRemaining = (int)( totalTime - timeElapsed );
	if ( currentTime > lastProgressUpdateTime )
	{
		float progressRate = currentProgress / timeElapsed;
		float extrapolatedProgress = progressRate * ( currentTime - startTime );
		float extrapolatedTotalTime = ( currentTime - startTime ) / extrapolatedProgress;
		secondsRemaining = (int)( extrapolatedTotalTime - timeElapsed );
	}
	if ( !secondsRemaining && totalTime - timeElapsed > 0.0f ) secondsRemaining = 1;
	int minutesRemaining = 0;
	while ( secondsRemaining > 59 )
	{
		secondsRemaining -= 60;
		++minutesRemaining;
	}
	char minutesBuf[16], secondsBuf[16];
	sprintf( minutesBuf, "%d", minutesRemaining );
	sprintf( secondsBuf, "%d", secondsRemaining );
	if ( minutesRemaining > 0 )
	{
		wchar_t unicodeMinutes[16], unicodeSeconds[16];
		localize()->ConvertANSIToUnicode( minutesBuf, unicodeMinutes, sizeof( unicodeMinutes ) );
		localize()->ConvertANSIToUnicode( secondsBuf, unicodeSeconds, sizeof( unicodeSeconds ) );
		const char *unlocalizedString;
		if ( minutesRemaining == 1 && secondsRemaining == 1 )
		{
			unlocalizedString = "#vgui_TimeLeftMinuteSecond";
		}
		else if ( minutesRemaining == 1 )
		{
			unlocalizedString = "#vgui_TimeLeftMinuteSeconds";
		}
		else
		{
			unlocalizedString = "#vgui_TimeLeftMinutesSeconds";
			if ( secondsRemaining == 1 )
			{
				unlocalizedString = "#vgui_TimeLeftMinutesSecond";
			}
		}
		char unlocString[64];
		strcpy( unlocString, unlocalizedString );
		if ( addRemainingSuffix ) strcat( unlocString, "Remaining" );
		localize()->ConstructString( output, outputBufferSizeInBytes, localize()->Find( unlocString ), 2, unicodeMinutes, unicodeSeconds );
		return true;
	}
	if ( secondsRemaining > 0 )
	{
		wchar_t unicodeSeconds[16];
		localize()->ConvertANSIToUnicode( secondsBuf, unicodeSeconds, sizeof( unicodeSeconds ) );
		const char *unlocalizedString = "#vgui_TimeLeftSeconds";
		if ( secondsRemaining == 1 )
		{
			unlocalizedString = "#vgui_TimeLeftSecond";
		}
		char unlocString[64];
		strcpy( unlocString, unlocalizedString );
		if ( addRemainingSuffix ) strcat( unlocString, "Remaining" );
		localize()->ConstructString( output, outputBufferSizeInBytes, localize()->Find( unlocString ), 1, unicodeSeconds );
		return true;
	}
	return false;
}

void ProgressBar::SetBarInset( int pixels )
{
	m_iBarInset = pixels;
}

int ProgressBar::GetBarInset()
{
	return m_iBarInset;
}

void ProgressBar::ApplySettings( KeyValues *inResourceData )
{
	_progress = inResourceData->GetFloat( "progress", 0.0f );
	const char *dialogVar = inResourceData->GetString( "variable", "" );
	if ( dialogVar && dialogVar[0] )
	{
		m_pszDialogVar = new char[strlen( dialogVar ) + 1];
		strcpy( m_pszDialogVar, dialogVar );
	}
	Panel::ApplySettings( inResourceData );
}

void ProgressBar::GetSettings( KeyValues *outResourceData )
{
	Panel::GetSettings( outResourceData );
	outResourceData->SetFloat( "progress", _progress );
	if ( m_pszDialogVar ) outResourceData->SetString( "variable", m_pszDialogVar );
}

const char *ProgressBar::GetDescription()
{
	static char buf[1024];
	snprintf( buf, sizeof( buf ), "%s, string progress, string variable", Panel::GetDescription() );
	return buf;
}

void ProgressBar::OnDialogVariablesChanged( KeyValues *dialogVariables )
{
	if ( m_pszDialogVar )
	{
		int val = dialogVariables->GetInt( m_pszDialogVar, -1 );
		if ( val >= 0.0f ) SetProgress( val / 100.0f );
	}
}
