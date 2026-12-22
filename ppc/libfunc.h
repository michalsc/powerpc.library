/*
    Copyright © 2026 Michal Schulz <michal.schulz@gmx.de>
    https://github.com/michalsc

    This Source Code Form is subject to the terms of the
    Mozilla Public License, v. 2.0. If a copy of the MPL was not distributed
    with this file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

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

void L_SPrintF(struct PrivatePPCBase *, STRPTR format_string, APTR args);
void L_AddHeadPPC(struct PrivatePPCBase *, struct List *list, struct Node *node);
void L_AddTailPPC(struct PrivatePPCBase *, struct List *list, struct Node *node);
void L_AddTimePPC(struct PrivatePPCBase *, struct timeval *dest, struct timeval *source);
void L_ChangeMMU(struct PrivatePPCBase *, ULONG);
LONG L_CmpTimePPC(struct PrivatePPCBase *, struct timeval *dest, struct timeval *source);
void L_CopyMemPPC(struct PrivatePPCBase *, void * source, void * dest, ULONG size);
void L_EnqueuePPC(struct PrivatePPCBase *, struct List *list, struct Node *node);
struct Node * L_FindNamePPC(struct PrivatePPCBase *, struct List *list, STRPTR name);
struct TagItem * L_FindTagItemPPC(struct PrivatePPCBase *base, ULONG tag, struct TagItem *tagList);
ULONG L_GetTagDataPPC(struct PrivatePPCBase *base, ULONG tag, ULONG defaultValue, struct TagItem *tagList);
void L_NewListPPC(struct PrivatePPCBase *, struct List *list);
struct TagItem * L_NextTagItemPPC(struct PrivatePPCBase *, struct TagItem **tagList);
struct Node * L_RemHeadPPC(struct PrivatePPCBase *, struct List *list);
struct Node * L_RemTailPPC(struct PrivatePPCBase *, struct List *list);
void L_RemovePPC(struct PrivatePPCBase *, struct Node *node);
void L_SubTimePPC(struct PrivatePPCBase *, struct timeval *dest, struct timeval *source);
void L_InsertPPC(struct PrivatePPCBase *, struct List *list, struct Node *node, struct Node *pred);
void L_GetInfo(struct PrivatePPCBase *PowerPCBase, struct TagItem *tagList);
void L_GetHALInfo(struct PrivatePPCBase *PowerPCBase, struct TagItem *tagList);
ULONG L_Super(struct PrivatePPCBase *);
void L_User(struct PrivatePPCBase *, ULONG key);
void L_CauseInterrupt(struct PrivatePPCBase *PowerPCBase);
LONG L_Run68K(struct PrivatePPCBase *, struct PPCArgs* PPStruct);
ULONG L_Run68KLowLevel(struct PrivatePPCBase* PowerPCBase, ULONG Code, LONG Offset, 
                       ULONG a0, ULONG a1, ULONG d0, ULONG d1);
LONG L_AllocSignalPPC(struct PrivatePPCBase *PowerPCBase, LONG signum);
void L_FreeSignalPPC(struct PrivatePPCBase* PowerPCBase, LONG signum);
ULONG L_SetSignalPPC(struct PrivatePPCBase* PowerPCBase, ULONG signals, ULONG mask);
void L_SignalPPC(struct PrivatePPCBase* PowerPCBase, struct TaskPPC* task, ULONG signals);
void L_Signal68K(struct PrivatePPCBase* PowerPCBase, struct Task* task, ULONG signals);
LONG L_WaitFor68K(struct PrivatePPCBase* , struct PPCArgs* PPStruct);
APTR L_AllocVecPPC(struct PrivatePPCBase*, ULONG size, ULONG flags, ULONG align);
LONG L_FreeVecPPC(struct PrivatePPCBase*, APTR memblock);
void L_GetSysTimePPC(struct PrivatePPCBase*, struct timeval* timeval);
ULONG L_SnoopTask(struct PrivatePPCBase*, struct TagItem* taglist);
void L_EndSnoopTask(struct PrivatePPCBase*, ULONG id);
void L_FreeAllMem(struct PrivatePPCBase*);
APTR L_CreatePoolPPC(struct PrivatePPCBase*, ULONG flags, ULONG puddle_size, ULONG thres_size);
void L_DeletePoolPPC(struct PrivatePPCBase*, APTR poolheader);
APTR L_AllocPooledPPC(struct PrivatePPCBase*, APTR poolheader, ULONG size);
void L_FreePooledPPC(struct PrivatePPCBase*, APTR poolheader, APTR ptr, ULONG size);
void L_StartTask(struct PrivatePPCBase* PowerPCBase, struct MsgFrame* myFrame);
ULONG L_WaitPPC(struct PrivatePPCBase* PowerPCBase, ULONG signals);
LONG L_InitSemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC);
void L_ObtainSemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC);
struct SignalSemaphorePPC* L_FindSemaphorePPC(struct PrivatePPCBase* PowerPCBase, STRPTR name);
void L_ReleaseSemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC);
void L_FreeSemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC);
LONG L_AttemptSemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC);
LONG L_AddSemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC);
void L_RemSemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC);
LONG L_TrySemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC, ULONG timeout);
struct Message* L_GetMsgPPC(struct PrivatePPCBase* PowerPCBase, struct MsgPortPPC* port);
void L_PutMsgPPC(struct PrivatePPCBase* PowerPCBase, struct MsgPortPPC* port, struct Message* message);
void L_ReplyMsgPPC(struct PrivatePPCBase* PowerPCBase, struct Message* message);
BOOL L_IsExceptionMode(struct PrivatePPCBase* PowerPCBase);
ULONG L_WaitTime(struct PrivatePPCBase* PowerPCBase, ULONG signals, ULONG time);
struct MsgPortPPC* L_CreateMsgPortPPC(struct PrivatePPCBase* PowerPCBase);
void L_DeleteMsgPortPPC(struct PrivatePPCBase* PowerPCBase, struct MsgPortPPC* port);
struct TaskPtr* L_LockTaskList(struct PrivatePPCBase* PowerPCBase);
void L_UnLockTaskList(struct PrivatePPCBase* PowerPCBase);
void L_AddPortPPC(struct PrivatePPCBase* PowerPCBase, struct MsgPortPPC* port);
void L_RemPortPPC(struct PrivatePPCBase* PowerPCBase, struct MsgPortPPC* port);
struct MsgPortPPC* L_FindPortPPC(struct PrivatePPCBase* PowerPCBase, STRPTR name);
struct Message* L_WaitPortPPC(struct PrivatePPCBase* PowerPCBase, struct MsgPortPPC* port);
struct TaskPPC* L_CreateTaskPPC(struct PrivatePPCBase* PowerPCBase, struct TagItem* taglist);
void L_EndTask(void);
void L_DeleteTaskPPC(struct PrivatePPCBase* PowerPCBase, struct TaskPPC* PPCtask);
struct TaskPPC* L_FindTaskPPC(struct PrivatePPCBase* PowerPCBase, STRPTR name);
void L_ProcurePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC, struct SemaphoreMessage* SemaphoreMessage);
void L_VacatePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC, struct SemaphoreMessage* SemaphoreMessage);
LONG L_SetNiceValue(struct PrivatePPCBase* PowerPCBase, struct TaskPPC* task, LONG nice);
LONG L_SetTaskPriPPC(struct PrivatePPCBase* PowerPCBase, struct TaskPPC* task, LONG pri);
void L_AllocPrivateMem(void);
void L_FreePrivateMem(void);
struct Message* L_AllocXMsgPPC(struct PrivatePPCBase* PowerPCBase, ULONG length, struct MsgPortPPC* port);
void L_FreeXMsgPPC(struct PrivatePPCBase* PowerPCBase, struct Message* message);
void L_PutXMsgPPC(struct PrivatePPCBase* PowerPCBase, struct MsgPort* port, struct Message* message);
void L_SetCache(struct PrivatePPCBase* PowerPCBase, ULONG flags, APTR start, ULONG length);
APTR L_RawDoFmtPPC(struct PrivatePPCBase* PowerPCBase, STRPTR formatstring, APTR datastream, APTR (*putchproc)(APTR, UBYTE), APTR putchdata);
void L_RemExcHandler(struct PrivatePPCBase* PowerPCBase, APTR xlock);
APTR L_SetExcHandler(struct PrivatePPCBase* PowerPCBase, struct TagItem* taglist);
void L_SetScheduling(struct PrivatePPCBase* PowerPCBase, struct TagItem* taglist);
void L_ObtainSemaphoreSharedPPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC);
LONG L_AttemptSemaphoreSharedPPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC);
struct TaskPPC* L_FindTaskByID(struct PrivatePPCBase* PowerPCBase, LONG id);
struct MsgPortPPC* L_SetReplyPortPPC(struct PrivatePPCBase* PowerPCBase, struct Message* message, struct MsgPortPPC* port);
LONG L_PutPublicMsgPPC(struct PrivatePPCBase* PowerPCBase, STRPTR portname, struct Message* message);
LONG L_AddUniquePortPPC(struct PrivatePPCBase* PowerPCBase, struct MsgPortPPC* port);
LONG L_AddUniqueSemaphorePPC(struct PrivatePPCBase* PowerPCBase, struct SignalSemaphorePPC* SemaphorePPC);
ULONG L_SetHardware(struct PrivatePPCBase* PowerPCBase, ULONG flags, APTR param);
ULONG L_SetExceptPPC(struct PrivatePPCBase* PowerPCBase, ULONG signals, ULONG mask, ULONG flag);
void L_ModifyFPExc(struct PrivatePPCBase* PowerPCBase, ULONG fpflags);
LONG L_ChangeStack(struct PrivatePPCBase* PowerPCBase, ULONG NewStackSize);
void L_SystemStart(struct PrivatePPCBase* PowerPCBase);
LONG L_WaitFor68K_LVO(struct PrivatePPCBase* PowerPCBase, struct PPCArgs* PPStruct);

#endif /* __LIBFUNC_H */
