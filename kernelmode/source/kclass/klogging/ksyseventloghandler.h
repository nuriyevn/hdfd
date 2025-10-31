//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ksyseventloghandler.h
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

#ifndef _KERNEL_MODE_SYSTEM_EVENT_LOG_HANDLER_H_
 #define _KERNEL_MODE_SYSTEM_EVENT_LOG_HANDLER_H_

#include "../kbase.h"
#include "kloghandler.h"

namespace kclass {

class KSysEventLogHandler;
//**********************************************************************//

class KSysEventLogHandler : public KLogHandler
{
  //
  // type definitions
  //
  public:
  protected:
   #define KSEV_ROUND_TO_ALIGN(size, align)    \
         (((size_t)(size) + align - 1) & ~(align - 1))

  private:

  //
  // methods
  //
  public:
                      KSysEventLogHandler ();
             explicit KSysEventLogHandler (KLogLevel level);
                      KSysEventLogHandler (KLogLevel level, const KLogFormatter::PtrToKLogFormatter& ptrFormatter);
   virtual           ~KSysEventLogHandler ();

   virtual   void     publish (const PtrToKLogRecord& ptrRecord);
   virtual   bool     isDefer (const PtrToKLogRecord& ptrRecord);

   
  protected:
  private:
   KSysEventLogHandler (const KSysEventLogHandler& /*right*/) {};
   KSysEventLogHandler& operator= (const KSysEventLogHandler& /*right*/) { return *this; };

  //
  // data
  //
  public:
  protected:

  private:
}; // KSysEventLogHandler

} // kclass
#endif // _KERNEL_MODE_SYSTEM_EVENT_LOG_HANDLER_H_
