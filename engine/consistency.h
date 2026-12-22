#ifndef HL_ENGINE_CONSISTENCY_H
#define HL_ENGINE_CONSISTENCY_H

#define MAX_CONSISTENCY 512

typedef struct consistency_s consistency_t;

struct consistency_s
{
	char *filename;
	int issound;
	int orig_index;
	int value;
	int check_type;
	float mins[3];
	float maxs[3];
};

#endif // HL_ENGINE_CONSISTENCY_H
