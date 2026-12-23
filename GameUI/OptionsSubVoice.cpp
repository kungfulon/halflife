#include "OptionsSubVoice.h"
#include "CvarSlider.h"
#include "CvarToggleCheckButton.h"
#include "EngineInterface.h"
#include "vgui_controls/CheckButton.h"
#include "vgui_controls/ImagePanel.h"
#include "vgui_controls/Button.h"
#include "vgui_controls/Label.h"
#include "vgui_controls/Slider.h"
#include "vgui/KeyValues.h"
#include <string.h>
#include "../common/stricmp.h"

using namespace vgui2;

void COptionsSubVoice::OnCommand( const char *command )
{
	if ( !stricmp( command, "TestMicrophone" ) )
	{
		if ( m_bVoiceOn ) EndTestMicrophone();
		else StartTestMicrophone();
	}
	else Panel::OnCommand( command );
}

void COptionsSubVoice::OnPageHide()
{
	if ( m_bVoiceOn ) EndTestMicrophone();
	PropertyPage::OnPageHide();
}

void COptionsSubVoice::OnThink()
{
	Panel::OnThink();
	if ( m_bVoiceOn )
	{
		int nValue = m_pVoiceTweak->GetSpeakingVolume();
		int width = GetProportionalScaledValue( 160 * nValue / 32768 );
		int incrementScaled = GetProportionalScaledValue( 8 );
		int onePixelScaled = GetProportionalScaledValue( 1 );
		width = ( width + ( incrementScaled - onePixelScaled ) ) / incrementScaled * incrementScaled;
		int wide, tall;
		m_pMicMeter2->GetSize( wide, tall );
		m_pMicMeter2->SetSize( width, tall );
		m_pMicMeter2->Repaint();
	}
}

COptionsSubVoice::COptionsSubVoice( Panel *parent )
	: PropertyPage( parent, NULL, true )
{
	m_pVoiceTweak = engine->pVoiceTweak;
	m_pMicMeter = new ImagePanel( this, "MicMeter" );
	m_pMicMeter2 = new ImagePanel( this, "MicMeter2" );
	m_pReceiveSliderLabel = new Label( this, "ReceiveLabel", "#GameUI_VoiceReceiveVolume" );
	m_pReceiveVolume = new CCvarSlider( this, "VoiceReceive", "#GameUI_ReceiveVolume", 0.0f, 1.0f, "voice_scale", false );
	m_pMicrophoneSliderLabel = new Label( this, "MicrophoneLabel", "#GameUI_VoiceTransmitVolume" );
	m_pMicrophoneVolume = new Slider( this, "VoiceVolume" );
	m_pMicrophoneVolume->Slider::SetRange( 0, 100 );
	m_pMicrophoneVolume->AddActionSignalTarget( this );
	m_pVoiceEnableCheckButton = new CCvarToggleCheckButton( this, "voice_modenable", "#GameUI_EnableVoice", "voice_modenable" );
	m_pMicBoost = new CheckButton( this, "MicBoost", "#GameUI_BoostMicrophone" );
	m_pMicBoost->Panel::AddActionSignalTarget( this );
	m_pTestMicrophoneButton = new Button( this, "TestMicrophone", "#GameUI_TestMicrophone" );
	EditablePanel::LoadControlSettings( "Resource\\OptionsSubVoice.res", NULL );
	int micMeter2ImageWidth, micMeter2ImageHeight;
	m_pMicMeter2->GetImageSize( micMeter2ImageWidth, micMeter2ImageHeight );
	m_pMicMeter2->SetImageSize( GetProportionalScaledValue( micMeter2ImageWidth ), GetProportionalScaledValue( micMeter2ImageHeight ) );
	m_bVoiceOn = false;
	m_pMicMeter2->SetVisible( false );
	if ( m_pVoiceTweak ) OnResetData();
	else
	{
		m_pReceiveVolume->SetEnabled( false );
		m_pMicrophoneVolume->SetEnabled( false );
		m_pVoiceEnableCheckButton->SetEnabled( false );
		m_pMicBoost->SetEnabled( false );
		m_pTestMicrophoneButton->SetEnabled( false );
	}
}

COptionsSubVoice::~COptionsSubVoice()
{
	if ( m_bVoiceOn ) EndTestMicrophone();
}

void COptionsSubVoice::OnResetData()
{
	if ( !m_pVoiceTweak ) return;
	float micVolume = m_pVoiceTweak->GetControlFloat( MicrophoneVolume );
	m_pMicrophoneVolume->SetValue( (int)( micVolume * 100.0f ), true );
	m_nMicVolumeValue = m_pMicrophoneVolume->GetValue();
	float fMicBoost = m_pVoiceTweak->GetControlFloat( MicBoost );
	m_pMicBoost->SetSelected( fMicBoost != 0.0f );
	m_bMicBoostSelected = m_pMicBoost->IsSelected();
	m_pReceiveVolume->Reset();
	m_fReceiveVolume = m_pReceiveVolume->GetSliderValue();
	m_pVoiceEnableCheckButton->Reset();
}

void COptionsSubVoice::OnSliderMoved( int position )
{
	if ( m_pVoiceTweak && m_pMicrophoneVolume->GetValue() != m_nMicVolumeValue ) PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
}

void COptionsSubVoice::OnCheckButtonChecked( int state )
{
	if ( m_pVoiceTweak && m_pMicBoost->IsSelected() != m_bMicBoostSelected ) PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
}

void COptionsSubVoice::OnApplyChanges()
{
	if ( m_pVoiceTweak )
	{
		m_nMicVolumeValue = m_pMicrophoneVolume->GetValue();
		m_pVoiceTweak->SetControlFloat( MicrophoneVolume, m_nMicVolumeValue / 100.0f );
		m_bMicBoostSelected = m_pMicBoost->IsSelected();
		m_pVoiceTweak->SetControlFloat( MicBoost, m_bMicBoostSelected ? 1.0f : 0.0f );
		m_pReceiveVolume->ApplyChanges();
		m_fReceiveVolume = m_pReceiveVolume->GetSliderValue();
		m_pVoiceEnableCheckButton->ApplyChanges();
	}
}

void COptionsSubVoice::StartTestMicrophone()
{
	if ( m_pVoiceTweak && !m_bVoiceOn )
	{
		m_bVoiceOn = true;
		UseCurrentVoiceParameters();
		if ( m_pVoiceTweak->StartVoiceTweakMode() )
		{
			m_pTestMicrophoneButton->SetText( "#GameUI_StopTestMicrophone" );
			m_pReceiveVolume->SetEnabled( false );
			m_pMicrophoneVolume->SetEnabled( false );
			m_pVoiceEnableCheckButton->SetEnabled( false );
			m_pMicBoost->SetEnabled( false );
			m_pMicrophoneSliderLabel->SetEnabled( false );
			m_pReceiveSliderLabel->SetEnabled( false );
			m_pMicMeter2->SetVisible( true );
		}
		else
		{
			ResetVoiceParameters();
			m_bVoiceOn = false;
		}
	}
}

void COptionsSubVoice::UseCurrentVoiceParameters()
{
	int nVal = m_pMicrophoneVolume->GetValue();
	float val = nVal / 100.0f;
	m_pVoiceTweak->SetControlFloat( MicrophoneVolume, val );
	bool bSelected = m_pMicBoost->IsSelected();
	val = bSelected ? 1.0f : 0.0f;
	m_pVoiceTweak->SetControlFloat( MicBoost, val );
	m_nReceiveSliderValue = m_pReceiveVolume->GetValue();
	m_pReceiveVolume->ApplyChanges();
}

void COptionsSubVoice::ResetVoiceParameters()
{
	m_pVoiceTweak->SetControlFloat( MicrophoneVolume, m_nMicVolumeValue / 100.0f );
	m_pVoiceTweak->SetControlFloat( MicBoost, m_bMicBoostSelected ? 1.0f : 0.0f );
	engine->Cvar_SetValue( "voice_scale", m_fReceiveVolume );
	m_pReceiveVolume->Reset();
	m_pReceiveVolume->SetValue( m_nReceiveSliderValue, true );
}

void COptionsSubVoice::EndTestMicrophone()
{
	if ( m_pVoiceTweak && m_bVoiceOn )
	{
		m_pVoiceTweak->EndVoiceTweakMode();
		ResetVoiceParameters();
		m_pTestMicrophoneButton->SetText( "#GameUI_TestMicrophone" );
		m_bVoiceOn = false;
		m_pReceiveVolume->SetEnabled( true );
		m_pMicrophoneVolume->SetEnabled( true );
		m_pVoiceEnableCheckButton->SetEnabled( true );
		m_pMicBoost->SetEnabled( true );
		m_pMicrophoneSliderLabel->SetEnabled( true );
		m_pReceiveSliderLabel->SetEnabled( true );
		m_pMicMeter2->SetVisible( false );
	}
}





void COptionsSubVoice::OnControlModified() { PostActionSignal( new KeyValues( "ApplyButtonEnable" ) ); }


