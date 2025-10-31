//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kshadowdriver.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:15:00 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_SHADOW_DRIVER_H_
 #define _KERNEL_MODE_SHADOW_DRIVER_H_

#include "../kbase.h"
#include "../kobject.h"
#include "../ksmartreference.h"
#include "../kallocator.h"
#include "../ksyncobjects/kspin.h"
#include "../kiomanagerobjects/kdriverobject.h"
#include "../kiomanagerobjects/khandlercontext.h"

#include <hash_map>

namespace kclass {

class KShadowDriver;
//******************************************************************//

class KShadowDriver : public KDriverObject, public KObject, public enable_shared_from_this
{
  //
  // type definitions
  //
  public:
   typedef struct tag_IRP_COMPLETION_INFO : public KRequestHandler::tag_IRP_COMPLETION_INFO
   {
     KShadowDriver*          m_pShadowDriver;
     PIO_COMPLETION_ROUTINE  m_pOriginalCompletionRoutine;
     PVOID                   m_pOriginalContext;
     UCHAR                   m_OriginalControl;
     NTSTATUS                m_ResultNtStatus;
     bool                    m_bHighLevelIrpComletion;

     tag_IRP_COMPLETION_INFO::tag_IRP_COMPLETION_INFO (KShadowDriver* pShadowDriver, bool bHighLevelIrpComletion) 
                            : KRequestHandler::tag_IRP_COMPLETION_INFO (),
     m_pShadowDriver (pShadowDriver),                             
     m_pOriginalCompletionRoutine (NULL), m_pOriginalContext (NULL), m_OriginalControl (0),
     m_ResultNtStatus (STATUS_SUCCESS), m_bHighLevelIrpComletion (bHighLevelIrpComletion)
     {
       
     }
    protected:
     virtual ~tag_IRP_COMPLETION_INFO ()
     {
     }
   } IRP_COMPLETION_INFO, *PIRP_COMPLETION_INFO;

   typedef s_ref<KShadowDriver> RefToKShadowDriver;
   
   struct hash_code
   {
     size_t operator () (const PDRIVER_OBJECT pObj) const
     {
       return ((UINT_PTR)(pObj) >> 8);
     }
   }; // hash_code
   typedef std::hash_map<PDRIVER_OBJECT, RefToKShadowDriver, hash_code>    StlHookersMap;
   
   typedef s_ptr<KHandlerContext>  PtrToKHandlerContext;

  protected:

  //
  // methods
  //
  public:
                     KShadowDriver (PDRIVER_OBJECT pDriverObject, PtrToKHandlerResolver& ptrHandlerResolver);
                     KShadowDriver (PWSTR pwszDriverName, PtrToKHandlerResolver& ptrHandlerResolver);
   
   virtual  bool     destroy ();
            bool     hook (bool bHookUnloadable = true);
            bool     unhook ();
   static   bool     isAlreadyHooked (PDRIVER_OBJECT pDriverObject);
   static   RefToKShadowDriver getHooker (PDRIVER_OBJECT pDriverObject);
//   virtual  bool     AddHandler (const PtrToKRequestHandler& ptrRequestHandler);
//   virtual  bool     RemoveHandler (const PtrToKRequestHandler& ptrRequestHandler);

//   virtual  bool     AddHelper (const s_ptr<KObjectHelper>& ptrObjectHelper, const PtrToKRequestHandler& ptrRequestHandler);
//   virtual  bool     RemoveHelper (const PtrToKRequestHandler& ptrRequestHandler);
//   virtual  s_ptr<KObjectHelper> GetHelper (const PtrToKRequestHandler& ptrRequestHandler) const;

   virtual  NTSTATUS onDriverEntry ();
   virtual  void     onDriverUnload ();

   virtual  void     completeRequest (IN PIRP pIrp, IN CCHAR PriorityBoost);
   virtual  void     deferCompletion (PIRP pIrp, KRequestHandler::PIRP_COMPLETION_INFO pInfo, bool bRepeatCurrent);
   virtual  void     undoDeferCompletion (PIRP pIrp);
   virtual  bool     setIrpCompletion (PIRP pIrp, PtrToKHandlerContext& handlerContext, UCHAR invokeControl = SL_INVOKE_ON_SUCCESS | SL_INVOKE_ON_ERROR | SL_INVOKE_ON_CANCEL);

   virtual  bool     setCancelRoutine (PIRP pIrp, bool bOwnQueue);
   virtual  bool     resetCancelRoutine (PIRP pIrp, bool bOwnQueue);

   //
   // filter helper methods
   //
   virtual  NTSTATUS callLowerDriver (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS continueIrpCompletion (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, KRequestHandler::PIRP_COMPLETION_INFO _pInfo);

   virtual  BOOLEAN  __cdecl InvokeLowerFastIoBoolean (KRequestHandler::DISPATCH_TYPE type, ...);
   virtual  NTSTATUS __cdecl InvokeLowerFastIoNtStatus (KRequestHandler::DISPATCH_TYPE type, ...);
   virtual  void     __cdecl InvokeLowerFastIoVoid (KRequestHandler::DISPATCH_TYPE type, ...);

            void*    getIrpDispatchOriginal (KRequestHandler::DISPATCH_TYPE type, int nMajorFn);

   static   bool     UnhookAllDrivers ();            

   bool operator> (const KShadowDriver& rObject) const
   {
     return (systemObject () > (rObject.systemObject ()));
   } // operator>
   
   bool operator< (const KShadowDriver& rObject) const
   {
     return (systemObject () < (rObject.systemObject ()));
   } // operator<
   
   bool operator>= (const KShadowDriver& rObject) const
   {
     return (systemObject () >= (rObject.systemObject ()));
   } // operator>=

   bool operator<= (const KShadowDriver& rObject) const
   {
     return (systemObject () <= (rObject.systemObject ()));
   } // operator<=
   
   bool operator== (const KShadowDriver& rObject) const
   {
     return (systemObject () == (rObject.systemObject ()));
   } // operator==

   bool operator!= (const KShadowDriver& rObject) const
   {
     return (systemObject () != (rObject.systemObject ()));
   } // operator!=

  protected:
                     KShadowDriver ();
   virtual          ~KShadowDriver ();

   virtual  PtrToKRequestHandler getHandler (KRequestHandler::DISPATCH_TYPE type, PDEVICE_OBJECT pDeviceObject, PIRP pIrp);

   virtual  bool     resetIrpCompletion (PIO_STACK_LOCATION pIrpStack);

   virtual  NTSTATUS onIrpDispatch (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   virtual  NTSTATUS onIrpCompletion (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp, void* pUserContext);

   virtual  void     onIrpCancellation (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);

   virtual  BOOLEAN  onFastIoCheckIfPossible (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN BOOLEAN CheckForReadOperation, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, OUT PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoQueryBasicInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_BASIC_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoQueryStandardInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_STANDARD_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoLock (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, BOOLEAN FailImmediately, BOOLEAN ExclusiveLock, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoUnlockSingle (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoUnlockAll (IN PFILE_OBJECT FileObject, PEPROCESS ProcessId, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoUnlockAllByKey (IN PFILE_OBJECT FileObject, PVOID ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoDeviceControl (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, IN PVOID InputBuffer OPTIONAL, IN ULONG InputBufferLength, OUT PVOID OutputBuffer OPTIONAL, IN ULONG OutputBufferLength, IN ULONG IoControlCode, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  void     onFastIoAcquireFileForNtCreateSection (IN PFILE_OBJECT FileObject);
   virtual  void     onFastIoReleaseFileForNtCreateSection (IN PFILE_OBJECT FileObject);
   virtual  void     onFastIoDetachDevice (IN PDEVICE_OBJECT SourceDevice, IN PDEVICE_OBJECT TargetDevice);
   virtual  BOOLEAN  onFastIoQueryNetworkOpenInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_NETWORK_OPEN_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  NTSTATUS onFastIoAcquireForModWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER EndingOffset, OUT PERESOURCE *ResourceToRelease, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoMdlRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoMdlReadComplete (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoPrepareMdlWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoMdlWriteComplete (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoReadCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, OUT struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoWriteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, IN PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoMdlReadCompleteCompressed (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoMdlWriteCompleteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject);
   virtual  BOOLEAN  onFastIoQueryOpen (IN PIRP Irp, OUT PFILE_NETWORK_OPEN_INFORMATION NetworkInformation, IN PDEVICE_OBJECT DeviceObject);
   virtual  NTSTATUS onFastIoReleaseForModWrite (IN PFILE_OBJECT FileObject, IN PERESOURCE ResourceToRelease, IN PDEVICE_OBJECT DeviceObject);
   virtual  NTSTATUS onFastIoAcquireForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject);
   virtual  NTSTATUS onFastIoReleaseForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject);

  private:
                     KShadowDriver (const KShadowDriver& rKDriver);
   
   static   void     DriverUnload (IN PDRIVER_OBJECT pDriverObject);
   static   NTSTATUS IrpDispatch (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   static   NTSTATUS IrpCompletion (IN PDEVICE_OBJECT DeviceObject, IN PIRP Irp, IN PVOID Context);

   static   void     IrpCancellation (IN PDEVICE_OBJECT pDeviceObject, IN PIRP pIrp);
   
   static   BOOLEAN  FastIoCheckIfPossible (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN BOOLEAN CheckForReadOperation, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, OUT PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN BOOLEAN Wait, IN ULONG LockKey, IN PVOID Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoQueryBasicInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_BASIC_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoQueryStandardInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_STANDARD_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoLock (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, BOOLEAN FailImmediately, BOOLEAN ExclusiveLock, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoUnlockSingle (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PLARGE_INTEGER Length, PEPROCESS ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoUnlockAll (IN PFILE_OBJECT FileObject, PEPROCESS ProcessId, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoUnlockAllByKey (IN PFILE_OBJECT FileObject, PVOID ProcessId, ULONG Key, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoDeviceControl (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, IN PVOID InputBuffer OPTIONAL, IN ULONG InputBufferLength, OUT PVOID OutputBuffer OPTIONAL, IN ULONG OutputBufferLength, IN ULONG IoControlCode, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   void     FastIoAcquireFileForNtCreateSection (PFILE_OBJECT FileObject);
   static   void     FastIoReleaseFileForNtCreateSection (PFILE_OBJECT FileObject);
   static   void     FastIoDetachDevice (IN PDEVICE_OBJECT SourceDevice, IN PDEVICE_OBJECT TargetDevice);
   static   BOOLEAN  FastIoQueryNetworkOpenInfo (IN PFILE_OBJECT FileObject, IN BOOLEAN Wait, OUT PFILE_NETWORK_OPEN_INFORMATION Buffer, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   NTSTATUS FastIoAcquireForModWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER EndingOffset, OUT PERESOURCE *ResourceToRelease, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoMdlRead (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoMdlReadComplete (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoPrepareMdlWrite (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoMdlWriteComplete (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoReadCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, OUT PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, OUT struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoWriteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN ULONG Length, IN ULONG LockKey, IN PVOID Buffer, OUT PMDL *MdlChain, OUT PIO_STATUS_BLOCK IoStatus, IN struct _COMPRESSED_DATA_INFO *CompressedDataInfo, IN ULONG CompressedDataInfoLength, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoMdlReadCompleteCompressed (IN PFILE_OBJECT FileObject, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoMdlWriteCompleteCompressed (IN PFILE_OBJECT FileObject, IN PLARGE_INTEGER FileOffset, IN PMDL MdlChain, IN PDEVICE_OBJECT DeviceObject);
   static   BOOLEAN  FastIoQueryOpen (IN PIRP Irp, OUT PFILE_NETWORK_OPEN_INFORMATION NetworkInformation, IN PDEVICE_OBJECT DeviceObject);
   static   NTSTATUS FastIoReleaseForModWrite (IN PFILE_OBJECT FileObject, IN PERESOURCE ResourceToRelease, IN PDEVICE_OBJECT DeviceObject);
   static   NTSTATUS FastIoAcquireForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject);
   static   NTSTATUS FastIoReleaseForCcFlush (IN PFILE_OBJECT FileObject, IN PDEVICE_OBJECT DeviceObject);

   PDRIVER_OBJECT    GetDriverObject (PWSTR pwszDriverName);
   void              SaveOriginalCallbacks (PDRIVER_OBJECT pDriverObject);
   void              RestoreOriginalCallbacks (PDRIVER_OBJECT pDriverObject);
   bool              IsDriverHooked (PDRIVER_OBJECT pDriverObject);
   bool              IsHookPossible (PDRIVER_OBJECT pDriverObject, bool bHookUnloadable);
   bool              IsUnhookPossible (PDRIVER_OBJECT pDriverObject);

   //void              InitStatic ();
   //void              DestroyStatic ();

   static   RefToKShadowDriver SearchDriver (PDRIVER_OBJECT pDriverObject);
//   static   int      CompareDriverObject (KShadowDriver** ppDriverInfo1, KShadowDriver** ppDriverInfo2, void* pCompareParam);

  //
  // data
  //
  public:
  protected:
   PDRIVER_UNLOAD    m_pDriverUnloadOriginal;                              // original DriverUnload fn
   PFAST_IO_DISPATCH m_pFastIoDispatchOriginal;                            // original FastIoDispatch pointer
   PDRIVER_DISPATCH  m_MajorFunctionOriginal[IRP_MJ_MAXIMUM_FUNCTION + 1]; // original MajorFunction table
   FAST_IO_DISPATCH  m_FastIoDispatchHook;                                 // new FastIoDispatch table
//   mutable KSpin     m_HandlersSync;
//   mutable KSpin     m_HelpersSync;
//   KDList<PtrToKRequestHandler> m_Handlers;
//   KHashMap<PtrToKRequestHandler, s_ptr<KObjectHelper>, 8, KSyncNull> m_mapHelpers;

  private:
   static KSpin                   m_SyncObject;
   //static KBTree<RefToKShadowDriver>* m_pKBTreeDrivers;
   static StlHookersMap           m_HookDrivers;
   static KInterlockedCounter     m_Busy;
   static FAST_IO_DISPATCH        m_FastIoHook;
   static KInterlockedCounter     m_StackCounterAcquire; // FastIoAcquireFileForNtCreateSection
   static KInterlockedCounter     m_StackCounterRelease; // FastIoReleaseFileForNtCreateSection
   //static LONG                    m_dwClientsCount;
}; // KShadowDriver

template <>
class alloc_new<KShadowDriver>
{
  public:
   static KShadowDriver* create (int /*count*/) 
   {
     KShadowDriver* object = NULL;
     
     //if (1 == count)
     //  object = new KShadowDriver (NULL);

     return object;
   } // create

   static KShadowDriver* create (int /*count*/, const KShadowDriver& /*orig*/) 
   {
     KShadowDriver* object = NULL;
     
     //if (1 == count)
     //  object = new KShadowDriver (orig);

     return object;
   } // create

   static void destroy (KShadowDriver* object)
   {
     if (NULL != object)
       object->destroy ();
   } // destroy
}; // alloc_new<KShadowDriver>

} // namespace kclass

#endif // _KERNEL_MODE_SHADOW_DRIVER_H_



