#ifndef TUTORWINDOWMANAGER_H
#define TUTORWINDOWMANAGER_H

typedef struct cl_entity_s cl_entity_t;
class CTutorTextWindow;
class CTutorStateWindow;

enum CreateTutorWindowReturnType
{
	CREATETUTOR_LOWER_PRIORITY = 0,
	CREATETUTOR_REFRESH = 1,
	CREATETUTOR_NEWWINDOW = 2,
	CREATETUTOR_ERROR = 3,
};

class TutorWindowManager
{
protected:
	int m_hardwareMode;
	CTutorTextWindow *m_currentWindow;
	bool m_animating;
	int m_currentMessageID;
	cl_entity_t *m_currentLineEntity;
	int m_lineAttachedToThisMessageID;
	CTutorStateWindow *m_currentStateWindow;

public:
	TutorWindowManager( void );
	virtual ~TutorWindowManager( void );
	void NewTutorWindow(const wchar_t *, int, int, int);
	void NewTutorLine(int, int);
	void NewTutorState(const wchar_t *);
	void CloseTutorTextWindow( void );
	void Think(float);
	void CloseAllWindows( void );
	bool IsTutorTextWindowOpen( void ) const;
	void SetHardwareMode( int mode ) { m_hardwareMode = mode; }

protected:
	CreateTutorWindowReturnType CreateNewWindow(int);
	void PostWindowCreation(int);
	void DrawLineFromWindowToEntity( void );
	void InsertPlayerNames(wchar_t *, int);
};

#endif // TUTORWINDOWMANAGER_H
