#ifndef HL_ENGINE_CMD_INTERNAL_H
#define HL_ENGINE_CMD_INTERNAL_H

#include "cmd.h"

#ifdef __cplusplus
extern "C" {
#endif

void Cmd_CmdList_f( void );
void Cmd_AddHUDCommand( char *cmd_name, xcommand_t function );
void Cmd_AddGameCommand( char *cmd_name, xcommand_t function );
void Cmd_AddWrapperCommand( char *cmd_name, xcommand_t function );
void Cmd_RemoveHudCmds( void );
void Cmd_RemoveWrapperCmds( void );
cmd_function_t *Cmd_FindCmd( char *cmd_name );
char *Cmd_CompleteCommand( char *search, int forward );
int Cmd_CheckParm( char *parm );

#ifdef __cplusplus
}
#endif

#endif // HL_ENGINE_CMD_INTERNAL_H
