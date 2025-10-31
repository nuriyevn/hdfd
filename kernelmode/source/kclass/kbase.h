//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kbase.h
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

#ifndef _KERNEL_MODE_BASE_H_
 #define _KERNEL_MODE_BASE_H_

#include "kconfig.h"

//#define _KCLASS_LIB_VER_         0x0107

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
 #include "ntverp.h"

//#if (_WIN32_WINNT == 0x0600)
// #undef VER_PRODUCTBUILD
// #define VER_PRODUCTBUILD    2600
//#endif //(_WIN32_WINNT == 0x0600)

#pragma warning(pop)

#ifdef __cplusplus
} // extern "C"
#endif

#include "ktypes.h"
#include "kbuildversion.h"
#include "kassert.h"
#include "kmemory.h"
#include "sguard.h"
#include "kcallback.h"

#ifndef s_ptr

 #include "ksmartpointer.h"
 #include "ksmartreference.h"

 #define s_ptr    kclass::ksptr::KSmartPointer
 #define s_ref    kclass::ksptr::KSmartReference
 #define enable_shared_from_this ksptr::enable_shared_from_this

 #define IsValidSPtr(ptr) (ptr.IsValid ())
 #define GetRealPtrSPtr(ptr) (ptr.Object ())
 
 typedef unsigned char                           byte;
 typedef s_ptr<byte, kclass::alloc_newarray<byte> >         ptr_to_byte_array;                                          
 typedef s_ptr<wchar_t, kclass::alloc_newarray<wchar_t> >   ptr_to_wchar_array;

#endif // s_ptr

void EnableUnload ();
void DisableUnload ();

//
// for usage IMPLEMENT_CREATION_KDRIVER_CLASS
//#define _KCLASS_USE_DEFAULT_KDRIVER_CREATION_ 
// must be defined for entire project
//
#ifdef _KCLASS_USE_DEFAULT_KDRIVER_CREATION_
 #define IMPLEMENT_CREATION_KDRIVER_CLASS(class_name) \
         void create_kdriver_object(PDRIVER_OBJECT pDriverObject, PUNICODE_STRING pRegistryPath) \
         { \
           KDriver::PtrToKDriver (KDriver::Instance <class_name> (pDriverObject, pRegistryPath)); \
         }
#endif //_KCLASS_USE_DEFAULT_KDRIVER_CREATION_        


#ifdef __cplusplus
extern "C" {
#endif

#include "kextdefs.h"

#ifdef __cplusplus
} // extern "C"
#endif

#endif  // _KERNEL_MODE_BASE_H_





