#ifndef Z_MATERIALS_H
#define Z_MATERIALS_H

#include "ev_hldm.h"

class CMaterial
{
public:
	CMaterial() : m_iIndex(0), pNext(NULL), pMaterial(NULL) {}

	int m_iIndex;
	char m_szName[64];
	CMaterial *pNext;
	materials_t *pMaterial;
};

class CMaterialFIO
{
public:
	void WriteToErrorFile(char *, char *, ...);
};

class CMaterialSystem
{
public:
	CMaterialSystem() : m_iElements(0), pFirst(NULL), pCurrent(NULL) {}
	bool AddMaterial(char *);
	void ClearMaterials();
	bool CheckMaterial(char *);
	materials_t *GetMaterialByIndex(int);
	int GetMaterialIndex(char *);
	void CopyMaterials(CMaterialSystem *);
	void FixTextureName(const char *, char *);
	int GetMaterialIndexAtPos(pmtrace_t *, float *, float *);
	bool ShouldLoad(char *);
	bool IsValidMaterialName(char *);
	bool LoadMaterial(char *);
	~CMaterialSystem() { ClearMaterials(); }

	int m_iElements;
	int m_iNewMaterials;
	CMaterial *pFirst;
	CMaterial *pCurrent;
	CMaterialFIO m_MatFIO;
};

void LoadLevelMaterials();
void MAT_FlushAndReload();
extern CMaterialSystem g_pMaterialSystem;
extern CMaterialSystem *g_pMaterialSystemPointer;

#endif // Z_MATERIALS_H
