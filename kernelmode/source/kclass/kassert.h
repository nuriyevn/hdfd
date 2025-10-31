//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kassert.h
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

#ifndef _KERNEL_MODE_ASSERT_H_
 #define _KERNEL_MODE_ASSERT_H_

#include "kconfig.h"

#ifdef __cplusplus
extern "C" {
#endif

#pragma warning(push, 3)

#ifdef _KCLASS_USE_IFS_DEF_
 #undef _KCLASS_USE_BOSSE_DEF_
 #include "ntifs.h"
#else
 #include "ntddk.h"
#endif // _KCLASS_USE_IFS_DEF_

#pragma warning(pop)

#if DBG
 void _kassert (void* expression, void* filename, int line);
 #define kassert(exp) (void)( (exp) || (_kassert(#exp, __FILE__, __LINE__), 0) )
 #define DbgPrintMain(arg) DbgPrint arg
#else
 #define kassert(exp)    ((void)0)
 #define DbgPrintMain(arg)
// #define DbgPrintMain(arg) DbgPrint arg
#endif

#define __STR2__(x) #x
#define __STR1__(x) __STR2__(x)
#define __WARNING__ __FILE__ "("__STR1__(__LINE__)") : "
#define __ERROR__ __FILE__ "("__STR1__(__LINE__)") : "

#ifdef __cplusplus
} // extern "C"
#endif

template <bool x> struct STATIC_ASSERTION_FAILURE;

template <> struct STATIC_ASSERTION_FAILURE<true> {};

#define STATIC_ASSERT(expr)  (STATIC_ASSERTION_FAILURE<0 != (expr)> ())

#endif //_KERNEL_MODE_ASSERT_H_


