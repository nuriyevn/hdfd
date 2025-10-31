//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kthread.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:15:03 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_THREAD_
 #define _KERNEL_MODE_THREAD_

#include "../kbase.h"
#include "kdispatchobject.h"

namespace kclass {

template <class TUserContext>
class KThread;
//******************************************************************//

template <class TUserContext>
class KThread : public KDispatchObject
{
  public:
   typedef void (*FUNC_THREAD_PROC) (TUserContext&);

  public:
   KThread () 
     : KDispatchObject(), 
       m_pfnThreadProc (NULL),
       m_pLock (NULL)
   {
     
   } // KThread

   /*!
       \param pfnThreadProc - указатель на пользовательскую функцию потока.
       \param userContext   - пользовательский параметр передаваемый в функцию потока.
   */
   explicit KThread (IN FUNC_THREAD_PROC pfnThreadProc, IN TUserContext& userContext)
     : KDispatchObject(), 
       m_pfnThreadProc (pfnThreadProc), 
       m_UserContext (userContext),
       m_pLock (NULL)
   {
     
   } // KThread

   virtual ~KThread ()
   {
     WAIT_DISPATCH_OBJECT_ONFO WaitInfo;

     WaitInfo.m_WaitReason = Executive;
     WaitInfo.m_WaitMode   = KernelMode; 
     WaitInfo.m_bAlertable = false;
     
     Destroy (NULL, &WaitInfo);
   } // ~KThread

   virtual  NTSTATUS Lock (PLARGE_INTEGER pTimeout = NULL, IN void* pUserContext = NULL)
   {
     if (m_pLock == NULL)
       return STATUS_SUCCESS;
    
     return KDispatchObject::Lock(pTimeout, pUserContext);
   } // Lock

   virtual  NTSTATUS UnLock (IN void* pUserContext = NULL)
   {
     static_cast<void> (pUserContext); // disable C4189 warning
     return STATUS_SUCCESS;
   } // UnLock

   virtual  void* GetSyncObject ()
   {
     return m_pLock;
   } // GetSyncObject

   virtual  bool IsSignaled ()
   {
     return (m_pLock == NULL);
   } // IsSignaled

   /*!
       задает пользовательскую функцию потока и параметр передаваемый в функцию потока

       \param pfnThreadProc - указатель на пользовательскую функцию потока.
       \param userContext   - пользовательский параметр передаваемый в функцию потока.
   */
   void SetThreadProc (IN FUNC_THREAD_PROC pfnThreadProc, IN TUserContext& userContext)
   {
     m_pfnThreadProc = pfnThreadProc;
     m_UserContext   = userContext;
   } // SetThreadProc

   /*!
       создает поток.

       \return true в случае успеха, иначе false.
   */
   bool Create ()
   {
     if (
         KeGetCurrentIrql() > PASSIVE_LEVEL ||
         m_pfnThreadProc == NULL ||
         m_pLock != NULL
        )
       return false;
    
     HANDLE   hThread;
     NTSTATUS NtStatus = STATUS_UNSUCCESSFUL;
    
     NtStatus = PsCreateSystemThread(&hThread, THREAD_ALL_ACCESS, NULL, NULL, NULL, (PKSTART_ROUTINE) KThread::Dispatch, (PVOID) this);
     kassert (NT_SUCCESS(NtStatus));
     if (NT_SUCCESS(NtStatus))
     {
       NtStatus = ObReferenceObjectByHandle(hThread, THREAD_ALL_ACCESS, NULL, KernelMode, &m_pLock, NULL);
       kassert (NT_SUCCESS(NtStatus));
       if (!NT_SUCCESS(NtStatus))
       {
         m_pLock = NULL;
       }
       ZwClose(hThread);
     }
    
     return (NtStatus == STATUS_SUCCESS);
   } // Create


   /*!                                                                                   
       ожидает завершения потока,                                                        
                                                                                         
       \param pTimeout     - указатель на переменную содержащую время ожидания завершения
                             потока. время указывается в 100 наносекундных интервалах.   
       \param pUserContext - указатель на структуру WAIT_DISPATCH_OBJECT_ONFO.           
                                                                                         
       \return true в случае успеха, иначе false.                                        
   */                                                                                    
   bool Destroy (IN PLARGE_INTEGER pTimeout = NULL, IN void* pUserContext = NULL)
   {
     if (KeGetCurrentIrql() > PASSIVE_LEVEL)
       return false;
     
     if (m_pLock != NULL)
     {
       if (Lock(pTimeout, pUserContext) == STATUS_SUCCESS)
       {
         ObDereferenceObject(m_pLock);
         m_pLock = NULL;
       }
     }
     
     return (m_pLock == NULL);
   } // Destroy

  private:
   static  void Dispatch (void* pUserContext)
   {
     KThread* _this = static_cast <KThread*> (pUserContext);

     if (_this != NULL)
     {
       if (_this->m_pfnThreadProc != NULL)
         _this->m_pfnThreadProc (_this->m_UserContext);
     }
     
     PsTerminateSystemThread(STATUS_SUCCESS);
   } // Dispatch

  protected:
   FUNC_THREAD_PROC  m_pfnThreadProc;
   TUserContext      m_UserContext;
   void*             m_pLock;
};

}// namespace kclass

#endif //_KERNEL_MODE_THREAD_





