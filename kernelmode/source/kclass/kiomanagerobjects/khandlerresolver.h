//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     khandlerresolver.h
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

#ifndef _KERNEL_MODE_HANDLER_RESOLVER_H_
 #define _KERNEL_MODE_HANDLER_RESOLVER_H_

#include "../kbase.h"
#include "krequesthandler.h"

namespace kclass {

class KHandlerResolver;
//******************************************************************//

class KHandlerResolver
{
  //
  // type definitions
  //
  public:
   typedef s_ptr<KRequestHandler> PtrToKRequestHandler;

  //
  // methods
  //
  public:
                     KHandlerResolver () {};
   virtual          ~KHandlerResolver () {};

   virtual  bool     addHandler (const PtrToKRequestHandler& ptrRequestHandler, PDEVICE_OBJECT pDeviceObject) = 0;
   virtual  bool     removeHandler (PDEVICE_OBJECT pDeviceObject)                                             = 0;
   virtual  int      handlersCount ()                                                                         = 0;
   virtual  void     clear ()                                                                                 = 0;
   
   virtual  PtrToKRequestHandler getHandler (PDEVICE_OBJECT pDeviceObject, PIRP pIrp)                         = 0;

  protected:
   KHandlerResolver (const KHandlerResolver& /*orig*/) {};
   KHandlerResolver& operator=(const KHandlerResolver& /*orig*/) { return *this; };
                     
  private:
                     
  //
  // data
  //
  public:
  protected:
  private:
}; // KHandlerResolver

} // namespace kclass

#endif //_KERNEL_MODE_HANDLER_RESOLVER_H__



