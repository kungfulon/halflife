#ifndef GAMEUI_SCRIPTOBJECT_H
#define GAMEUI_SCRIPTOBJECT_H
#ifdef _WIN32
#pragma once
#endif

#include "vgui_controls/Panel.h"
#include "FileSystem.h"

enum objtype_t
{
	O_BADTYPE = 0,
	O_BOOL = 1,
	O_NUMBER = 2,
	O_LIST = 3,
	O_STRING = 4,
};

typedef struct
{
	objtype_t type;
	char szDescription[32];
} objtypedesc_t;

extern objtypedesc_t objtypes[4];

class CPanelListPanel;
class CScriptObject;
namespace vgui2 { class Label; }

class CScriptListItem
{
public:
	char szItemText[128];
	char szValue[256];
	CScriptListItem * pNext;
	CScriptListItem(  );
	CScriptListItem( const char * arg1, const char * arg2 );
};

class CScriptObject : public vgui2::Panel
{
public:
	objtype_t type;
	char cvarname[64];
	char prompt[256];
	CScriptListItem * pListItems;
	float fMin;
	float fMax;
	char defValue[128];
	float fdefValue;
	char curValue[128];
	float fcurValue;
	bool bSetInfo;
	CScriptObject * pNext;
	void AddItem( CScriptListItem * arg1 );
	CScriptObject(  );
	virtual ~CScriptObject(  );
	bool ReadFromBuffer( char * * arg1 );
	void WriteToConfig(  );
	void WriteToFile( FileHandle_t arg1 );
	void WriteToScriptFile( FileHandle_t arg1 );
	void SetCurValue( const char * arg1 );
	objtype_t GetType( char * arg1 );
};

class CDescription
{
public:
	CScriptObject * pObjList;
private:
	char * m_pszHintText;
	char * m_pszDescriptionType;
	CPanelListPanel * m_pListPanel;
public:
	CDescription( CPanelListPanel * arg1 );
	~CDescription(  );
	bool ReadFromBuffer( char * * arg1 );
	virtual bool InitFromFile( char * arg1 );
	void TransferCurrentValues( const char * arg1 );
	void AddObject( CScriptObject * arg1 );
	void WriteToConfig(  );
	void WriteToFile( FileHandle_t arg1 );
	void WriteToScriptFile( FileHandle_t arg1 );
	virtual void WriteScriptHeader( FileHandle_t arg1 ) = 0;
	virtual void WriteFileHeader( FileHandle_t arg1 ) = 0;
	void setDescription( const char * arg1 );
	void setHint( const char * arg1 );
	const char * GetDescription(  );
	const char * getHint() { return m_pszHintText; }
};

class mpcontrol_t : public vgui2::Panel
{
public:
	objtype_t type;
	vgui2::Panel * pControl;
	vgui2::Label * pPrompt;
	CScriptObject * pScrObj;
	mpcontrol_t * next;
	mpcontrol_t( vgui2::Panel * arg1, const char * arg2 );
	virtual void OnSizeChanged( int arg1, int arg2 );
};

void StripFloatTrailingZeros( char *str );
void UTIL_StripInvalidCharacters( char *str );
void FixupString( char *str );


class CInfoDescription : public CDescription
{
public:
	CInfoDescription( CPanelListPanel *panel );
	virtual void WriteScriptHeader( FileHandle_t fp );
	virtual void WriteFileHeader( FileHandle_t fp );
	virtual bool InitFromFile( char *pszFileName );
};

#endif // GAMEUI_SCRIPTOBJECT_H
