#ifndef __LIBFUNC_H
#define __LIBFUNC_H

#pragma pack(push,2)
#include <exec/types.h>
#include <exec/nodes.h>
#include <exec/lists.h>
#include <devices/timer.h>
#include <utility/tagitem.h>
#include <powerpc/powerpc.h>
#include <powerpc/tasksPPC.h>
#pragma pack(pop)

#include "../src/msgframe.h"

void L_SPrintF(struct PPCBase *, STRPTR format_string, APTR args);
void L_AddHeadPPC(struct PPCBase *, struct List *list, struct Node *node);
void L_AddTailPPC(struct PPCBase *, struct List *list, struct Node *node);
void L_AddTimePPC(struct PPCBase *, struct timeval *dest, struct timeval *source);
void L_ChangeMMU(struct PPCBase *, ULONG);
LONG L_CmpTimePPC(struct PPCBase *, struct timeval *dest, struct timeval *source);
void L_CopyMemPPC(struct PPCBase *, void * source, void * dest, ULONG size);
void L_EnqueuePPC(struct PPCBase *, struct List *list, struct Node *node);
struct Node * L_FindNamePPC(struct PPCBase *, struct List *list, STRPTR name);
struct TagItem * L_FindTagItemPPC(struct PPCBase *base, ULONG tag, struct TagItem *tagList);
ULONG L_GetTagDataPPC(struct PPCBase *base, ULONG tag, ULONG defaultValue, struct TagItem *tagList);
void L_NewListdPPC(struct PPCBase *, struct List *list);
struct TagItem * L_NextTagItemPPC(struct PPCBase *, struct TagItem **tagList);
struct Node * L_RemHeadPPC(struct PPCBase *, struct List *list);
struct Node * L_RemTailPPC(struct PPCBase *, struct List *list);
void L_RemovePPC(struct PPCBase *, struct Node *node);
void L_SubTimePPC(struct PPCBase *, struct timeval *dest, struct timeval *source);
void L_InsertPPC(struct PPCBase *, struct List *list, struct Node *node, struct Node *pred);
void L_GetInfo(struct PPCBase *PowerPCBase, struct TagItem *tagList);
void L_GetHALInfo(struct PPCBase *PowerPCBase, struct TagItem *tagList);
ULONG L_Super(struct PPCBase *);
void L_User(struct PPCBase *, ULONG key);
void L_CauseInterrupt(struct PPCBase *PowerPCBase);
LONG L_Run68K(struct PPCBase *, struct PPCArgs* PPStruct);
ULONG L_Run68KLowLevel(struct PPCBase* PowerPCBase, ULONG Code, LONG Offset, 
                       ULONG a0, ULONG a1, ULONG d0, ULONG d1);
LONG L_AllocSignalPPC(struct PPCBase *PowerPCBase, LONG signum);
void L_FreeSignalPPC(struct PPCBase* PowerPCBase, LONG signum);
ULONG L_SetSignalPPC(struct PPCBase* PowerPCBase, ULONG signals, ULONG mask);
void L_SignalPPC(struct PPCBase* PowerPCBase, struct TaskPPC* task, ULONG signals);
void L_Signal68K(struct PPCBase* PowerPCBase, struct Task* task, ULONG signals);
LONG L_WaitFor68K(struct PPCBase* , struct PPCArgs* PPStruct);
APTR L_AllocVecPPC(struct PPCBase*, ULONG size, ULONG flags, ULONG align);
LONG L_FreeVecPPC(struct PPCBase*, APTR memblock);
void L_GetSysTimePPC(struct PPCBase*, struct timeval* timeval);
ULONG L_SnoopTask(struct PPCBase*, struct TagItem* taglist);
void L_EndSnoopTask(struct PPCBase*, ULONG id);
void L_FreeAllMem(struct PPCBase*);
APTR L_CreatePoolPPC(struct PPCBase*, ULONG flags, ULONG puddle_size, ULONG thres_size);
void L_DeletePoolPPC(struct PPCBase*, APTR poolheader);
APTR L_AllocPooledPPC(struct PPCBase*, APTR poolheader, ULONG size);
void L_FreePooledPPC(struct PPCBase*, APTR poolheader, APTR ptr, ULONG size);
void L_StartTask(struct PPCBase* PowerPCBase, struct MsgFrame* myFrame);
ULONG L_WaitPPC(struct PrivatePPCBase* PowerPCBase, ULONG signals);
LONG L_InitSemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC);
void L_ObtainSemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC);
struct SignalSemaphorePPC* L_FindSemaphorePPC(struct PrivatePPCBase* PowerPCBase, STRPTR name);
void L_ReleaseSemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC);
void L_FreeSemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC);
LONG L_AttemptSemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC);
LONG L_AddSemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC);
void L_RemSemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC);
struct Message* L_GetMsgPPC(struct PrivatePPCBase* PowerPCBase, struct MsgPortPPC* port);
void L_PutMsgPPC(struct PrivatePPCBase* PowerPCBase, struct MsgPortPPC* port, struct Message* message);
void L_ReplyMsgPPC(struct PrivatePPCBase* PowerPCBase, struct Message* message);

#endif /* __LIBFUNC_H */
