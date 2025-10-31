//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kclass.h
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

#ifndef _KERNEL_MODE_CLASSES_LIB_H_
 #define _KERNEL_MODE_CLASSES_LIB_H_

#include "kconfig.h"
#include "kbase.h"

#ifdef _USE_KSYNCOBJECTS_
 #include "ksyncobjects.h"
#endif // _USE_KSYNCOBJECTS_

#ifdef _USE_KUTILS_
 #include "kutils.h"
#endif // _USE_KUTILS_

#ifdef _USE_KLOGGING_
 #include "klogging.h"
#endif // _USE_KLOGGING_

#ifdef _USE_KIOMANAGEROBJECTS_
 #include "kiomanagerobjects.h"
#endif // _USE_KIOMANAGEROBJECTS_

#ifdef _USE_KFILTEROBJECTS_
 #include "kfilterobjects.h"
#endif // _USE_KFILTEROBJECTS_

#ifdef _USE_KSTREAMS_
 #include "kstreams.h"
#endif // _USE_KSTREAMS_

#endif // _KERNEL_MODE_CLASSES_LIB_H_




