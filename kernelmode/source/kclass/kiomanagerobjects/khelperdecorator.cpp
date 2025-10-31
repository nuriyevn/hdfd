//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     khelperdecorator.cpp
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

#include "khelperdecorator.h"
#include "krequestdispatcher.h"
#include "kobjecthelper.h"

using namespace kclass;

KHelperDecorator::KHelperDecorator () 
                : KHandlerDecorator ()
{                                                      
  Init ();
} // KHelperDecorator

KHelperDecorator::KHelperDecorator (const PtrToKRequestHandler& ptrRequestHandler, const PtrToKObjectHelper& ptrObjectHelper) 
                : KHandlerDecorator (ptrRequestHandler), m_ptrObjectHelper (ptrObjectHelper)
{
  Init ();
} // KHelperDecorator

KHelperDecorator::KHelperDecorator (const KHelperDecorator& right)
                : KHandlerDecorator (right), m_ptrObjectHelper (right.m_ptrObjectHelper)
{
  Init ();
} // KHelperDecorator

KHelperDecorator::~KHelperDecorator ()
{
  Deinit ();
} // ~KHelperDecorator

KHelperDecorator& KHelperDecorator::operator= (const KHelperDecorator& right)
{
  if (this != &right)
  {
    this->~KHelperDecorator ();
    new(this) KHelperDecorator (right);
  }
  return *this;
} // operator=

KHelperDecorator::PtrToKObjectHelper KHelperDecorator::getHelper ()
{
  return m_ptrObjectHelper;
} // GetHelper

KHelperDecorator::PtrToKRequestDispatcher KHelperDecorator::getDispatcher () const
{
  return m_ptrObjectHelper->GetDispatcher (m_ptrRequestHandler);
} // GetDispatcher

void KHelperDecorator::setHelper (PtrToKObjectHelper& ptrHelper)
{
  m_ptrObjectHelper->setHelper (m_ptrRequestHandler, ptrHelper);
} // SetHelper

void* KHelperDecorator::systemObject () const // for uniquely identifications????
{
  return m_ptrObjectHelper->systemObject (m_ptrRequestHandler);
} // SystemObject
   
void KHelperDecorator::completeRequest (PIRP pIrp, CCHAR PriorityBoost)
{
  m_ptrObjectHelper->completeRequest (m_ptrRequestHandler, pIrp, PriorityBoost);
} // CompleteRequest

void KHelperDecorator::deferCompletion (PIRP pIrp, PIRP_COMPLETION_INFO pInfo, bool bRepeatCurrent)
{
  m_ptrObjectHelper->deferCompletion (m_ptrRequestHandler, pIrp, pInfo, bRepeatCurrent);
} // DeferCompletion

bool KHelperDecorator::setIrpCompletion (PIRP pIrp, PtrToKHandlerContext& handlerContext, UCHAR invokeControl)
{
  return m_ptrObjectHelper->setIrpCompletion (m_ptrRequestHandler, pIrp, handlerContext, invokeControl);
} // SetIrpCompletion

bool KHelperDecorator::setCancelRoutine (PIRP pIrp, bool bOwnQueue)
{
  return m_ptrObjectHelper->setCancelRoutine (m_ptrRequestHandler, pIrp, bOwnQueue);
} // SetCancelRoutine

bool KHelperDecorator::resetCancelRoutine (PIRP pIrp, bool bOwnQueue)
{
  return m_ptrObjectHelper->resetCancelRoutine (m_ptrRequestHandler, pIrp, bOwnQueue);
} // ResetCancelRoutine

//
// request handlers functions
//

NTSTATUS KHelperDecorator::onIrpDispatch (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  return m_ptrObjectHelper->onIrpDispatch (m_ptrRequestHandler, pDeviceObject, pIrp);
} // onIrpDispatch

NTSTATUS KHelperDecorator::onIrpCompletion (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, void* pUserContext)
{
  return m_ptrObjectHelper->onIrpCompletion (m_ptrRequestHandler, pDeviceObject, pIrp, pUserContext);
} // onIrpCompletion

void KHelperDecorator::onIrpCancellation (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  m_ptrObjectHelper->onIrpCancellation (m_ptrRequestHandler, pDeviceObject, pIrp);
} // onIrpCancellation

BOOLEAN  KHelperDecorator::onFastIoCheckIfPossible (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN BOOLEAN CheckForReadOperation, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoCheckIfPossible (m_ptrRequestHandler, FileObject, FileOffset, Length, Wait, LockKey, CheckForReadOperation, IoStatus, DeviceObject);
} // onFastIoCheckIfPossible

BOOLEAN  KHelperDecorator::onFastIoRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, OUT PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoRead (m_ptrRequestHandler, FileObject, FileOffset, Length, Wait, LockKey, Buffer, IoStatus, DeviceObject);
} // onFastIoRead

BOOLEAN  KHelperDecorator::onFastIoWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoWrite (m_ptrRequestHandler, FileObject, FileOffset, Length, Wait, LockKey, Buffer, IoStatus, DeviceObject);
} // onFastIoWrite

BOOLEAN  KHelperDecorator::onFastIoQueryBasicInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_BASIC_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoQueryBasicInfo (m_ptrRequestHandler, FileObject, Wait, Buffer, IoStatus, DeviceObject);
} // onFastIoQueryBasicInfo

BOOLEAN  KHelperDecorator::onFastIoQueryStandardInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_STANDARD_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoQueryStandardInfo (m_ptrRequestHandler, FileObject, Wait, Buffer, IoStatus, DeviceObject);
} // onFastIoQueryStandardInfo

BOOLEAN  KHelperDecorator::onFastIoLock (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, BOOLEAN FailImmediately, BOOLEAN ExclusiveLock, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoLock (m_ptrRequestHandler, FileObject, FileOffset, Length, ProcessId, Key, FailImmediately, ExclusiveLock, IoStatus, DeviceObject);
} // onFastIoLock

BOOLEAN  KHelperDecorator::onFastIoUnlockSingle (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoUnlockSingle (m_ptrRequestHandler, FileObject, FileOffset, Length, ProcessId, Key, IoStatus, DeviceObject);
} // onFastIoUnlockSingle

BOOLEAN  KHelperDecorator::onFastIoUnlockAll (IN PFILE_OBJECT FileObject, PEPROCESS ProcessId, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoUnlockAll (m_ptrRequestHandler, FileObject, ProcessId, IoStatus, DeviceObject);
} // onFastIoUnlockAll

BOOLEAN  KHelperDecorator::onFastIoUnlockAllByKey (IN PFILE_OBJECT FileObject, PVOID ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoUnlockAllByKey (m_ptrRequestHandler, FileObject, ProcessId, Key, IoStatus, DeviceObject);
} // onFastIoUnlockAllByKey

BOOLEAN  KHelperDecorator::onFastIoDeviceControl (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, IN PVOID InputBuffer OPTIONAL, IN ULONG InputBufferLength, OUT PVOID OutputBuffer OPTIONAL, IN ULONG OutputBufferLength, IN ULONG IoControlCode, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoDeviceControl (m_ptrRequestHandler, FileObject, Wait, InputBuffer, InputBufferLength, OutputBuffer, OutputBufferLength, IoControlCode, IoStatus, DeviceObject);
} // onFastIoDeviceControl

void     KHelperDecorator::onFastIoAcquireFileForNtCreateSection (IN PFILE_OBJECT FileObject)
{
  m_ptrObjectHelper->onFastIoAcquireFileForNtCreateSection (m_ptrRequestHandler, FileObject);
} // onFastIoAcquireFileForNtCreateSection

void     KHelperDecorator::onFastIoReleaseFileForNtCreateSection (IN PFILE_OBJECT FileObject)
{
  m_ptrObjectHelper->onFastIoReleaseFileForNtCreateSection (m_ptrRequestHandler, FileObject);
} // onFastIoReleaseFileForNtCreateSection

void     KHelperDecorator::onFastIoDetachDevice (IN PDEVICE_OBJECT SourceDevice, IN PDEVICE_OBJECT TargetDevice)
{
  m_ptrObjectHelper->onFastIoDetachDevice (m_ptrRequestHandler, SourceDevice, TargetDevice);
} // onFastIoDetachDevice

BOOLEAN  KHelperDecorator::onFastIoQueryNetworkOpenInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_NETWORK_OPEN_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoQueryNetworkOpenInfo (m_ptrRequestHandler, FileObject, Wait, Buffer, IoStatus, DeviceObject);
} // onFastIoQueryNetworkOpenInfo

NTSTATUS KHelperDecorator::onFastIoAcquireForModWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER EndingOffset, OUT PERESOURCE *ResourceToRelease, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoAcquireForModWrite (m_ptrRequestHandler, FileObject, EndingOffset, ResourceToRelease, DeviceObject);
} // onFastIoAcquireForModWrite

BOOLEAN  KHelperDecorator::onFastIoMdlRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoMdlRead (m_ptrRequestHandler, FileObject, FileOffset, Length, LockKey, MdlChain, IoStatus, DeviceObject);
} // onFastIoMdlRead

BOOLEAN  KHelperDecorator::onFastIoMdlReadComplete (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoMdlReadComplete (m_ptrRequestHandler, FileObject, MdlChain, DeviceObject);
} // onFastIoMdlReadComplete

BOOLEAN  KHelperDecorator::onFastIoPrepareMdlWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoPrepareMdlWrite (m_ptrRequestHandler, FileObject, FileOffset, Length, LockKey, MdlChain, IoStatus, DeviceObject);
} // onFastIoPrepareMdlWrite

BOOLEAN  KHelperDecorator::onFastIoMdlWriteComplete (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoMdlWriteComplete (m_ptrRequestHandler, FileObject, FileOffset, MdlChain, DeviceObject);
} // onFastIoMdlWriteComplete

BOOLEAN  KHelperDecorator::onFastIoReadCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, OUT struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoReadCompressed (m_ptrRequestHandler, FileObject, FileOffset, Length, LockKey, Buffer, MdlChain, IoStatus, CompressedDataInfo, CompressedDataInfoLength, DeviceObject);
} // onFastIoReadCompressed

BOOLEAN  KHelperDecorator::onFastIoWriteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, IN PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoWriteCompressed (m_ptrRequestHandler, FileObject, FileOffset, Length, LockKey, Buffer, MdlChain, IoStatus, CompressedDataInfo, CompressedDataInfoLength, DeviceObject);
} // onFastIoWriteCompressed

BOOLEAN  KHelperDecorator::onFastIoMdlReadCompleteCompressed (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoMdlReadCompleteCompressed (m_ptrRequestHandler, FileObject, MdlChain, DeviceObject);
} // onFastIoMdlReadCompleteCompressed

BOOLEAN  KHelperDecorator::onFastIoMdlWriteCompleteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoMdlWriteCompleteCompressed (m_ptrRequestHandler, FileObject, FileOffset, MdlChain, DeviceObject);
} // onFastIoMdlWriteCompleteCompressed

BOOLEAN  KHelperDecorator::onFastIoQueryOpen (IN PIRP Irp, OUT PFILE_NETWORK_OPEN_INFORMATION NetworkInformation, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoQueryOpen (m_ptrRequestHandler, Irp, NetworkInformation, DeviceObject);
} // onFastIoQueryOpen

NTSTATUS KHelperDecorator::onFastIoReleaseForModWrite (IN PFILE_OBJECT FileObject, IN PERESOURCE ResourceToRelease, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoReleaseForModWrite (m_ptrRequestHandler, FileObject, ResourceToRelease, DeviceObject);
} // onFastIoReleaseForModWrite

NTSTATUS KHelperDecorator::onFastIoAcquireForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoAcquireForCcFlush (m_ptrRequestHandler, FileObject, DeviceObject);
} // onFastIoAcquireForCcFlush

NTSTATUS KHelperDecorator::onFastIoReleaseForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrObjectHelper->onFastIoReleaseForCcFlush (m_ptrRequestHandler, FileObject, DeviceObject);
} // onFastIoReleaseForCcFlush

void KHelperDecorator::Init ()
{
  if (
      true == IsValidSPtr (m_ptrRequestHandler) && 
      true == IsValidSPtr (m_ptrObjectHelper)
     )
  {
    m_ptrRequestHandler->SetHelper (m_ptrObjectHelper);
//    if (true == IsValidSPtr (m_ptrRequestHandler->GetDispatcher ()))
//      m_ptrRequestHandler->GetDispatcher ()->AddHelper (m_ptrObjectHelper, m_ptrRequestHandler);
  }
} // Init

void KHelperDecorator::Deinit ()
{
  if (
      true == IsValidSPtr (m_ptrRequestHandler) && 
      true == IsValidSPtr (m_ptrObjectHelper)
     )
  {
    m_ptrRequestHandler->SetHelper (PtrToKObjectHelper (NULL));
//    if (true == IsValidSPtr (m_ptrRequestHandler->GetDispatcher ()))
//      m_ptrRequestHandler->GetDispatcher ()->RemoveHelper (m_ptrRequestHandler);
  }
} // Deinit




