#ifndef HL_ENGINE_DELTA_H
#define HL_ENGINE_DELTA_H

#include "engine_common.h"

#define DT_BYTE            (1 << 0)
#define DT_SHORT           (1 << 1)
#define DT_FLOAT           (1 << 2)
#define DT_INTEGER         (1 << 3)
#define DT_ANGLE           (1 << 4)
#define DT_TIMEWINDOW_8    (1 << 5)
#define DT_TIMEWINDOW_BIG  (1 << 6)
#define DT_STRING          (1 << 7)
#define DT_SIGNED          (1U << 31)
#define FDT_MARK           1

typedef struct delta_encoder_s delta_encoder_t;
typedef struct delta_s delta_t;
typedef struct delta_description_s delta_description_t;
typedef void (*encoder_t)(struct delta_s *, const unsigned char *, const unsigned char *);

typedef struct
{
	int sendcount;
	int receivedcount;
} delta_stats_t;

struct delta_description_s
{
	int fieldType;
	char fieldName[32];
	int fieldOffset;
	short fieldSize;
	int significant_bits;
	float premultiply;
	float postmultiply;
	short flags;
	delta_stats_t stats;
};

struct delta_s
{
	int dynamic;
	int fieldCount;
	char conditionalencodename[32];
	encoder_t conditionalencode;
	struct delta_description_s *pdd;
};

struct delta_encoder_s
{
	struct delta_encoder_s *next;
	char *name;
	encoder_t conditionalencode;
};

delta_description_t *DELTA_FindField( delta_t *pFields, const char *pszField );
int DELTA_FindFieldIndex( delta_t *pFields, const char *fieldname );
void DELTA_SetField( delta_t *pFields, const char *fieldname );
void DELTA_UnsetField( delta_t *pFields, const char *fieldname );
void DELTA_SetFieldByIndex( delta_t *pFields, int fieldNumber );
void DELTA_UnsetFieldByIndex( delta_t *pFields, int fieldNumber );
void DELTA_ClearFlags( delta_t *pFields );
int DELTA_CountSendFields( delta_t *pFields );
void DELTA_MarkSendFields( unsigned char *from, unsigned char *to, delta_t *pFields );
void DELTA_SetSendFlagBits( delta_t *pFields, int *bits, int *bytecount );
void DELTA_WriteMarkedFields( unsigned char *from, unsigned char *to, delta_t *pFields );
int _DELTA_WriteDelta( unsigned char *from, unsigned char *to, qboolean force, delta_t *pFields, void (*callback)(void), int sendfields );
void DELTA_AddEncoder( char *name, encoder_t conditionalencode );
void DELTA_ClearEncoders( void );
qboolean DELTA_ParseDescription( char *name, delta_t **ppdesc, char *pstream );
void DELTA_RegisterDescription( char *name );
void DELTA_ClearRegistrations( void );
void DELTA_ClearStats( delta_t *p );
void DELTA_ClearStats_f( void );
void DELTA_PrintStats( char *name, delta_t *p );
void DELTA_DumpStats_f( void );

#ifdef __cplusplus
extern "C" {
#endif

delta_t *SV_LookupDelta( char *name );
void COM_NormalizeAngles( vec_t *angles );
void DELTA_Init( void );
void DELTA_Shutdown( void );
int DELTA_WriteDelta(unsigned char *from, unsigned char *to, qboolean force, delta_t *pFields, void (*callback)());
int DELTA_ParseDelta( unsigned char *from, unsigned char *to, delta_t *pFields, int nBufSize );
int DELTA_CheckDelta( unsigned char *from, unsigned char *to, delta_t *pFields );
qboolean DELTA_Load( char *name, delta_t **ppdesc, char *pszFile );
void DELTA_FreeDescription( delta_t **ppdesc );
int DELTA_TestDelta( unsigned char *from, unsigned char *to, delta_t *pFields );
delta_t **DELTA_LookupRegistration( char *name );
encoder_t DELTA_LookupEncoder( char *name );
extern delta_t g_MetaDelta;
extern delta_t *g_peventdelta;

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_DELTA_H
