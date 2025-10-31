//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kconfig.h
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

#ifndef _KERNEL_MODE_CLASSES_CONFIG_H_
 #define _KERNEL_MODE_CLASSES_CONFIG_H_

//#define _KCLASS_USE_DEFAULT_KDRIVER_CREATION_
//#define _KCLASS_USE_IFS_DEF_

#if !DBG
 #define _KCLASS_KHEAP_USE_SYSTEM_HEAP_
#endif // !DBG

#endif // _KERNEL_MODE_CLASSES_CONFIG_H_




