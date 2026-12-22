#ifndef HL_ENGINE_USERID_H
#define HL_ENGINE_USERID_H

#define AUTH_IDTYPE_STEAM 1
#define AUTH_IDTYPE_VALVE 2
#define AUTH_IDTYPE_LOCAL 3

typedef struct USERID_s USERID_t;

struct USERID_s
{
	int idtype;
	uint64 m_SteamID;
	unsigned int clientip;
};

#endif // HL_ENGINE_USERID_H
