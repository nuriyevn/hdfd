//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kmemoryloghandler.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:15:01 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_MEMORY_LOG_HANDLER_H_
 #define _KERNEL_MODE_MEMORY_LOG_HANDLER_H_

#include "../kbase.h"
#include "../ksmartpointer.h"
#include "../ksyncobjects/kspin.h"
#include "../ksyncobjects/kevent.h"

#include "kloghandler.h"

#include <queue>

namespace kclass {

class KMemoryLogHandler;
//**********************************************************************//

class KMemoryLogHandler : public KLogHandler
{
  //
  // type definitions
  //
  public:
   typedef std::queue<PtrToKLogRecord>       Records;

  protected:
  private:

  //
  // methods
  //
  public:
                      KMemoryLogHandler ();
             explicit KMemoryLogHandler (KLogLevel level, int nMaxSize = 1024, KEvent* pNotifyEvent = NULL);
   virtual           ~KMemoryLogHandler ();

   virtual   void     publish (const PtrToKLogRecord& ptrRecord);

             bool     push (const PtrToKLogRecord& ptrRecord);
             PtrToKLogRecord pop ();
             PtrToKLogRecord get (bool bRemove);
             
             int      size ();
             int      capacity ();
   
  protected:
  private:
                      KMemoryLogHandler (const KMemoryLogHandler& /*right*/) {};
         KMemoryLogHandler& operator= (const KMemoryLogHandler& /*right*/) { return *this; };

  //
  // data
  //
  public:
  protected:
   KEvent*            m_pNotifyEvent;
   Records            m_Records;
   int                m_nMaxSize;
   mutable KSpin      m_SyncObject;
  private:
}; // KMemoryLogHandler

} // kclass
#endif // _KERNEL_MODE_MEMORY_LOG_HANDLER_H_




