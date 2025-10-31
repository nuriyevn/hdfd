//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kdriver.cpp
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

#include "kdriver.h"

#pragma message (__WARNING__ "_fixup_ KDriver::Destroy & delete handlers for correct unload driver")

using namespace kclass;

KDriver::PtrToKDriver KDriver::m_Driver = KDriver::PtrToKDriver (NULL);
KFastMutex            KDriver::m_InstanceSyncObject;
FAST_IO_DISPATCH KDriver::m_GlobalFastIo = 
{
  sizeof (FAST_IO_DISPATCH), 
  FastIoCheckIfPossible,
  FastIoRead,
  FastIoWrite,
  FastIoQueryBasicInfo,
  FastIoQueryStandardInfo,
  FastIoLock,
  FastIoUnlockSingle,
  FastIoUnlockAll,
  FastIoUnlockAllByKey,
  FastIoDeviceControl,
  FastIoAcquireFileForNtCreateSection,
  FastIoReleaseFileForNtCreateSection,
  FastIoDetachDevice,
  
  //
  // new for NT 4.0
  //
  FastIoQueryNetworkOpenInfo,
  FastIoAcquireForModWrite,
  FastIoMdlRead,
  FastIoMdlReadComplete,
  FastIoPrepareMdlWrite,
  FastIoMdlWriteComplete,
  FastIoReadCompressed,
  FastIoWriteCompressed,
  FastIoMdlReadCompleteCompressed,
  FastIoMdlWriteCompleteCompressed,
  FastIoQueryOpen,
  FastIoReleaseForModWrite,
  FastIoAcquireForCcFlush,
  FastIoReleaseForCcFlush
};


KDriver::KDriver () 
 : KDriverObject ()
{
  memcpy (&m_FastIoDispatch, &m_GlobalFastIo, sizeof (m_GlobalFastIo));
} // KDriver

KDriver::KDriver (PDRIVER_OBJECT pDriverObject, PUNICODE_STRING RegistryPath, PtrToKHandlerResolver& ptrHandlerResolver) 
 : KDriverObject (pDriverObject, PtrToKHandlerResolver (ptrHandlerResolver))
{
  if (0 != RegistryPath->Length)
    m_registryPath = wstring (RegistryPath->Buffer, RegistryPath->Length/sizeof (wchar_t));
    
  memcpy (&m_FastIoDispatch, &m_GlobalFastIo, sizeof (m_GlobalFastIo));
} // KDriver

KDriver::KDriver (const KDriver& rKDriver)
 : KDriverObject (rKDriver),
   m_registryPath (rKDriver.m_registryPath)    
{
  memcpy (&m_FastIoDispatch, &rKDriver.m_FastIoDispatch, sizeof (rKDriver.m_FastIoDispatch));
} // KDriver

KDriver::~KDriver ()
{
  destroy ();
} // ~KDriver

bool KDriver::destroy ()
{
DbgPrintMain(("\nKDriver::Destroy ()\n"));
  KLocker locker (&m_InstanceSyncObject);
  bool bRes = true;
  
  if (true == IsValidSPtr (m_Driver))
  {
DbgPrintMain(("\nKDriver::Destroy (): m_Driver.GetReferenceCount () = %u\n", m_Driver.GetReferenceCount ()));
    //if (2 >= m_Driver.GetReferenceCount ())
    {
      m_Driver = PtrToKDriver (NULL);
      bRes = true;
    }
    //else
    //{
    //  bRes = false;
    //}
  } // if (true == IsValidSPtr (m_Driver))

DbgPrintMain(("\nKDriver::Destroy (): end => bRes = %u\n", bRes));
  return bRes;  
} // Destroy

//void KDriver::CompleteRequest (IN PIRP pIrp, IN CCHAR PriorityBoost)
//{
//  //PIO_STACK_LOCATION pStack = IoGetCurrentIrpStackLocation (pIrp);
//  //SetIrpCompletion (pIrp, pStack);
//  IofCompleteRequest (pIrp, PriorityBoost);
//} // CompleteRequest

//void KDriver::DeferCompletion (PIRP pIrp, KRequestHandler::PIRP_COMPLETION_INFO pInfo, bool bRepeatCurrent)
//{
//
//} // DeferCompletion

bool KDriver::setIrpCompletion (PIRP pIrp, PtrToKHandlerContext& handlerContext, UCHAR invokeControl)
{
  PIRP_COMPLETION_INFO info = new IRP_COMPLETION_INFO (handlerContext);
  if (NULL != info)
  {
    PIO_STACK_LOCATION pIrpStack = IoGetNextIrpStackLocation (pIrp);
    //PIO_STACK_LOCATION pIrpStack;
    //if (pIrp->StackCount == pIrp->CurrentLocation)
    //  pIrpStack = IoGetNextIrpStackLocation (pIrp);
    //else
    //  pIrpStack = IoGetCurrentIrpStackLocation (pIrp);

    m_Driver.ReferenceObject ();
    info->m_CurrentIrpStack = *pIrpStack;

    IoSetCompletionRoutine (pIrp, KDriver::IrpCompletion, info, (invokeControl & SL_INVOKE_ON_SUCCESS) != 0, (invokeControl & SL_INVOKE_ON_ERROR) != 0, (invokeControl & SL_INVOKE_ON_CANCEL) != 0);
    return true;
  }
  
  return false;
} // SetIrpCompletion

//bool KDriver::ResetIrpCompletion (PIO_STACK_LOCATION pIrpStack)
//{
//  if (NULL != pIrpStack)
//  {
//    pIrpStack->CompletionRoutine = NULL;
//    pIrpStack->Context = NULL;
//    pIrpStack->Control = 0;
//    return true;
//  }  
//
//  return false;  
//} // ResetIrpCompletion

bool KDriver::setCancelRoutine (PIRP pIrp, bool bOwnQueue)
{
  KIRQL oldIrql;
  bool  bRes = false;

//  if (false == bOwnQueue)
    IoAcquireCancelSpinLock (&oldIrql);

  bRes = (NULL != IoSetCancelRoutine (pIrp, KDriver::IrpCancellation));

//  if (false == bOwnQueue)
    IoReleaseCancelSpinLock (oldIrql);
    
  return true; //bRes;  
} // SetCancelRoutine

bool KDriver::resetCancelRoutine (PIRP pIrp, bool bOwnQueue)
{
  KIRQL oldIrql;
  bool  bRes = false;

//  if (false == bOwnQueue)
    IoAcquireCancelSpinLock (&oldIrql);

  bRes = (NULL != IoSetCancelRoutine (pIrp, NULL));

//  if (false == bOwnQueue)
    IoReleaseCancelSpinLock (oldIrql);

  return true; //bRes;  
} // ResetCancelRoutine

KDriver::PtrToKRequestHandler KDriver::getHandler (PDEVICE_OBJECT pDeviceObject, PIRP pIrp)
{
  PtrToKRequestHandler handler;
  
  if (true == IsValidSPtr (m_ptrHandlerResolver))
    handler = m_ptrHandlerResolver->getHandler (pDeviceObject, pIrp);
  
  return handler;
} // getHandler

//
// handlers
//

NTSTATUS KDriver::onDriverEntry ()
{
  for (int i = 0; i <= IRP_MJ_MAXIMUM_FUNCTION; ++i)
  {
    InterlockedExchangePointer (reinterpret_cast<volatile PVOID*> (&m_pDriverObject->MajorFunction[i]), KDriver::IrpDispatch);
  }

  //m_pDriverObject->FastIoDispatch = &m_FastIoDispatch;
  return STATUS_UNSUCCESSFUL;
} // onDriverEntry

void KDriver::onDriverUnload ()
{
  
} // onDriverUnload

void KDriver::setAddDevice ()
{
  m_pDriverObject->DriverExtension->AddDevice = KDriver::AddDevice;
} // setAddDevice

void KDriver::resetAddDevice ()
{
  m_pDriverObject->DriverExtension->AddDevice = NULL;
} // resetAddDevice

NTSTATUS KDriver::onAddDevice (IN PDRIVER_OBJECT DriverObject, IN PDEVICE_OBJECT PhysicalDeviceObject)
{
  return STATUS_SUCCESS;
} // onAddDevice

void KDriver::onRemoveDevice (IN PDEVICE_OBJECT FilterDeviceObject, IN PDEVICE_OBJECT PhysicalDeviceObject)
{

} // onRemoveDevice

NTSTATUS KDriver::onIrpDispatch (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
//DbgPrintMain (("\nKDriver::onIrpDispatch (%08x, %08x): mj = %04x, mn = %04x\n", pDeviceObject, pIrp, IoGetCurrentIrpStackLocation (pIrp)->MajorFunction, IoGetCurrentIrpStackLocation (pIrp)->MinorFunction));
  NTSTATUS             NtStatus = STATUS_INVALID_DEVICE_REQUEST;
  PtrToKRequestHandler handler  = getHandler (pDeviceObject, pIrp);
  
  if (true == IsValidSPtr (handler)) 
  {
    NtStatus = handler->onIrpDispatch (pDeviceObject, pIrp);
  }
  else
  {
    NtStatus = STATUS_INVALID_DEVICE_REQUEST;
    pIrp->IoStatus.Status = NtStatus;
    pIrp->IoStatus.Information = 0;
    IoCompleteRequest (pIrp, IO_NO_INCREMENT);
  }
  
  return NtStatus;
} // onIrpDispatch

NTSTATUS KDriver::onIrpCompletion (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, void* pUserContext)
{
  PIRP_COMPLETION_INFO info     = (PIRP_COMPLETION_INFO) pUserContext;
//DbgPrintMain (("\nKDriver::onIrpCompletion (%08x, %08x): %08x, %08x\n", pDeviceObject, pIrp, pUserContext, (NULL == pUserContext) ? NULL : GetRealPtrSPtr (info->m_handlerContext)));

  NTSTATUS             NtStatus = STATUS_SUCCESS;
  PtrToKRequestHandler handler  = getHandler (reinterpret_cast <PDEVICE_OBJECT> (info->m_handlerContext->m_key), pIrp);
  
#pragma message (__WARNING__ "_fixup_ KDriver::onIrpCompletion (): IoMarkIrpPending move to RequestHandler or not?????")
  if (pIrp->StackCount >= pIrp->CurrentLocation)
  {
//DbgPrintMain (("\nKDriver::onIrpCompletion (%08x, %08x): stackCount = %u, currentloc = %u\n", pDeviceObject, pIrp, pIrp->StackCount, pIrp->CurrentLocation));
    if (pIrp->PendingReturned)
      IoMarkIrpPending (pIrp);
  }  

  if (true == IsValidSPtr (handler)) 
    NtStatus = handler->onIrpCompletion (pDeviceObject, pIrp, pUserContext);
  
  info->DereferenceObject ();
  m_Driver.DereferenceObject ();

  return NtStatus;
} // onIrpCompletion

void KDriver::onIrpCancellation (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  PtrToKRequestHandler handler  = getHandler (pDeviceObject, pIrp);
  if (true == IsValidSPtr (handler)) 
  {
    handler->onIrpCancellation (pDeviceObject, pIrp);
  }
  else  
  {
    IoReleaseCancelSpinLock (pIrp->CancelIrql);
    pIrp->IoStatus.Status      = STATUS_CANCELLED;
    pIrp->IoStatus.Information = 0;
    IoCompleteRequest (pIrp, IO_NO_INCREMENT);
  }    
} // onIrpCancellation
         
BOOLEAN  KDriver::onFastIoCheckIfPossible (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN BOOLEAN CheckForReadOperation, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN              bRes     = FALSE;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    bRes = handler->onFastIoCheckIfPossible (FileObject, FileOffset, Length, Wait, LockKey, CheckForReadOperation, IoStatus, DeviceObject);
  
  return bRes;
} // onFastIoCheckIfPossible

BOOLEAN  KDriver::onFastIoRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, OUT PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN              bRes     = FALSE;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    bRes = handler->onFastIoRead (FileObject, FileOffset, Length, Wait, LockKey, Buffer, IoStatus, DeviceObject);
  
  return bRes;
} // onFastIoRead

BOOLEAN  KDriver::onFastIoWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN              bRes     = FALSE;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    bRes = handler->onFastIoWrite (FileObject, FileOffset, Length, Wait, LockKey, Buffer, IoStatus, DeviceObject);
  
  return bRes;
} // onFastIoWrite

BOOLEAN  KDriver::onFastIoQueryBasicInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_BASIC_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN              bRes     = FALSE;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    bRes = handler->onFastIoQueryBasicInfo (FileObject, Wait, Buffer, IoStatus, DeviceObject);
  
  return bRes;
} // onFastIoQueryBasicInfo

BOOLEAN  KDriver::onFastIoQueryStandardInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_STANDARD_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN              bRes     = FALSE;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    bRes = handler->onFastIoQueryStandardInfo (FileObject, Wait, Buffer, IoStatus, DeviceObject);
  
  return bRes;
} // onFastIoQueryStandardInfo

BOOLEAN  KDriver::onFastIoLock (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, BOOLEAN FailImmediately, BOOLEAN ExclusiveLock, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN              bRes     = FALSE;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    bRes = handler->onFastIoLock (FileObject, FileOffset, Length, ProcessId, Key, FailImmediately, ExclusiveLock, IoStatus, DeviceObject);
  
  return bRes;
} // onFastIoLock

BOOLEAN  KDriver::onFastIoUnlockSingle (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN              bRes     = FALSE;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    bRes = handler->onFastIoUnlockSingle (FileObject, FileOffset, Length, ProcessId, Key, IoStatus, DeviceObject);
  
  return bRes;
} // onFastIoUnlockSingle

BOOLEAN  KDriver::onFastIoUnlockAll (IN PFILE_OBJECT FileObject, PEPROCESS ProcessId, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN              bRes     = FALSE;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    bRes = handler->onFastIoUnlockAll (FileObject, ProcessId, IoStatus, DeviceObject);
  
  return bRes;
} // onFastIoUnlockAll

BOOLEAN  KDriver::onFastIoUnlockAllByKey (IN PFILE_OBJECT FileObject, PVOID ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN              bRes     = FALSE;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    bRes = handler->onFastIoUnlockAllByKey (FileObject, ProcessId, Key, IoStatus, DeviceObject);
  
  return bRes;
} // onFastIoUnlockAllByKey

BOOLEAN  KDriver::onFastIoDeviceControl (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, IN PVOID InputBuffer OPTIONAL, IN ULONG InputBufferLength, OUT PVOID OutputBuffer OPTIONAL, IN ULONG OutputBufferLength, IN ULONG IoControlCode, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN              bRes     = FALSE;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    bRes = handler->onFastIoDeviceControl (FileObject, Wait, InputBuffer, InputBufferLength, OutputBuffer, OutputBufferLength, IoControlCode, IoStatus, DeviceObject);
  
  return bRes;
} // onFastIoDeviceControl

void     KDriver::onFastIoAcquireFileForNtCreateSection (PFILE_OBJECT FileObject)
{
  PtrToKRequestHandler handler  = getHandler (FileObject->DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    handler->onFastIoAcquireFileForNtCreateSection (FileObject);
} // onFastIoAcquireFileForNtCreateSection

void     KDriver::onFastIoReleaseFileForNtCreateSection (PFILE_OBJECT FileObject)
{
  PtrToKRequestHandler handler  = getHandler (FileObject->DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    handler->onFastIoReleaseFileForNtCreateSection (FileObject);
} // onFastIoReleaseFileForNtCreateSection

void     KDriver::onFastIoDetachDevice (IN PDEVICE_OBJECT SourceDevice, IN PDEVICE_OBJECT TargetDevice)
{
  PtrToKRequestHandler handler  = getHandler (SourceDevice, NULL);
  
  if (true == IsValidSPtr (handler)) 
    handler->onFastIoDetachDevice (SourceDevice, TargetDevice);
} // onFastIoDetachDevice

BOOLEAN  KDriver::onFastIoQueryNetworkOpenInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_NETWORK_OPEN_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN              bRes     = FALSE;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    bRes = handler->onFastIoQueryNetworkOpenInfo (FileObject, Wait, Buffer, IoStatus, DeviceObject);
  
  return bRes;
} // onFastIoQueryNetworkOpenInfo

NTSTATUS KDriver::onFastIoAcquireForModWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER EndingOffset, OUT PERESOURCE *ResourceToRelease, IN PDEVICE_OBJECT DeviceObject)
{
  NTSTATUS             NtStatus = STATUS_NOT_SUPPORTED;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    NtStatus = handler->onFastIoAcquireForModWrite (FileObject, EndingOffset, ResourceToRelease, DeviceObject);
  
  return NtStatus;
} // onFastIoAcquireForModWrite

BOOLEAN  KDriver::onFastIoMdlRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN              bRes     = FALSE;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    bRes = handler->onFastIoMdlRead (FileObject, FileOffset, Length, LockKey, MdlChain, IoStatus, DeviceObject);
  
  return bRes;
} // onFastIoMdlRead

BOOLEAN  KDriver::onFastIoMdlReadComplete (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN              bRes     = FALSE;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    bRes = handler->onFastIoMdlReadComplete (FileObject, MdlChain, DeviceObject);
  
  return bRes;
} // onFastIoMdlReadComplete

BOOLEAN  KDriver::onFastIoPrepareMdlWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN              bRes     = FALSE;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    bRes = handler->onFastIoPrepareMdlWrite (FileObject, FileOffset, Length, LockKey, MdlChain, IoStatus, DeviceObject);
  
  return bRes;
} // onFastIoPrepareMdlWrite

BOOLEAN  KDriver::onFastIoMdlWriteComplete (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN              bRes     = FALSE;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    bRes = handler->onFastIoMdlWriteComplete (FileObject, FileOffset, MdlChain, DeviceObject);
  
  return bRes;
} // onFastIoMdlWriteComplete

BOOLEAN  KDriver::onFastIoReadCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, OUT struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN              bRes     = FALSE;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    bRes = handler->onFastIoReadCompressed (FileObject, FileOffset, Length, LockKey, Buffer, MdlChain, IoStatus, CompressedDataInfo, CompressedDataInfoLength, DeviceObject);
  
  return bRes;
} // onFastIoReadCompressed

BOOLEAN  KDriver::onFastIoWriteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, IN PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN              bRes     = FALSE;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    bRes = handler->onFastIoWriteCompressed (FileObject, FileOffset, Length, LockKey, Buffer, MdlChain, IoStatus, CompressedDataInfo, CompressedDataInfoLength, DeviceObject);
  
  return bRes;
} // onFastIoWriteCompressed

BOOLEAN  KDriver::onFastIoMdlReadCompleteCompressed (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN              bRes     = FALSE;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    bRes = handler->onFastIoMdlReadCompleteCompressed (FileObject, MdlChain, DeviceObject);
  
  return bRes;
} // onFastIoMdlReadCompleteCompressed

BOOLEAN  KDriver::onFastIoMdlWriteCompleteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN              bRes     = FALSE;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    bRes = handler->onFastIoMdlWriteCompleteCompressed (FileObject, FileOffset, MdlChain, DeviceObject);
  
  return bRes;
} // onFastIoMdlWriteCompleteCompressed

BOOLEAN  KDriver::onFastIoQueryOpen (IN PIRP Irp, OUT PFILE_NETWORK_OPEN_INFORMATION NetworkInformation, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN              bRes     = FALSE;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    bRes = handler->onFastIoQueryOpen (Irp, NetworkInformation, DeviceObject);
  
  return bRes;
} // onFastIoQueryOpen

NTSTATUS KDriver::onFastIoReleaseForModWrite (IN PFILE_OBJECT FileObject, IN PERESOURCE ResourceToRelease, IN PDEVICE_OBJECT DeviceObject)
{
  NTSTATUS             NtStatus = STATUS_NOT_SUPPORTED;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    NtStatus = handler->onFastIoReleaseForModWrite (FileObject, ResourceToRelease, DeviceObject);
  
  return NtStatus;
} // onFastIoReleaseForModWrite

NTSTATUS KDriver::onFastIoAcquireForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject)
{
  NTSTATUS             NtStatus = STATUS_NOT_SUPPORTED;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    NtStatus = handler->onFastIoAcquireForCcFlush (FileObject, DeviceObject);
  
  return NtStatus;
} // onFastIoAcquireForCcFlush

NTSTATUS KDriver::onFastIoReleaseForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject)
{
  NTSTATUS             NtStatus = STATUS_NOT_SUPPORTED;
  PtrToKRequestHandler handler  = getHandler (DeviceObject, NULL);
  
  if (true == IsValidSPtr (handler)) 
    NtStatus = handler->onFastIoReleaseForCcFlush (FileObject, DeviceObject);
  
  return NtStatus;
} // onFastIoReleaseForCcFlush

//
// static handlers
//

void KDriver::DriverUnload (IN PDRIVER_OBJECT pDriverObject)
{
  KDriver::Instance ()->onDriverUnload ();
} // DriverUnload

NTSTATUS KDriver::AddDevice (IN PDRIVER_OBJECT DriverObject, IN PDEVICE_OBJECT PhysicalDeviceObject)
{
  return KDriver::Instance ()->onAddDevice (DriverObject, PhysicalDeviceObject);
} // AddDevice

NTSTATUS KDriver::IrpDispatch (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  return KDriver::Instance ()->onIrpDispatch (pDeviceObject, pIrp);
} // IrpDispatch

NTSTATUS KDriver::IrpCompletion (IN PDEVICE_OBJECT DeviceObject, IN PIRP Irp, IN PVOID Context)
{
  return KDriver::Instance ()->onIrpCompletion (DeviceObject, Irp, (KRequestHandler::PIRP_COMPLETION_INFO) Context);
} // IrpCompletion

void KDriver::IrpCancellation (IN PDEVICE_OBJECT DeviceObject, IN PIRP Irp)
{
  return KDriver::Instance ()->onIrpCancellation (DeviceObject, Irp);
} // IrpCancellation
         
BOOLEAN  KDriver::FastIoCheckIfPossible (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN BOOLEAN CheckForReadOperation, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoCheckIfPossible (FileObject, FileOffset, Length, Wait, LockKey, CheckForReadOperation, IoStatus, DeviceObject);
} // FastIoCheckIfPossible

BOOLEAN  KDriver::FastIoRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, OUT PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoRead (FileObject, FileOffset, Length, Wait, LockKey, Buffer, IoStatus, DeviceObject);
} // FastIoRead

BOOLEAN  KDriver::FastIoWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoWrite (FileObject, FileOffset, Length, Wait, LockKey, Buffer, IoStatus, DeviceObject);
} // FastIoWrite

BOOLEAN  KDriver::FastIoQueryBasicInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_BASIC_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoQueryBasicInfo (FileObject, Wait, Buffer, IoStatus, DeviceObject);
} // FastIoQueryBasicInfo

BOOLEAN  KDriver::FastIoQueryStandardInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_STANDARD_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoQueryStandardInfo (FileObject, Wait, Buffer, IoStatus, DeviceObject);
} // FastIoQueryStandardInfo

BOOLEAN  KDriver::FastIoLock (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, BOOLEAN FailImmediately, BOOLEAN ExclusiveLock, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoLock (FileObject, FileOffset, Length, ProcessId, Key, FailImmediately, ExclusiveLock, IoStatus, DeviceObject);
} // FastIoLock

BOOLEAN  KDriver::FastIoUnlockSingle (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoUnlockSingle (FileObject, FileOffset, Length, ProcessId, Key, IoStatus, DeviceObject);
} // FastIoUnlockSingle

BOOLEAN  KDriver::FastIoUnlockAll (IN PFILE_OBJECT FileObject, PEPROCESS ProcessId, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoUnlockAll (FileObject, ProcessId, IoStatus, DeviceObject);
} // FastIoUnlockAll

BOOLEAN  KDriver::FastIoUnlockAllByKey (IN PFILE_OBJECT FileObject, PVOID ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoUnlockAllByKey (FileObject, ProcessId, Key, IoStatus, DeviceObject);
} // FastIoUnlockAllByKey

BOOLEAN  KDriver::FastIoDeviceControl (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, IN PVOID InputBuffer OPTIONAL, IN ULONG InputBufferLength, OUT PVOID OutputBuffer OPTIONAL, IN ULONG OutputBufferLength, IN ULONG IoControlCode, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoDeviceControl (FileObject, Wait, InputBuffer, InputBufferLength, OutputBuffer, OutputBufferLength, IoControlCode, IoStatus, DeviceObject);
} // FastIoDeviceControl

void     KDriver::FastIoAcquireFileForNtCreateSection (PFILE_OBJECT FileObject)
{
  KDriver::Instance ()->onFastIoAcquireFileForNtCreateSection (FileObject);
} // FastIoAcquireFileForNtCreateSection

void     KDriver::FastIoReleaseFileForNtCreateSection (PFILE_OBJECT FileObject)
{
  KDriver::Instance ()->onFastIoReleaseFileForNtCreateSection (FileObject);
} // FastIoReleaseFileForNtCreateSection

void     KDriver::FastIoDetachDevice (IN PDEVICE_OBJECT SourceDevice, IN PDEVICE_OBJECT TargetDevice)
{
  KDriver::Instance ()->onFastIoDetachDevice (SourceDevice, TargetDevice);
} // FastIoDetachDevice

BOOLEAN  KDriver::FastIoQueryNetworkOpenInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_NETWORK_OPEN_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoQueryNetworkOpenInfo (FileObject, Wait, Buffer, IoStatus, DeviceObject);
} // FastIoQueryNetworkOpenInfo

NTSTATUS KDriver::FastIoAcquireForModWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER EndingOffset, OUT PERESOURCE *ResourceToRelease, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoAcquireForModWrite (FileObject, EndingOffset, ResourceToRelease, DeviceObject);
} // FastIoAcquireForModWrite

BOOLEAN  KDriver::FastIoMdlRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoMdlRead (FileObject, FileOffset, Length, LockKey, MdlChain, IoStatus, DeviceObject);
} // FastIoMdlRead

BOOLEAN  KDriver::FastIoMdlReadComplete (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoMdlReadComplete (FileObject, MdlChain, DeviceObject);
} // FastIoMdlReadComplete

BOOLEAN  KDriver::FastIoPrepareMdlWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoPrepareMdlWrite (FileObject, FileOffset, Length, LockKey, MdlChain, IoStatus, DeviceObject);
} // FastIoPrepareMdlWrite

BOOLEAN  KDriver::FastIoMdlWriteComplete (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoMdlWriteComplete (FileObject, FileOffset, MdlChain, DeviceObject);
} // FastIoMdlWriteComplete

BOOLEAN  KDriver::FastIoReadCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, OUT struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoReadCompressed (FileObject, FileOffset, Length, LockKey, Buffer, MdlChain, IoStatus, CompressedDataInfo, CompressedDataInfoLength, DeviceObject);
} // FastIoReadCompressed

BOOLEAN  KDriver::FastIoWriteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, IN PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoWriteCompressed (FileObject, FileOffset, Length, LockKey, Buffer, MdlChain, IoStatus, CompressedDataInfo, CompressedDataInfoLength, DeviceObject);
} // FastIoWriteCompressed

BOOLEAN  KDriver::FastIoMdlReadCompleteCompressed (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoMdlReadCompleteCompressed (FileObject, MdlChain, DeviceObject);
} // FastIoMdlReadCompleteCompressed

BOOLEAN  KDriver::FastIoMdlWriteCompleteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoMdlWriteCompleteCompressed (FileObject, FileOffset, MdlChain, DeviceObject);
} // FastIoMdlWriteCompleteCompressed

BOOLEAN  KDriver::FastIoQueryOpen (IN PIRP Irp, OUT PFILE_NETWORK_OPEN_INFORMATION NetworkInformation, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoQueryOpen (Irp, NetworkInformation, DeviceObject);
} // FastIoQueryOpen

NTSTATUS KDriver::FastIoReleaseForModWrite (IN PFILE_OBJECT FileObject, IN PERESOURCE ResourceToRelease, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoReleaseForModWrite (FileObject, ResourceToRelease, DeviceObject);
} // FastIoReleaseForModWrite

NTSTATUS KDriver::FastIoAcquireForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoAcquireForCcFlush (FileObject, DeviceObject);
} // FastIoAcquireForCcFlush

NTSTATUS KDriver::FastIoReleaseForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject)
{
  return KDriver::Instance ()->onFastIoReleaseForCcFlush (FileObject, DeviceObject);
} // FastIoReleaseForCcFlush




