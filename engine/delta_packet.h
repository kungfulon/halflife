#ifndef HL_ENGINE_DELTA_PACKET_H
#define HL_ENGINE_DELTA_PACKET_H

typedef struct
{
	int num_entities;
	unsigned char flags[128];
	struct entity_state_s *entities;
} packet_entities_t;

#if defined( HW_ENGINE ) && !defined( HL_ENGINE_CORE_ONLY )
#ifdef __cplusplus
extern "C" {
#endif
#define MAX_PACKET_ENTITIES 1024
extern int CL_UPDATE_BACKUP;
extern int CL_UPDATE_MASK;
#ifdef __cplusplus
}
#endif
#endif

#endif // HL_ENGINE_DELTA_PACKET_H
