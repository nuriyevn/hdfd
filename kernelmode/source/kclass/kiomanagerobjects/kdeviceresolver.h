//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kdeviceresolver.h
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

#ifndef _KERNEL_MODE_DEVICE_RESOLVER_H_
 #define _KERNEL_MODE_DEVICE_RESOLVER_H_

#include "khandlerresolver.h"
#include "../ksyncobjects/kspin.h"

#pragma warning(push, 3)
#include <hash_map>
#pragma warning(pop)

namespace kclass {

class KDeviceResolver;
//******************************************************************//

class KDeviceResolver : public KHandlerResolver
{
  //
  // type definitions
  //
  public:
  protected:
   struct hash_code
   {
     size_t operator () (const PDEVICE_OBJECT pObj) const
     {
       return ((UINT_PTR)(pObj) >> 8);
     }
   }; // hash_code

   typedef std::hash_map<PDEVICE_OBJECT, PtrToKRequestHandler, hash_code>    Handlers;

  //
  // methods
  //
  public:
                     KDeviceResolver ();
   virtual          ~KDeviceResolver ();

   virtual  bool     addHandler (const PtrToKRequestHandler& ptrRequestHandler, PDEVICE_OBJECT pDeviceObject);
   virtual  bool     removeHandler (PDEVICE_OBJECT pDeviceObject);
   virtual  int      handlersCount ();
   virtual  void     clear ();
   virtual  PtrToKRequestHandler getHandler (PDEVICE_OBJECT pDeviceObject, PIRP pIrp);

  protected:
                     
  private:
   KDeviceResolver (const KDeviceResolver& /*orig*/) {};
   KDeviceResolver& operator=(const KDeviceResolver& /*orig*/) { return *this; };
                     
  //
  // data
  //
  public:
  protected:
   mutable KSpin     m_lockStorage;
   Handlers          m_mapHandlers;
   
  private:
}; // KDeviceResolver

} // namespace kclass {

#endif //_KERNEL_MODE_DEVICE_RESOLVER_H_



