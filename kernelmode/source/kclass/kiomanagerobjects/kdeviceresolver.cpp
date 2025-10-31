//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kdeviceresolver.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:55 2004
//  
// Revision History:
//  
////

#include "kdeviceresolver.h"
#include "../kclass/ksyncobjects/klocker.h"

using namespace kclass;

KDeviceResolver::KDeviceResolver () 
               : KHandlerResolver ()
{

} // KDeviceResolver

KDeviceResolver::~KDeviceResolver () 
{
  clear ();
} // ~KDeviceResolver

bool KDeviceResolver::addHandler (const PtrToKRequestHandler& ptrRequestHandler, PDEVICE_OBJECT pDeviceObject)
{
//DbgPrint ("\nKDeviceResolver::AddHandler(): ptrIsValid = %u, pDeviceObject = %08x\n", IsValidSPtr (ptrRequestHandler), pDeviceObject);
  KLocker locker (&m_lockStorage);
  if (true == IsValidSPtr (ptrRequestHandler) && NULL != pDeviceObject)
  {
    m_mapHandlers [pDeviceObject] = ptrRequestHandler;
    return true;
  }  
  return false;
} // addHandler

bool KDeviceResolver::removeHandler (PDEVICE_OBJECT pDeviceObject)
{
//DbgPrintMain (("\nKDeviceResolver::removeHandler () - start, dev = %08x\n", pDeviceObject));  
  bool    bRes = true;
  KLocker locker (&m_lockStorage);
  
  if (NULL != pDeviceObject)
  {
    PtrToKRequestHandler ptrHandler;

    Handlers::iterator i = m_mapHandlers.find (pDeviceObject);
    if (i != m_mapHandlers.end ())
      ptrHandler = (*i).second;

    if (true == IsValidSPtr (ptrHandler))
    {
//DbgPrintMain (("\nKDeviceResolver::removeHandler () - [1], %08x\n", GetRealPtrSPtr (ptrHandler)));  
      ptrHandler->markForDestroy ();
//DbgPrintMain (("\nKDeviceResolver::removeHandler () - [2], %08x\n", GetRealPtrSPtr (ptrHandler)));  
      bRes = ptrHandler->isReadyToDestroy ();
//DbgPrintMain (("\nKDeviceResolver::removeHandler () - [3], %08x\n", GetRealPtrSPtr (ptrHandler)));        
      if (true == bRes)
      {
//DbgPrintMain (("\nKDeviceResolver::removeHandler () - [4], %08x\n", GetRealPtrSPtr (ptrHandler)));                      
        m_mapHandlers.erase (pDeviceObject);
      }
#if DBG
      else
        DbgPrint ("\nKDeviceResolver::AddHandler(): ptrHandler->IsReadyToDestroy () = %u, pDeviceObject = %08x\n", false, pDeviceObject);
#endif // DBG        

//DbgPrintMain (("\nKDeviceResolver::removeHandler () - [5], %08x\n", GetRealPtrSPtr (ptrHandler)));                
    } // if (true == IsValidSPtr (ptrHandler)); 
  } // if (NULL != pDeviceObject)
//DbgPrintMain (("\nKDeviceResolver::removeHandler () - end, dev = %08x\n", pDeviceObject));  
  return bRes;
} // removeHandler

int KDeviceResolver::handlersCount ()
{
  return m_mapHandlers.size ();
} // handlersCount

void KDeviceResolver::clear ()
{
  m_mapHandlers.clear ();
} // clear

KDeviceResolver::PtrToKRequestHandler KDeviceResolver::getHandler (PDEVICE_OBJECT pDeviceObject, PIRP pIrp)
{
  KLocker locker (&m_lockStorage);

  PtrToKRequestHandler ptrHandler;
  
  if (NULL != pDeviceObject)
  {
    Handlers::iterator i = m_mapHandlers.find (pDeviceObject);
    if (i != m_mapHandlers.end ())
      ptrHandler = (*i).second;
  }  

  return ptrHandler;
} // GetHandler




