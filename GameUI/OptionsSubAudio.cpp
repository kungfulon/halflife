#include "OptionsSubAudio.h"
#include "CvarSlider.h"
#include "LabeledCommandComboBox.h"
#include "ModInfo.h"
#include "EngineInterface.h"
#include "vgui/KeyValues.h"

using namespace vgui2;

COptionsSubAudio::COptionsSubAudio( Panel *parent )
	: PropertyPage( parent, NULL, true )
{
	m_pSFXSlider = new CCvarSlider( this, "SFX Slider", "#GameUI_SoundEffectVolume", 0.0f, 2.0f, "volume", false );
	m_pHEVSlider = new CCvarSlider( this, "Suit Slider", "#GameUI_HEVSuitVolume", 0.0f, 2.0f, "suitvolume", false );
	m_pMP3Slider = new CCvarSlider( this, "MP3 Volume", "#GameUI_MP3Volume", 0.0f, 1.0f, "mp3volume", false );
	m_pSoundQualityCombo = new CLabeledCommandComboBox( this, "Sound Quality" );
	m_pSoundQualityCombo->CLabeledCommandComboBox::AddItem( "#GameUI_High", "hisound 1" );
	m_pSoundQualityCombo->AddItem( "#GameUI_Low", "hisound 0" );
	m_pSoundQualityCombo->SetInitialItem( engine->pfnGetCvarFloat( "hisound" ) == 0.0f );
	EditablePanel::LoadControlSettings( "Resource\\OptionsSubAudio.res", NULL );
	if ( ModInfo().IsMultiplayerOnly() )
	{
		Panel *child = FindChildByName( "suit label", false );
		if ( child ) child->SetVisible( false );
		child = FindChildByName( "Suit Slider", false );
		if ( child ) child->SetVisible( false );
	}
}

COptionsSubAudio::~COptionsSubAudio() {}

void COptionsSubAudio::OnResetData()
{
	m_pSFXSlider->Reset();
	m_pHEVSlider->Reset();
	m_pMP3Slider->Reset();
	m_pSoundQualityCombo->Reset();
}

void COptionsSubAudio::OnApplyChanges()
{
	m_pSFXSlider->ApplyChanges();
	m_pHEVSlider->ApplyChanges();
	m_pMP3Slider->ApplyChanges();
	m_pSoundQualityCombo->ApplyChanges();
}

void COptionsSubAudio::OnControlModified()
{
	PostActionSignal( new KeyValues( "ApplyButtonEnable" ) );
}
