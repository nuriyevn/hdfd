//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     khandlercontext.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:15:00 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_RQ_HANDLER_CONTEXT_H_
 #define _KERNEL_MODE_RQ_HANDLER_CONTEXT_H_

#include "../kbase.h"

namespace kclass {

class KHandlerContext;
//**********************************************************************//

class KHandlerContext
{
  //
  // type definitions
  //
  public:
   typedef s_ptr<KHandlerContext> PtrToKHandlerContext;

  protected:
  private:

  //
  // methods
  //
  public:
   explicit KHandlerContext (void* key) 
    : m_key (key), 
      m_context (NULL)
   {

   } // KHandlerContext

   KHandlerContext (void* key, void* context) 
    : m_key (key),
      m_context (context)
   {

   } // KHandlerContext
   
   KHandlerContext (const KHandlerContext& right) 
    : m_key (right.m_key),
      m_context (right.m_context)
   {

   } // KHandlerContext

   virtual ~KHandlerContext () 
   {
   } // ~KHandlerContext

   KHandlerContext& operator= (const KHandlerContext& /*right*/) 
   { 
     return *this; 
   } // KHandlerContext

  protected :
  private:

  //
  // data
  //
  public:
   void*     m_key;
   void*     m_context;

  protected:
  private:
}; // KLogContext

} // kclass
#endif // _KERNEL_MODE_RQ_HANDLER_CONTEXT_H_




