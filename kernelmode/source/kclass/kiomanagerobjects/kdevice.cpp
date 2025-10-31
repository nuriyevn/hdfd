//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kdevice.cpp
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

#include "kdriver.h"
#include "kdevice.h"

using namespace kclass;

KDevice::KDevice ()
 : KDeviceObject (), 
   m_ptrDriver (m_ptrRequestDispatcher, ksptr::tag_static_cast ())
{
  kassert (true == IsValidSPtr (m_ptrDriver));
} // KDevice

KDevice::KDevice (const PtrToKRequestDispatcher& dispatcher, PDEVICE_OBJECT pDeviceObject) 
 : KDeviceObject (dispatcher, pDeviceObject), 
   m_ptrDriver (m_ptrRequestDispatcher, ksptr::tag_static_cast ())
{
  kassert (true == IsValidSPtr (m_ptrDriver));
  kassert (NULL != m_pDeviceObject);
  kassert (true == IsValidSPtr (m_ptrDriver->getHandlerResolver ()));

//  bool result = m_ptrDriver->GetHandlerResolver ()->addHandler (shared_from_this <KDevice, alloc_new <KDevice> > (), m_pDeviceObject);
//  kassert (true == result);
} // KDevice

KDevice::KDevice (const PtrToKRequestDispatcher& dispatcher, ULONG deviceExtensionSize, DEVICE_TYPE deviceType, ULONG deviceCharacteristics, bool bExclusive, PWSTR pwszDeviceName, PWSTR pwszSymLinkName)
 : KDeviceObject (dispatcher, deviceExtensionSize, deviceType, deviceCharacteristics, bExclusive, pwszDeviceName, pwszSymLinkName), 
   m_ptrDriver (m_ptrRequestDispatcher, ksptr::tag_static_cast ())
{
  kassert (true == IsValidSPtr (m_ptrDriver));
  kassert (NULL != m_pDeviceObject);
  kassert (true == IsValidSPtr (m_ptrDriver->getHandlerResolver ()));

//  bool result = m_ptrDriver->GetHandlerResolver ()->addHandler (shared_from_this <KDevice, alloc_new <KDevice> > (), m_pDeviceObject);
//  kassert (true == result);
} // KDevice

KDevice::KDevice (const KDevice& right)
 : KDeviceObject (right), 
   m_ptrDriver (right.m_ptrDriver)
{
  kassert (true == IsValidSPtr (m_ptrDriver));
} // KDevice

KDevice::~KDevice ()
{
DbgPrintMain (("\nKDevice::~KDevice () - start, this = %08x, drv = %08x, handlerRes = %08x\n", 
   this, GetRealPtrSPtr (m_ptrDriver), (NULL != GetRealPtrSPtr (m_ptrDriver)) ? GetRealPtrSPtr (m_ptrDriver->getHandlerResolver ()) : NULL));
// well-known feature - regarding smart pointer usage
//  m_ptrDriver->GetHandlerResolver ()->removeHandler (m_pDeviceObject);
//DbgPrintMain (("\nKDevice::~KDevice () - end\n"));  
} // ~KDevice

void KDevice::completeRequest (PIRP pIrp, CCHAR PriorityBoost)
{
  IoCompleteRequest (pIrp, PriorityBoost);
} // CompleteRequest

void KDevice::deferCompletion (PIRP pIrp, PIRP_COMPLETION_INFO pInfo, bool bRepeatCurrent)
{
//  m_ptrShadowDriver->DeferCompletion (pIrp, pInfo, bRepeatCurrent);
#pragma message (__WARNING__ "_fixup_ KDevice::DeferCompletion must be implement")
} // DeferCompletion

void KDevice::undoDeferCompletion (PIRP pIrp)
{
#pragma message (__WARNING__ "_fixup_ KDevice::UndoDeferCompletion must be implement")
} // UndoDeferCompletion

bool KDevice::setIrpCompletion (PIRP pIrp, PtrToKHandlerContext& handlerContext, UCHAR invokeControl)
{
  return m_ptrDriver->setIrpCompletion (pIrp, handlerContext, invokeControl);
//#pragma message (__WARNING__ "_fixup_ KDevice::SetIrpCompletion do not implement")
//  return false;
} // SetIrpCompletion

bool KDevice::setCancelRoutine (PIRP pIrp, bool bOwnQueue)
{
  return m_ptrDriver->setCancelRoutine (pIrp, bOwnQueue);
} // SetCancelRoutine

bool KDevice::resetCancelRoutine (PIRP pIrp, bool bOwnQueue)
{
  return m_ptrDriver->resetCancelRoutine (pIrp, bOwnQueue);
} // ResetCancelRoutine

//
// request handlers functions
//

NTSTATUS KDevice::onIrpDispatch (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  NTSTATUS NtStatus = STATUS_INVALID_DEVICE_REQUEST;
  pIrp->IoStatus.Status = NtStatus;
  pIrp->IoStatus.Information = 0;
  IoCompleteRequest (pIrp, IO_NO_INCREMENT);
  return NtStatus;
} // onIrpDispatch

NTSTATUS KDevice::onIrpCompletion (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, void* pUserContext)
{
//  return m_ptrRequestDispatcher->ContinueIrpCompletion (pDeviceObject, pIrp, pInfo);
  return STATUS_SUCCESS;
} // onIrpCompletion

void KDevice::onIrpCancellation (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  IoReleaseCancelSpinLock (pIrp->CancelIrql);
  pIrp->IoStatus.Status      = STATUS_CANCELLED;
  pIrp->IoStatus.Information = 0;
  IoCompleteRequest (pIrp, IO_NO_INCREMENT);
} // onIrpCancellation


BOOLEAN  KDevice::onFastIoCheckIfPossible (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN BOOLEAN CheckForReadOperation, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoCheckIfPossible

BOOLEAN  KDevice::onFastIoRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, OUT PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoRead

BOOLEAN  KDevice::onFastIoWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoWrite

BOOLEAN  KDevice::onFastIoQueryBasicInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_BASIC_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoQueryBasicInfo

BOOLEAN  KDevice::onFastIoQueryStandardInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_STANDARD_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoQueryStandardInfo

BOOLEAN  KDevice::onFastIoLock (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, BOOLEAN FailImmediately, BOOLEAN ExclusiveLock, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoLock

BOOLEAN  KDevice::onFastIoUnlockSingle (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoUnlockSingle

BOOLEAN  KDevice::onFastIoUnlockAll (IN PFILE_OBJECT FileObject, PEPROCESS ProcessId, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoUnlockAll

BOOLEAN  KDevice::onFastIoUnlockAllByKey (IN PFILE_OBJECT FileObject, PVOID ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoUnlockAllByKey

BOOLEAN  KDevice::onFastIoDeviceControl (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, IN PVOID InputBuffer OPTIONAL, IN ULONG InputBufferLength, OUT PVOID OutputBuffer OPTIONAL, IN ULONG OutputBufferLength, IN ULONG IoControlCode, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoDeviceControl

void KDevice::onFastIoAcquireFileForNtCreateSection (IN PFILE_OBJECT FileObject)
{
  
} // onFastIoAcquireFileForNtCreateSection

void KDevice::onFastIoReleaseFileForNtCreateSection (IN PFILE_OBJECT FileObject)
{
  
} // onFastIoReleaseFileForNtCreateSection

void KDevice::onFastIoDetachDevice (IN PDEVICE_OBJECT SourceDevice, IN PDEVICE_OBJECT TargetDevice)
{
  
} // onFastIoDetachDevice

BOOLEAN  KDevice::onFastIoQueryNetworkOpenInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_NETWORK_OPEN_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoQueryNetworkOpenInfo

NTSTATUS KDevice::onFastIoAcquireForModWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER EndingOffset, OUT PERESOURCE *ResourceToRelease, IN PDEVICE_OBJECT DeviceObject)
{
  return STATUS_NOT_SUPPORTED;
} // onFastIoAcquireForModWrite

BOOLEAN  KDevice::onFastIoMdlRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoMdlRead

BOOLEAN  KDevice::onFastIoMdlReadComplete (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoMdlReadComplete

BOOLEAN  KDevice::onFastIoPrepareMdlWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoPrepareMdlWrite

BOOLEAN  KDevice::onFastIoMdlWriteComplete (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoMdlWriteComplete

BOOLEAN  KDevice::onFastIoReadCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, OUT struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoReadCompressed

BOOLEAN  KDevice::onFastIoWriteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, IN PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoWriteCompressed

BOOLEAN  KDevice::onFastIoMdlReadCompleteCompressed (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoMdlReadCompleteCompressed

BOOLEAN  KDevice::onFastIoMdlWriteCompleteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoMdlWriteCompleteCompressed

BOOLEAN  KDevice::onFastIoQueryOpen (IN PIRP Irp, OUT PFILE_NETWORK_OPEN_INFORMATION NetworkInformation, IN PDEVICE_OBJECT DeviceObject)
{
//DbgPrint ("\nKSDev::onFastIoQueryOpen (pIrp = %08x, FileInfo = %08x, Dev = %08x)\n", Irp, NetworkInformation, DeviceObject);
  return FALSE;
} // onFastIoQueryOpen

NTSTATUS KDevice::onFastIoReleaseForModWrite (IN PFILE_OBJECT FileObject, IN PERESOURCE ResourceToRelease, IN PDEVICE_OBJECT DeviceObject)
{
  return STATUS_NOT_SUPPORTED;
} // onFastIoReleaseForModWrite

NTSTATUS KDevice::onFastIoAcquireForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject)
{
  return STATUS_NOT_SUPPORTED;
} // onFastIoAcquireForCcFlush

NTSTATUS KDevice::onFastIoReleaseForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject)
{
  return STATUS_NOT_SUPPORTED;
} // onFastIoReleaseForCcFlush





