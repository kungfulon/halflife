#ifndef GENERICITEM_H
#define GENERICITEM_H
#pragma once

class CGenericItem : public CBaseMonster
{
public:
	CGenericItem();
	virtual void KeyValue(KeyValueData *);
	virtual void Spawn();
	virtual void Precache();
	virtual int Save(CSave &);
	virtual int Restore(CRestore &);
	void EXPORT AnimateThink();
	virtual void Use(CBaseEntity *, CBaseEntity *, USE_TYPE, float);
	virtual void Restart();
	void EXPORT StartItem();

	static TYPEDESCRIPTION m_SaveData[];
	float m_lastTime;
	int m_iSequence;
	BOOL m_bCanSpawn;
	int m_iLightValue;
	BOOL m_bSetPVSDefault;
	BOOL m_removeOnUse;
	BOOL m_nopvs;
};

#endif // GENERICITEM_H
