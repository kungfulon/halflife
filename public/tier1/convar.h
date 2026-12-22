#ifndef TIER1_CONVAR_H
#define TIER1_CONVAR_H
#ifdef _WIN32
#pragma once
#endif

#include "utlvector.h"
#include <steam/steamtypes.h>
class ConCommandBase;
class ConVar;
class CValidator;
class CRemoteCmd;

#define FCVAR_UNREGISTERED 1
#define FCVAR_NEVER_AS_STRING 2
#define FCVAR_REPLICATED 4

const int k_cchMaxArg = 256;
const int k_cMaxArgs = 30;

// The accessor is opaque in this build. Only the first slot and its
// arguments survive in ConCommandBase::Init. The return value is unused.
class IConCommandBaseAccessor
{
public:
	virtual bool RegisterConCommandBase( ConCommandBase * ) = 0;
};
class ConCommandBaseMgr
{
	static bool g_bReplicatedReadOnly;

public:
	static void OneTimeInit( IConCommandBaseAccessor * );
	static void SetReplicatedReadOnly( bool state )
	{
		g_bReplicatedReadOnly = state;
	}
	static bool BReplicatedReadOnly()
	{
		return g_bReplicatedReadOnly;
	}
};
class ConParams
{
public:
	enum EPosition
	{
		PARM_HEAD,
		PARM_TAIL
	};

private:
	char m_rgchCmd[k_cchMaxArg];
	struct Entry_t
	{
		char m_rgchName[k_cchMaxArg];
	};
	CUtlVector<ConParams::Entry_t, CUtlMemory<ConParams::Entry_t>> m_VecArgs;

public:
	ConParams( void );
	void Set( const char * );
	void Set( const char *, const char *, const char *, const char *, const char * );
	void Set( const char *, const CUtlVector<char const *, CUtlMemory<char const *>> & );
	char *PchCmd( void );
	int CArgs( void );
	char *PchArg( int );
	int NArg( int );
	bool BVerifyArgCount( int );
	void AddParm( ConParams::EPosition, const char * );
};

typedef void ( *FnChangeCallback )( ConVar *, const char * );
typedef void ( *FnCommandCallback )( void *, ConParams & );
typedef void ( *FnRemoteCommandCallback )( void *, CRemoteCmd * );
typedef int ( *FnCommandCompletionCallback )( const char *, char ( * )[64] );
class ConCommandBase
{
	friend class ConCommandBaseMgr;
	friend class ConVar;

protected:
	ConCommandBase *m_pNext;

private:
	bool m_bRegistered;
	const char *m_pszName;
	const char *m_pszHelpString;
	uint64 m_nFlags;

protected:
	static ConCommandBase *s_pConCommandBases;
	static IConCommandBaseAccessor *s_pAccessor;

public:
	ConCommandBase( void );
	ConCommandBase( const char *, const char *, uint64 );
	virtual ~ConCommandBase( void );
	virtual bool IsCommand( void ) const;
	virtual bool IsBitSet( uint64 ) const;
	virtual void AddFlags( uint64 );
	virtual uint64 GetFlags( void ) const;
	virtual const char *GetName( void ) const;
	virtual const char *GetHelpText( void ) const;
	const ConCommandBase *GetNext( void ) const;
	void SetNext( ConCommandBase * );
	virtual bool IsRegistered( void ) const;
	static const ConCommandBase *GetCommands( void );
	static void AddToList( ConCommandBase * );
	static void RemoveFlaggedCommands( uint64 );
	static void RevertFlaggedCvars( uint64 );
	static const ConCommandBase *FindCommand( const char * );
	static void ValidateConCommands( CValidator & );

protected:
	virtual void Create( const char *, const char *, uint64 );
	virtual void Init( void );
	char *CopyString( const char * );
};
class ConCommand : public ConCommandBase
{
	FnCommandCallback m_fnCommandCallback;
	FnRemoteCommandCallback m_fnRemoteCommandCallback;
	FnCommandCompletionCallback m_fnCompletionCallback;
	bool m_bHasCompletionCallback;

public:
	ConCommand( void );
	ConCommand(
	    const char *, FnCommandCallback, const char *, uint64, FnCommandCompletionCallback, FnRemoteCommandCallback );
	virtual ~ConCommand( void );
	virtual bool IsCommand( void ) const;
	virtual int AutoCompleteSuggest( const char *, char ( * )[64] );
	virtual void SetCompletionFunc( FnCommandCompletionCallback );
	virtual bool CanAutoComplete( void );
	virtual void Dispatch( void *, ConParams & );
	FnRemoteCommandCallback GetRemoteCallback()
	{
		return m_fnRemoteCommandCallback;
	}

private:
	virtual void Create(
	    const char *, FnCommandCallback, const char *, uint64, FnCommandCompletionCallback, FnRemoteCommandCallback );
};
class ConVar : public ConCommandBase
{
	friend class CDefaultCvar;
	ConVar *m_pParent;
	const char *m_pszDefaultValue;
	char *m_pszString;
	int m_StringLength;
	float m_fValue;
	int m_nValue;
	bool m_bHasMin;
	float m_fMinVal;
	bool m_bHasMax;
	float m_fMaxVal;
	bool m_bReplicated;
	bool m_bLocked;
	FnChangeCallback m_fnChangeCallback;

public:
	ConVar( const char *, const char *, uint64 );
	ConVar( const char *, const char *, uint64, const char * );
	ConVar( const char *, const char *, uint64, const char *, bool, float, bool, float );
	ConVar( const char *, const char *, uint64, const char *, FnChangeCallback );
	ConVar( const char *, const char *, uint64, const char *, bool, float, bool, float, FnChangeCallback );
	virtual ~ConVar( void );
	virtual bool IsBitSet( uint64 ) const;
	virtual const char *GetHelpText( void ) const;
	virtual bool IsRegistered( void ) const;
	virtual const char *GetName( void ) const;
	virtual void AddFlags( uint64 );
	virtual bool IsCommand( void ) const;
	bool Locked( void );
	void SetLock( bool );
	void InstallChangeCallback( FnChangeCallback );
	float GetFloat() const
	{
		return m_pParent->m_fValue;
	}
	int GetInt() const
	{
		return m_pParent->m_nValue;
	}
	bool GetBool() const
	{
		return GetInt() != 0;
	}
	const char *GetString() const
	{
		if ( m_nFlags & FCVAR_NEVER_AS_STRING )
			return "FCVAR_NEVER_AS_STRING";
		return m_pParent->m_pszString ? m_pParent->m_pszString : "";
	}
	virtual void SetValue( const char * );
	virtual void SetValue( float );
	virtual void SetValue( int );
	void Revert( void );
	bool GetMin( float & ) const;
	bool GetMax( float & ) const;
	const char *GetDefault( void ) const;
	static void RevertAll( void );

private:
	virtual void InternalSetValue( const char * );
	virtual void InternalSetFloatValue( float );
	virtual void InternalSetIntValue( int );
	virtual bool ClampValue( float & );
	virtual void ChangeStringValue( const char * );
	virtual void Create(
	    const char *, const char *, uint64, const char *, bool, float, bool, float, FnChangeCallback );
	virtual void Init( void );
	virtual bool BReplicated()
	{
		return m_bReplicated;
	}
	virtual void SetReplicated()
	{
		m_bReplicated = true;
	}
};

#endif // TIER1_CONVAR_H
