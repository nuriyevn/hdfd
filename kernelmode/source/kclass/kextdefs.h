//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kextdefs.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:57 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_EXTDEFS_H_
 #define _KERNEL_MODE_EXTDEFS_H_

#include "kconfig.h"

#ifdef _KCLASS_USE_BOSSE_DEF_
 #undef _KCLASS_USE_IFS_DEF_
 #include "ntifs_bosse_37.h"
#else
 #include "kundocumented.h"
 
 #if (_WIN32_WINNT == 0x0400)
  #define InterlockedExchangePointer(Target, Value) \
    (PVOID)InterlockedExchange((PLONG)(Target), (LONG)(Value))
 #endif //#if (_WIN32_WINNT == 0x0400)

#endif // _KCLASS_USE_BOSSE_DEF_

#ifdef __cplusplus
extern "C"
{
#endif


#ifdef __cplusplus
} //extern "C"
#endif

#endif //_KERNEL_MODE_EXTDEFS_H_





