//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kdeviceobject.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:54 2004
//  
// Revision History:
//  
////

#include "kdeviceobject.h"
#include "../kutils/kutils.h"

using namespace kclass;

KDeviceObject::KDeviceObject ()
             : KRequestHandler (), 
               m_pDeviceObject (NULL), 
               m_bDeleteDeviceObject (0)
{

} // KDeviceObject

KDeviceObject::KDeviceObject (const PtrToKRequestDispatcher& dispatcher, PDEVICE_OBJECT pDeviceObject) 
             : KRequestHandler (dispatcher), 
               m_pDeviceObject (pDeviceObject),
               m_bDeleteDeviceObject (0)
{
  queryDeviceName (pDeviceObject);
} // KDeviceObject

KDeviceObject::KDeviceObject (const PtrToKRequestDispatcher& dispatcher, ULONG deviceExtensionSize, DEVICE_TYPE deviceType, ULONG deviceCharacteristics, bool bExclusive, PWSTR pwszDeviceName, PWSTR pwszSymLinkName)
             : KRequestHandler (dispatcher),
               m_bDeleteDeviceObject (0) 
{
  kassert (PASSIVE_LEVEL >= KeGetCurrentIrql());
  
  if (NULL != pwszDeviceName)
    m_strDeviceName = std::wstring (pwszDeviceName);
  if (NULL != pwszSymLinkName)
    m_strSymLinkName = std::wstring (pwszSymLinkName);
    
  m_pDeviceObject = createDevice (deviceExtensionSize, deviceType, deviceCharacteristics, bExclusive);
  if (NULL != m_pDeviceObject)
  { 
    m_bDeleteDeviceObject = 1;
  }
  else
  {
    m_strDeviceName.clear ();
    m_strSymLinkName.clear ();
  }
  
  kassert (true == IsValidSPtr (m_ptrRequestDispatcher));
  kassert (NULL != m_pDeviceObject);
} // KDeviceObject

KDeviceObject::KDeviceObject (const KDeviceObject& rKDeviceObject)
             : KRequestHandler (rKDeviceObject), 
               m_pDeviceObject (rKDeviceObject.m_pDeviceObject),
               m_strDeviceName (rKDeviceObject.m_strDeviceName), 
               m_strSymLinkName (rKDeviceObject.m_strSymLinkName),
               m_bDeleteDeviceObject (rKDeviceObject.m_bDeleteDeviceObject.Value ())
{

} // KDeviceObject

KDeviceObject::~KDeviceObject ()
{
  erase ();
} // ~KDeviceObject

//PDEVICE_OBJECT KDeviceObject::Object ()
void* KDeviceObject::systemObject () const // for uniquely identifications????
{
  return m_pDeviceObject;
} // SystemObject

void KDeviceObject::setSystemObject (const void* pObject) // for uniquely identifications????
{
  m_pDeviceObject = (PDEVICE_OBJECT) pObject;
} // SetSystemObject

PDEVICE_OBJECT KDeviceObject::createDevice (ULONG deviceExtensionSize, DEVICE_TYPE deviceType, ULONG deviceCharacteristics, bool bExclusive)
{
  UNICODE_STRING  uniDeviceName;
  UNICODE_STRING  uniSymLinkName;
  PUNICODE_STRING puniDeviceName  = NULL;
  PUNICODE_STRING puniSymLinkName = NULL;
  PDEVICE_OBJECT  pDeviceObject   = NULL;
  
  if (false == m_strDeviceName.empty ())
  {
    RtlInitUnicodeString (&uniDeviceName, m_strDeviceName.c_str ());
    puniDeviceName = &uniDeviceName;
  } // if (false == m_strDeviceName.empty ())
  
  if (false == m_strSymLinkName.empty ())
  {
    RtlInitUnicodeString (&uniSymLinkName, m_strSymLinkName.c_str ());
    puniSymLinkName = &uniSymLinkName;
  } // if (false == m_strDeviceName.empty ())
  
  NTSTATUS NtStatus = IoCreateDevice (static_cast <PDRIVER_OBJECT> (m_ptrRequestDispatcher->systemObject ()), deviceExtensionSize, puniDeviceName, deviceType, deviceCharacteristics, bExclusive, &pDeviceObject);
  kassert (NT_SUCCESS(NtStatus));
  if (!NT_SUCCESS(NtStatus))
  {
DbgPrintMain(("\nKDevice::CreateDevice: NtStatus = %08x\n", NtStatus));    
    pDeviceObject = NULL;
  } // if (!NT_SUCCESS(NtStatus))
  else
  {
    if (NULL != puniSymLinkName && NULL != puniDeviceName)
    {
      NtStatus= IoCreateSymbolicLink (puniSymLinkName, puniDeviceName);
      kassert (NT_SUCCESS(NtStatus));
      if (!NT_SUCCESS(NtStatus))
      {
DbgPrintMain(("\nKDevice::CreateDevice: NtStatus = %08x\n", NtStatus));    
        IoDeleteDevice (pDeviceObject);
        pDeviceObject = NULL;
      }
    }  
  }   // else if (!NT_SUCCESS(NtStatus))
    
  return pDeviceObject;
} // createDevice

void KDeviceObject::swap_owning_system_object (KDeviceObject& device)
{
    m_bDeleteDeviceObject.Exchange (
        device.m_bDeleteDeviceObject.Exchange (m_bDeleteDeviceObject.Value ())
    );
} // swap_owning_system_object

void KDeviceObject::erase ()
{
DbgPrintMain(("\nKDevice::Erase (): start, m_bDeleteDeviceObject = %u\n", m_bDeleteDeviceObject.Value ()));
  //if (true == m_bDeleteDeviceObject)
  if (true == m_bDeleteDeviceObject.CompareExchange (1, 1))
  {
    kassert (PASSIVE_LEVEL >= KeGetCurrentIrql());
    
    if (NULL != m_pDeviceObject)
      IoDeleteDevice (m_pDeviceObject);    
    m_pDeviceObject = NULL;
    if (false == m_strSymLinkName.empty ())
    {
      UNICODE_STRING  uniSymLinkName;
      RtlInitUnicodeString (&uniSymLinkName, m_strSymLinkName.c_str ());
      IoDeleteSymbolicLink (&uniSymLinkName);
    }
    
    m_strDeviceName.clear ();
    m_strSymLinkName.clear ();
    m_bDeleteDeviceObject = 0;  
  } // if (true == m_bDeleteDeviceObject)
} // erase

void KDeviceObject::queryDeviceName (PDEVICE_OBJECT pDeviceObject)
{
  KQueryObjectName (pDeviceObject, m_strDeviceName);
} // queryDeviceName



