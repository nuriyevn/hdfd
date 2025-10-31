//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     diskguard.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:13:33 2004
//  
// Revision History:
//  
////

#include <kclass/kiomanagerobjects.h>

#include "diskguard.h"
#include "volumesupport.h"

#pragma warning(push, 3)
#include <ntdddisk.h>
#pragma warning(pop)

using namespace kclass;

DiskGuard::DiskGuard ()
 : KFilterDevice ()
{

} // DiskGuard

DiskGuard::DiskGuard (const PtrToKRequestDispatcher& dispatcher, PDEVICE_OBJECT pTargetDeviceObject)
 : KFilterDevice (dispatcher, pTargetDeviceObject, 0, FILE_DEVICE_DISK, FILE_DEVICE_SECURE_OPEN, false, NULL, NULL)
{
  if (NULL != m_pDeviceObject)
  {
    m_pDeviceObject->Flags |= DO_DIRECT_IO;  
    m_pDeviceObject->AlignmentRequirement = m_pTargetDeviceObject->AlignmentRequirement;
  }
} // DiskGuard

DiskGuard::~DiskGuard ()
{

} // ~DiskGuard

bool DiskGuard::isReadyToDestroy () const
{
  return true;
} // isReadyToDestroy

//
// request handlers functions
//

NTSTATUS DiskGuard::onRead (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  return KFilterDevice::onRead (pDeviceObject, pIrp);
  //return rejectRequest (pDeviceObject, pIrp, STATUS_INVALID_DEVICE_REQUEST, 0);
} // onRead

NTSTATUS DiskGuard::onWrite (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  PIO_STACK_LOCATION currentStack = IoGetCurrentIrpStackLocation (pIrp);
  if (0 == currentStack->Parameters.Write.ByteOffset.QuadPart)
    return rejectRequest (pDeviceObject, pIrp, STATUS_INVALID_PARAMETER, 0);
  return KFilterDevice::onWrite (pDeviceObject, pIrp);
} // onWrite

NTSTATUS DiskGuard::onDeviceControl (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  PIO_STACK_LOCATION pIrpStack   = IoGetCurrentIrpStackLocation(pIrp);
  
  switch (pIrpStack->Parameters.DeviceIoControl.IoControlCode)
  {
    case IOCTL_DISK_GROW_PARTITION:
    case IOCTL_DISK_SET_DRIVE_LAYOUT:
    case IOCTL_DISK_SET_DRIVE_LAYOUT_EX:
         return rejectRequest (pDeviceObject, pIrp, STATUS_INVALID_PARAMETER, 0);
  }
  
  return KFilterDevice::onDeviceControl (pDeviceObject, pIrp);
} // onDeviceControl

NTSTATUS DiskGuard::onStartDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
//DbgPrintMain (("\nDiskGuard::onStartDevice (%08x, %08x)\n", pDeviceObject, pIrp));
  //return KFilterDevice::onStartDevice (pDeviceObject, pIrp);
  NTSTATUS status = forwardIrpSynchronous (pDeviceObject, pIrp);
DbgPrintMain (("\nDiskGuard::onStartDevice (%08x, %08x): status = %08x\n", pDeviceObject, pIrp, status));
  syncSettingFilterWithTarget (m_pDeviceObject, m_pLowerDeviceObject);
  IoCompleteRequest (pIrp, IO_NO_INCREMENT);
  return status;
} // onStartDevice

NTSTATUS DiskGuard::onRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
#pragma message (__WARNING__ "_fixup_ DiskGuard::onRemoveDevice () - safe delete object")
DbgPrintMain (("\nDiskGuard::onRemoveDevice (%08x, %08x)\n", pDeviceObject, pIrp));
  return KFilterDevice::onRemoveDevice (pDeviceObject, pIrp);
} // onRemoveDevice

NTSTATUS DiskGuard::onCompleteStartDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
DbgPrintMain (("\nDiskGuard::onCompleteStartDevice (%08x, %08x)\n", pDeviceObject, pIrp));
  //syncSettingFilterWithTarget (m_pDeviceObject, m_pLowerDeviceObject);
  //return KFilterDevice::onCompleteStartDevice (pDeviceObject, pIrp, pUserContext);
  if (NULL != pUserContext)
  {
    KEvent* event = static_cast <KEvent*> (pUserContext->m_handlerContext->m_context);
    if (NULL != event)
    {
      event->Set (IO_NO_INCREMENT, false);
      return STATUS_MORE_PROCESSING_REQUIRED;
    } 
  }
  return KFilterDevice::onCompleteStartDevice (pDeviceObject, pIrp, pUserContext);
} // onCompleteStartDevice

NTSTATUS DiskGuard::onCompleteRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
DbgPrintMain (("\nDiskGuard::onCompleteRemoveDevice (%08x, %08x)\n", pDeviceObject, pIrp));
  detach ();
#pragma message (__WARNING__ "_fixup_ DiskGuard::onCompleteRemoveDevice implement delete filter device on remove pnp device")  
  m_ptrDriver->onRemoveDevice (m_pDeviceObject, m_pTargetDeviceObject);
  return KFilterDevice::onCompleteRemoveDevice (pDeviceObject, pIrp, pUserContext);
} // onCompleteRemoveDevice

void DiskGuard::syncSettingFilterWithTarget (PDEVICE_OBJECT pDeviceObject, PDEVICE_OBJECT pLowerDeviceObject)
{
  ULONG propFlags = pLowerDeviceObject->Flags & FILTER_DEVICE_PROPOGATE_FLAGS;
  pDeviceObject->Flags |= propFlags;

  propFlags = pLowerDeviceObject->Characteristics & FILTER_DEVICE_PROPOGATE_CHARACTERISTICS;
  pDeviceObject->Characteristics |= propFlags;
} // syncSettingFilterWithTarget

NTSTATUS DiskGuard::forwardIrpSynchronous (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, bool noCompletion)
{
  KEvent event (NotificationEvent, false);
  
  IoCopyCurrentIrpStackLocationToNext (pIrp);
  if (false == noCompletion)
    setIrpCompletion (pIrp, PtrToKHandlerContext (new KHandlerContext (m_pDeviceObject, &event)), SL_INVOKE_ON_CANCEL | SL_INVOKE_ON_ERROR | SL_INVOKE_ON_SUCCESS);
  NTSTATUS status = IoCallDriver (m_pLowerDeviceObject, pIrp);
  
  if (status == STATUS_PENDING) 
  {
    event.Wait ();
    status = pIrp->IoStatus.Status;
  }
  
  return status;
} // forwardIrpSynchronous

NTSTATUS DiskGuard::rejectRequest (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, IN NTSTATUS status, IN ULONG info)
{
  pIrp->IoStatus.Status      = status;
  pIrp->IoStatus.Information = info;
  IoCompleteRequest (pIrp, IO_NO_INCREMENT);
  return status;
} // rejectRequest



