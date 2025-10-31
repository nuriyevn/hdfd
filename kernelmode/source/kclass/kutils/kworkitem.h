//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kworkitem.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:15:04 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_WORK_ITEM_
 #define _KERNEL_MODE_WORK_ITEM_

#include "../kbase.h"
#include "../ksyncobjects/ksyncobject.h"

namespace kclass {

template <class TUserContext>
class KWorkItem;
//******************************************************************//

template <class TUserContext>
class KWorkItem
{
  public:
   typedef void (*FUNC_WORK_ITEM_PROC) (TUserContext&);

  public:
   KWorkItem ()
     : m_pfnWorkItemProc (NULL), m_pSyncObject (NULL)
   {
     ExInitializeWorkItem (&m_Item, KWorkItem::Dispatch, this);
   } // KWorkItem
   
   explicit KWorkItem (IN FUNC_WORK_ITEM_PROC pfnWorkItemProc, IN TUserContext& userContext)
     : m_pfnWorkItemProc (pfnWorkItemProc), m_UserContext (userContext), m_pSyncObject (NULL)
   {
     ExInitializeWorkItem (&m_Item, KWorkItem::Dispatch, this);
   } // KWorkItem
   
   virtual ~KWorkItem ()
   {
   
   } // ~KWorkItem

   void setWorkItemProc (IN FUNC_WORK_ITEM_PROC pfnWorkItemProc, IN TUserContext& userContext)
   {
     m_pfnWorkItemProc = pfnWorkItemProc;
     m_UserContext     = userContext;
   } // setWorkItemProc
   
   TUserContext getUserContext ()
   {
     return m_UserContext;
   } // getUserContext

   bool queue (IN WORK_QUEUE_TYPE QueueType = DelayedWorkQueue, IN KSyncObject* pSyncObject = NULL)
   {
     if (KeGetCurrentIrql() > DISPATCH_LEVEL || m_pfnWorkItemProc == NULL)
       return false;

     m_pSyncObject = pSyncObject;
     ExQueueWorkItem (&m_Item, QueueType);

     return true;
   } // queue
   
   NTSTATUS wait (IN PLARGE_INTEGER pTimeout = NULL, IN void* pSyncContext = NULL)
   {
     if (NULL != m_pSyncObject)
       return m_pSyncObject->Wait (pTimeout, pSyncContext);
     return STATUS_CANT_WAIT;
   } // wait

  private:
   static void Dispatch (void* pUserContext)
   {
     KWorkItem<TUserContext>* _this = static_cast <KWorkItem<TUserContext>*> (pUserContext);

     if (_this != NULL)
     {
       KSyncObject* pSyncObject = _this->m_pSyncObject;
    
       if (NULL != _this->m_pfnWorkItemProc)
         _this->m_pfnWorkItemProc (_this->m_UserContext);

       if (NULL != pSyncObject)
         pSyncObject->UnLock (NULL);
       else
        delete _this;
     } // if (_this != NULL)
   } // Dispatch

   KWorkItem (const KWorkItem<TUserContext>&) {};
   KWorkItem<TUserContext>& operator= (const KWorkItem<TUserContext>& right) { return *this; };


  protected:
   FUNC_WORK_ITEM_PROC m_pfnWorkItemProc;
   TUserContext        m_UserContext;
   WORK_QUEUE_ITEM     m_Item;
   KSyncObject*        m_pSyncObject;
}; // KWorkItem

} // kclass

#endif //_KERNEL_MODE_WORK_ITEM_





