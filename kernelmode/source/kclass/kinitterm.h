//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kinitterm.h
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

#ifndef _KERNEL_MODE_INIT_TERM_H_
 #define _KERNEL_MODE_INIT_TERM_H_
 
#include "kmemory.h" 

typedef void (__cdecl *_PVFV)(void);
extern _PVFV __xc_a[], __xc_z[];    /* C++ initializers */

void __cdecl _initterm ( _PVFV * pfbegin, _PVFV * pfend );
void __cdecl _atexit_init (void);
void __cdecl _DoExit( void );

#endif // _KERNEL_MODE_INIT_TERM_H_



