/* Automatically generated header (sfdc 1.13)! Do not edit! */

#ifndef _INLINE_POWERPC_H
#define _INLINE_POWERPC_H

#ifndef _SFDC_VARARG_DEFINED
#define _SFDC_VARARG_DEFINED
#ifdef __HAVE_IPTR_ATTR__
typedef APTR _sfdc_vararg __attribute__((iptr));
#else
typedef ULONG _sfdc_vararg;
#endif /* __HAVE_IPTR_ATTR__ */
#endif /* _SFDC_VARARG_DEFINED */

#ifndef __INLINE_MACROS_H
#include <inline/macros.h>
#endif /* !__INLINE_MACROS_H */

#ifndef POWERPC_BASE_NAME
#define POWERPC_BASE_NAME PowerPCBase
#endif /* !POWERPC_BASE_NAME */

#define RunPPC(___ppcstruct) \
      LP1(0x1e, LONG , RunPPC , struct PPCArgs* , ___ppcstruct, a0,\
      , POWERPC_BASE_NAME)

#define WaitForPPC(___ppcstruct) \
      LP1(0x24, LONG , WaitForPPC , struct PPCArgs* , ___ppcstruct, a0,\
      , POWERPC_BASE_NAME)

#define GetCPU() \
      LP0(0x2a, ULONG , GetCPU ,\
      , POWERPC_BASE_NAME)

#define PowerDebugMode(___debuglevel) \
      LP1NR(0x30, PowerDebugMode , ULONG , ___debuglevel, d0,\
      , POWERPC_BASE_NAME)

#define AllocVec32(___size, ___reqs) \
      LP2(0x36, APTR , AllocVec32 , ULONG , ___size, d0, ULONG , ___reqs, d1,\
      , POWERPC_BASE_NAME)

#define FreeVec32(___memory) \
      LP1NR(0x3c, FreeVec32 , APTR , ___memory, a1,\
      , POWERPC_BASE_NAME)

#if 0
    0x42 L_Reserved,     // (APTR)mySPrintF68K,
    0x48 L_AllocXMsg,
    0x4e L_FreeXMsg,
    0x54 L_Reserved,     // (APTR)myPutXMsg,
    0x5a L_Reserved,     // (APTR)myGetPPCState,
    0x60 L_Reserved,     // (APTR)mySetCache68K,
    0x66 L_Reserved,     // (APTR)myCreatePPCTask,
    0x6c L_Reserved,     // (APTR)myCausePPCInterrupt,
#endif


#endif /* !_INLINE_DEVICETREE_H */
