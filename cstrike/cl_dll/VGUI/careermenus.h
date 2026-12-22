#ifndef VGUI_CAREERMENUS_H
#define VGUI_CAREERMENUS_H

class ICareerTask;
namespace vgui2 { class Label; }

enum
{
	MENU_CLASS_T = 26,
	MENU_CLASS_CT = 27,
	MENU_EQUIPMENT = 34,
	MENU_CAREER_ROUND_END = 35,
	MENU_CAREER_MATCH_END = 36,
	MENU_CREDITS = 37,
	MENU_COUNT = 40
};

void ShowCareerMatchEndMenu( int ctWins, int tWins, int neededWins, int winBy, int roundResult );
void ShowCareerRoundEndMenu( int ctWins, int tWins, int neededWins, int winBy, int roundResult );
void ShowCreditsMenu( bool disconnectAfter );
void OnRoundEndMenuOpen( bool didWin );
void OnRoundEndMenuClose( bool stillPlaying );
wchar_t *GetTaskStatusString( ICareerTask *task );
void PopulateWinsAndLosses( bool playAsCT, vgui2::Label *pWinsLabel, vgui2::Label *pLossesLabel );

struct CareerMatchStatus
{
	int ctWins;
	int tWins;
	int neededWins;
	int winBy;
	int roundResult;
};

extern CareerMatchStatus TheCareerMatchStatus;

#endif // VGUI_CAREERMENUS_H
