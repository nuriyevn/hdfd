//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kobjecthelper.h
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

#ifndef _KERNEL_MODE_OBJECT_HELPER_H_
 #define _KERNEL_MODE_OBJECT_HELPER_H_

#include "../kbase.h"
#include "krequesthandlerwrapper.h"

namespace kclass {

class KObjectHelper;
//******************************************************************//

class KObjectHelper : public KRequestHandlerWrapper
{
  //
  // type definitions
  //
  public:

  //
  // methods
  //
  public:
                     KObjectHelper () {};
   virtual          ~KObjectHelper () {};

   virtual  WCHAR*   getObjectName (void* pObject, bool bQueryFullName) const = 0;

  protected:
                     
  private:
                     
  //
  // data
  //
  public:
  protected:
  private:
}; // KObjectHelper

} // namespace kclass

#endif //_KERNEL_MODE_OBJECT_HELPER_H_



