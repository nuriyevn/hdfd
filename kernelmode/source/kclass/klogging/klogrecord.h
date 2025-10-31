//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     klogrecord.h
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

#ifndef _KERNEL_MODE_LOG_RECORD_H_
 #define _KERNEL_MODE_LOG_RECORD_H_

#include "../kbase.h"

#include "klogcontext.h"
#include "kloglevel.h"

#include <string>

namespace kclass {

class KLogRecord;
//**********************************************************************//

class KLogRecord
{
  //
  // type definitions
  //
  public:
   typedef s_ptr<KLogRecord>         PtrToKLogRecord;

  protected:
  private:

  //
  // methods
  //
  public:
                       KLogRecord ();
           explicit    KLogRecord (KLogLevel level);
                       KLogRecord (KLogLevel level, const std::string& message, const KLogContext::PtrToKLogContext& ptrUserContext = KLogContext::PtrToKLogContext (NULL));
                       KLogRecord (KLogLevel level, const char* pszMessage, const KLogContext::PtrToKLogContext& ptrUserContext = KLogContext::PtrToKLogContext (NULL));
                       KLogRecord (KLogLevel level, const wchar_t* pszMessage, const KLogContext::PtrToKLogContext& ptrUserContext = KLogContext::PtrToKLogContext (NULL));
                       KLogRecord (const KLogRecord& right);
   virtual            ~KLogRecord ();

           KLogRecord& operator= (const KLogRecord& right);

           KLogLevel   getLevel () const;
           std::string getMessage () const;
           void        appendMessage (std::string& message) const;
           const char* getCStrMessage () const;
           LARGE_INTEGER getTime () const;
           long        getSequence () const;
           
           KLogContext::PtrToKLogContext getUserContext () const;
   
  protected:
  private:

  //
  // data
  //
  public:
  protected:

  private:
   long            m_nSequenceNumber;
   LARGE_INTEGER   m_SystemTime;         // 100*nanosec intervals
   KLogLevel       m_Level;
   
   std::string     m_Message;
   KLogContext::PtrToKLogContext m_ptrUserContext;

   static LONG     m_nGlobalSequenceNumber;    
}; // KLogRecord

} // kclass
#endif // _KERNEL_MODE_LOG_RECORD_H_




