#ifndef HL_ENGINE_CMD_H
#define HL_ENGINE_CMD_H

#include "engine_common.h"

#define CMD_FL_HUD             (1 << 0)
#define CMD_FL_GAME            (1 << 1)
#define CMD_FL_WRAPPER         (1 << 2)
#define CMD_FL_PRIVILEGED      (1 << 3)
#define CMD_FL_FILTERSTUFFTEXT (1 << 4)

typedef struct cmd_function_s cmd_function_t;
typedef void (*xcommand_t)(void);

struct cmd_function_s
{
	struct cmd_function_s *next;
	char *name;
	xcommand_t function;
	int flags;
};

typedef enum
{
	src_client = 0,
	src_command = 1,
} cmd_source_t;

#ifdef __cplusplus
extern "C" {
#endif

extern cmd_function_t *cmd_functions;
qboolean Cmd_CurrentCommandIsPrivileged( void );
void Cbuf_InsertTextLines( char *text );
void Cbuf_Init( void );
void Cbuf_AddText( char *text );
void Cbuf_AddFilteredText( char *text );
void Cbuf_InsertText( char *text );
void Cbuf_Execute( void );
extern cmd_source_t cmd_source;
void Cmd_Init( void );
void Cmd_Shutdown( void );
void Cmd_AddCommand( char *cmd_name, xcommand_t function );
void Cmd_AddCommandWithFlags( char *cmd_name, xcommand_t function, int flags );
void Cmd_RemoveGameCmds( void );
qboolean Cmd_Exists( char *cmd_name );
int Cmd_Argc( void );
char *Cmd_Argv( int arg );
char *Cmd_Args( void );
void Cmd_TokenizeString( char *text );
void Cmd_ExecuteString( char *text, cmd_source_t src );
void Cmd_ForwardToServer( void );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CMD_H
