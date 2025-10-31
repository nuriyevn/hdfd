//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kdispatchobject.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:15:03 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_DISPATCH_OBJECT_H_
 #define _KERNEL_MODE_DISPATCH_OBJECT_H_

#include "ksyncobject.h"

namespace kclass {

class KDispatchObject;
//  class KMutext
//  class KEvent
//  class KThread
//  class KTimer
//**************************************************************************//

typedef struct tag_WAIT_DISPATCH_OBJECT_ONFO
{
  KWAIT_REASON     m_WaitReason;
  KPROCESSOR_MODE  m_WaitMode;
  bool             m_bAlertable;
} WAIT_DISPATCH_OBJECT_ONFO,
  *PWAIT_DISPATCH_OBJECT_ONFO;

//! базовый класс для объектов синхронизации контролируемых диспетчером объектов.
//! во всех наследниках KDispatchObject методы Lock и Wait в качестве
//! pUserContext принимают указатель на структуру WAIT_DISPATCH_OBJECT_ONFO.

class KDispatchObject : public KSyncObject
{
  public:
            KDispatchObject();
   virtual ~KDispatchObject();

   virtual  NTSTATUS Lock (PLARGE_INTEGER pTimeout = NULL, IN void* pUserContext = NULL);
   virtual  NTSTATUS Wait (PLARGE_INTEGER pTimeout = NULL, IN void* pUserContext = NULL);

  protected:

  private:
   KDispatchObject(const KDispatchObject&) {};
   KDispatchObject& operator=(const KDispatchObject& /*right*/) { return *this; };

  protected:
};

} // namespace kclass

#endif //_KERNEL_MODE_DISPATCH_OBJECT_H_





