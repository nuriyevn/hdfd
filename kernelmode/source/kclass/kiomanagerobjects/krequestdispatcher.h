//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     krequestdispatcher.h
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

#ifndef _KERNEL_MODE_REQUEST_DISPATCHER_H_
 #define _KERNEL_MODE_REQUEST_DISPATCHER_H_

#include "../kbase.h"
#include "../kallocator.h"
#include "../ksyncobjects/kspin.h"
#include "krequesthandler.h"
#include "kobjecthelper.h"
#include "khandlerresolver.h"

namespace kclass {

class KRequestDispatcher;
//******************************************************************//

class KRequestDispatcher
{
  //
  // type definitions
  //
  public:
   typedef s_ptr<KRequestHandler>  PtrToKRequestHandler;
   typedef s_ptr<KHandlerResolver> PtrToKHandlerResolver;

  //
  // methods
  //
  public:
                     KRequestDispatcher ();
            explicit KRequestDispatcher (PtrToKHandlerResolver& ptrHandlerResolver);
                     KRequestDispatcher (const KRequestDispatcher& rKRequestDispatcher);

   virtual  int      hashCode () const;

   virtual  bool     destroy () = 0;
   virtual  void*    systemObject () const = 0; // for uniquely identifications????

   virtual  PtrToKHandlerResolver getHandlerResolver ();
   virtual  void     setHandlerResolver (const PtrToKHandlerResolver& ptrHandlerResolver);

//   virtual  bool     AddHelper (const s_ptr<KObjectHelper>& ptrObjectHelper, const PtrToKRequestHandler& ptrRequestHandler) = 0;
//   virtual  bool     RemoveHelper (const PtrToKRequestHandler& ptrRequestHandler) = 0;
//   virtual  s_ptr<KObjectHelper> GetHelper (const PtrToKRequestHandler& ptrRequestHandler) const = 0;

   //
   // filter helper methods
   //
//   virtual  void     CompleteRequest (IN PIRP pIrp, IN CCHAR PriorityBoost) = 0;
//   virtual  void     DeferCompletion (PIRP pIrp, KRequestHandler::PIRP_COMPLETION_INFO pInfo, bool bRepeatCurrent) = 0;

//   virtual  NTSTATUS CallLowerDriver (IN PDEVICE_OBJECT DeviceObject, IN OUT PIRP pIrp) = 0;
//   virtual  NTSTATUS ContinueIrpCompletion (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, KRequestHandler::PIRP_COMPLETION_INFO _pInfo) = 0;

//   virtual  BOOLEAN  __cdecl InvokeLowerFastIoBoolean (KRequestHandler::DISPATCH_TYPE type, ...) = 0;
//   virtual  NTSTATUS __cdecl InvokeLowerFastIoNtStatus (KRequestHandler::DISPATCH_TYPE type, ...) = 0;
//   virtual  void     __cdecl InvokeLowerFastIoVoid (KRequestHandler::DISPATCH_TYPE type, ...) = 0;

  protected:
   virtual          ~KRequestDispatcher ();

  private:

  //
  // data
  //
  public:
  protected:
   mutable KSpin         m_lockStorage;
   PtrToKHandlerResolver m_ptrHandlerResolver;

  private:

}; // KRequestDispatcher

template <>
class alloc_new<KRequestDispatcher>
{
  public:
   static KRequestDispatcher* create (int /*count*/) 
   {
     KRequestDispatcher* object = NULL;
     
     return object;
   } // create

   static KRequestDispatcher* create (int /*count*/, const KRequestDispatcher& /*orig*/) 
   {
     KRequestDispatcher* object = NULL;

     return object;
   } // create

   static void destroy (KRequestDispatcher* object)
   {
     if (NULL != object)
       object->destroy ();
   } // destroy
}; // alloc_new<KRequestDispatcher>

} // namespace kclass

#endif //_KERNEL_MODE_REQUEST_DISPATCHER_H_



