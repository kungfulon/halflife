#ifndef HL_ENGINE_FILTER_H
#define HL_ENGINE_FILTER_H

typedef struct
{
	unsigned int mask;
	unsigned int compare;
	float banEndTime;
	float banTime;
} ipfilter_t;

typedef struct
{
	USERID_t userid;
	float banEndTime;
	float banTime;
} userfilter_t;

#endif // HL_ENGINE_FILTER_H
