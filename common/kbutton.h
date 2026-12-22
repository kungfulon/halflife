#ifndef HL_ENGINE_KBUTTON_H
#define HL_ENGINE_KBUTTON_H

typedef struct kbutton_s kbutton_t;

struct kbutton_s
{
	int down[2];
	int state;
};

#endif // HL_ENGINE_KBUTTON_H
