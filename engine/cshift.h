#ifndef HL_ENGINE_CSHIFT_H
#define HL_ENGINE_CSHIFT_H


#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
	int destcolor[3];
	int percent;
} cshift_t;


extern cshift_t cshift_water;

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CSHIFT_H
