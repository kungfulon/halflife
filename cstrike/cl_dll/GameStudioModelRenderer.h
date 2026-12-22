//========= Copyright © 1996-2002, Valve LLC, All rights reserved. ============
//
// Purpose: 
//
// $NoKeywords: $
//=============================================================================

#if !defined( GAMESTUDIOMODELRENDERER_H )
#define GAMESTUDIOMODELRENDERER_H
#if defined( _WIN32 )
#pragma once
#endif

enum BoneIndex
{
	BONE_HEAD = 0,
	BONE_PELVIS = 1,
	BONE_SPINE1 = 2,
	BONE_SPINE2 = 3,
	BONE_SPINE3 = 4,
	BONE_MAX = 5,
};

class CGameStudioModelRenderer : public CStudioModelRenderer
{
	int m_nPlayerGaitSequences[32];
	bool m_bLocal;
	int m_boneIndexCache[5];
	bool m_isBoneCacheValid;

public:
	CGameStudioModelRenderer( void );
	virtual void StudioSetupBones( void );
	virtual void StudioEstimateGait(entity_state_t *);
	virtual void StudioProcessGait(entity_state_t *);
	virtual int StudioDrawPlayer(int, entity_state_t *);
	virtual int _StudioDrawPlayer(int, entity_state_t *);
	virtual void StudioFxTransform(cl_entity_t *, float (*)[4]);
	virtual void StudioPlayerBlend(mstudioseqdesc_t *, int *, float *);
	virtual void CalculateYawBlend(entity_state_t *);
	virtual void CalculatePitchBlend(entity_state_t *);
	bool GetPlayerBoneWorldPosition(BoneIndex, Vector &);

private:
	void SavePlayerState(entity_state_t *);
	void SetupClientAnimation(entity_state_t *);
	void RestorePlayerState(entity_state_t *);
	mstudioanim_t *LookupAnimation(mstudioseqdesc_t *, int);
	void CachePlayerBoneIndices( void );
	int GetPlayerBoneIndex(BoneIndex);
};

extern CGameStudioModelRenderer g_StudioRenderer;

#endif // GAMESTUDIOMODELRENDERER_H
