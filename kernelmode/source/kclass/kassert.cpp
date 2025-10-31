//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kassert.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:53 2004
//  
// Revision History:
//  
////

#include "kassert.h"

#ifdef __cplusplus
extern "C" {
#endif

#if DBG
void _kassert (void* expression, void* filename, int line)
{
  DbgPrintMain (("\nAssertion failed: %s, file %s, line %d\n", expression, filename, line));
//  KdBreakPoint ();
//  __asm int 3;
} // kassert
#endif // DBG

#ifdef __cplusplus
} // extern "C"
#endif


