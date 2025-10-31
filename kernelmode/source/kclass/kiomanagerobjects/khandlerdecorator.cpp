//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     khandlerdecorator.cpp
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

#include "khandlerdecorator.h"
#include "krequestdispatcher.h"
#include "kobjecthelper.h"

using namespace kclass;

KHandlerDecorator::KHandlerDecorator () 
                 : KRequestHandler (), m_ptrRequestHandler (PtrToKRequestHandler (NULL))
{                                                      
  
} // KHandlerDecorator

KHandlerDecorator::KHandlerDecorator (const PtrToKRequestHandler& ptrRequestHandler) 
                 : KRequestHandler (), m_ptrRequestHandler (ptrRequestHandler)
{
  
} // KHandlerDecorator

KHandlerDecorator::KHandlerDecorator (const KHandlerDecorator& right)
                 : KRequestHandler (right), m_ptrRequestHandler (right.m_ptrRequestHandler)
{
  
} // KHandlerDecorator

KHandlerDecorator::~KHandlerDecorator ()
{
  
} // ~KHandlerDecorator

KHandlerDecorator& KHandlerDecorator::operator= (const KHandlerDecorator& right)
{
  if (this != &right)
  {
    this->~KHandlerDecorator ();
    new(this) KHandlerDecorator (right);
  }
  return *this;
} // operator=

KHandlerDecorator::PtrToKRequestHandler KHandlerDecorator::getHandler ()
{
  return m_ptrRequestHandler;
} // GetHandler

KHandlerDecorator::PtrToKRequestDispatcher KHandlerDecorator::getDispatcher () const
{
  return m_ptrRequestHandler->getDispatcher ();
} // GetDispatcher

void KHandlerDecorator::setHelper (PtrToKObjectHelper& ptrHelper)
{
  m_ptrRequestHandler->setHelper (ptrHelper);
} // SetHelper

void* KHandlerDecorator::systemObject () const // for uniquely identifications????
{
  return m_ptrRequestHandler->systemObject ();
} // SystemObject

void KHandlerDecorator::completeRequest (PIRP pIrp, CCHAR PriorityBoost)
{
  m_ptrRequestHandler->completeRequest (pIrp, PriorityBoost);
} // CompleteRequest

void KHandlerDecorator::deferCompletion (PIRP pIrp, PIRP_COMPLETION_INFO pInfo, bool bRepeatCurrent)
{
  m_ptrRequestHandler->deferCompletion (pIrp, pInfo, bRepeatCurrent);
} // DeferCompletion

bool KHandlerDecorator::setIrpCompletion (PIRP pIrp, PtrToKHandlerContext& handlerContext, UCHAR invokeControl)
{
  return m_ptrRequestHandler->setIrpCompletion (pIrp, handlerContext, invokeControl);
} // SetIrpCompletion

bool KHandlerDecorator::setCancelRoutine (PIRP pIrp, bool bOwnQueue)
{
  return m_ptrRequestHandler->setCancelRoutine (pIrp, bOwnQueue);
} // SetCancelRoutine

bool KHandlerDecorator::resetCancelRoutine (PIRP pIrp, bool bOwnQueue)
{                       
  return m_ptrRequestHandler->resetCancelRoutine (pIrp, bOwnQueue);
} // ResetCancelRoutine

//
// request handlers functions
//

NTSTATUS KHandlerDecorator::onIrpDispatch (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  return m_ptrRequestHandler->onIrpDispatch (pDeviceObject, pIrp);
} // onIrpDispatch

NTSTATUS KHandlerDecorator::onIrpCompletion (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, void* pUserContext)
{
  return m_ptrRequestHandler->onIrpCompletion (pDeviceObject, pIrp, pUserContext);
} // onIrpCompletion

void KHandlerDecorator::onIrpCancellation (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  m_ptrRequestHandler->onIrpCancellation (pDeviceObject, pIrp);
} // onIrpCancellation

BOOLEAN  KHandlerDecorator::onFastIoCheckIfPossible (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN BOOLEAN CheckForReadOperation, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoCheckIfPossible (FileObject, FileOffset, Length, Wait, LockKey, CheckForReadOperation, IoStatus, DeviceObject);
} // onFastIoCheckIfPossible

BOOLEAN  KHandlerDecorator::onFastIoRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, OUT PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoRead (FileObject, FileOffset, Length, Wait, LockKey, Buffer, IoStatus, DeviceObject);
} // onFastIoRead

BOOLEAN  KHandlerDecorator::onFastIoWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoWrite (FileObject, FileOffset, Length, Wait, LockKey, Buffer, IoStatus, DeviceObject);
} // onFastIoWrite

BOOLEAN  KHandlerDecorator::onFastIoQueryBasicInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_BASIC_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoQueryBasicInfo (FileObject, Wait, Buffer, IoStatus, DeviceObject);
} // onFastIoQueryBasicInfo

BOOLEAN  KHandlerDecorator::onFastIoQueryStandardInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_STANDARD_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoQueryStandardInfo (FileObject, Wait, Buffer, IoStatus, DeviceObject);
} // onFastIoQueryStandardInfo

BOOLEAN  KHandlerDecorator::onFastIoLock (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, BOOLEAN FailImmediately, BOOLEAN ExclusiveLock, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoLock (FileObject, FileOffset, Length, ProcessId, Key, FailImmediately, ExclusiveLock, IoStatus, DeviceObject);
} // onFastIoLock

BOOLEAN  KHandlerDecorator::onFastIoUnlockSingle (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoUnlockSingle (FileObject, FileOffset, Length, ProcessId, Key, IoStatus, DeviceObject);
} // onFastIoUnlockSingle

BOOLEAN  KHandlerDecorator::onFastIoUnlockAll (IN PFILE_OBJECT FileObject, PEPROCESS ProcessId, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoUnlockAll (FileObject, ProcessId, IoStatus, DeviceObject);
} // onFastIoUnlockAll

BOOLEAN  KHandlerDecorator::onFastIoUnlockAllByKey (IN PFILE_OBJECT FileObject, PVOID ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoUnlockAllByKey (FileObject, ProcessId, Key, IoStatus, DeviceObject);
} // onFastIoUnlockAllByKey

BOOLEAN  KHandlerDecorator::onFastIoDeviceControl (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, IN PVOID InputBuffer OPTIONAL, IN ULONG InputBufferLength, OUT PVOID OutputBuffer OPTIONAL, IN ULONG OutputBufferLength, IN ULONG IoControlCode, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoDeviceControl (FileObject, Wait, InputBuffer, InputBufferLength, OutputBuffer, OutputBufferLength, IoControlCode, IoStatus, DeviceObject);
} // onFastIoDeviceControl

void     KHandlerDecorator::onFastIoAcquireFileForNtCreateSection (IN PFILE_OBJECT FileObject)
{
  m_ptrRequestHandler->onFastIoAcquireFileForNtCreateSection (FileObject);
} // onFastIoAcquireFileForNtCreateSection

void     KHandlerDecorator::onFastIoReleaseFileForNtCreateSection (IN PFILE_OBJECT FileObject)
{
  m_ptrRequestHandler->onFastIoReleaseFileForNtCreateSection (FileObject);
} // onFastIoReleaseFileForNtCreateSection

void     KHandlerDecorator::onFastIoDetachDevice (IN PDEVICE_OBJECT SourceDevice, IN PDEVICE_OBJECT TargetDevice)
{
  m_ptrRequestHandler->onFastIoDetachDevice (SourceDevice, TargetDevice);
} // onFastIoDetachDevice

BOOLEAN  KHandlerDecorator::onFastIoQueryNetworkOpenInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_NETWORK_OPEN_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoQueryNetworkOpenInfo (FileObject, Wait, Buffer, IoStatus, DeviceObject);
} // onFastIoQueryNetworkOpenInfo

NTSTATUS KHandlerDecorator::onFastIoAcquireForModWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER EndingOffset, OUT PERESOURCE *ResourceToRelease, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoAcquireForModWrite (FileObject, EndingOffset, ResourceToRelease, DeviceObject);
} // onFastIoAcquireForModWrite

BOOLEAN  KHandlerDecorator::onFastIoMdlRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoMdlRead (FileObject, FileOffset, Length, LockKey, MdlChain, IoStatus, DeviceObject);
} // onFastIoMdlRead

BOOLEAN  KHandlerDecorator::onFastIoMdlReadComplete (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoMdlReadComplete (FileObject, MdlChain, DeviceObject);
} // onFastIoMdlReadComplete

BOOLEAN  KHandlerDecorator::onFastIoPrepareMdlWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoPrepareMdlWrite (FileObject, FileOffset, Length, LockKey, MdlChain, IoStatus, DeviceObject);
} // onFastIoPrepareMdlWrite

BOOLEAN  KHandlerDecorator::onFastIoMdlWriteComplete (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoMdlWriteComplete (FileObject, FileOffset, MdlChain, DeviceObject);
} // onFastIoMdlWriteComplete

BOOLEAN  KHandlerDecorator::onFastIoReadCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, OUT struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoReadCompressed (FileObject, FileOffset, Length, LockKey, Buffer, MdlChain, IoStatus, CompressedDataInfo, CompressedDataInfoLength, DeviceObject);
} // onFastIoReadCompressed

BOOLEAN  KHandlerDecorator::onFastIoWriteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, IN PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoWriteCompressed (FileObject, FileOffset, Length, LockKey, Buffer, MdlChain, IoStatus, CompressedDataInfo, CompressedDataInfoLength, DeviceObject);
} // onFastIoWriteCompressed

BOOLEAN  KHandlerDecorator::onFastIoMdlReadCompleteCompressed (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoMdlReadCompleteCompressed (FileObject, MdlChain, DeviceObject);
} // onFastIoMdlReadCompleteCompressed

BOOLEAN  KHandlerDecorator::onFastIoMdlWriteCompleteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoMdlWriteCompleteCompressed (FileObject, FileOffset, MdlChain, DeviceObject);
} // onFastIoMdlWriteCompleteCompressed

BOOLEAN  KHandlerDecorator::onFastIoQueryOpen (IN PIRP Irp, OUT PFILE_NETWORK_OPEN_INFORMATION NetworkInformation, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoQueryOpen (Irp, NetworkInformation, DeviceObject);
} // onFastIoQueryOpen

NTSTATUS KHandlerDecorator::onFastIoReleaseForModWrite (IN PFILE_OBJECT FileObject, IN PERESOURCE ResourceToRelease, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoReleaseForModWrite (FileObject, ResourceToRelease, DeviceObject);
} // onFastIoReleaseForModWrite

NTSTATUS KHandlerDecorator::onFastIoAcquireForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoAcquireForCcFlush (FileObject, DeviceObject);
} // onFastIoAcquireForCcFlush

NTSTATUS KHandlerDecorator::onFastIoReleaseForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject)
{
  return m_ptrRequestHandler->onFastIoReleaseForCcFlush (FileObject, DeviceObject);
} // onFastIoReleaseForCcFlush





