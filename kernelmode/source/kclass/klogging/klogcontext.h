//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     klogcontext.h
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

#ifndef _KERNEL_MODE_LOG_CONTEXT_H_
 #define _KERNEL_MODE_LOG_CONTEXT_H_

#if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
 #include "../kbase.h"
#endif // _USER_MODE_ 

#include <string>

namespace kclass {

class KLogContext;
//**********************************************************************//

class KLogContext
{
  //
  // type definitions
  //
  public:
  #if !(_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
   typedef s_ptr<KLogContext> PtrToKLogContext;
  #endif // _USER_MODE_ 

  protected:
  private:

  //
  // methods
  //
  public:
                        KLogContext () {};
                        KLogContext (const KLogContext& /*right*/) {};
   virtual             ~KLogContext () {};

           KLogContext& operator= (const KLogContext& /*right*/) { return *this; };

   virtual void         toString (std::string& message) = 0;
   virtual void         toString (std::wstring& message) = 0;
            
  protected :
  private:

  //
  // data
  //
  public:
  protected:
  private:
}; // KLogContext

} // kclass
#endif // _KERNEL_MODE_LOG_CONTEXT_H_




