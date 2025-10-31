//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kconsoleloghandler.h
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

#ifndef _KERNEL_MODE_CONSOLE_LOG_HANDLER_H_
 #define _KERNEL_MODE_CONSOLE_LOG_HANDLER_H_

#include "../kbase.h"
#include "kloghandler.h"

namespace kclass {

class KConsoleLogHandler;
//**********************************************************************//

class KConsoleLogHandler : public KLogHandler
{
  //
  // type definitions
  //
  public:
  protected:
  private:

  //
  // methods
  //
  public:
                      KConsoleLogHandler ();
             explicit KConsoleLogHandler (KLogLevel level);
                      KConsoleLogHandler (KLogLevel level, const KLogFormatter::PtrToKLogFormatter& ptrFormatter);
   virtual           ~KConsoleLogHandler ();

   virtual   void     publish (const PtrToKLogRecord& ptrRecord);
   virtual   bool     isDefer (const PtrToKLogRecord& ptrRecord);

   
  protected:
  private:
                      KConsoleLogHandler (const KConsoleLogHandler& /*right*/) {};
         KConsoleLogHandler& operator= (const KConsoleLogHandler& /*right*/) { return *this; };

  //
  // data
  //
  public:
  protected:

  private:
}; // KConsoleLogHandler

} // kclass
#endif // _KERNEL_MODE_CONSOLE_LOG_HANDLER_H_




