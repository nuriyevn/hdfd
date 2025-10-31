//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kshadowdevice.cpp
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

#include "kshadowdevice.h"
#include "kshadowdriver.h"

using namespace kclass;

KShadowDevice::KShadowDevice ()
             : KDeviceObject (), m_ptrShadowDriver (m_ptrRequestDispatcher, ksptr::tag_static_cast ())
{
  kassert (true == IsValidSPtr (m_ptrShadowDriver));
} // KShadowDevice

KShadowDevice::KShadowDevice (const PtrToKRequestDispatcher& dispatcher, PDEVICE_OBJECT pDeviceObject) 
             : KDeviceObject (dispatcher, pDeviceObject), m_ptrShadowDriver (m_ptrRequestDispatcher, ksptr::tag_static_cast ())
{
  kassert (true == IsValidSPtr (m_ptrShadowDriver));
} // KShadowDevice

KShadowDevice::KShadowDevice (const KShadowDevice& rKDeviceObject)
             : KDeviceObject (rKDeviceObject), m_ptrShadowDriver (rKDeviceObject.m_ptrShadowDriver)
{
  kassert (true == IsValidSPtr (m_ptrShadowDriver));
} // KShadowDevice

KShadowDevice::~KShadowDevice ()
{

} // ~KShadowDevice

void KShadowDevice::completeRequest (PIRP pIrp, CCHAR PriorityBoost)
{
  m_ptrShadowDriver->completeRequest (pIrp, PriorityBoost);
} // CompleteRequest

void KShadowDevice::deferCompletion (PIRP pIrp, PIRP_COMPLETION_INFO pInfo, bool bRepeatCurrent)
{
  m_ptrShadowDriver->deferCompletion (pIrp, pInfo, bRepeatCurrent);
} // DeferCompletion

void KShadowDevice::undoDeferCompletion (PIRP pIrp)
{
  m_ptrShadowDriver->undoDeferCompletion (pIrp);
} // UndoDeferCompletion

bool KShadowDevice::setIrpCompletion (PIRP pIrp, PtrToKHandlerContext& handlerContext, UCHAR invokeControl)
{
  return m_ptrShadowDriver->setIrpCompletion (pIrp, handlerContext, invokeControl);
} // SetIrpCompletion

bool KShadowDevice::setCancelRoutine (PIRP pIrp, bool bOwnQueue)
{
  return m_ptrShadowDriver->setCancelRoutine (pIrp, bOwnQueue);
} // SetCancelRoutine

bool KShadowDevice::resetCancelRoutine (PIRP pIrp, bool bOwnQueue)
{
  return m_ptrShadowDriver->resetCancelRoutine (pIrp, bOwnQueue);
} // ResetCancelRoutine

//
// request handlers functions
//

NTSTATUS KShadowDevice::onIrpDispatch (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
//DbgPrint ("\nKShadowDevice::onIrpDispatch(%u): start m_ptrRequestDispatcher = %08x\n", sizeof (m_ptrRequestDispatcher), GetRealPtrSPtr (m_ptrRequestDispatcher));
  //return ((KShadowDriver*)(GetRealPtrSPtr (m_ptrRequestDispatcher)))->CallLowerDriver (pDeviceObject, pIrp);
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->callLowerDriver (pDeviceObject, pIrp);
  //return STATUS_SUCCESS;
} // onIrpDispatch

NTSTATUS KShadowDevice::onIrpCompletion (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, void* pUserContext)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->continueIrpCompletion (pDeviceObject, pIrp, (KRequestHandler::PIRP_COMPLETION_INFO) pUserContext);
} // onIrpCompletion

void KShadowDevice::onIrpCancellation (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  IoReleaseCancelSpinLock (pIrp->CancelIrql);
  pIrp->IoStatus.Status      = STATUS_CANCELLED;
  pIrp->IoStatus.Information = 0;
  IoCompleteRequest (pIrp, IO_NO_INCREMENT);
} // onIrpCancellation

BOOLEAN  KShadowDevice::onFastIoCheckIfPossible (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN BOOLEAN CheckForReadOperation, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoBoolean (KRequestHandler::FastIoCheckIfPossible, FileObject, FileOffset, Length, Wait, LockKey, CheckForReadOperation, IoStatus, DeviceObject);
} // onFastIoCheckIfPossible

BOOLEAN  KShadowDevice::onFastIoRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, OUT PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoBoolean (KRequestHandler::FastIoRead, FileObject, FileOffset, Length, Wait, LockKey, Buffer, IoStatus, DeviceObject);
} // onFastIoRead

BOOLEAN  KShadowDevice::onFastIoWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoBoolean (KRequestHandler::FastIoWrite, FileObject, FileOffset, Length, Wait, LockKey, Buffer, IoStatus, DeviceObject);
} // onFastIoWrite

BOOLEAN  KShadowDevice::onFastIoQueryBasicInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_BASIC_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoBoolean (KRequestHandler::FastIoQueryBasicInfo, FileObject, Wait, Buffer, IoStatus, DeviceObject);
} // onFastIoQueryBasicInfo

BOOLEAN  KShadowDevice::onFastIoQueryStandardInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_STANDARD_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoBoolean (KRequestHandler::FastIoQueryStandardInfo, FileObject, Wait, Buffer, IoStatus, DeviceObject);
} // onFastIoQueryStandardInfo

BOOLEAN  KShadowDevice::onFastIoLock (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, BOOLEAN FailImmediately, BOOLEAN ExclusiveLock, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoBoolean (KRequestHandler::FastIoLock, FileObject, FileOffset, Length, ProcessId, Key, FailImmediately, ExclusiveLock, IoStatus, DeviceObject);
} // onFastIoLock

BOOLEAN  KShadowDevice::onFastIoUnlockSingle (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoBoolean (KRequestHandler::FastIoUnlockSingle, FileObject, FileOffset, Length, ProcessId, Key, IoStatus, DeviceObject);
} // onFastIoUnlockSingle

BOOLEAN  KShadowDevice::onFastIoUnlockAll (IN PFILE_OBJECT FileObject, PEPROCESS ProcessId, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoBoolean (KRequestHandler::FastIoUnlockAll, FileObject, ProcessId, IoStatus, DeviceObject);
} // onFastIoUnlockAll

BOOLEAN  KShadowDevice::onFastIoUnlockAllByKey (IN PFILE_OBJECT FileObject, PVOID ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoBoolean (KRequestHandler::FastIoUnlockAllByKey, FileObject, ProcessId, Key, IoStatus, DeviceObject);
} // onFastIoUnlockAllByKey

BOOLEAN  KShadowDevice::onFastIoDeviceControl (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, IN PVOID InputBuffer OPTIONAL, IN ULONG InputBufferLength, OUT PVOID OutputBuffer OPTIONAL, IN ULONG OutputBufferLength, IN ULONG IoControlCode, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoBoolean (KRequestHandler::FastIoDeviceControl, FileObject, Wait, InputBuffer, InputBufferLength, OutputBuffer, OutputBufferLength, IoControlCode, IoStatus, DeviceObject);
} // onFastIoDeviceControl

void KShadowDevice::onFastIoAcquireFileForNtCreateSection (IN PFILE_OBJECT FileObject)
{
  /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoVoid (KRequestHandler::FastIoAcquireFileForNtCreateSection, FileObject);
} // onFastIoAcquireFileForNtCreateSection

void KShadowDevice::onFastIoReleaseFileForNtCreateSection (IN PFILE_OBJECT FileObject)
{
  /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoVoid (KRequestHandler::FastIoReleaseFileForNtCreateSection, FileObject);
} // onFastIoReleaseFileForNtCreateSection

void KShadowDevice::onFastIoDetachDevice (IN PDEVICE_OBJECT SourceDevice, IN PDEVICE_OBJECT TargetDevice)
{
  /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoVoid (KRequestHandler::FastIoDetachDevice, SourceDevice, TargetDevice);
} // onFastIoDetachDevice

BOOLEAN  KShadowDevice::onFastIoQueryNetworkOpenInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_NETWORK_OPEN_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoBoolean (KRequestHandler::FastIoQueryNetworkOpenInfo, FileObject, Wait, Buffer, IoStatus, DeviceObject);
} // onFastIoQueryNetworkOpenInfo

NTSTATUS KShadowDevice::onFastIoAcquireForModWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER EndingOffset, OUT PERESOURCE *ResourceToRelease, IN PDEVICE_OBJECT DeviceObject)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoNtStatus (KRequestHandler::FastIoAcquireForModWrite, FileObject, EndingOffset, ResourceToRelease, DeviceObject);
} // onFastIoAcquireForModWrite

BOOLEAN  KShadowDevice::onFastIoMdlRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoBoolean (KRequestHandler::FastIoMdlRead, FileObject, FileOffset, Length, LockKey, MdlChain, IoStatus, DeviceObject);
} // onFastIoMdlRead

BOOLEAN  KShadowDevice::onFastIoMdlReadComplete (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoBoolean (KRequestHandler::FastIoMdlReadComplete, FileObject, MdlChain, DeviceObject);
} // onFastIoMdlReadComplete

BOOLEAN  KShadowDevice::onFastIoPrepareMdlWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoBoolean (KRequestHandler::FastIoPrepareMdlWrite, FileObject, FileOffset, Length, LockKey, MdlChain, IoStatus, DeviceObject);
} // onFastIoPrepareMdlWrite

BOOLEAN  KShadowDevice::onFastIoMdlWriteComplete (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoBoolean (KRequestHandler::FastIoMdlWriteComplete, FileObject, FileOffset, MdlChain, DeviceObject);
} // onFastIoMdlWriteComplete

BOOLEAN  KShadowDevice::onFastIoReadCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, OUT struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoBoolean (KRequestHandler::FastIoReadCompressed, FileObject, FileOffset, Length, LockKey, Buffer, MdlChain, IoStatus, CompressedDataInfo, CompressedDataInfoLength, DeviceObject);
} // onFastIoReadCompressed

BOOLEAN  KShadowDevice::onFastIoWriteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, IN PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoBoolean (KRequestHandler::FastIoWriteCompressed, FileObject, FileOffset, Length, LockKey, Buffer, MdlChain, IoStatus, CompressedDataInfo, CompressedDataInfoLength, DeviceObject);
} // onFastIoWriteCompressed

BOOLEAN  KShadowDevice::onFastIoMdlReadCompleteCompressed (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoBoolean (KRequestHandler::FastIoMdlReadCompleteCompressed, FileObject, MdlChain, DeviceObject);
} // onFastIoMdlReadCompleteCompressed

BOOLEAN  KShadowDevice::onFastIoMdlWriteCompleteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoBoolean (KRequestHandler::FastIoMdlWriteCompleteCompressed, FileObject, FileOffset, MdlChain, DeviceObject);
} // onFastIoMdlWriteCompleteCompressed

BOOLEAN  KShadowDevice::onFastIoQueryOpen (IN PIRP Irp, OUT PFILE_NETWORK_OPEN_INFORMATION NetworkInformation, IN PDEVICE_OBJECT DeviceObject)
{
//DbgPrint ("\nKSDev::onFastIoQueryOpen (pIrp = %08x, FileInfo = %08x, Dev = %08x)\n", Irp, NetworkInformation, DeviceObject);
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoBoolean (KRequestHandler::FastIoQueryOpen, Irp, NetworkInformation, DeviceObject);
} // onFastIoQueryOpen

NTSTATUS KShadowDevice::onFastIoReleaseForModWrite (IN PFILE_OBJECT FileObject, IN PERESOURCE ResourceToRelease, IN PDEVICE_OBJECT DeviceObject)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoNtStatus (KRequestHandler::FastIoReleaseForModWrite, FileObject, ResourceToRelease, DeviceObject);
} // onFastIoReleaseForModWrite

NTSTATUS KShadowDevice::onFastIoAcquireForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoNtStatus (KRequestHandler::FastIoAcquireForCcFlush, FileObject, DeviceObject);
} // onFastIoAcquireForCcFlush

NTSTATUS KShadowDevice::onFastIoReleaseForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject)
{
  return /*m_ptrRequestDispatcher*/m_ptrShadowDriver->InvokeLowerFastIoNtStatus (KRequestHandler::FastIoReleaseForCcFlush, FileObject, DeviceObject);
} // onFastIoReleaseForCcFlush





