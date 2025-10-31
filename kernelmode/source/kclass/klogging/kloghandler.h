//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kloghandler.h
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

#ifndef _KERNEL_MODE_LOG_HANDLER_H_
 #define _KERNEL_MODE_LOG_HANDLER_H_

#include "../kbase.h"
#include "../ksyncobjects/kinterlockedcounter.h"

#include "klogcontext.h"
#include "klogrecord.h"
#include "klogformatter.h"

namespace kclass {

class KLogHandler;
//**********************************************************************//

class KLogHandler
{
  //
  // type definitions
  //
  public:
   typedef s_ptr<KLogHandler>             PtrToKLogHandler;
   typedef KLogRecord::PtrToKLogRecord    PtrToKLogRecord;

  protected:
  private:

  //
  // methods
  //
  public:
                      KLogHandler ();
            explicit  KLogHandler (KLogLevel level);
                      KLogHandler (KLogLevel level, const KLogFormatter::PtrToKLogFormatter& ptrFormatter);
   virtual           ~KLogHandler ();

   virtual  void      publish (const PtrToKLogRecord& ptrRecord) = 0;
   virtual  bool      isDefer (const PtrToKLogRecord& /*ptrRecord*/) { return false; };

            void      setLevel (const KLogLevel level);
            KLogLevel getLevel () const;

            bool      setFormatter (const KLogFormatter::PtrToKLogFormatter& ptrFormatter);
            KLogFormatter::PtrToKLogFormatter getFormatter () const;

            bool      isLoggable (const PtrToKLogRecord& ptrRecord);
  protected:
  private:
                      KLogHandler (const KLogHandler& /*right*/) {};
         KLogHandler& operator= (const KLogHandler& /*right*/) { return *this; };

  //
  // data
  //
  public:
  protected:

  private:
   KLogLevel                          m_Level;
   KLogFormatter::PtrToKLogFormatter  m_Formatter;
   mutable KInterlockedCounter        m_Locker;
}; // KLogHandler

} // kclass
#endif // _KERNEL_MODE_LOG_HANDLER_H_




