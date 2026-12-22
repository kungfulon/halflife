#ifndef MODINFO_H
#define MODINFO_H
#ifdef _WIN32
#pragma once
#endif

class KeyValues;

class CModInfo
{
public:
	CModInfo();
	~CModInfo();
	void FreeModInfo();
	void LoadCurrentGameInfo();
	void LoadGameInfoFromBuffer( const char *buffer, int bufferSize );
	const char *GetStartMap();
	const char *GetTrainMap();
	bool IsMultiplayerOnly();
	bool IsSinglePlayerOnly();
	bool BShowSimpleLoadingDialog();
	bool NoModels();
	bool NoHiModel();
	bool BShowAnimatedTitle();
	bool BHasHDBackground();
	const char *GetGameDescription();
	const char *GetFallbackDir();
	bool GetDetailedTexture();
	bool UseFallbackDirMaps();
	const char *GetMPFilter();

private:
	KeyValues *m_pModData;
};

CModInfo &ModInfo();

#endif // MODINFO_H
