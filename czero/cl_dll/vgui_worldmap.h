#ifndef VGUI_WORLDMAP_H
#define VGUI_WORLDMAP_H
#pragma once

#include "vgui_controls/Frame.h"
#include "vgui/hl_base/mouseoverpanelbutton.h"
#include "vgui_controls/PanelMessageMap.h"

#ifndef vgui
namespace vgui = vgui2;
#endif

namespace vgui2 { class ImageList; class Label; }
class CHighlightButton;
class CWorldMapMissionSelect;

class CWorldMap : public vgui2::Frame
{
	DECLARE_CLASS_SIMPLE( CWorldMap, vgui::Frame );

public:
	CWorldMap( vgui2::Panel *parent );
	virtual ~CWorldMap();
	void Open();
	virtual vgui2::Panel *CreateControlByName( const char *controlName );
	void UnlockMission( const char *mapName );
	void LockMission( const char *mapName );
	void CurrentMission( const char *mapName );

	enum MissionType_E
	{
		MISSION_UNLOCKED,
		MISSION_CURRENT,
		MISSION_LOCKED
	};
	MissionType_E GetMissionStatus( const char *mapName );

protected:
	virtual void ApplySchemeSettings( vgui2::IScheme *pScheme );
	virtual void OnCommand( const char *command );
	virtual void PaintBackground();

private:
	void MissionStatusHelper( const char *mapName, MissionType_E status );

	class ClassHelperPanel : public vgui2::EditablePanel
	{
	public:
		ClassHelperPanel( vgui2::Panel *parent, const char *panelName );
		void SetMissionStatus( MissionType_E status );
		virtual void PerformLayout();
		virtual void ApplySchemeSettings( vgui2::IScheme *pScheme );

	private:
		const char *GetClassPage( const char *className );
		vgui2::Label *m_pMissionTitle;
		vgui2::Label *m_pMissionOverview;
		MissionType_E m_Status;
	};

	class CMissionButton : public MouseOverPanelButton
	{
	public:
		CMissionButton( vgui2::Panel *parent, const char *name, vgui2::Panel *helper );
		virtual ~CMissionButton() {}

		virtual void PerformLayout();
		virtual void ApplySettings( KeyValues *resourceData );
		virtual void ApplySchemeSettings( vgui2::IScheme *pScheme );
		virtual void DrawFocusBorder( int tx0, int ty0, int tx1, int ty1 ) {}
		void SetMissionStatus( MissionType_E status );
		MissionType_E GetMissionStatus();
		const char *GetMapName();
		const char *GetMissionName();

	private:
		virtual void Paint();
		vgui2::ImageList *m_pMissionImageList;
		ClassHelperPanel *m_pHelperPanel;
		char m_sMapName[32];
		MissionType_E m_Status;
	};

	vgui2::Panel *m_pPanel;
	vgui2::Label *m_pMissionLabel;
	CHighlightButton *m_pResumeButton;
	CWorldMapMissionSelect *m_pMissionSelect;

	struct bimage_t
	{
		int imageID;
		int width, height;
	};
	bimage_t m_ImageID[2][3];
};

#endif // VGUI_WORLDMAP_H
