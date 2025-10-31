//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ktypes.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:58 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_TYPES_DEFINITION_HEADER_
# define _KERNEL_MODE_TYPES_DEFINITION_HEADER_

#include <windef.h>

namespace kclass {

typedef unsigned char  uchar_ut;
typedef unsigned int   ulong_ut;
typedef unsigned short ushort_ut;
typedef unsigned int   uint_ut;
/*
typedef unsigned char    BYTE, *PBYTE;
typedef unsigned short   WORD;
typedef unsigned long    DWORD;
typedef __int64          INT64_PTR, *PINT64_PTR;
typedef unsigned __int64 UINT64_PTR, *PUINT64_PTR;

//#ifdef WINNT_40
#if (_WIN32_WINNT == 0x0400)
//
// The LONG_PTR is guaranteed to be the same size as a pointer.  Its
// size with change with pointer size (32/64).  It should be used
// anywhere that a pointer is cast to an integer type. ULONG_PTR is
//

typedef long          LONG_PTR, *PLONG_PTR;
typedef unsigned long ULONG_PTR, *PULONG_PTR;
typedef int           INT_PTR, *PINT_PTR;
typedef unsigned int  UINT_PTR, *PUINT_PTR;
typedef ULONG_PTR     DWORD_PTR, *PDWORD_PTR;

#endif // #if (_WIN32_WINNT == 0x0400)
//#endif // WINNT_40
*/

} // namespace kclass

#endif //_KERNEL_MODE_TYPES_DEFINITION_HEADER_





