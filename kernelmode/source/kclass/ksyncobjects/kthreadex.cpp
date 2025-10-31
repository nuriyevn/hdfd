//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  Rumyantsev Serge
//  
// Module Name:
//  
//     kthreadex.cpp
//  
// Abstract:
//    
// Author:
//  
//    Rumyantsev Serge (mailto: cb@smtp.ru) Tue Jan  6 10:16:35 2004
//  
// Revision History:
//  
////

#include "kthreadex.h"

namespace kclass {

//struct thread_stub
//{
//  public:
//   thread_stub (const kthreadex::Handler& handler)
//    : m_handler (handler)
//   {
//   } // thread_stub
//
//   ~thread_stub ()
//   {
//   } // ~thread_stub
//
//   const kthreadex::Handler m_handler;
//}; // thread_stub

extern "C" {
static void __stdcall thread_proc (void* param)
{
  __try
  {
      //thread_stub* stub = reinterpret_cast <thread_stub*> (param);
      kthreadex::thread_stub* stub = reinterpret_cast <kthreadex::thread_stub*> (param);
      
      __try
      {
        (*stub) ();
      }
      __except (EXCEPTION_EXECUTE_HANDLER)
      {
DbgPrintMain(("\nkclass::thread_proc (): EXCEPTION [0]\n"));
      }
      
      delete stub;
  }
  __except (EXCEPTION_EXECUTE_HANDLER)
  {
DbgPrintMain(("\nkclass::thread_proc (): EXCEPTION [1]\n"));
  }

  PsTerminateSystemThread (STATUS_SUCCESS);
} // thread_proc

} // extern "C"

//kthreadex::kthreadex ()
//  : m_joinable (false)
//{
//  m_thread = reinterpret_cast<void*> (GetCurrentThread ());
//  m_id     = GetCurrentThreadId ();
//} // thread

//template <typename fun_t>
//kthreadex::kthreadex (const fun_t& handler)
// : KDispatchObject(),
//   m_thread (NULL),
//   m_joinable (true)
//{
//    if (KeGetCurrentIrql() > PASSIVE_LEVEL)
//        return;
//
//    thread_stub* stub = new function0<fun_t> (handler);
//    if (NULL != stub)
//    {
//        create (stub);
//
//        if (NULL == m_thread)
//            delete stub;
//    }  
//
//// if (NULL == m_thread)
////   throw thread_resource_error ();
//} // thread

kthreadex::kthreadex (thread_stub* stub)
 : KDispatchObject(),
   m_thread (NULL),
   m_joinable (true),
   m_is_created (false)
{
    if (KeGetCurrentIrql() > PASSIVE_LEVEL)
        return;

    if (NULL != stub)
    {
        create (stub);

        if (NULL == m_thread)
            delete stub;
    }  
} // thread

kthreadex::~kthreadex ()
{
    if (PASSIVE_LEVEL == KeGetCurrentIrql () && NULL != m_thread && true == m_joinable)
    {
        ObDereferenceObject(m_thread);
        m_thread = NULL;
    }
} // ~thread

void kthreadex::join ()
{
    if (NULL != m_thread && PASSIVE_LEVEL == KeGetCurrentIrql ())
    { 
        WAIT_DISPATCH_OBJECT_ONFO WaitInfo;

        WaitInfo.m_WaitReason = Executive;
        WaitInfo.m_WaitMode   = KernelMode; 
        WaitInfo.m_bAlertable = false;

        if (Lock (NULL, NULL) == STATUS_SUCCESS)
        {
            ObDereferenceObject(m_thread);
            m_thread = NULL;
        }
    }
} // join

NTSTATUS kthreadex::Lock (PLARGE_INTEGER pTimeout, IN void* pUserContext)
{
    if (NULL == m_thread)
        return STATUS_SUCCESS;
 
    return KDispatchObject::Lock (pTimeout, pUserContext);
} // Lock

NTSTATUS kthreadex::UnLock (IN void* pUserContext)
{
    return STATUS_SUCCESS;
} // UnLock

void* kthreadex::GetSyncObject ()
{
    return m_thread;
} // GetSyncObject

bool kthreadex::IsSignaled ()
{
    return (m_thread == NULL);
} // IsSignaled

void kthreadex::create (thread_stub* stub)
{
    HANDLE   hThread;
    NTSTATUS NtStatus = STATUS_UNSUCCESSFUL;

    NtStatus = PsCreateSystemThread (&hThread, THREAD_ALL_ACCESS, NULL, NULL, NULL, (PKSTART_ROUTINE) &thread_proc, (PVOID) stub);
    kassert (NT_SUCCESS(NtStatus));
    if (NT_SUCCESS(NtStatus))
    {
        m_is_created = true;

        NtStatus = ObReferenceObjectByHandle (hThread, THREAD_ALL_ACCESS, NULL, KernelMode, &m_thread, NULL);
        kassert (NT_SUCCESS(NtStatus));
        if (!NT_SUCCESS(NtStatus))
            m_thread = NULL;

        ZwClose(hThread);
    }
}

} // namespace commonlib
