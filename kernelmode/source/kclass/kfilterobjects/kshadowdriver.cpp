//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kshadowdriver.cpp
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

#include <stdarg.h>
#include "kshadowdriver.h"
#include "../ksyncobjects/kspin.h"

#pragma message (__WARNING__ "_fixup_ KShadowDriver::Unhook & KShadowDriver::Destroy for correct unload driver")

#ifndef FSRTL_FSP_TOP_LEVEL_IRP
 #define FSRTL_FSP_TOP_LEVEL_IRP         0x01
#endif // FSRTL_FSP_TOP_LEVEL_IRP

using namespace kclass;

KSpin                   KShadowDriver::m_SyncObject;
//KBTree<KShadowDriver::RefToKShadowDriver>* KShadowDriver::m_pKBTreeDrivers = NULL;
KShadowDriver::StlHookersMap KShadowDriver::m_HookDrivers;
KInterlockedCounter     KShadowDriver::m_Busy;
KInterlockedCounter     KShadowDriver::m_StackCounterAcquire;
KInterlockedCounter     KShadowDriver::m_StackCounterRelease;
//LONG                    KShadowDriver::m_dwClientsCount = 0;

FAST_IO_DISPATCH KShadowDriver::m_FastIoHook = 
{
  sizeof (FAST_IO_DISPATCH), 
  KShadowDriver::FastIoCheckIfPossible,
  KShadowDriver::FastIoRead,
  KShadowDriver::FastIoWrite,
  KShadowDriver::FastIoQueryBasicInfo,
  KShadowDriver::FastIoQueryStandardInfo,
  KShadowDriver::FastIoLock,
  KShadowDriver::FastIoUnlockSingle,
  KShadowDriver::FastIoUnlockAll,
  KShadowDriver::FastIoUnlockAllByKey,
  KShadowDriver::FastIoDeviceControl,
  KShadowDriver::FastIoAcquireFileForNtCreateSection,
  KShadowDriver::FastIoReleaseFileForNtCreateSection,
  KShadowDriver::FastIoDetachDevice,
  
  //
  // new for NT 4.0
  //
  KShadowDriver::FastIoQueryNetworkOpenInfo,
  KShadowDriver::FastIoAcquireForModWrite,
  KShadowDriver::FastIoMdlRead,
  KShadowDriver::FastIoMdlReadComplete,
  KShadowDriver::FastIoPrepareMdlWrite,
  KShadowDriver::FastIoMdlWriteComplete,
  KShadowDriver::FastIoReadCompressed,
  KShadowDriver::FastIoWriteCompressed,
  KShadowDriver::FastIoMdlReadCompleteCompressed,
  KShadowDriver::FastIoMdlWriteCompleteCompressed,
  KShadowDriver::FastIoQueryOpen,
  KShadowDriver::FastIoReleaseForModWrite,
  KShadowDriver::FastIoAcquireForCcFlush,
  KShadowDriver::FastIoReleaseForCcFlush
};

KShadowDriver::KShadowDriver ()
             : KObject (), KDriverObject (),
m_pDriverUnloadOriginal (NULL), m_pFastIoDispatchOriginal (NULL)
{
  memset (&m_FastIoDispatchHook, 0, sizeof (m_FastIoDispatchHook));
  memset (m_MajorFunctionOriginal, 0, sizeof (m_MajorFunctionOriginal));

//  InitStatic ();
} // KShadowDriver

KShadowDriver::KShadowDriver (PDRIVER_OBJECT pDriverObject, PtrToKHandlerResolver& ptrHandlerResolver)
             : KObject (), KDriverObject (pDriverObject, ptrHandlerResolver),
m_pDriverUnloadOriginal (NULL), m_pFastIoDispatchOriginal (NULL)
{
  memset (&m_FastIoDispatchHook, 0, sizeof (m_FastIoDispatchHook));
  memset (m_MajorFunctionOriginal, 0, sizeof (m_MajorFunctionOriginal));

//  InitStatic ();
} // KShadowDriver

KShadowDriver::KShadowDriver (PWSTR pwszDriverName, PtrToKHandlerResolver& ptrHandlerResolver)
             : KObject (), KDriverObject (NULL, ptrHandlerResolver),
m_pDriverUnloadOriginal (NULL), m_pFastIoDispatchOriginal (NULL)
{
  memset (&m_FastIoDispatchHook, 0, sizeof (m_FastIoDispatchHook));
  memset (m_MajorFunctionOriginal, 0, sizeof (m_MajorFunctionOriginal));

  m_pDriverObject = GetDriverObject (pwszDriverName);

//  InitStatic ();
} // KShadowDriver

KShadowDriver::KShadowDriver (const KShadowDriver& rKDriver)
             : KObject (rKDriver), KDriverObject (rKDriver)
{

} // KDriver


KShadowDriver::~KShadowDriver ()
{
//DbgPrintMain (("\nKShadowDriver::~KShadowDriver () - start\n"));
//  DestroyStatic ();
} // ~KShadowDriver

bool KShadowDriver::destroy ()
{
DbgPrintMain (("\nKShadowDriver::Destroy () - start\n"));
  bool bRes = false;
  
  setHandlerResolver (PtrToKHandlerResolver (NULL));
//  m_Handlers.Clear ();
//  m_mapHelpers.Clear ();
  if (true == unhook ())
  {
    if (m_Busy == 0 && m_ReferenceCount == 1)
    {
      bRes = true;
      DereferenceObject ();
    }  
  } // if (UnHook () == true)

  return bRes;
} // Destroy

bool KShadowDriver::hook (bool bHookUnloadable)
{
  bool bRes = false;

  if (
      DISPATCH_LEVEL < KeGetCurrentIrql ()// || 
//      NULL == m_pKBTreeDrivers || 
//      false == IsValidSPtr (ptrToSelf)
     )
    return bRes;

  if (m_pDriverObject == NULL)
    return bRes;

  if (IsHookPossible (m_pDriverObject, bHookUnloadable) == true)
  {
    m_SyncObject.Lock ();

    NTSTATUS NtStatus = ObReferenceObjectByPointer (m_pDriverObject, 0, NULL, KernelMode);
    if (NT_SUCCESS (NtStatus))
    {
      SaveOriginalCallbacks (m_pDriverObject);
      
      RefToKShadowDriver ptrShadowDriverFind;

      //
      // hook DriverObject 
      //
      //bRes = m_HookDrivers.SearchData (ptrToSelf, ptrShadowDriverFind, 0);
      //if (false == bRes)
      //{
      //  bRes = (NULL != m_HookDrivers.Insert (ptrToSelf, 0));
      //  if (true == bRes)
      //    ReferenceObject ();
      //}  

//      ptrShadowDriverFind = m_HookDrivers[(PDRIVER_OBJECT) SystemObject ()];
      StlHookersMap::iterator i = m_HookDrivers.find ((PDRIVER_OBJECT) systemObject ());
      if (i != m_HookDrivers.end ())
        ptrShadowDriverFind = (*i).second;

      bRes = IsValidSPtr (ptrShadowDriverFind);
      if (false == bRes)
      {
        m_HookDrivers[(PDRIVER_OBJECT) systemObject ()] = shared_from_this<KShadowDriver, alloc_new<KShadowDriver> > ();//ptrToSelf;
        bRes = true;
        ReferenceObject ();
      }  
      
      if (true == bRes)
      {
//        bRes = true;
//        ReferenceObject ();

        if (m_pDriverUnloadOriginal != NULL)
          //m_pDriverObject->DriverUnload = KShadowDriver::DriverUnload;
          InterlockedExchangePointer (&m_pDriverObject->DriverUnload, KShadowDriver::DriverUnload);
        if (m_pDriverObject->FastIoDispatch != NULL)
          //m_pDriverObject->FastIoDispatch = &(m_FastIoDispatchHook);
          InterlockedExchangePointer (&m_pDriverObject->FastIoDispatch, &m_FastIoDispatchHook);
        
        for (int i = 0; i <= IRP_MJ_MAXIMUM_FUNCTION; ++i)
        {
          if (m_pDriverObject->MajorFunction[i] != NULL)
            //m_pDriverObject->MajorFunction[i] = KShadowDriver::IrpDispatch;
            InterlockedExchangePointer (&m_pDriverObject->MajorFunction[i], KShadowDriver::IrpDispatch);
        }
      
//DbgPrintMain (("\nKShadowDriver::Hook (...): Hooked drivers - %u (%08x) !!!\n", m_HookDrivers.NodesInTree(), m_pDriverObject));
DbgPrintMain (("\nKShadowDriver::Hook (...): Hooked drivers - %u (%08x) !!!\n", m_HookDrivers.size(), m_pDriverObject));
      } // if (m_HookDrivers.Insert (this, 0) != NULL)
      else
      {
        ObDereferenceObject (m_pDriverObject);
      } // else if (m_HookDrivers.Insert(this, 0) != NULL)
    } // if (NT_SUCCESS(NtStatus))

    m_SyncObject.UnLock ();
  } // if (IsHookPossible (m_pDriverObject, bHookUnloadable) == true)

  return bRes;
} // Hook

bool KShadowDriver::isAlreadyHooked (PDRIVER_OBJECT pDriverObject)
{
  RefToKShadowDriver pDI = getHooker (pDriverObject);
  return IsValidSPtr (pDI);
} // IsAlreadyHooked

KShadowDriver::RefToKShadowDriver KShadowDriver::getHooker (PDRIVER_OBJECT pDriverObject)
{
  return SearchDriver (pDriverObject);
} // GetHooker

bool KShadowDriver::unhook ()
{
  bool bRes = false;

  if (
         DISPATCH_LEVEL < KeGetCurrentIrql () 
//      || NULL == m_pKBTreeDrivers
     )
    return bRes;

  if (m_pDriverObject == NULL)
    return true;

  m_SyncObject.Lock ();

  RefToKShadowDriver pHDI_Find = SearchDriver (m_pDriverObject);
  if (true == IsValidSPtr (pHDI_Find))
  {
    if (GetRealPtrSPtr (pHDI_Find) == this && IsUnhookPossible (m_pDriverObject) == true)
    {
      RestoreOriginalCallbacks (m_pDriverObject);

//      bRes = m_HookDrivers.Delete (pHDI_Find, 0);
//      if (bRes == true)
//      {
////        DereferenceObject ();
//        ObDereferenceObject (m_pDriverObject);
//      }

      bRes = true;
    } // if (m_pDriverObject->DriverUnload == KShadowDriver::DriverUnload)

//    DereferenceObject ();
  } // if (pHDI_Find != NULL)
  else
  {
    bRes = true;
  } // else if (pHDI_Find != NULL)

  m_SyncObject.UnLock ();

  return bRes;
} // UnHook

bool KShadowDriver::UnhookAllDrivers ()
{
  if (
         KeGetCurrentIrql() > DISPATCH_LEVEL 
//      || m_pKBTreeDrivers == NULL
     )
    return false;

  bool bRes = true;
  
  m_SyncObject.Lock();

//  RefToKShadowDriver ptrShadowDriver;
  
  for (StlHookersMap::iterator i = m_HookDrivers.begin(); i != m_HookDrivers.end (); )
  {
    if (true == IsValidSPtr (((*i).second)))
      bRes = bRes && ((*i).second)->unhook ();
  }
  m_HookDrivers.clear ();

//  while (m_HookDrivers.IsEmpty() == false)
//  {
//    if (m_HookDrivers.GetRootData (ptrShadowDriver) == true)
//    {
//      bRes = bRes && ptrShadowDriver->UnHook ();
//    }
//  }

  m_SyncObject.UnLock();

  return bRes;
} // UnHookAllDrivers

//bool KShadowDriver::AddHandler (const PtrToKRequestHandler& ptrRequestHandler)
//{
//  bool bRes = false;
//
//  if (true == IsValidSPtr (ptrRequestHandler))
//  {
//    m_HandlersSync.Lock ();
//    bRes = m_Handlers.AddTailObject (ptrRequestHandler);
//    m_HandlersSync.UnLock ();
//  } // if (true == IsValidSPtr (ptrRequestHandler))
//
//  return bRes;
//} // onCreateRequestHandler
//
//bool KShadowDriver::RemoveHandler (const PtrToKRequestHandler& ptrRequestHandler)
//{
//  bool bRes = false;
//  
//  if (true == IsValidSPtr (ptrRequestHandler))
//  {
//    m_HandlersSync.Lock ();
//    
//    KDListItem<PtrToKRequestHandler>* pItem = m_Handlers.GetHead ();
//    while (NULL != pItem)
//    {
//      if (GetRealPtrSPtr (ptrRequestHandler) == GetRealPtrSPtr (pItem->GetObject ()))
//      {
//        bRes = m_Handlers.Remove (pItem, NULL);
//        break;
//      }  
//      pItem = pItem->GetNext ();
//    } // while (NULL != pItem)  
//  
//    m_HandlersSync.UnLock ();  
//  } // if (true == IsValidSPtr (ptrRequestHandler))
//  
//  return bRes; 
//} // RemoveHandler

//bool KShadowDriver::AddHelper (const s_ptr<KObjectHelper>& ptrObjectHelper, const PtrToKRequestHandler& ptrRequestHandler)
//{
//  bool bRes = false;
//
//  if (true == IsValidSPtr (ptrObjectHelper) && true == IsValidSPtr (ptrRequestHandler))
//  {
//    m_HelpersSync.Lock ();
//    bRes = m_mapHelpers.Put (ptrRequestHandler, ptrObjectHelper);
//    m_HelpersSync.UnLock ();
//  } // if (true == IsValidSPtr (ptrObjectHelper) && true == IsValidSPtr (ptrRequestHandler))
//
//  return bRes;
//} // AddHelper
//
//bool KShadowDriver::RemoveHelper (const PtrToKRequestHandler& ptrRequestHandler)
//{
//  bool bRes = false;
//  
//  if (true == IsValidSPtr (ptrRequestHandler))
//  {
//    s_ptr<KObjectHelper> helper;
//    m_HelpersSync.Lock ();
//    bRes = m_mapHelpers.Remove (ptrRequestHandler, helper);
//    m_HelpersSync.UnLock ();
//  } // if (true == IsValidSPtr (ptrRequestHandler))
//
//  return bRes;
//} // RemoveHelper
//
//s_ptr<KObjectHelper> KShadowDriver::GetHelper (const PtrToKRequestHandler& ptrRequestHandler) const
//{
////DbgPrint ("\nKShadowDriver::GetHelper (ptr): this = %08x\n", this);
//  s_ptr<KObjectHelper> helper;
//
//  if (true == IsValidSPtr (ptrRequestHandler))
//  {
//    m_HelpersSync.Lock ();
//    m_HelpersSync.UnLock ();
//  } // if (true == IsValidSPtr (ptrRequestHandler))
//
//  return helper;
//} // GetHelper

void KShadowDriver::completeRequest (IN PIRP pIrp, IN CCHAR PriorityBoost)
{
  setIrpCompletion (pIrp, PtrToKHandlerContext (new KHandlerContext ((IoGetCurrentIrpStackLocation (pIrp))->DeviceObject)));
  IofCompleteRequest (pIrp, PriorityBoost);
} // CompleteRequest


NTSTATUS KShadowDriver::callLowerDriver (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
//DbgPrint ("\nKShadowDriver::CallLowerDriver(%08x, %08x(%u), %08x): DriverObject = %08x !!!\n", pDeviceObject, pIrp, (IoGetCurrentIrpStackLocation(pIrp))->MajorFunction, this, pDeviceObject->DriverObject);
  setIrpCompletion (pIrp, PtrToKHandlerContext (new KHandlerContext (pDeviceObject)));
  return m_MajorFunctionOriginal[(IoGetCurrentIrpStackLocation (pIrp))->MajorFunction] (pDeviceObject, pIrp);
} // CallDriver

NTSTATUS KShadowDriver::continueIrpCompletion (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, KRequestHandler::PIRP_COMPLETION_INFO _pInfo)
{
  KShadowDriver::PIRP_COMPLETION_INFO pInfo = (KShadowDriver::PIRP_COMPLETION_INFO) _pInfo;
  PIO_COMPLETION_ROUTINE  pOriginalCompletionRoutine = pInfo->m_pOriginalCompletionRoutine;
  PVOID                   pOriginalContext = pInfo->m_pOriginalContext;
  UCHAR                   OriginalControl = pInfo->m_OriginalControl;
  bool                    bSuccess = false, bError = false, bCancel = false, bHighLevel = pInfo->m_bHighLevelIrpComletion;
  NTSTATUS                NtStatus = STATUS_SUCCESS;//pIrp->IoStatus.Status;

//DbgPrint ("\nKShadowDriver::ContinueIrpCompletion (%08x, %08x, %08x): pOriginalCompletionRoutine = %08x (%08x)\n", pDeviceObject, pIrp, pInfo, pOriginalCompletionRoutine, KShadowDriver::IrpCompletion);

  if (NT_SUCCESS (pIrp->IoStatus.Status))
  {
    bSuccess = true;
  }
  else
  {
    if (pIrp->IoStatus.Status == STATUS_CANCELLED)
    {
      bCancel = true;
    }
    else
    {
      bError = true;
    }
  }

  m_SyncObject.Lock();
  DereferenceObject ();
  pInfo->DereferenceObject ();
  m_SyncObject.UnLock();

  if (
      (pOriginalCompletionRoutine == NULL) ||
      (OriginalControl == 0) ||
      ((bSuccess == true) && ((OriginalControl & SL_INVOKE_ON_SUCCESS) == 0)) ||
      ((bError == true) && ((OriginalControl & SL_INVOKE_ON_ERROR) == 0)) ||
      ((bCancel == true) && ((OriginalControl & SL_INVOKE_ON_CANCEL) == 0)) 
     )
  {
    if (bHighLevel == false) //????
    {
      if (pIrp->PendingReturned)
      {
        IoMarkIrpPending(pIrp);
      }
    }
    --m_Busy;
//DbgPrint ("\nKShadowDriver::IntermediateIrpCompletion(%08x): END without original call!!!\n", DeviceObject);
//DbgPrint ("\nKShadowDriver::onIrpCompletion (%08x, %08x, %08x): end without invoke original\n", pDeviceObject, pIrp, pInfo);
    return STATUS_SUCCESS;
  }

  --m_Busy;

  NtStatus = pOriginalCompletionRoutine (pDeviceObject, pIrp, pOriginalContext);
//DbgPrint ("\nKShadowDriver::onIrpCompletion (%08x, %08x, %08x): end with invoke original => %08x\n", pDeviceObject, pIrp, pInfo, NtStatus);

  return NtStatus;
//  return pIrp->IoStatus.Status;
} // ContinueIrpCompletion

BOOLEAN __cdecl KShadowDriver::InvokeLowerFastIoBoolean (KRequestHandler::DISPATCH_TYPE type, ...)
{
//DbgPrint ("\nKSDrv::InvokeLowerFastIoBoolean (type = %u, ...)\n", type);
  BOOLEAN bRes = FALSE;
  va_list arglist;
  
  va_start (arglist, type);
  
  if (NULL != m_pFastIoDispatchOriginal)
  {
    void** ppFunc = (void**)((char*)m_pFastIoDispatchOriginal + sizeof (ULONG));
    if (NULL != ppFunc[type])
    {
//      KRequestHandler::DISPATCH_TYPE type1 = va_arg (arglist, KRequestHandler::DISPATCH_TYPE); // skip first param
      switch (type)
      {
        case KRequestHandler::FastIoCheckIfPossible:
        {
             PFILE_OBJECT     pFileObject   = va_arg (arglist, PFILE_OBJECT);
             PLARGE_INTEGER   pFileOffset   = va_arg (arglist, PLARGE_INTEGER);
             ULONG            Length        = va_arg (arglist, ULONG);
             BOOLEAN          Wait          = va_arg (arglist, BOOLEAN);
             ULONG            LockKey       = va_arg (arglist, ULONG);
             BOOLEAN          CheckForReadOperation = va_arg (arglist, BOOLEAN);
             PIO_STATUS_BLOCK pIoStatus     = va_arg (arglist, PIO_STATUS_BLOCK);
             PDEVICE_OBJECT   pDeviceObject = va_arg (arglist, PDEVICE_OBJECT);
             bRes = ((PFAST_IO_CHECK_IF_POSSIBLE)ppFunc[type]) (pFileObject, pFileOffset, Length, Wait, LockKey, CheckForReadOperation, pIoStatus, pDeviceObject);
             //bRes = ((PFAST_IO_CHECK_IF_POSSIBLE)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT), va_arg (arglist, PLARGE_INTEGER), va_arg (arglist, ULONG), va_arg (arglist, BOOLEAN), va_arg (arglist, ULONG), va_arg (arglist, BOOLEAN), va_arg (arglist, PIO_STATUS_BLOCK), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }
        case KRequestHandler::FastIoRead:
        {
             PFILE_OBJECT     pFileObject   = va_arg (arglist, PFILE_OBJECT);
             PLARGE_INTEGER   pFileOffset   = va_arg (arglist, PLARGE_INTEGER);
             ULONG            Length        = va_arg (arglist, ULONG);
             BOOLEAN          Wait          = va_arg (arglist, BOOLEAN);
             ULONG            LockKey       = va_arg (arglist, ULONG);
             PVOID            Buffer        = va_arg (arglist, PVOID);
             PIO_STATUS_BLOCK pIoStatus     = va_arg (arglist, PIO_STATUS_BLOCK);
             PDEVICE_OBJECT   pDeviceObject = va_arg (arglist, PDEVICE_OBJECT);
             bRes = ((PFAST_IO_READ)ppFunc[type]) (pFileObject, pFileOffset, Length, Wait, LockKey, Buffer, pIoStatus, pDeviceObject);
             //bRes = ((PFAST_IO_READ)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT), va_arg (arglist, PLARGE_INTEGER), va_arg (arglist, ULONG), va_arg (arglist, BOOLEAN), va_arg (arglist, ULONG), va_arg (arglist, PVOID), va_arg (arglist, PIO_STATUS_BLOCK), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }     
        case KRequestHandler::FastIoWrite:
        {
             PFILE_OBJECT     pFileObject   = va_arg (arglist, PFILE_OBJECT);
             PLARGE_INTEGER   pFileOffset   = va_arg (arglist, PLARGE_INTEGER);
             ULONG            Length        = va_arg (arglist, ULONG);
             BOOLEAN          Wait          = va_arg (arglist, BOOLEAN);
             ULONG            LockKey       = va_arg (arglist, ULONG);
             PVOID            Buffer        = va_arg (arglist, PVOID);
             PIO_STATUS_BLOCK pIoStatus     = va_arg (arglist, PIO_STATUS_BLOCK);
             PDEVICE_OBJECT   pDeviceObject = va_arg (arglist, PDEVICE_OBJECT);
             bRes = ((PFAST_IO_WRITE)ppFunc[type]) (pFileObject, pFileOffset, Length, Wait, LockKey, Buffer, pIoStatus, pDeviceObject);
             //bRes = ((PFAST_IO_WRITE)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT), va_arg (arglist, PLARGE_INTEGER), va_arg (arglist, ULONG), va_arg (arglist, BOOLEAN), va_arg (arglist, ULONG), va_arg (arglist, PVOID), va_arg (arglist, PIO_STATUS_BLOCK), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }     
        case KRequestHandler::FastIoQueryBasicInfo:
        {
             PFILE_OBJECT     pFileObject   = va_arg (arglist, PFILE_OBJECT);
             BOOLEAN          Wait          = va_arg (arglist, BOOLEAN);
             PFILE_BASIC_INFORMATION Buffer = va_arg (arglist, PFILE_BASIC_INFORMATION);
             PIO_STATUS_BLOCK pIoStatus     = va_arg (arglist, PIO_STATUS_BLOCK);
             PDEVICE_OBJECT   pDeviceObject = va_arg (arglist, PDEVICE_OBJECT);
             bRes = ((PFAST_IO_QUERY_BASIC_INFO)ppFunc[type]) (pFileObject, Wait, Buffer, pIoStatus, pDeviceObject);
             //bRes = ((PFAST_IO_QUERY_BASIC_INFO)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT), va_arg (arglist, BOOLEAN), va_arg (arglist, PFILE_BASIC_INFORMATION), va_arg (arglist, PIO_STATUS_BLOCK), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }     
        case KRequestHandler::FastIoQueryStandardInfo:
        {
             PFILE_OBJECT     pFileObject   = va_arg (arglist, PFILE_OBJECT);
             BOOLEAN          Wait          = va_arg (arglist, BOOLEAN);
             PFILE_STANDARD_INFORMATION Buffer = va_arg (arglist, PFILE_STANDARD_INFORMATION);
             PIO_STATUS_BLOCK pIoStatus     = va_arg (arglist, PIO_STATUS_BLOCK);
             PDEVICE_OBJECT   pDeviceObject = va_arg (arglist, PDEVICE_OBJECT);
             bRes = ((PFAST_IO_QUERY_STANDARD_INFO)ppFunc[type]) (pFileObject, Wait, Buffer, pIoStatus, pDeviceObject);
             //bRes = ((PFAST_IO_QUERY_STANDARD_INFO)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT), va_arg (arglist, BOOLEAN), va_arg (arglist, PFILE_STANDARD_INFORMATION), va_arg (arglist, PIO_STATUS_BLOCK), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }     
        case KRequestHandler::FastIoLock:
        {
             PFILE_OBJECT     pFileObject   = va_arg (arglist, PFILE_OBJECT);
             PLARGE_INTEGER   pFileOffset   = va_arg (arglist, PLARGE_INTEGER);
             PLARGE_INTEGER   pLength       = va_arg (arglist, PLARGE_INTEGER);
             PEPROCESS        pProcessId    = va_arg (arglist, PEPROCESS);
             ULONG            Key           = va_arg (arglist, ULONG);
             BOOLEAN          FailImmediately = va_arg (arglist, BOOLEAN);
             BOOLEAN          ExclusiveLock = va_arg (arglist, BOOLEAN);
             PIO_STATUS_BLOCK pIoStatus     = va_arg (arglist, PIO_STATUS_BLOCK);
             PDEVICE_OBJECT   pDeviceObject = va_arg (arglist, PDEVICE_OBJECT);
             bRes = ((PFAST_IO_LOCK)ppFunc[type]) (pFileObject, pFileOffset, pLength, pProcessId, Key, FailImmediately, ExclusiveLock, pIoStatus, pDeviceObject);
             //bRes = ((PFAST_IO_LOCK)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT), va_arg (arglist, PLARGE_INTEGER), va_arg (arglist, PLARGE_INTEGER), va_arg (arglist, PEPROCESS), va_arg (arglist, ULONG), va_arg (arglist, BOOLEAN), va_arg (arglist, BOOLEAN), va_arg (arglist, PIO_STATUS_BLOCK), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }     
        case KRequestHandler::FastIoUnlockSingle:
        {
             PFILE_OBJECT     pFileObject   = va_arg (arglist, PFILE_OBJECT);
             PLARGE_INTEGER   pFileOffset   = va_arg (arglist, PLARGE_INTEGER);
             PLARGE_INTEGER   pLength       = va_arg (arglist, PLARGE_INTEGER);
             PEPROCESS        pProcessId    = va_arg (arglist, PEPROCESS);
             ULONG            Key           = va_arg (arglist, ULONG);
             PIO_STATUS_BLOCK pIoStatus     = va_arg (arglist, PIO_STATUS_BLOCK);
             PDEVICE_OBJECT   pDeviceObject = va_arg (arglist, PDEVICE_OBJECT);
             bRes = ((PFAST_IO_UNLOCK_SINGLE)ppFunc[type]) (pFileObject, pFileOffset, pLength, pProcessId, Key, pIoStatus, pDeviceObject);
             //bRes = ((PFAST_IO_UNLOCK_SINGLE)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT), va_arg (arglist, PLARGE_INTEGER), va_arg (arglist, PLARGE_INTEGER), va_arg (arglist, PEPROCESS), va_arg (arglist, ULONG), va_arg (arglist, PIO_STATUS_BLOCK), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }     
        case KRequestHandler::FastIoUnlockAll:
        {
             PFILE_OBJECT     pFileObject   = va_arg (arglist, PFILE_OBJECT);
             PEPROCESS        pProcessId    = va_arg (arglist, PEPROCESS);
             PIO_STATUS_BLOCK pIoStatus     = va_arg (arglist, PIO_STATUS_BLOCK);
             PDEVICE_OBJECT   pDeviceObject = va_arg (arglist, PDEVICE_OBJECT);
             bRes = ((PFAST_IO_UNLOCK_ALL)ppFunc[type]) (pFileObject, pProcessId, pIoStatus, pDeviceObject);
             //bRes = ((PFAST_IO_UNLOCK_ALL)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT), va_arg (arglist, PEPROCESS), va_arg (arglist, PIO_STATUS_BLOCK), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }     
        case KRequestHandler::FastIoUnlockAllByKey:
        {
             PFILE_OBJECT     pFileObject   = va_arg (arglist, PFILE_OBJECT);
             PVOID            pProcessId    = va_arg (arglist, PVOID);
             ULONG            Key           = va_arg (arglist, ULONG);
             PIO_STATUS_BLOCK pIoStatus     = va_arg (arglist, PIO_STATUS_BLOCK);
             PDEVICE_OBJECT   pDeviceObject = va_arg (arglist, PDEVICE_OBJECT);
             bRes = ((PFAST_IO_UNLOCK_ALL_BY_KEY)ppFunc[type]) (pFileObject, pProcessId, Key, pIoStatus, pDeviceObject);
             //bRes = ((PFAST_IO_UNLOCK_ALL_BY_KEY)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT), va_arg (arglist, PVOID), va_arg (arglist, ULONG), va_arg (arglist, PIO_STATUS_BLOCK), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }     
        case KRequestHandler::FastIoDeviceControl:
        {
             PFILE_OBJECT     pFileObject   = va_arg (arglist, PFILE_OBJECT);
             BOOLEAN          Wait          = va_arg (arglist, BOOLEAN);
             PVOID            InputBuffer   = va_arg (arglist, PVOID);
             ULONG            InputBufferLength = va_arg (arglist, ULONG);
             PVOID            OutputBuffer  = va_arg (arglist, PVOID);
             ULONG            OutputBufferLength = va_arg (arglist, ULONG);
             ULONG            IoControlCode = va_arg (arglist, ULONG);
             PIO_STATUS_BLOCK pIoStatus     = va_arg (arglist, PIO_STATUS_BLOCK);
             PDEVICE_OBJECT   pDeviceObject = va_arg (arglist, PDEVICE_OBJECT);
             bRes = ((PFAST_IO_DEVICE_CONTROL)ppFunc[type]) (pFileObject, Wait, InputBuffer, InputBufferLength, OutputBuffer, OutputBufferLength, IoControlCode, pIoStatus, pDeviceObject);
             //bRes = ((PFAST_IO_DEVICE_CONTROL)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT), va_arg (arglist, BOOLEAN), va_arg (arglist, PVOID), va_arg (arglist, ULONG), va_arg (arglist, PVOID), va_arg (arglist, ULONG), va_arg (arglist, ULONG), va_arg (arglist, PIO_STATUS_BLOCK), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }     
        case KRequestHandler::FastIoQueryNetworkOpenInfo:
        {
             PFILE_OBJECT     pFileObject   = va_arg (arglist, PFILE_OBJECT);
             BOOLEAN          Wait          = va_arg (arglist, BOOLEAN);
             PFILE_NETWORK_OPEN_INFORMATION Buffer = va_arg (arglist, FILE_NETWORK_OPEN_INFORMATION*);
             PIO_STATUS_BLOCK pIoStatus     = va_arg (arglist, PIO_STATUS_BLOCK);
             PDEVICE_OBJECT   pDeviceObject = va_arg (arglist, PDEVICE_OBJECT);
             bRes = ((PFAST_IO_QUERY_NETWORK_OPEN_INFO)ppFunc[type]) (pFileObject, Wait, Buffer, pIoStatus, pDeviceObject);
             //bRes = ((PFAST_IO_QUERY_NETWORK_OPEN_INFO)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT), va_arg (arglist, BOOLEAN), va_arg (arglist, FILE_NETWORK_OPEN_INFORMATION*), va_arg (arglist, PIO_STATUS_BLOCK), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }     
        case KRequestHandler::FastIoMdlRead:
        {
             PFILE_OBJECT     pFileObject   = va_arg (arglist, PFILE_OBJECT);
             PLARGE_INTEGER   pFileOffset   = va_arg (arglist, PLARGE_INTEGER);
             ULONG            Length        = va_arg (arglist, ULONG);
             ULONG            LockKey       = va_arg (arglist, ULONG);
             PMDL*            ppMdlChain    = va_arg (arglist, PMDL*);
             PIO_STATUS_BLOCK pIoStatus     = va_arg (arglist, PIO_STATUS_BLOCK);
             PDEVICE_OBJECT   pDeviceObject = va_arg (arglist, PDEVICE_OBJECT);
             bRes = ((PFAST_IO_MDL_READ)ppFunc[type]) (pFileObject, pFileOffset, Length, LockKey, ppMdlChain, pIoStatus, pDeviceObject);
             //bRes = ((PFAST_IO_MDL_READ)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT), va_arg (arglist, PLARGE_INTEGER), va_arg (arglist, ULONG), va_arg (arglist, ULONG), va_arg (arglist, PMDL*), va_arg (arglist, PIO_STATUS_BLOCK), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }     
        case KRequestHandler::FastIoMdlReadComplete:
        {
             PFILE_OBJECT     pFileObject   = va_arg (arglist, PFILE_OBJECT);
             PMDL             pMdlChain     = va_arg (arglist, PMDL);
             PDEVICE_OBJECT   pDeviceObject = va_arg (arglist, PDEVICE_OBJECT);
             bRes = ((PFAST_IO_MDL_READ_COMPLETE)ppFunc[type]) (pFileObject, pMdlChain, pDeviceObject);
             //bRes = ((PFAST_IO_MDL_READ_COMPLETE)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT), va_arg (arglist, PMDL), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }     
        case KRequestHandler::FastIoPrepareMdlWrite:
        {
             PFILE_OBJECT     pFileObject   = va_arg (arglist, PFILE_OBJECT);
             PLARGE_INTEGER   pFileOffset   = va_arg (arglist, PLARGE_INTEGER);
             ULONG            Length        = va_arg (arglist, ULONG);
             ULONG            LockKey       = va_arg (arglist, ULONG);
             PMDL*            ppMdlChain    = va_arg (arglist, PMDL*);
             PIO_STATUS_BLOCK pIoStatus     = va_arg (arglist, PIO_STATUS_BLOCK);
             PDEVICE_OBJECT   pDeviceObject = va_arg (arglist, PDEVICE_OBJECT);
             bRes = ((PFAST_IO_PREPARE_MDL_WRITE)ppFunc[type]) (pFileObject, pFileOffset, Length, LockKey, ppMdlChain, pIoStatus, pDeviceObject);
             //bRes = ((PFAST_IO_PREPARE_MDL_WRITE)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT), va_arg (arglist, PLARGE_INTEGER), va_arg (arglist, ULONG), va_arg (arglist, ULONG), va_arg (arglist, PMDL*), va_arg (arglist, PIO_STATUS_BLOCK), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }     
        case KRequestHandler::FastIoMdlWriteComplete:
        {
             PFILE_OBJECT     pFileObject   = va_arg (arglist, PFILE_OBJECT);
             PLARGE_INTEGER   pFileOffset   = va_arg (arglist, PLARGE_INTEGER);
             PMDL             pMdlChain     = va_arg (arglist, PMDL);
             PDEVICE_OBJECT   pDeviceObject = va_arg (arglist, PDEVICE_OBJECT);
             bRes = ((PFAST_IO_MDL_WRITE_COMPLETE)ppFunc[type]) (pFileObject, pFileOffset, pMdlChain, pDeviceObject);
             //bRes = ((PFAST_IO_MDL_WRITE_COMPLETE)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT), va_arg (arglist, PLARGE_INTEGER), va_arg (arglist, PMDL), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }
        case KRequestHandler::FastIoReadCompressed:
        {
             PFILE_OBJECT     pFileObject   = va_arg (arglist, PFILE_OBJECT);
             PLARGE_INTEGER   pFileOffset   = va_arg (arglist, PLARGE_INTEGER);
             ULONG            Length        = va_arg (arglist, ULONG);
             ULONG            LockKey       = va_arg (arglist, ULONG);
             PVOID            Buffer        = va_arg (arglist, PVOID);
             PMDL*            ppMdlChain    = va_arg (arglist, PMDL*);
             PIO_STATUS_BLOCK pIoStatus     = va_arg (arglist, PIO_STATUS_BLOCK);
             COMPRESSED_DATA_INFO* pCompressedDataInfo = va_arg (arglist, COMPRESSED_DATA_INFO*);
             ULONG            CompressedDataInfoLength = va_arg (arglist, ULONG);
             PDEVICE_OBJECT   pDeviceObject = va_arg (arglist, PDEVICE_OBJECT);
             bRes = ((PFAST_IO_READ_COMPRESSED)ppFunc[type]) (pFileObject, pFileOffset, Length, LockKey, Buffer, ppMdlChain, pIoStatus, pCompressedDataInfo, CompressedDataInfoLength, pDeviceObject);
             //bRes = ((PFAST_IO_READ_COMPRESSED)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT), va_arg (arglist, PLARGE_INTEGER), va_arg (arglist, ULONG), va_arg (arglist, ULONG), va_arg (arglist, PVOID), va_arg (arglist, PMDL*), va_arg (arglist, PIO_STATUS_BLOCK), va_arg (arglist, COMPRESSED_DATA_INFO*), va_arg (arglist, ULONG), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }
        case KRequestHandler::FastIoWriteCompressed:
        {
             PFILE_OBJECT     pFileObject   = va_arg (arglist, PFILE_OBJECT);
             PLARGE_INTEGER   pFileOffset   = va_arg (arglist, PLARGE_INTEGER);
             ULONG            Length        = va_arg (arglist, ULONG);
             ULONG            LockKey       = va_arg (arglist, ULONG);
             PVOID            Buffer        = va_arg (arglist, PVOID);
             PMDL*            ppMdlChain    = va_arg (arglist, PMDL*);
             PIO_STATUS_BLOCK pIoStatus     = va_arg (arglist, PIO_STATUS_BLOCK);
             COMPRESSED_DATA_INFO* pCompressedDataInfo = va_arg (arglist, COMPRESSED_DATA_INFO*);
             ULONG            CompressedDataInfoLength = va_arg (arglist, ULONG);
             PDEVICE_OBJECT   pDeviceObject = va_arg (arglist, PDEVICE_OBJECT);
             bRes = ((PFAST_IO_WRITE_COMPRESSED)ppFunc[type]) (pFileObject, pFileOffset, Length, LockKey, Buffer, ppMdlChain, pIoStatus, pCompressedDataInfo, CompressedDataInfoLength, pDeviceObject);
             //bRes = ((PFAST_IO_WRITE_COMPRESSED)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT), va_arg (arglist, PLARGE_INTEGER), va_arg (arglist, ULONG), va_arg (arglist, ULONG), va_arg (arglist, PVOID), va_arg (arglist, PMDL*), va_arg (arglist, PIO_STATUS_BLOCK), va_arg (arglist, COMPRESSED_DATA_INFO*), va_arg (arglist, ULONG), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }
        case KRequestHandler::FastIoMdlReadCompleteCompressed:
        {
             PFILE_OBJECT     pFileObject   = va_arg (arglist, PFILE_OBJECT);
             PMDL             pMdlChain     = va_arg (arglist, PMDL);
             PDEVICE_OBJECT   pDeviceObject = va_arg (arglist, PDEVICE_OBJECT);
             bRes = ((PFAST_IO_MDL_READ_COMPLETE_COMPRESSED)ppFunc[type]) (pFileObject, pMdlChain, pDeviceObject);
             //bRes = ((PFAST_IO_MDL_READ_COMPLETE_COMPRESSED)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT), va_arg (arglist, PMDL), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }
        case KRequestHandler::FastIoMdlWriteCompleteCompressed:
        {
             PFILE_OBJECT     pFileObject   = va_arg (arglist, PFILE_OBJECT);
             PLARGE_INTEGER   pFileOffset   = va_arg (arglist, PLARGE_INTEGER);
             PMDL             pMdlChain     = va_arg (arglist, PMDL);
             PDEVICE_OBJECT   pDeviceObject = va_arg (arglist, PDEVICE_OBJECT);
             bRes = ((PFAST_IO_MDL_WRITE_COMPLETE_COMPRESSED)ppFunc[type]) (pFileObject, pFileOffset, pMdlChain, pDeviceObject);
             //bRes = ((PFAST_IO_MDL_WRITE_COMPLETE_COMPRESSED)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT), va_arg (arglist, PLARGE_INTEGER), va_arg (arglist, PMDL), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }     
        case KRequestHandler::FastIoQueryOpen:
        {
             PIRP pIrp = va_arg (arglist, PIRP);
             PFILE_NETWORK_OPEN_INFORMATION pFileInfo = va_arg (arglist, PFILE_NETWORK_OPEN_INFORMATION);
             PDEVICE_OBJECT pDev = va_arg (arglist, PDEVICE_OBJECT);
//DbgPrint ("\nKSDrv::InvokeLowerFastIoBoolean (type = %u, pIrp = %08x, FileInfo = %08x, pDev = %08x)\n", type, pIrp, pFileInfo, pDev);
             bRes = ((PFAST_IO_QUERY_OPEN)ppFunc[type]) (pIrp, pFileInfo, pDev);
             //bRes = ((PFAST_IO_QUERY_OPEN)ppFunc[type]) (va_arg (arglist, PIRP), va_arg (arglist, PFILE_NETWORK_OPEN_INFORMATION), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }     
      } // switch (type)
    } // if (NULL != ppFunc[type])
  } // if (NULL != m_pFastIoDispatchOriginal)
  
  va_end (arglist);
  
  return bRes;
} // InvokeLowerFastIoBoolean

NTSTATUS __cdecl KShadowDriver::InvokeLowerFastIoNtStatus (KRequestHandler::DISPATCH_TYPE type, ...)
{
  NTSTATUS NtStatus = STATUS_INVALID_DEVICE_REQUEST; //STATUS_NOT_SUPPORTED;

  va_list arglist;
  
  va_start (arglist, type);
  
  if (NULL != m_pFastIoDispatchOriginal)
  {
    void** ppFunc = (void**)((char*)m_pFastIoDispatchOriginal + sizeof (ULONG));
    if (NULL != ppFunc[type])
    {
      //va_arg (arglist, KRequestHandler::DISPATCH_TYPE); // skip first param
      switch (type)
      {
        case KRequestHandler::FastIoAcquireForModWrite:
        {
             PFILE_OBJECT     pFileObject   = va_arg (arglist, PFILE_OBJECT);
             PLARGE_INTEGER   pEndingOffset = va_arg (arglist, PLARGE_INTEGER);
             PERESOURCE*      ppResourceToRelease = va_arg (arglist, ERESOURCE **);
             PDEVICE_OBJECT   pDeviceObject = va_arg (arglist, PDEVICE_OBJECT);
             NtStatus = ((PFAST_IO_ACQUIRE_FOR_MOD_WRITE)ppFunc[type]) (pFileObject, pEndingOffset, ppResourceToRelease, pDeviceObject);
             //NtStatus = ((PFAST_IO_ACQUIRE_FOR_MOD_WRITE)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT), va_arg (arglist, PLARGE_INTEGER), va_arg (arglist, ERESOURCE **), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }     
        case KRequestHandler::FastIoReleaseForModWrite:
        {
             PFILE_OBJECT     pFileObject   = va_arg (arglist, PFILE_OBJECT);
             PERESOURCE       pResourceToRelease = va_arg (arglist, PERESOURCE);
             PDEVICE_OBJECT   pDeviceObject = va_arg (arglist, PDEVICE_OBJECT);
             NtStatus = ((PFAST_IO_RELEASE_FOR_MOD_WRITE)ppFunc[type]) (pFileObject, pResourceToRelease, pDeviceObject);
             //NtStatus = ((PFAST_IO_RELEASE_FOR_MOD_WRITE)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT), va_arg (arglist, ERESOURCE*), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }     
        case KRequestHandler::FastIoAcquireForCcFlush:
        {
             PFILE_OBJECT     pFileObject   = va_arg (arglist, PFILE_OBJECT);
             PDEVICE_OBJECT   pDeviceObject = va_arg (arglist, PDEVICE_OBJECT);
             NtStatus = ((PFAST_IO_ACQUIRE_FOR_CCFLUSH)ppFunc[type]) (pFileObject, pDeviceObject);
             //NtStatus = ((PFAST_IO_ACQUIRE_FOR_CCFLUSH)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }     
        case KRequestHandler::FastIoReleaseForCcFlush:
        {
             PFILE_OBJECT     pFileObject   = va_arg (arglist, PFILE_OBJECT);
             PDEVICE_OBJECT   pDeviceObject = va_arg (arglist, PDEVICE_OBJECT);
             NtStatus = ((PFAST_IO_RELEASE_FOR_CCFLUSH)ppFunc[type]) (pFileObject, pDeviceObject);
             //NtStatus = ((PFAST_IO_RELEASE_FOR_CCFLUSH)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }     
      } // switch (type)
    } // if (NULL != ppFunc[type])
  } // if (NULL != m_pFastIoDispatchOriginal)
  
  va_end (arglist);
  
  return NtStatus;
} // InvokeLowerFastIoNtStatus

void __cdecl KShadowDriver::InvokeLowerFastIoVoid (KRequestHandler::DISPATCH_TYPE type, ...)
{
  va_list arglist;
  
  va_start (arglist, type);
  
  if (NULL != m_pFastIoDispatchOriginal)
  {
    void** ppFunc = (void**)((char*)m_pFastIoDispatchOriginal + sizeof (ULONG));
    if (NULL != ppFunc[type])
    {
      //va_arg (arglist, KRequestHandler::DISPATCH_TYPE); // skip first param
      switch (type)
      {
        case KRequestHandler::FastIoAcquireFileForNtCreateSection:
        {
#pragma message (__WARNING__ "_fixup_ KShadowDriver::InvokeLowerFastIoVoid (): FastIoAcquireFileForNtCreateSection")
//             IoSetTopLevelIrp ((PIRP) FSRTL_FSP_TOP_LEVEL_IRP);
             ((PFAST_IO_ACQUIRE_FILE)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT));
             break;
        }     
        case KRequestHandler::FastIoReleaseFileForNtCreateSection:
        {
#pragma message (__WARNING__ "_fixup_ KShadowDriver::InvokeLowerFastIoVoid (): FastIoReleaseFileForNtCreateSection")
//             IoSetTopLevelIrp (NULL);
             ((PFAST_IO_RELEASE_FILE)ppFunc[type]) (va_arg (arglist, PFILE_OBJECT));
             break;
        }     
        case KRequestHandler::FastIoDetachDevice:
        {    
             PDEVICE_OBJECT pSourceDevice = va_arg (arglist, PDEVICE_OBJECT);
             PDEVICE_OBJECT pTargetDevice = va_arg (arglist, PDEVICE_OBJECT);
             ((PFAST_IO_DETACH_DEVICE)ppFunc[type]) (pSourceDevice, pTargetDevice);
             //((PFAST_IO_DETACH_DEVICE)ppFunc[type]) (va_arg (arglist, PDEVICE_OBJECT), va_arg (arglist, PDEVICE_OBJECT));
             break;
        }     
      } // switch (type)
    } // if (NULL != ppFunc[type])
  } // if (NULL != m_pFastIoDispatchOriginal)
  
  va_end (arglist);
} // InvokeFastIoVoid

void* KShadowDriver::getIrpDispatchOriginal (KRequestHandler::DISPATCH_TYPE type, int nMajorFn)
{
  void* pFn = NULL;

  if (
      KRequestHandler::FastIoCheckIfPossible <= type &&
      KRequestHandler::FastIoReleaseForCcFlush >= type
     )
  {
    void** ppFunc = (void**)((char*)m_pFastIoDispatchOriginal + sizeof (ULONG));
    pFn = ppFunc[type];
  }
  else
  {
    if (KRequestHandler::IrpDispatch == type)
      pFn = m_MajorFunctionOriginal [nMajorFn];
  }

  return pFn;
} // GetIrpDispatchOriginal

//
// protected methods
//

KShadowDriver::PtrToKRequestHandler KShadowDriver::getHandler (KRequestHandler::DISPATCH_TYPE type, PDEVICE_OBJECT pDeviceObject, PIRP pIrp)
{
  PtrToKRequestHandler handler (NULL);
  
  m_lockStorage.Lock ();

  if (true == IsValidSPtr (m_ptrHandlerResolver))
    handler = m_ptrHandlerResolver->getHandler (pDeviceObject, pIrp);
    
  if (true == IsValidSPtr (handler))  
  {
    if (true == handler->isMarkForDestroy () && KRequestHandler::IrpCompletion != type)
      handler = PtrToKRequestHandler (NULL);
  }

  m_lockStorage.UnLock ();

//  m_HandlersSync.Lock ();
//  
//  KDListItem<PtrToKRequestHandler>* pItem = m_Handlers.GetHead ();
//  while (NULL != pItem)
//  {
//    if (true == IsValidSPtr (pItem->GetObject ()))
//    {
//      if (true == pItem->GetObject ()->IsProcessable (pDeviceObject))
//      {
//        handler = pItem->GetObject ();
////DbgPrint ("\nGetRealPtrSPtr (handler) = %08x\n", GetRealPtrSPtr (handler));
//        break;
//      }  
//    } // if (true == IsValidSPtr (pItem->GetObject ()))
//    pItem = pItem->GetNext ();
//  } // while (NULL != pItem)
//  
//  m_HandlersSync.UnLock ();
  
  return handler;
} // getHandler

NTSTATUS KShadowDriver::onDriverEntry ()
{
  return STATUS_SUCCESS;
} // onDriverEntry

void KShadowDriver::onDriverUnload ()
{

} // onDriverUnload

bool KShadowDriver::setIrpCompletion (PIRP pIrp, PtrToKHandlerContext& handlerContext, UCHAR invokeControl)
{
  bool bRes = false;

  if (pIrp != NULL)
  {
    PIO_STACK_LOCATION pIrpStack = IoGetCurrentIrpStackLocation (pIrp);
    
    KShadowDriver::PIRP_COMPLETION_INFO pIrpCompletionInfo = new KShadowDriver::IRP_COMPLETION_INFO (this, (pIrp->StackCount == pIrp->CurrentLocation));
    if (pIrpCompletionInfo != NULL)
    {
//DbgPrintMain (("\nKShadowDriver::HookIrpComletion(...) - OK\n"));
    
      pIrpCompletionInfo->m_pOriginalCompletionRoutine = pIrpStack->CompletionRoutine;
      pIrpCompletionInfo->m_pOriginalContext = pIrpStack->Context;
      pIrpCompletionInfo->m_OriginalControl = pIrpStack->Control;
      pIrpCompletionInfo->m_CurrentIrpStack = *pIrpStack;
      
      ReferenceObject ();
    
      pIrpStack->Context = pIrpCompletionInfo;
      pIrpStack->Control = invokeControl | (pIrpStack->Control & SL_PENDING_RETURNED); // save pending bit !!!!!
    
      pIrpStack->CompletionRoutine = KShadowDriver::IrpCompletion;
    
      ++m_Busy;
      bRes = true;
    } // if (pIrpCompletionInfo != NULL)
  } // if (pIrp != NULL && pIrpStack != NULL)

  return bRes;
} // SetIrpCompletion

bool KShadowDriver::resetIrpCompletion (PIO_STACK_LOCATION pIrpStack)
{
  bool bRes = false;

  if (pIrpStack != NULL)
  {
    if (pIrpStack->CompletionRoutine == KShadowDriver::IrpCompletion)
    {
      KShadowDriver::PIRP_COMPLETION_INFO pInfo = (KShadowDriver::PIRP_COMPLETION_INFO) pIrpStack->Context;
      if (pInfo != NULL)
      {
        pIrpStack->Context = pInfo->m_pOriginalContext;
        pIrpStack->Control = pInfo->m_OriginalControl;
        pIrpStack->CompletionRoutine = pInfo->m_pOriginalCompletionRoutine;

        m_SyncObject.Lock();
        DereferenceObject ();
        pInfo->DereferenceObject ();
        m_SyncObject.UnLock();

        --m_Busy;
        bRes = true;
      }
    }
  }

  return bRes;
} // ResetIrpCompletion

void KShadowDriver::deferCompletion (PIRP pIrp, KRequestHandler::PIRP_COMPLETION_INFO pInfo, bool bRepeatCurrent)
{
  if (NULL != pIrp && NULL != pInfo)
  {
//DbgPrint ("\nKShadowDriver::DeferCompletion (ptr): this = %08x\n", this);  
    PIO_STACK_LOCATION      next_stack = IoGetNextIrpStackLocation (pIrp);   
    PIO_COMPLETION_ROUTINE  pCompletionRoutine = KShadowDriver::IrpCompletion;
    PVOID                   pContext = pInfo;
    UCHAR                   Control = SL_INVOKE_ON_SUCCESS | SL_INVOKE_ON_ERROR | SL_INVOKE_ON_CANCEL;
    
//    *next_stack = *(IoGetCurrentIrpStackLocation (pIrp)); // bug check
//    *next_stack = pInfo->m_CurrentIrpStack; // copy original stack
    next_stack->CompletionRoutine = pCompletionRoutine;
    next_stack->Context = pContext;
    next_stack->Control = Control;             
  
    IoSetNextIrpStackLocation (pIrp);
    
    if (false == bRepeatCurrent)
      resetIrpCompletion (next_stack);
  } // if (pIrp != NULL && pInfo != NULL)
} // DeferCompletion

void KShadowDriver::undoDeferCompletion (PIRP pIrp)
{
  ++(pIrp->CurrentLocation);
  ++(pIrp->Tail.Overlay.CurrentStackLocation);
} // UndoDeferCompletion

bool KShadowDriver::setCancelRoutine (PIRP pIrp, bool bOwnQueue)
{
  KIRQL oldIrql;
  bool  bRes = false;

//  if (false == bOwnQueue)
    IoAcquireCancelSpinLock (&oldIrql);

  bRes = (NULL != IoSetCancelRoutine (pIrp, KShadowDriver::IrpCancellation));

//  if (false == bOwnQueue)
    IoReleaseCancelSpinLock (oldIrql);

  return true; //bRes;
} // SetCancelRoutine

bool KShadowDriver::resetCancelRoutine (PIRP pIrp, bool bOwnQueue)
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

NTSTATUS KShadowDriver::onIrpDispatch (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  NTSTATUS NtStatus;

//DbgPrint ("\nKShadowDriver::onDispatch(%08x, %08x(%u), %08x): DriverObject = %08x !!!\n", pDeviceObject, pIrp, (IoGetCurrentIrpStackLocation(pIrp))->MajorFunction, this, pDeviceObject->DriverObject);

  if (pIrp != NULL)
  {
    PtrToKRequestHandler handler = getHandler (KRequestHandler::IrpDispatch, pDeviceObject, pIrp);
    
    if (true == IsValidSPtr (handler))
      NtStatus = handler->onIrpDispatch (pDeviceObject, pIrp);
    else  
      NtStatus = callLowerDriver (pDeviceObject, pIrp);
  }
  else
  {
    NtStatus = STATUS_INVALID_DEVICE_REQUEST;
    pIrp->IoStatus.Status = NtStatus;
    pIrp->IoStatus.Information = 0;
    IoCompleteRequest(pIrp, IO_NO_INCREMENT);
  }

//DbgPrint ("\nKShadowDriver::onDispatch(%08x, %08x, %08x): EXIT NtStatus = %08x !!!\n", pDeviceObject, pIrp, this, NtStatus);
  return NtStatus;
} // onIrpDispatch

//
// IN PDEVICE_OBJECT DeviceObject, // may be NULL ????
//
NTSTATUS KShadowDriver::onIrpCompletion (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, void* pUserContext)
{
  NTSTATUS                              NtStatus;
  KRequestHandler::PIRP_COMPLETION_INFO _pInfo  = (KRequestHandler::PIRP_COMPLETION_INFO) pUserContext;
  PtrToKRequestHandler                  handler = getHandler (KRequestHandler::IrpCompletion, _pInfo->m_CurrentIrpStack.DeviceObject, pIrp);
    
  if (true == IsValidSPtr (handler))
    NtStatus = handler->onIrpCompletion (pDeviceObject, pIrp, _pInfo);
  else  
    NtStatus = continueIrpCompletion (pDeviceObject, pIrp, _pInfo);
    
  return NtStatus;
} // onIrpCompletion

void KShadowDriver::onIrpCancellation (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  PtrToKRequestHandler handler = getHandler (KRequestHandler::IrpCancellation, pDeviceObject, pIrp);
    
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

BOOLEAN KShadowDriver::onFastIoCheckIfPossible (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN BOOLEAN CheckForReadOperation, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoCheckIfPossible, DeviceObject, NULL);
    
  if (true == IsValidSPtr (handler))
  {
    bRes = handler->onFastIoCheckIfPossible (FileObject, FileOffset, Length, Wait, LockKey, CheckForReadOperation, IoStatus, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->FastIoCheckIfPossible != NULL)
      bRes = m_pFastIoDispatchOriginal->FastIoCheckIfPossible (FileObject, FileOffset, Length, Wait, LockKey, CheckForReadOperation, IoStatus, DeviceObject);
  }    

  return bRes;
} // onFastIoCheckIfPossible

BOOLEAN KShadowDriver::onFastIoRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, OUT PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;
  
  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoRead, DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    bRes = handler->onFastIoRead (FileObject, FileOffset, Length, Wait, LockKey, Buffer, IoStatus, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->FastIoRead != NULL)
      bRes = m_pFastIoDispatchOriginal->FastIoRead (FileObject, FileOffset, Length, Wait, LockKey, Buffer, IoStatus, DeviceObject);
  }    

  return bRes;
} // onFastIoRead

BOOLEAN KShadowDriver::onFastIoWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;
  
  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoWrite, DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    bRes = handler->onFastIoWrite (FileObject, FileOffset, Length, Wait, LockKey, Buffer, IoStatus, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->FastIoWrite != NULL)
      bRes = m_pFastIoDispatchOriginal->FastIoWrite (FileObject, FileOffset, Length, Wait, LockKey, Buffer, IoStatus, DeviceObject);
  }    

  return bRes;
} // onFastIoWrite

BOOLEAN KShadowDriver::onFastIoQueryBasicInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_BASIC_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;
  
  PtrToKRequestHandler handler  = getHandler (KRequestHandler::FastIoQueryBasicInfo, DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    bRes = handler->onFastIoQueryBasicInfo (FileObject, Wait, Buffer, IoStatus, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->FastIoQueryBasicInfo != NULL)
      bRes = m_pFastIoDispatchOriginal->FastIoQueryBasicInfo (FileObject, Wait, Buffer, IoStatus, DeviceObject);
  }    

  return bRes;
} // onFastIoQueryBasicInfo

BOOLEAN KShadowDriver::onFastIoQueryStandardInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_STANDARD_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoQueryStandardInfo, DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    bRes = handler->onFastIoQueryStandardInfo (FileObject, Wait, Buffer, IoStatus, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->FastIoQueryStandardInfo != NULL)
      bRes = m_pFastIoDispatchOriginal->FastIoQueryStandardInfo (FileObject, Wait, Buffer, IoStatus, DeviceObject);
  }    

  return bRes;
} // onFastIoQueryStandardInfo

BOOLEAN KShadowDriver::onFastIoLock (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, BOOLEAN FailImmediately, BOOLEAN ExclusiveLock, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoLock, DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    bRes = handler->onFastIoLock (FileObject, FileOffset, Length, ProcessId, Key, FailImmediately, ExclusiveLock, IoStatus, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->FastIoLock != NULL)
      bRes = m_pFastIoDispatchOriginal->FastIoLock (FileObject, FileOffset, Length, ProcessId, Key, FailImmediately, ExclusiveLock, IoStatus, DeviceObject);
  }    

  return bRes;
} // onFastIoLock

BOOLEAN KShadowDriver::onFastIoUnlockSingle (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoUnlockSingle, DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    bRes = handler->onFastIoUnlockSingle (FileObject, FileOffset, Length, ProcessId, Key, IoStatus, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->FastIoUnlockSingle != NULL)
      bRes = m_pFastIoDispatchOriginal->FastIoUnlockSingle (FileObject, FileOffset, Length, ProcessId, Key, IoStatus, DeviceObject);
  }  

  return bRes;
} // onFastIoUnlockSingle

BOOLEAN KShadowDriver::onFastIoUnlockAll (IN PFILE_OBJECT FileObject, PEPROCESS ProcessId, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoUnlockAll, DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    bRes = handler->onFastIoUnlockAll (FileObject, ProcessId, IoStatus, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->FastIoUnlockAll != NULL)
      bRes = m_pFastIoDispatchOriginal->FastIoUnlockAll (FileObject, ProcessId, IoStatus, DeviceObject);
  }  

  return bRes;
} // onFastIoUnlockAll

BOOLEAN KShadowDriver::onFastIoUnlockAllByKey (IN PFILE_OBJECT FileObject, PVOID ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoUnlockAllByKey, DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    bRes = handler->onFastIoUnlockAllByKey (FileObject, ProcessId, Key, IoStatus, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->FastIoUnlockAllByKey != NULL)
      bRes = m_pFastIoDispatchOriginal->FastIoUnlockAllByKey (FileObject, ProcessId, Key, IoStatus, DeviceObject);
  }  

  return bRes;
} // onFastIoUnlockAllByKey

BOOLEAN KShadowDriver::onFastIoDeviceControl (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, IN PVOID InputBuffer OPTIONAL, IN ULONG InputBufferLength, OUT PVOID OutputBuffer OPTIONAL, IN ULONG OutputBufferLength, IN ULONG IoControlCode, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoDeviceControl, DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    bRes = handler->onFastIoDeviceControl (FileObject, Wait, InputBuffer, InputBufferLength, OutputBuffer, OutputBufferLength, IoControlCode, IoStatus, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->FastIoDeviceControl != NULL)
      bRes = m_pFastIoDispatchOriginal->FastIoDeviceControl (FileObject, Wait, InputBuffer, InputBufferLength, OutputBuffer, OutputBufferLength, IoControlCode, IoStatus, DeviceObject);
  }  

  return bRes;
} // onFastIoDeviceControl

void KShadowDriver::onFastIoAcquireFileForNtCreateSection (PFILE_OBJECT FileObject)
{
  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoAcquireFileForNtCreateSection, FileObject->DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    handler->onFastIoAcquireFileForNtCreateSection (FileObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->AcquireFileForNtCreateSection != NULL)
    {
#pragma message (__WARNING__ "_fixup_ KShadowDriver::onFastIoAcquireFileForNtCreateSection (): FastIoAcquireFileForNtCreateSection")
//      IoSetTopLevelIrp ((PIRP) FSRTL_FSP_TOP_LEVEL_IRP);
      m_pFastIoDispatchOriginal->AcquireFileForNtCreateSection (FileObject);
    }  
  }  
} // onFastIoAcquireFileForNtCreateSection

void KShadowDriver::onFastIoReleaseFileForNtCreateSection (PFILE_OBJECT FileObject)
{
  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoReleaseFileForNtCreateSection, FileObject->DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    handler->onFastIoReleaseFileForNtCreateSection (FileObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->ReleaseFileForNtCreateSection != NULL)
    {
#pragma message (__WARNING__ "_fixup_ KShadowDriver::onFastIoReleaseFileForNtCreateSection (): FastIoReleaseFileForNtCreateSection")
//      IoSetTopLevelIrp (NULL);
      m_pFastIoDispatchOriginal->ReleaseFileForNtCreateSection (FileObject);
    }  
  }    
} // onFastIoReleaseFileForNtCreateSection

void KShadowDriver::onFastIoDetachDevice (IN PDEVICE_OBJECT SourceDevice, IN PDEVICE_OBJECT TargetDevice)
{
  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoDetachDevice, SourceDevice, NULL);

  if (true == IsValidSPtr (handler))
  {
    handler->onFastIoDetachDevice (SourceDevice, TargetDevice);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->FastIoDetachDevice != NULL)
      m_pFastIoDispatchOriginal->FastIoDetachDevice (SourceDevice, TargetDevice);
  }  
} // onFastIoDetachDevice

BOOLEAN KShadowDriver::onFastIoQueryNetworkOpenInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_NETWORK_OPEN_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoQueryNetworkOpenInfo, DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    bRes = handler->onFastIoQueryNetworkOpenInfo (FileObject, Wait, Buffer, IoStatus, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->FastIoQueryNetworkOpenInfo != NULL)
      bRes = m_pFastIoDispatchOriginal->FastIoQueryNetworkOpenInfo (FileObject, Wait, Buffer, IoStatus, DeviceObject);
  }  

  return bRes;
} // onFastIoQueryNetworkOpenInfo

NTSTATUS KShadowDriver::onFastIoAcquireForModWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER EndingOffset, OUT PERESOURCE *ResourceToRelease, IN PDEVICE_OBJECT DeviceObject)
{
  NTSTATUS NtStatus = STATUS_INVALID_DEVICE_REQUEST; //STATUS_NOT_SUPPORTED;

  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoAcquireForModWrite, DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    NtStatus = handler->onFastIoAcquireForModWrite (FileObject, EndingOffset, ResourceToRelease, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->AcquireForModWrite != NULL)
      NtStatus = m_pFastIoDispatchOriginal->AcquireForModWrite (FileObject, EndingOffset, ResourceToRelease, DeviceObject);
  }  

  return NtStatus;
} // onFastIoAcquireForModWrite

BOOLEAN KShadowDriver::onFastIoMdlRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoMdlRead, DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    bRes = handler->onFastIoMdlRead (FileObject, FileOffset, Length, LockKey, MdlChain, IoStatus, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->MdlRead != NULL)
      bRes = m_pFastIoDispatchOriginal->MdlRead (FileObject, FileOffset, Length, LockKey, MdlChain, IoStatus, DeviceObject);
  }  

  return bRes;
} // onFastIoMdlRead

BOOLEAN KShadowDriver::onFastIoMdlReadComplete (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoMdlReadComplete, DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    bRes = handler->onFastIoMdlReadComplete (FileObject, MdlChain, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->MdlReadComplete != NULL)
      bRes = m_pFastIoDispatchOriginal->MdlReadComplete (FileObject, MdlChain, DeviceObject);
  }    

  return bRes;
} // onFastIoMdlReadComplete

BOOLEAN KShadowDriver::onFastIoPrepareMdlWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoPrepareMdlWrite, DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    bRes = handler->onFastIoPrepareMdlWrite (FileObject, FileOffset, Length, LockKey, MdlChain, IoStatus, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->PrepareMdlWrite != NULL)
      bRes = m_pFastIoDispatchOriginal->PrepareMdlWrite (FileObject, FileOffset, Length, LockKey, MdlChain, IoStatus, DeviceObject);
  }  

  return bRes;
} // onFastIoPrepareMdlWrite

BOOLEAN KShadowDriver::onFastIoMdlWriteComplete (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoMdlWriteComplete, DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    bRes = handler->onFastIoMdlWriteComplete (FileObject, FileOffset, MdlChain, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->MdlWriteComplete != NULL)
      bRes = m_pFastIoDispatchOriginal->MdlWriteComplete (FileObject, FileOffset, MdlChain, DeviceObject);
  }    

  return bRes;
} // onFastIoMdlWriteComplete

BOOLEAN KShadowDriver::onFastIoReadCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, OUT struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoReadCompressed, DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    bRes = handler->onFastIoReadCompressed (FileObject, FileOffset, Length, LockKey, Buffer, MdlChain, IoStatus, CompressedDataInfo, CompressedDataInfoLength, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->FastIoReadCompressed != NULL)
      bRes = m_pFastIoDispatchOriginal->FastIoReadCompressed (FileObject, FileOffset, Length, LockKey, Buffer, MdlChain, IoStatus, CompressedDataInfo, CompressedDataInfoLength, DeviceObject);
  }    

  return bRes;
} // onFastIoReadCompressed

BOOLEAN KShadowDriver::onFastIoWriteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, IN PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoWriteCompressed, DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    bRes = handler->onFastIoWriteCompressed (FileObject, FileOffset, Length, LockKey, Buffer, MdlChain, IoStatus, CompressedDataInfo, CompressedDataInfoLength, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->FastIoWriteCompressed != NULL)
      bRes = m_pFastIoDispatchOriginal->FastIoWriteCompressed (FileObject, FileOffset, Length, LockKey, Buffer, MdlChain, IoStatus, CompressedDataInfo, CompressedDataInfoLength, DeviceObject);
  }
  
  return bRes;
} // onFastIoWriteCompressed

BOOLEAN KShadowDriver::onFastIoMdlReadCompleteCompressed (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoMdlReadCompleteCompressed, DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    bRes = handler->onFastIoMdlReadCompleteCompressed (FileObject, MdlChain, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->MdlReadCompleteCompressed != NULL)
      bRes = m_pFastIoDispatchOriginal->MdlReadCompleteCompressed (FileObject, MdlChain, DeviceObject);
  }    

  return bRes;
} // onFastIoMdlReadCompleteCompressed

BOOLEAN KShadowDriver::onFastIoMdlWriteCompleteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoMdlWriteCompleteCompressed, DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    bRes = handler->onFastIoMdlWriteCompleteCompressed (FileObject, FileOffset, MdlChain, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->MdlWriteCompleteCompressed != NULL)
      bRes = m_pFastIoDispatchOriginal->MdlWriteCompleteCompressed (FileObject, FileOffset, MdlChain, DeviceObject);
  }  

  return bRes;
} // onFastIoMdlWriteCompleteCompressed

BOOLEAN KShadowDriver::onFastIoQueryOpen (IN PIRP Irp, OUT PFILE_NETWORK_OPEN_INFORMATION NetworkInformation, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoQueryOpen, DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    bRes = handler->onFastIoQueryOpen (Irp, NetworkInformation, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->FastIoQueryOpen != NULL)
      bRes = m_pFastIoDispatchOriginal->FastIoQueryOpen (Irp, NetworkInformation, DeviceObject);
  }    

  return bRes;
} // onFastIoQueryOpen

NTSTATUS KShadowDriver::onFastIoReleaseForModWrite (IN PFILE_OBJECT FileObject, IN PERESOURCE ResourceToRelease, IN PDEVICE_OBJECT DeviceObject)
{
  NTSTATUS NtStatus = STATUS_INVALID_DEVICE_REQUEST; //STATUS_NOT_SUPPORTED;

  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoReleaseForModWrite, DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    NtStatus = handler->onFastIoReleaseForModWrite (FileObject, ResourceToRelease, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->ReleaseForModWrite != NULL)
      NtStatus = m_pFastIoDispatchOriginal->ReleaseForModWrite (FileObject, ResourceToRelease, DeviceObject);
  }    

  return NtStatus;
} // onFastIoReleaseForModWrite

NTSTATUS KShadowDriver::onFastIoAcquireForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject)
{
  NTSTATUS NtStatus = STATUS_INVALID_DEVICE_REQUEST; //STATUS_NOT_SUPPORTED;

  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoAcquireForCcFlush, DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    NtStatus = handler->onFastIoAcquireForCcFlush (FileObject, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->AcquireForCcFlush != NULL)
      NtStatus = m_pFastIoDispatchOriginal->AcquireForCcFlush (FileObject, DeviceObject);
  }    

  return NtStatus;
} // onFastIoAcquireForCcFlush

NTSTATUS KShadowDriver::onFastIoReleaseForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject)
{
  NTSTATUS NtStatus = STATUS_INVALID_DEVICE_REQUEST; //STATUS_NOT_SUPPORTED;
  
  PtrToKRequestHandler handler = getHandler (KRequestHandler::FastIoReleaseForCcFlush, DeviceObject, NULL);

  if (true == IsValidSPtr (handler))
  {
    NtStatus = handler->onFastIoReleaseForCcFlush (FileObject, DeviceObject);
  }  
  else  
  {
    if (m_pFastIoDispatchOriginal != NULL && m_pFastIoDispatchOriginal->ReleaseForCcFlush != NULL)
      NtStatus = m_pFastIoDispatchOriginal->ReleaseForCcFlush (FileObject, DeviceObject);
  }    

  return NtStatus;
} // onFastIoReleaseForCcFlush

//
// private static handlers
//

void KShadowDriver::DriverUnload (IN PDRIVER_OBJECT pDriverObject)
{
  ++m_Busy;

DbgPrintMain (("\nKShadowDriver::DriverUnload(%08x) !!!\n", pDriverObject));
  
  RefToKShadowDriver pHDI_Find = SearchDriver (pDriverObject);
  if (true == IsValidSPtr (pHDI_Find))
  {
    pHDI_Find->onDriverUnload ();
    pHDI_Find->unhook ();

    //
    // call original DriverUnload
    //
    if (pDriverObject != NULL && pDriverObject->DriverUnload != NULL)
      pDriverObject->DriverUnload (pDriverObject);

    //pHDI_Find->DereferenceObject ();
  } // if (pHDI_Find != NULL)

DbgPrintMain (("\nKShadowDriver::DriverUnload(%08x) exit !!!\n", pDriverObject));

  --m_Busy;
} // DriverUnload

NTSTATUS KShadowDriver::IrpDispatch (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  ++m_Busy;

//DbgPrintMain (("\nKShadowDriver::IrpDispatch(%08x): DriverObject = %08x !!!\n", pDeviceObject, pDeviceObject->DriverObject));
//DbgPrint ("\nKShadowDriver::IrpDispatch(%08x): DriverObject = %08x !!!\n", pDeviceObject, pDeviceObject->DriverObject);
//DbgPrint ("\n[1] m_pSyncObject = %08x\n", m_pSyncObject);

  NTSTATUS NtStatus = STATUS_INVALID_DEVICE_REQUEST;

  RefToKShadowDriver pDI = SearchDriver (pDeviceObject->DriverObject);
//DbgPrint ("\n[2] m_pSyncObject = %08x\n", m_pSyncObject);  
  if (true == IsValidSPtr (pDI))
  {
    //pDI->SetIrpCompletion (pIrp, IoGetCurrentIrpStackLocation (pIrp));
    
    NtStatus = pDI->onIrpDispatch (pDeviceObject, pIrp);
      
//DbgPrint ("\n[3] m_pSyncObject = %08x\n", m_pSyncObject);
//    __asm int 1h
    //pDI->DereferenceObject ();
  }
  else
  {
    NtStatus = STATUS_INVALID_DEVICE_REQUEST;
    pIrp->IoStatus.Status = NtStatus;
    pIrp->IoStatus.Information = 0;
    IoCompleteRequest (pIrp, IO_NO_INCREMENT);
  }

//DbgPrintMain (("\nKShadowDriver::IrpDispatch(%08x): exit Ntstatus = %08x !!!\n", pDeviceObject, NtStatus));
//DbgPrint ("\nKShadowDriver::IrpDispatch(%08x): exit Ntstatus = %08x !!!\n", pDeviceObject, NtStatus);

  --m_Busy;

  return NtStatus;
} // IrpDispatch

NTSTATUS KShadowDriver::IrpCompletion (IN PDEVICE_OBJECT DeviceObject, IN PIRP Irp, IN PVOID Context)
{
  ++m_Busy;

  KShadowDriver::PIRP_COMPLETION_INFO pInfo = (KShadowDriver::PIRP_COMPLETION_INFO) Context;
  NTSTATUS NtStatus = STATUS_SUCCESS; // pIrp->IoStatus.Status;

//  m_SyncObject.Lock ();
  pInfo->ReferenceObject ();
//  m_SyncObject.UnLock ();

  if (pInfo->m_pShadowDriver != NULL)
  {
    NtStatus = (pInfo->m_pShadowDriver)->onIrpCompletion (DeviceObject, Irp, pInfo);
//    Irp->IoStatus.Status = NtStatus;
  }
//  pInfo->m_ResultNtStatus = NtStatus;

//  m_SyncObject.Lock ();
  pInfo->DereferenceObject ();
//  m_SyncObject.UnLock ();

  --m_Busy;

  return NtStatus;
} // IrpCompletion

void KShadowDriver::IrpCancellation (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp)
{
  ++m_Busy;
  
  RefToKShadowDriver pDI = SearchDriver (pDeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    pDI->onIrpCancellation (pDeviceObject, pIrp);
  }
  else
  {
    IoReleaseCancelSpinLock (pIrp->CancelIrql);
    pIrp->IoStatus.Status      = STATUS_CANCELLED;
    pIrp->IoStatus.Information = 0;
    IoCompleteRequest (pIrp, IO_NO_INCREMENT);
  }
  
  --m_Busy;
} // IrpCancellation

BOOLEAN KShadowDriver::FastIoCheckIfPossible (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN BOOLEAN CheckForReadOperation, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    bRes = pDI->onFastIoCheckIfPossible (FileObject, FileOffset, Length, Wait, LockKey, CheckForReadOperation, IoStatus, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return bRes;
} // FastIoCheckIfPossible

BOOLEAN KShadowDriver::FastIoRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, OUT PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    bRes = pDI->onFastIoRead (FileObject, FileOffset, Length, Wait, LockKey, Buffer, IoStatus, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return bRes;
} // FastIoRead

BOOLEAN KShadowDriver::FastIoWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    bRes = pDI->onFastIoWrite (FileObject, FileOffset, Length, Wait, LockKey, Buffer, IoStatus, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return bRes;
} // FastIoWrite

BOOLEAN KShadowDriver::FastIoQueryBasicInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_BASIC_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    bRes = pDI->onFastIoQueryBasicInfo (FileObject, Wait, Buffer, IoStatus, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return bRes;
} // FastIoQueryBasicInfo

BOOLEAN KShadowDriver::FastIoQueryStandardInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_STANDARD_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    bRes = pDI->onFastIoQueryStandardInfo (FileObject, Wait, Buffer, IoStatus, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return bRes;
} // FastIoQueryStandardInfo

BOOLEAN KShadowDriver::FastIoLock (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, BOOLEAN FailImmediately, BOOLEAN ExclusiveLock, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    bRes = pDI->onFastIoLock (FileObject, FileOffset, Length, ProcessId, Key, FailImmediately, ExclusiveLock, IoStatus, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return bRes;
} // FastIoLock

BOOLEAN KShadowDriver::FastIoUnlockSingle (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    bRes = pDI->onFastIoUnlockSingle (FileObject, FileOffset, Length, ProcessId, Key, IoStatus, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return bRes;
} // FastIoUnlockSingle

BOOLEAN KShadowDriver::FastIoUnlockAll (IN PFILE_OBJECT FileObject, PEPROCESS ProcessId, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    bRes = pDI->onFastIoUnlockAll (FileObject, ProcessId, IoStatus, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return bRes;
} // FastIoUnlockAll

BOOLEAN KShadowDriver::FastIoUnlockAllByKey (IN PFILE_OBJECT FileObject, PVOID ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    bRes = pDI->onFastIoUnlockAllByKey (FileObject, ProcessId, Key, IoStatus, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return bRes;
} // FastIoUnlockAllByKey

BOOLEAN KShadowDriver::FastIoDeviceControl (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, IN PVOID InputBuffer OPTIONAL, IN ULONG InputBufferLength, OUT PVOID OutputBuffer OPTIONAL, IN ULONG OutputBufferLength, IN ULONG IoControlCode, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    bRes = pDI->onFastIoDeviceControl (FileObject, Wait, InputBuffer, InputBufferLength, OutputBuffer, OutputBufferLength, IoControlCode, IoStatus, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return bRes;
} // FastIoDeviceControl

void KShadowDriver::FastIoAcquireFileForNtCreateSection (IN PFILE_OBJECT FileObject)
{
#pragma message (__WARNING__ "_fixup_ KShadowDriver::FastIoAcquireFileForNtCreateSection ()")
  PDRIVER_OBJECT pDriverObject = NULL;
  PDEVICE_OBJECT pDevObjVpb    = IoGetBaseFileSystemDeviceObject (FileObject);
                                 //FileObject->DeviceObject->Vpb ?
                                 //FileObject->DeviceObject->Vpb->DeviceObject : FileObject->DeviceObject;
  PDEVICE_OBJECT pDevObj       = pDevObjVpb;
  LONG           nPrevCounter  = KShadowDriver::m_StackCounterAcquire.ExchangeAdd (1);
  int            nStackSize    = 0;

//DbgPrintMain (("\nKShadowDriver::FastIoAcquireFileForNtCreateSection(): pDevObjVpb = %08x", pDevObjVpb));
  while (NULL != pDevObj)
  {
    pDriverObject = pDevObj->DriverObject;
DbgPrintMain (("\nKShadowDriver::FastIoAcquireFileForNtCreateSection(): pDevObj = %08x", pDevObj));
    RefToKShadowDriver pDI = SearchDriver (pDriverObject);
    if (true == IsValidSPtr (pDI))
      ++nStackSize;
    pDevObj = pDevObj->AttachedDevice;
  } // while (NULL != pDevObj)

DbgPrintMain (("\nKShadowDriver::FastIoAcquireFileForNtCreateSection(): nPrevCounter = %u, nStackSize %u", nPrevCounter, nStackSize));

  nStackSize -= nPrevCounter;
  pDevObj = pDevObjVpb;

  while (NULL != pDevObj)
  {
    pDriverObject = pDevObj->DriverObject;

    RefToKShadowDriver pDI = SearchDriver (pDriverObject);
    if (true == IsValidSPtr (pDI))
    {
      --nStackSize;
      if (0 == nStackSize)
      {
        pDI->onFastIoAcquireFileForNtCreateSection (FileObject);
        KShadowDriver::m_StackCounterAcquire.Decrement ();
DbgPrintMain (("\nKShadowDriver::FastIoAcquireFileForNtCreateSection(): SUCCESS"));
        return;
      }
    }

    pDevObj = pDevObj->AttachedDevice;
  } // while (NULL != pDevObj)
  
  KShadowDriver::m_StackCounterAcquire.Decrement ();
DbgPrintMain (("\nKShadowDriver::FastIoAcquireFileForNtCreateSection(): ERROR"));
//  kassert (false);

/*
  RefToKShadowDriver pDI = SearchDriver (FileObject->DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    pDI->onFastIoAcquireFileForNtCreateSection (FileObject);
    //pDI->DereferenceObject ();
  }
*/  
} // FastIoAcquireFileForNtCreateSection

void KShadowDriver::FastIoReleaseFileForNtCreateSection (IN PFILE_OBJECT FileObject)
{
#pragma message (__WARNING__ "_fixup_ KShadowDriver::FastIoReleaseFileForNtCreateSection ()")
  PDRIVER_OBJECT pDriverObject = NULL;
  PDEVICE_OBJECT pDevObjVpb    = IoGetBaseFileSystemDeviceObject (FileObject);//FileObject->DeviceObject->Vpb->DeviceObject;
  PDEVICE_OBJECT pDevObj       = pDevObjVpb;
  LONG           nPrevCounter  = KShadowDriver::m_StackCounterRelease.ExchangeAdd (1);
  int            nStackSize    = 0;

  while (NULL != pDevObj)
  {
    pDriverObject = pDevObj->DriverObject;
DbgPrintMain (("\nKShadowDriver::FastIoReleaseFileForNtCreateSection(): pDevObj = %08x", pDevObj));
    RefToKShadowDriver pDI = SearchDriver (pDriverObject);
    if (true == IsValidSPtr (pDI))
      ++nStackSize;
    pDevObj = pDevObj->AttachedDevice;
  } // while (NULL != pDevObj)

DbgPrintMain (("\nKShadowDriver::FastIoReleaseFileForNtCreateSection(): nPrevCounter = %u, nStackSize %u", nPrevCounter, nStackSize));
  nStackSize -= nPrevCounter;
  pDevObj = pDevObjVpb;

  while (NULL != pDevObj)
  {
    pDriverObject = pDevObj->DriverObject;

    RefToKShadowDriver pDI = SearchDriver (pDriverObject);
    if (true == IsValidSPtr (pDI))
    {
      --nStackSize;
      if (0 == nStackSize)
      {
        pDI->onFastIoReleaseFileForNtCreateSection (FileObject);
        KShadowDriver::m_StackCounterRelease.Decrement ();
DbgPrintMain (("\nKShadowDriver::FastIoReleaseFileForNtCreateSection(): SUCCESS"));        
        return;
      }
    }

    pDevObj = pDevObj->AttachedDevice;
  } // while (NULL != pDevObj)
  
  KShadowDriver::m_StackCounterRelease.Decrement ();
DbgPrintMain (("\nKShadowDriver::FastIoReleaseFileForNtCreateSection(): ERROR"));
//  kassert (false);

/*
  RefToKShadowDriver pDI = SearchDriver (FileObject->DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    pDI->onFastIoReleaseFileForNtCreateSection (FileObject);
    //pDI->DereferenceObject ();
  }
*/  
} // FastIoReleaseFileForNtCreateSection

void KShadowDriver::FastIoDetachDevice (IN PDEVICE_OBJECT SourceDevice, IN PDEVICE_OBJECT TargetDevice)
{
  RefToKShadowDriver pDI = SearchDriver (SourceDevice->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    pDI->onFastIoDetachDevice (SourceDevice, TargetDevice);
    //pDI->DereferenceObject ();
  }
} // FastIoDetachDevice

BOOLEAN KShadowDriver::FastIoQueryNetworkOpenInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_NETWORK_OPEN_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    bRes = pDI->onFastIoQueryNetworkOpenInfo (FileObject, Wait, Buffer, IoStatus, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return bRes;
} // FastIoQueryNetworkOpenInfo

NTSTATUS KShadowDriver::FastIoAcquireForModWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER EndingOffset, OUT PERESOURCE *ResourceToRelease, IN PDEVICE_OBJECT DeviceObject)
{
  NTSTATUS NtStatus = STATUS_INVALID_DEVICE_REQUEST; //STATUS_NOT_SUPPORTED;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    NtStatus = pDI->onFastIoAcquireForModWrite (FileObject, EndingOffset, ResourceToRelease, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return NtStatus;
} // FastIoAcquireForModWrite

BOOLEAN KShadowDriver::FastIoMdlRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    bRes = pDI->onFastIoMdlRead (FileObject, FileOffset, Length, LockKey, MdlChain, IoStatus, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return bRes;
} // FastIoMdlRead

BOOLEAN KShadowDriver::FastIoMdlReadComplete (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    bRes = pDI->onFastIoMdlReadComplete (FileObject, MdlChain, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return bRes;
} // FastIoMdlReadComplete

BOOLEAN KShadowDriver::FastIoPrepareMdlWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    bRes = pDI->onFastIoPrepareMdlWrite (FileObject, FileOffset, Length, LockKey, MdlChain, IoStatus, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return bRes;
} // FastIoPrepareMdlWrite

BOOLEAN KShadowDriver::FastIoMdlWriteComplete (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    bRes = pDI->onFastIoMdlWriteComplete (FileObject, FileOffset, MdlChain, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return bRes;
} // FastIoMdlWriteComplete

BOOLEAN KShadowDriver::FastIoReadCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, OUT struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    bRes = pDI->onFastIoReadCompressed (FileObject, FileOffset, Length, LockKey, Buffer, MdlChain, IoStatus, CompressedDataInfo, CompressedDataInfoLength, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return bRes;
} // FastIoReadCompressed

BOOLEAN KShadowDriver::FastIoWriteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, IN PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    bRes = pDI->onFastIoWriteCompressed (FileObject, FileOffset, Length, LockKey, Buffer, MdlChain, IoStatus, CompressedDataInfo, CompressedDataInfoLength, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return bRes;
} // FastIoWriteCompressed

BOOLEAN KShadowDriver::FastIoMdlReadCompleteCompressed (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    bRes = pDI->onFastIoMdlReadCompleteCompressed (FileObject, MdlChain, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return bRes;
} // FastIoMdlReadCompleteCompressed

BOOLEAN KShadowDriver::FastIoMdlWriteCompleteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    bRes = pDI->onFastIoMdlWriteCompleteCompressed (FileObject, FileOffset, MdlChain, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return bRes;
} // FastIoMdlWriteCompleteCompressed

BOOLEAN KShadowDriver::FastIoQueryOpen (IN PIRP Irp, OUT PFILE_NETWORK_OPEN_INFORMATION NetworkInformation, IN PDEVICE_OBJECT DeviceObject)
{
  BOOLEAN bRes = FALSE;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    bRes = pDI->onFastIoQueryOpen (Irp, NetworkInformation, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return bRes;
} // FastIoQueryOpen

NTSTATUS KShadowDriver::FastIoReleaseForModWrite (IN PFILE_OBJECT FileObject, IN PERESOURCE ResourceToRelease, IN PDEVICE_OBJECT DeviceObject)
{
  NTSTATUS NtStatus = STATUS_INVALID_DEVICE_REQUEST; //STATUS_NOT_SUPPORTED;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    NtStatus = pDI->onFastIoReleaseForModWrite (FileObject, ResourceToRelease, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return NtStatus;
} // FastIoReleaseForModWrite

NTSTATUS KShadowDriver::FastIoAcquireForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject)
{
  NTSTATUS NtStatus = STATUS_INVALID_DEVICE_REQUEST; //STATUS_NOT_SUPPORTED;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    NtStatus = pDI->onFastIoAcquireForCcFlush (FileObject, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return NtStatus;
} // FastIoAcquireForCcFlush

NTSTATUS KShadowDriver::FastIoReleaseForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject)
{
  NTSTATUS NtStatus = STATUS_INVALID_DEVICE_REQUEST; //STATUS_NOT_SUPPORTED;

  RefToKShadowDriver pDI = SearchDriver (DeviceObject->DriverObject);
  if (true == IsValidSPtr (pDI))
  {
    NtStatus = pDI->onFastIoReleaseForCcFlush (FileObject, DeviceObject);
    //pDI->DereferenceObject ();
  }

  return NtStatus;
} // FastIoReleaseForCcFlush

//
// private methods
//

PDRIVER_OBJECT KShadowDriver::GetDriverObject (PWSTR pwszDriverName)
{
  PDRIVER_OBJECT pDriverObject = NULL;

  if (pwszDriverName == NULL || KeGetCurrentIrql() > PASSIVE_LEVEL)
    return pDriverObject;

  UNICODE_STRING uniDriverName;
  NTSTATUS       NtStatus;

  RtlInitUnicodeString (&uniDriverName, pwszDriverName);

  __try
  {
    NtStatus = ObReferenceObjectByName (&uniDriverName, OBJ_CASE_INSENSITIVE, NULL, 0, (POBJECT_TYPE)IoDriverObjectType, KernelMode, NULL, (PVOID*)&pDriverObject);
  }
  __except (EXCEPTION_EXECUTE_HANDLER)
  {
    pDriverObject = NULL;
    NtStatus = STATUS_ACCESS_VIOLATION;
  }

  if (NT_SUCCESS(NtStatus))
    ObDereferenceObject ((PVOID)pDriverObject);

  return pDriverObject;
} // GetDriverObject

void KShadowDriver::SaveOriginalCallbacks (PDRIVER_OBJECT pDriverObject)
{
  m_pDriverUnloadOriginal = pDriverObject->DriverUnload;

  if (pDriverObject->FastIoDispatch != NULL)
  {
    //m_pFastIoDispatchOriginal = pDriverObject->FastIoDispatch;
    InterlockedExchangePointer (&m_pFastIoDispatchOriginal, pDriverObject->FastIoDispatch);

    memcpy (&(m_FastIoDispatchHook), &(m_FastIoHook), sizeof(m_FastIoHook));
    void** pSource = (void**)((char*)(pDriverObject->FastIoDispatch)+sizeof(ULONG));
    void** pDest = (void**)((char*)(&(m_FastIoDispatchHook))+sizeof(ULONG));
//DbgPrint ("\nparse FastIo table: pSource = %08x, pDest = %08x, Count = %u\n", pSource, pDest, (pDriverObject->FastIoDispatch->SizeOfFastIoDispatch-sizeof(ULONG))/sizeof(void*));
//__asm {int 3h}
    for (int i=0; i<(int)((pDriverObject->FastIoDispatch->SizeOfFastIoDispatch-sizeof(ULONG))/sizeof(void*)); ++i)
    {
#pragma message (__WARNING__ "_fixup_ KShadowDriver::SaveOriginalCallbacks(): FastIo(Acqure/Release)FileForNtCreateSection")    
      if (*pDest == m_FastIoDispatchHook.AcquireFileForNtCreateSection)
        *pDest = *pSource;
      if (*pDest == m_FastIoDispatchHook.ReleaseFileForNtCreateSection)
        *pDest = *pSource;  
        
      if (*pSource == NULL)
        *pDest = NULL;
      ++pSource;
      ++pDest;
    }
  } // if (pDriverObject->FastIoDispatch != NULL)

  //memcpy (m_MajorFunctionOriginal, pDriverObject->MajorFunction, sizeof(m_MajorFunctionOriginal));
  for (int i = 0; i <= IRP_MJ_MAXIMUM_FUNCTION; ++i)
  {
    InterlockedExchangePointer (&m_MajorFunctionOriginal[i], pDriverObject->MajorFunction[i]);
  }

} // SaveOriginalCallbacks

void KShadowDriver::RestoreOriginalCallbacks (PDRIVER_OBJECT pDriverObject)
{
  //pDriverObject->DriverUnload = m_pDriverUnloadOriginal;
  InterlockedExchangePointer (&pDriverObject->DriverUnload, m_pDriverUnloadOriginal);
  for (int i = 0; i <= IRP_MJ_MAXIMUM_FUNCTION; ++i)
  {
    InterlockedExchangePointer (&pDriverObject->MajorFunction[i], m_MajorFunctionOriginal[i]);
    //pDriverObject->MajorFunction[i] = m_MajorFunctionOriginal[i];
  }
  //pDriverObject->FastIoDispatch = m_pFastIoDispatchOriginal;
  InterlockedExchangePointer (&pDriverObject->FastIoDispatch, m_pFastIoDispatchOriginal);
} // RestoreOriginalCallbacks

bool KShadowDriver::IsDriverHooked (PDRIVER_OBJECT pDriverObject)
{
  bool bRes = false;

  if (pDriverObject->DriverUnload == KShadowDriver::DriverUnload)
  {
    bRes = true;
  }
  else
  {
    for (int i = 0; i <= IRP_MJ_MAXIMUM_FUNCTION; ++i)
    {
      if (pDriverObject->MajorFunction[i] == KShadowDriver::IrpDispatch)
      {
        bRes = true;
        break;
      }
    }
  }

  return bRes;
} // IsDriverHooked

bool KShadowDriver::IsHookPossible (PDRIVER_OBJECT pDriverObject, bool bHookUnloadable)
{
  bool bRes = false;

  if (
      pDriverObject->DriverUnload == NULL || 
      (
       pDriverObject->DriverUnload != KShadowDriver::DriverUnload &&
       bHookUnloadable == true
      )
     )
    bRes = true;

  if (bRes == true)
  {
    for (int i = 0; i <= IRP_MJ_MAXIMUM_FUNCTION; ++i)
    {
      if (pDriverObject->MajorFunction[i] == KShadowDriver::IrpDispatch)
      {
        bRes = false;
        break;
      } // if (pDriverObject->MajorFunction[i] == KDriverHook::DriverDispatchFunction)
    } // for (i = 0; i <= IRP_MJ_MAXIMUM_FUNCTION; ++i)
  } // if (bRes == true)

  return bRes;
} // IsHookPossible

bool KShadowDriver::IsUnhookPossible (PDRIVER_OBJECT pDriverObject)
{
  bool bRes = true;

  for (int i = 0; i <= IRP_MJ_MAXIMUM_FUNCTION; ++i)
  {
    if (
        pDriverObject->MajorFunction[i] != NULL &&
        pDriverObject->MajorFunction[i] != KShadowDriver::IrpDispatch
       )
    {
      bRes = false;
      break;
    }
  }

  if (bRes == true)
  {
    if (
        pDriverObject->DriverUnload != NULL && 
        pDriverObject->DriverUnload != KShadowDriver::DriverUnload
       )
      bRes = false;
  }

  return bRes;
} // IsUnhookPossible

//void KShadowDriver::InitStatic ()
//{
//  if (m_pSyncObject == NULL)
//    m_pSyncObject = new KSpin ();
//
//  if (m_pSyncObject != NULL)
//  {
//    m_SyncObject.Lock ();
//
//    InterlockedIncrement (&m_dwClientsCount);
//
////    if (m_pKBTreeDrivers == NULL)
////      m_pKBTreeDrivers = new KBTree<RefToKShadowDriver > ();
//    if (m_pKBTreeDrivers == NULL)
//      m_pKBTreeDrivers = new StlHookersMap ();
//    
//    if (m_pBusy == NULL)
//      m_pBusy = new KInterlockedCounter (0);
//    
//    m_SyncObject.UnLock ();
//  }
//} // InitStatic
//
//void KShadowDriver::DestroyStatic ()
//{
////  __asm int 1
//  if (m_pSyncObject != NULL)
//  {
//    m_SyncObject.Lock ();
//
//    if (0 == InterlockedDecrement (&m_dwClientsCount))
//    {
//      if (m_pKBTreeDrivers != NULL)
//        delete m_pKBTreeDrivers;
//    
//      if (m_pBusy != NULL)
//        delete m_pBusy;
//    
//      m_SyncObject.UnLock ();
//
//      if (m_pSyncObject != NULL)
//        delete m_pSyncObject;
//    
//      m_pKBTreeDrivers = NULL;
//      m_pBusy = NULL;
//      m_pSyncObject = NULL;
//    }
//    else
//    {
//      m_SyncObject.UnLock ();
//    }
//  }
//} // DestroyStatic

KShadowDriver::RefToKShadowDriver KShadowDriver::SearchDriver (PDRIVER_OBJECT pDriverObject)
{
  //KShadowDriver       DI (pDriverObject, PtrToKHandlerResolver (NULL));
  //RefToKShadowDriver ptrShadowDriver (&DI, NULL);
  RefToKShadowDriver ptrShadowDriverFind;
  

  m_SyncObject.Lock();
  
  StlHookersMap::iterator i = m_HookDrivers.find (pDriverObject);
  if (i != m_HookDrivers.end ())
    ptrShadowDriverFind = (*i).second;

//  ptrShadowDriverFind = m_HookDrivers[pDriverObject];

  //if (m_HookDrivers.SearchData (&DI, pDI_Find, 0) == true)
//  if (m_HookDrivers.SearchData (ptrShadowDriver, ptrShadowDriverFind, 0) == true)
//  {
//    //ptrShadowDriverFind->ReferenceObject ();
//    ;
//  }
//  else
//  kassert (true == IsValidSPtr (ptrShadowDriverFind));
  if (false == IsValidSPtr (ptrShadowDriverFind))
    DbgPrintMain (("\nKShadowDriver::SearchDriver (%08x): ERROR !!!\n", pDriverObject));
  
  m_SyncObject.UnLock();
  
//  ptrShadowDriver.Release ();

  return ptrShadowDriverFind;
} // SearchDriver




