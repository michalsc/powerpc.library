/* Automatically generated header (sfdc 1.13)! Do not edit! */

#ifndef CLIB_POWERPC_PROTOS_H
#define CLIB_POWERPC_PROTOS_H

/*
**   $VER: powerpc_protos.h 0.1.0 $Id: powerpc_lib.sfd 0.1.0 $
**
**   C prototypes. For use with 32 bit integers only.
**
**   Copyright (c) 2001 Amiga, Inc.
**       All Rights Reserved
*/

#include <exec/types.h>
#include <exec/ports.h>
#include <powerpc/powerpc.h>
#include <utility/tagitem.h>

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */


/* "powerpc.library" */
LONG RunPPC(struct PPCArgs* PPStruct);
LONG WaitForPPC(struct PPCArgs* PPStruct);
ULONG GetCPU();
void PowerDebugMode(ULONG debuglevel);
APTR AllocVec32(ULONG memsize, ULONG attributes);
void FreeVec32(APTR memblock);
void SPrintF68K(STRPTR Formatstring, APTR values);
void FreeXMsg(struct Message* myXMsg);
struct Message* AllocXMsg(ULONG bodysize, struct MsgPort* replyport);
void PutXMsg(struct MsgPort* MsgPortPPC, struct Message* message);
ULONG GetPPCState();
void SetCache68K(ULONG cacheflags, APTR start, ULONG length);
struct TaskPPC* myCreatePPCTask(struct TagItem* TagItems);
void myCausePPCInterrupt();


#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CLIB_POWERPC_PROTOS_H */
