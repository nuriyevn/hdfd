//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     klogformatter.h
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

#ifndef _KERNEL_MODE_LOG_FORMATTER_H_
 #define _KERNEL_MODE_LOG_FORMATTER_H_

#include "../kbase.h"

#include "klogrecord.h"

#pragma warning(push, 3)
#include <string>
#pragma warning(pop)

namespace kclass {

class KLogFormatter;
//**********************************************************************//

class KLogFormatter
{
  //
  // type definitions
  //
  public:
   typedef s_ptr<KLogFormatter>           PtrToKLogFormatter;
   typedef KLogRecord::PtrToKLogRecord    PtrToKLogRecord;

  protected:
  private:

  //
  // methods
  //
  public:
                      KLogFormatter ();
                      KLogFormatter (const KLogFormatter& right);
   virtual           ~KLogFormatter ();

         KLogFormatter& operator= (const KLogFormatter& right);

   virtual  void      format (std::string& message, const PtrToKLogRecord& ptrRecord) = 0;
   virtual  bool      isDefer (const PtrToKLogRecord& ptrRecord) = 0;

  protected:
  private:

  //
  // data
  //
  public:
  protected:

  private:
}; // KLogFormatter

} // kclass
#endif // _KERNEL_MODE_LOG_FORMATTER_H_




