#ifndef HL_ENGINE_INST_BASELINE_H
#define HL_ENGINE_INST_BASELINE_H

typedef struct extra_baselines_s extra_baselines_t;

struct extra_baselines_s
{
	int number;
	int classname[64];
	entity_state_t baseline[64];
};

#endif // HL_ENGINE_INST_BASELINE_H
