//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kfilterdevice.cpp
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

#include "../kiomanagerobjects/kdriver.h"
#include "kfilterdevice.h"
#include "../kutils/kutils.h"

using namespace std;
using namespace kclass;

KFilterDevice::KFilterDevice ()
    : 
    KDevice (),
    m_pTargetDeviceObject (NULL),
    m_pLowerDeviceObject (NULL)
{

} // KFilterDevice

KFilterDevice::KFilterDevice (
    const PtrToKRequestDispatcher& dispatcher, 
    PDEVICE_OBJECT pTargetDeviceObject, 
    PDEVICE_OBJECT pDeviceObject,
    PDEVICE_OBJECT pLowerDeviceObject
) 
    : 
    KDevice (dispatcher, pDeviceObject),
    m_pTargetDeviceObject (pTargetDeviceObject),
    m_pLowerDeviceObject (pLowerDeviceObject)
{
    kassert (NULL != m_pTargetDeviceObject);
    if (NULL != m_pTargetDeviceObject)
        KQueryObjectName (m_pTargetDeviceObject, m_strTargetDeviceName);
} // KFilterDevice

KFilterDevice::KFilterDevice (
    const PtrToKRequestDispatcher& dispatcher, 
    PDEVICE_OBJECT pTargetDeviceObject, 
    ULONG deviceExtensionSize, 
    DEVICE_TYPE deviceType, 
    ULONG deviceCharacteristics, 
    bool bExclusive, 
    PWSTR pwszDeviceName, 
    PWSTR pwszSymLinkName
)
    : 
    KDevice (dispatcher, deviceExtensionSize, deviceType, deviceCharacteristics, bExclusive, pwszDeviceName, pwszSymLinkName),
    m_pTargetDeviceObject (pTargetDeviceObject),
    m_pLowerDeviceObject (NULL)
{
    kassert (NULL != m_pTargetDeviceObject);
    if (NULL != m_pTargetDeviceObject)
        KQueryObjectName (m_pTargetDeviceObject, m_strTargetDeviceName);
} // KFilterDevice

//KFilterDevice::KFilterDevice (const KFilterDevice& right)
// : KDevice (right),
//   m_pTargetDeviceObject (right.m_pTargetDeviceObject),
//   m_pLowerDeviceObject (right.m_pLowerDeviceObject)
//{
//  kassert (NULL != m_pTargetDeviceObject);
//} // KDevice

KFilterDevice::~KFilterDevice ()
{

} // ~KFilterDevice

void KFilterDevice::getTargetDeviceName (wstring& name) const
{
  name.append (m_strTargetDeviceName);
} // getTargetDeviceName

bool KFilterDevice::attach ()
{
  kassert (NULL != m_pDeviceObject);
  kassert (NULL != m_pTargetDeviceObject);

  if (NULL == m_pTargetDeviceObject || NULL == m_pTargetDeviceObject)
    return false;


  bool     result   = false;
  
#ifdef _KCLASS_USE_IFS_DEF_  
  NTSTATUS ntstatus = IoAttachDeviceToDeviceStackSafe (m_pDeviceObject, m_pTargetDeviceObject, &m_pLowerDeviceObject);
  kassert (STATUS_SUCCESS == ntstatus);
  if (STATUS_SUCCESS == ntstatus)
  {
    result = true;
    m_pDeviceObject->Flags &= ~DO_DEVICE_INITIALIZING;
  }
#else  
  m_pLowerDeviceObject = IoAttachDeviceToDeviceStack (m_pDeviceObject, m_pTargetDeviceObject);
  kassert (NULL != m_pLowerDeviceObject);
  if (NULL  != m_pLowerDeviceObject)
  {
    result = true;
    m_pDeviceObject->Flags &= ~DO_DEVICE_INITIALIZING;
  }
#endif // _KCLASS_USE_IFS_DEF_  

  return result;
} // attach

void KFilterDevice::detach ()
{
  kassert (NULL != m_pDeviceObject);
  kassert (NULL != m_pLowerDeviceObject);
  IoDetachDevice (m_pLowerDeviceObject);
} // detach

void KFilterDevice::completeRequest (PIRP pIrp, CCHAR PriorityBoost)
{
  IoCompleteRequest (pIrp, PriorityBoost);
} // CompleteRequest

void KFilterDevice::deferCompletion (PIRP /*pIrp*/, PIRP_COMPLETION_INFO /*pInfo*/, bool /*bRepeatCurrent*/)
{
//  m_ptrShadowDriver->DeferCompletion (pIrp, pInfo, bRepeatCurrent);
#pragma message (__WARNING__ "_fixup_ KFilterDevice::DeferCompletion must be implement")
} // DeferCompletion

void KFilterDevice::undoDeferCompletion (PIRP /*pIrp*/)
{
#pragma message (__WARNING__ "_fixup_ KFilterDevice::UndoDeferCompletion must be implement")
} // UndoDeferCompletion

bool KFilterDevice::setIrpCompletion (PIRP pIrp, PtrToKHandlerContext& handlerContext, UCHAR invokeControl)
{
  return m_ptrDriver->setIrpCompletion (pIrp, handlerContext, invokeControl);
} // SetIrpCompletion

bool KFilterDevice::setCancelRoutine (PIRP pIrp, bool bOwnQueue)
{
  return m_ptrDriver->setCancelRoutine (pIrp, bOwnQueue);
} // SetCancelRoutine

bool KFilterDevice::resetCancelRoutine (PIRP pIrp, bool bOwnQueue)
{
  return m_ptrDriver->resetCancelRoutine (pIrp, bOwnQueue);
} // ResetCancelRoutine

NTSTATUS KFilterDevice::continueDispatch (IN PDEVICE_OBJECT /*pDeviceObject*/, IN PIRP pIrp)
{
  IoCopyCurrentIrpStackLocationToNext (pIrp);
  return IoCallDriver (m_pLowerDeviceObject, pIrp);
} // continueDispatch

NTSTATUS KFilterDevice::continueCompletion (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, void* pUserContext)
{
  return KDevice::onIrpCompletion (pDeviceObject, pIrp, pUserContext);
} // continueCompletion

//
// request handlers functions
//

NTSTATUS KFilterDevice::onIrpDispatch (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
//DbgPrintMain (("\nKFilterDevice::onIrpDispatch (%08x, %08x): mj = %04x, mn = %04x\n", pDeviceObject, pIrp, IoGetCurrentIrpStackLocation (pIrp)->MajorFunction, IoGetCurrentIrpStackLocation (pIrp)->MinorFunction));
  NTSTATUS           NtStatus    = STATUS_SUCCESS;
  PIO_STACK_LOCATION pIrpStack   = IoGetCurrentIrpStackLocation(pIrp);
  ULONG              dwMajorFn   = pIrpStack->MajorFunction;
  
  switch (dwMajorFn)
  {
    case IRP_MJ_CREATE:
         NtStatus = onCreate (pDeviceObject, pIrp);
         break;
    case IRP_MJ_CLEANUP:
         NtStatus = onCleanup (pDeviceObject, pIrp);
         break;
    case IRP_MJ_CLOSE:
         NtStatus = onClose (pDeviceObject, pIrp);
         break;
    case IRP_MJ_READ:
         NtStatus = onRead (pDeviceObject, pIrp);
         break;     
    case IRP_MJ_WRITE:
         NtStatus = onWrite (pDeviceObject, pIrp);
         break;          
    case IRP_MJ_POWER:
         NtStatus = onPower (pDeviceObject, pIrp);
         break;               
    case IRP_MJ_DEVICE_CONTROL:
         NtStatus = onDeviceControl (pDeviceObject, pIrp);
         break;     
    case IRP_MJ_PNP:
         NtStatus = onPnP (pDeviceObject, pIrp);
         break;
    case IRP_MJ_FLUSH_BUFFERS:
         NtStatus = onFlushBuffer (pDeviceObject, pIrp);
         break;
    case IRP_MJ_SHUTDOWN:
         NtStatus = onShutdown (pDeviceObject, pIrp);
         break;
    default:
         NtStatus = continueDispatch (pDeviceObject, pIrp);
         break;
  } // switch (dwMajorFn)
  
  return NtStatus;
} // onIrpDispatch

NTSTATUS KFilterDevice::onIrpCompletion (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, void* pUserContext)
{
  PIRP_COMPLETION_INFO pInfo     = static_cast <PIRP_COMPLETION_INFO> (pUserContext);
  ULONG                dwMajorFn = pInfo->m_CurrentIrpStack.MajorFunction;
  NTSTATUS             NtStatus  = STATUS_SUCCESS;
  
  switch (dwMajorFn)
  {
    case IRP_MJ_CREATE:
         NtStatus = onCompleteCreate (pDeviceObject, pIrp, pInfo);
         break;
    case IRP_MJ_CLEANUP:
         NtStatus = onCompleteCleanup (pDeviceObject, pIrp, pInfo);
         break;
    case IRP_MJ_CLOSE:
         NtStatus = onCompleteClose (pDeviceObject, pIrp, pInfo);
         break;
    case IRP_MJ_READ:
         NtStatus = onCompleteRead (pDeviceObject, pIrp, pInfo);
         break;     
    case IRP_MJ_WRITE:
         NtStatus = onCompleteWrite (pDeviceObject, pIrp, pInfo);
         break;     
    case IRP_MJ_POWER:
         NtStatus = onCompletePower (pDeviceObject, pIrp, pInfo);
         break;     
    case IRP_MJ_DEVICE_CONTROL:
         NtStatus = onCompleteDeviceControl (pDeviceObject, pIrp, pInfo);
         break;               
    case IRP_MJ_PNP:
         NtStatus = onCompletePnp (pDeviceObject, pIrp, pInfo);
         break;
    case IRP_MJ_FLUSH_BUFFERS:
         NtStatus = onCompleteFlushBuffer (pDeviceObject, pIrp, pInfo);
         break;
    case IRP_MJ_SHUTDOWN:
         NtStatus = onCompleteShutdown (pDeviceObject, pIrp, pInfo);
         break;
    default:
         NtStatus = continueCompletion (pDeviceObject, pIrp, pUserContext);
         break;
  }
  
  return NtStatus;
} // onIrpCompletion

void KFilterDevice::onIrpCancellation (IN PDEVICE_OBJECT /*pDeviceObject*/, IN PIRP pIrp)
{
  IoReleaseCancelSpinLock (pIrp->CancelIrql);
  pIrp->IoStatus.Status      = STATUS_CANCELLED;
  pIrp->IoStatus.Information = 0;
  IoCompleteRequest (pIrp, IO_NO_INCREMENT);
} // onIrpCancellation

NTSTATUS KFilterDevice::onCreate (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  return continueDispatch (pDeviceObject, pIrp);
} // onCreate

NTSTATUS KFilterDevice::onCleanup (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  return continueDispatch (pDeviceObject, pIrp);
} // onCleanup

NTSTATUS KFilterDevice::onClose (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  return continueDispatch (pDeviceObject, pIrp);
} // onClose

NTSTATUS KFilterDevice::onRead (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  return continueDispatch (pDeviceObject, pIrp);
} // onRead

NTSTATUS KFilterDevice::onWrite (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  return continueDispatch (pDeviceObject, pIrp);
} // onWrite

NTSTATUS KFilterDevice::onPower (IN PDEVICE_OBJECT /*pDeviceObject*/, IN PIRP pIrp)
{
  PoStartNextPowerIrp (pIrp);
  IoCopyCurrentIrpStackLocationToNext (pIrp);
  
  return PoCallDriver (m_pLowerDeviceObject, pIrp);
} // onPower

NTSTATUS KFilterDevice::onDeviceControl (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  return continueDispatch (pDeviceObject, pIrp);
} // onDeviceControl

NTSTATUS KFilterDevice::onPnP (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  NTSTATUS NtStatus;
  
  switch (IoGetCurrentIrpStackLocation (pIrp)->MinorFunction)
  {
    case IRP_MN_START_DEVICE:
         NtStatus = onStartDevice (pDeviceObject, pIrp);
         break;
    case IRP_MN_REMOVE_DEVICE:
         NtStatus = onRemoveDevice (pDeviceObject, pIrp);
         break;
    case IRP_MN_QUERY_REMOVE_DEVICE:
         NtStatus = onQueryRemoveDevice (pDeviceObject, pIrp);
         break;
    case IRP_MN_CANCEL_REMOVE_DEVICE:
         NtStatus = onCancelRemoveDevice (pDeviceObject, pIrp);
         break;
    default:
         NtStatus = continueDispatch (pDeviceObject, pIrp);
         break;     
  }
  
  return NtStatus;
} // onPnP

NTSTATUS KFilterDevice::onFlushBuffer (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  return continueDispatch (pDeviceObject, pIrp);
} // onFlushBuffer

NTSTATUS KFilterDevice::onStartDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  return continueDispatch (pDeviceObject, pIrp);
} // onStartDevice

NTSTATUS KFilterDevice::onRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  return continueDispatch (pDeviceObject, pIrp);
} // onRemoveDevice

NTSTATUS KFilterDevice::onQueryRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  return continueDispatch (pDeviceObject, pIrp);
} // onQueryRemoveDevice

NTSTATUS KFilterDevice::onCancelRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  return continueDispatch (pDeviceObject, pIrp);
} // onCancelRemoveDevice

NTSTATUS KFilterDevice::onShutdown (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  return continueDispatch (pDeviceObject, pIrp);
} // onShutdown

NTSTATUS KFilterDevice::onCompleteCreate (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
  return continueCompletion (pDeviceObject, pIrp, pUserContext);
} // onCompleteCreate

NTSTATUS KFilterDevice::onCompleteCleanup (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
  return continueCompletion (pDeviceObject, pIrp, pUserContext);
} // onCompleteCleanup

NTSTATUS KFilterDevice::onCompleteClose (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
  return continueCompletion (pDeviceObject, pIrp, pUserContext);
} // onCompleteClose

NTSTATUS KFilterDevice::onCompleteRead (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
  return continueCompletion (pDeviceObject, pIrp, pUserContext);
} // onCompleteRead

NTSTATUS KFilterDevice::onCompleteWrite (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
  return continueCompletion (pDeviceObject, pIrp, pUserContext);
} // onCompleteWrite

NTSTATUS KFilterDevice::onCompletePower (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
  return continueCompletion (pDeviceObject, pIrp, pUserContext);
} // onCompletePower

NTSTATUS KFilterDevice::onCompleteDeviceControl (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
  return continueCompletion (pDeviceObject, pIrp, pUserContext);
} // onCompleteDeviceControl

NTSTATUS KFilterDevice::onCompletePnp (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
  NTSTATUS NtStatus = STATUS_SUCCESS;
  
  switch (pUserContext->m_CurrentIrpStack.MinorFunction)
  {
    case IRP_MN_START_DEVICE:
         NtStatus = onCompleteStartDevice (pDeviceObject, pIrp, pUserContext);
         break;
    case IRP_MN_REMOVE_DEVICE:
         NtStatus = onCompleteRemoveDevice (pDeviceObject, pIrp, pUserContext);
         break;
    case IRP_MN_QUERY_REMOVE_DEVICE:
         NtStatus = onCompleteQueryRemoveDevice (pDeviceObject, pIrp, pUserContext);
         break;
    case IRP_MN_CANCEL_REMOVE_DEVICE:
         NtStatus = onCompleteCancelRemoveDevice (pDeviceObject, pIrp, pUserContext);
         break;               
    default:
         NtStatus = continueCompletion (pDeviceObject, pIrp, pUserContext);
         break;     
  }
         
  return NtStatus;
} // onCompletePnp

NTSTATUS KFilterDevice::onCompleteFlushBuffer (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
  return continueCompletion (pDeviceObject, pIrp, pUserContext);
} // onCompleteFlushBuffer

NTSTATUS KFilterDevice::onCompleteStartDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
  return continueCompletion (pDeviceObject, pIrp, pUserContext);
} // onCompleteStartDevice

NTSTATUS KFilterDevice::onCompleteRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
  return continueCompletion (pDeviceObject, pIrp, pUserContext);
} // onCompleteRemoveDevice

NTSTATUS KFilterDevice::onCompleteQueryRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
  return continueCompletion (pDeviceObject, pIrp, pUserContext);
} // onCompleteQueryRemoveDevice

NTSTATUS KFilterDevice::onCompleteCancelRemoveDevice (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
  return continueCompletion (pDeviceObject, pIrp, pUserContext);
} // onCompleteCancelRemoveDevice

NTSTATUS KFilterDevice::onCompleteShutdown (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, PIRP_COMPLETION_INFO pUserContext)
{
  return continueCompletion (pDeviceObject, pIrp, pUserContext);
} // onCompleteShutdown

#pragma message (__WARNING__ "_fixup_ KFilterDevice::onFastIoXXX do not implement")

BOOLEAN  KFilterDevice::onFastIoCheckIfPossible (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN BOOLEAN CheckForReadOperation, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoCheckIfPossible

BOOLEAN  KFilterDevice::onFastIoRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, OUT PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoRead

BOOLEAN  KFilterDevice::onFastIoWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoWrite

BOOLEAN  KFilterDevice::onFastIoQueryBasicInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_BASIC_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoQueryBasicInfo

BOOLEAN  KFilterDevice::onFastIoQueryStandardInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_STANDARD_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoQueryStandardInfo

BOOLEAN  KFilterDevice::onFastIoLock (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, BOOLEAN FailImmediately, BOOLEAN ExclusiveLock, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoLock

BOOLEAN  KFilterDevice::onFastIoUnlockSingle (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoUnlockSingle

BOOLEAN  KFilterDevice::onFastIoUnlockAll (IN PFILE_OBJECT FileObject, PEPROCESS ProcessId, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoUnlockAll

BOOLEAN  KFilterDevice::onFastIoUnlockAllByKey (IN PFILE_OBJECT FileObject, PVOID ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoUnlockAllByKey

BOOLEAN  KFilterDevice::onFastIoDeviceControl (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, IN PVOID InputBuffer OPTIONAL, IN ULONG InputBufferLength, OUT PVOID OutputBuffer OPTIONAL, IN ULONG OutputBufferLength, IN ULONG IoControlCode, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoDeviceControl

void KFilterDevice::onFastIoAcquireFileForNtCreateSection (IN PFILE_OBJECT FileObject)
{
  
} // onFastIoAcquireFileForNtCreateSection

void KFilterDevice::onFastIoReleaseFileForNtCreateSection (IN PFILE_OBJECT FileObject)
{
  
} // onFastIoReleaseFileForNtCreateSection

void KFilterDevice::onFastIoDetachDevice (IN PDEVICE_OBJECT SourceDevice, IN PDEVICE_OBJECT TargetDevice)
{
  
} // onFastIoDetachDevice

BOOLEAN  KFilterDevice::onFastIoQueryNetworkOpenInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_NETWORK_OPEN_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoQueryNetworkOpenInfo

NTSTATUS KFilterDevice::onFastIoAcquireForModWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER EndingOffset, OUT PERESOURCE *ResourceToRelease, IN PDEVICE_OBJECT DeviceObject)
{
  return STATUS_NOT_SUPPORTED;
} // onFastIoAcquireForModWrite

BOOLEAN  KFilterDevice::onFastIoMdlRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoMdlRead

BOOLEAN  KFilterDevice::onFastIoMdlReadComplete (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoMdlReadComplete

BOOLEAN  KFilterDevice::onFastIoPrepareMdlWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoPrepareMdlWrite

BOOLEAN  KFilterDevice::onFastIoMdlWriteComplete (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoMdlWriteComplete

BOOLEAN  KFilterDevice::onFastIoReadCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, OUT struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoReadCompressed

BOOLEAN  KFilterDevice::onFastIoWriteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, IN PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoWriteCompressed

BOOLEAN  KFilterDevice::onFastIoMdlReadCompleteCompressed (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoMdlReadCompleteCompressed

BOOLEAN  KFilterDevice::onFastIoMdlWriteCompleteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return FALSE;
} // onFastIoMdlWriteCompleteCompressed

BOOLEAN  KFilterDevice::onFastIoQueryOpen (IN PIRP Irp, OUT PFILE_NETWORK_OPEN_INFORMATION NetworkInformation, IN PDEVICE_OBJECT DeviceObject)
{
//DbgPrint ("\nKSDev::onFastIoQueryOpen (pIrp = %08x, FileInfo = %08x, Dev = %08x)\n", Irp, NetworkInformation, DeviceObject);
  return FALSE;
} // onFastIoQueryOpen

NTSTATUS KFilterDevice::onFastIoReleaseForModWrite (IN PFILE_OBJECT FileObject, IN PERESOURCE ResourceToRelease, IN PDEVICE_OBJECT DeviceObject)
{
  return STATUS_NOT_SUPPORTED;
} // onFastIoReleaseForModWrite

NTSTATUS KFilterDevice::onFastIoAcquireForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject)
{
  return STATUS_NOT_SUPPORTED;
} // onFastIoAcquireForCcFlush

NTSTATUS KFilterDevice::onFastIoReleaseForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject)
{
  return STATUS_NOT_SUPPORTED;
} // onFastIoReleaseForCcFlush





