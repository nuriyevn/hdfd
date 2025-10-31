//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ksimplelogformatter.h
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

#ifndef _KERNEL_MODE_SIMPLE_LOG_FORMATTER_H_
 #define _KERNEL_MODE_SIMPLE_LOG_FORMATTER_H_

#include "../kbase.h"
#include "klogrecord.h"
#include "klogformatter.h"

#pragma warning(push, 3)
#include <string>
#pragma warning(pop)

namespace kclass {

class KSimpleLogFormatter;
//**********************************************************************//

class KSimpleLogFormatter : public KLogFormatter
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
                      KSimpleLogFormatter ();
                      KSimpleLogFormatter (const KSimpleLogFormatter& right);
   virtual           ~KSimpleLogFormatter ();

         KSimpleLogFormatter& operator= (const KSimpleLogFormatter& right);

   virtual  void      format (std::string& message, const PtrToKLogRecord& ptrRecord);
   virtual  bool      isDefer (const PtrToKLogRecord& ptrRecord);

  protected:
  private:

  //
  // data
  //
  public:
  protected:

  private:
}; // KSimpleLogFormatter

} // kclass
#endif // _KERNEL_MODE_SIMPLE_LOG_FORMATTER_H_




