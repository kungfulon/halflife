#ifndef HL_ENGINE_EVENT_H
#define HL_ENGINE_EVENT_H

struct event_s
{
	unsigned short index;
	const char *filename;
	int filesize;
	const char *pszScript;
};

#endif // HL_ENGINE_EVENT_H
