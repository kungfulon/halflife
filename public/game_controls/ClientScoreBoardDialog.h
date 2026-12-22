#ifndef CLIENTSCOREBOARDDIALOG_H
#define CLIENTSCOREBOARDDIALOG_H

#include "game_controls/iscoreboardinterface.h"
#include "vgui_controls/Frame.h"
#include "vgui_controls/SectionedListPanel.h"

struct ScoreBoardTeamInfo : public VGuiLibraryTeamInfo_t
{
	bool already_drawn;
	bool scores_overriden;
	bool ownteam;
};

class CClientScoreBoardDialog : public vgui2::Frame, public IScoreBoardInterface
{
protected:
	int m_iNumTeams;
	vgui2::SectionedListPanel *m_pPlayerList;
	int m_iSectionId;
	int s_VoiceImage[5];
	int TrackerImage;
	ScoreBoardTeamInfo m_TeamInfo[5];
	ScoreBoardTeamInfo m_BlankTeamInfo;

private:
	int m_iPlayerIndexSymbol;
	int m_iDesiredHeight;

public:
	CClientScoreBoardDialog(vgui2::Panel *);
	virtual ~CClientScoreBoardDialog( void );
	virtual void Reset( void );
	virtual void Update(const char *, bool, bool);
	virtual void RebuildTeams(const char *, bool, bool);
	virtual void DeathMsg(int, int);
	virtual void MoveToFront( void ) { vgui2::Frame::MoveToFront(); }
	virtual bool IsVisible( void ) { return vgui2::Frame::IsVisible(); }
	virtual void SetVisible( bool state ) { vgui2::Frame::SetVisible( state ); }
	virtual void SetParent( vgui2::VPANEL parent ) { vgui2::Frame::SetParent( parent ); }
	virtual void SetMouseInputEnabled( bool state ) { vgui2::Frame::SetMouseInputEnabled( state ); }
	virtual void Activate(bool);
	virtual void SetTeamName(int, const char *);
	virtual void SetTeamDetails(int, int, int);
	virtual const char *GetTeamName(int);
	virtual VGuiLibraryTeamInfo_t GetPlayerTeamInfo(int);

protected:
	virtual bool GetPlayerScoreInfo(int, KeyValues *);
	virtual void InitScoreboardSections( void );
	virtual void UpdateTeamInfo( void );
	virtual void UpdatePlayerInfo( void );
	virtual Color GetTeamColor(int);
	virtual void AddHeader( void );
	virtual void AddSection(int, VGuiLibraryTeamInfo_t *);
	static bool StaticPlayerSortFunc(vgui2::SectionedListPanel *, int, int);
	virtual void ApplySchemeSettings(vgui2::IScheme *);
	int FindItemIDForPlayerIndex(int);
	void MoveLabelToFront(const char *);

private:
	void FillScoreBoard( void );
};

#endif // CLIENTSCOREBOARDDIALOG_H
