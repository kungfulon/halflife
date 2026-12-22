#ifndef HL_ENGINE_USERMSG_H
#define HL_ENGINE_USERMSG_H

typedef struct _UserMsg UserMsg;

struct _UserMsg
{
	int iMsg;
	int iSize;
	char szName[16];
	struct _UserMsg *next;
	pfnUserMsgHook pfn;
};

#endif // HL_ENGINE_USERMSG_H
