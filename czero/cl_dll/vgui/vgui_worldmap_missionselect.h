#ifndef VGUI_WORLDMAP_MISSIONSELECT_H
#define VGUI_WORLDMAP_MISSIONSELECT_H
#pragma once

#include "vgui_controls/Frame.h"
#include "vgui_controls/PanelMessageMap.h"

#ifndef vgui
namespace vgui = vgui2;
#endif

namespace vgui2 { class Label; class ImagePanel; class RadioButton; }
class CHighlightButton;

class CWorldMapMissionSelect : public vgui2::Frame
{
	DECLARE_CLASS_SIMPLE( CWorldMapMissionSelect, vgui::Frame );

public:
	CWorldMapMissionSelect( vgui2::Panel *parent );
	virtual ~CWorldMapMissionSelect();
	void Open( const char *missionName, const char *mapName );

protected:
	virtual void ApplySchemeSettings( vgui2::IScheme *pScheme );
	virtual void OnCommand( const char *command );
	virtual void PaintBackground();

private:
	const char *GetClassPage( const char *className );

	class DataPanel : public vgui2::EditablePanel
	{
		DECLARE_CLASS_SIMPLE( DataPanel, vgui::EditablePanel );
	public:
		DataPanel( vgui2::Panel *parent, const char *panelName );
		virtual void ApplySchemeSettings( vgui2::IScheme *pScheme );

	private:
		const char *GetClassPage( const char *className );
		vgui2::Label *m_pMissionTitle;
		vgui2::Label *m_pMissionTime;
		vgui2::Label *m_pMissionLocation;
		vgui2::Label *m_pMissionOrganization;
		vgui2::Label *m_pMissionOverview;
		vgui2::Label *m_pMissionObjective;
	};

	char m_szMapName[64];
	DataPanel *m_pInfoPanel;
	vgui2::ImagePanel *m_pWorldMapImage00;
	vgui2::ImagePanel *m_pWorldMapImage10;
	vgui2::ImagePanel *m_pWorldMapImage20;
	vgui2::ImagePanel *m_pWorldMapImage01;
	vgui2::ImagePanel *m_pWorldMapImage11;
	vgui2::ImagePanel *m_pWorldMapImage21;
	vgui2::RadioButton *m_pEasyButton;
	vgui2::RadioButton *m_pNormalButton;
	vgui2::RadioButton *m_pHardButton;
	CHighlightButton *m_pOkayButton;
	CHighlightButton *m_pCancelButton;
	vgui2::Label *m_pMissionLabel;
	vgui2::Label *m_pLocaleLabel;
	vgui2::Label *m_pTimeLabel;
	vgui2::Label *m_pOrganizationLabel;
	vgui2::Label *m_pOverviewLabel;
	vgui2::Label *m_pObjectiveLabel;

	struct bimage_t
	{
		int imageID;
		int width, height;
	};
	bimage_t m_ImageID[2][3];
};

#endif // VGUI_WORLDMAP_MISSIONSELECT_H
