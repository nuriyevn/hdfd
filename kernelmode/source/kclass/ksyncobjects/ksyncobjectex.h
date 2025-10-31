//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     syncobject.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: cb@smtp.ru) Sat Sep  4 12:11:58 2004
//  
// Revision History:
//  
////

#ifndef _kernel_mode_syncobjectex_h_
 #define _kernel_mode_syncobjectex_h_

#include "../kbase.h"

#include "kevent.h"
#include "kmutex.h"

namespace kclass {

class SyncObjectEx;

class SyncObjectEx
{
  //
  // types
  //
  public:
    class Locker
    {
      public:
       Locker (SyncObjectEx& sync)
        : m_sync (sync)
       {
#ifdef _DEBUG           
           bool result = m_sync.lock ();
           if (false == result)
               DbgPrintMain (("\nSyncObjectEx::Locker (): lock error\n"));
#else
           m_sync.lock ();
#endif           
       }
    
       ~Locker ()
       {
           m_sync.unlock ();
       }
    
      protected:
               Locker (const Locker& right) : m_sync (right.m_sync) {};
       Locker& operator= (const Locker& /*right*/) { return *this; }
    
      private:
       SyncObjectEx& m_sync;
    }; // Locker
    
    enum wait_result_t
    {
        wait_result_err = -1,
        wait_result_ok  = 0,
        wait_result_cancel,
        wait_result_timeout
    }; // enum wait_result_t

  protected:
    typedef KMutex* pthread_mutex_t;
    typedef struct Events
    {
        enum 
        {
            Signal    = 0,
            Broadcast,
            CancelSignal,
            CancelBroadcast,
            MaxEvents
        };
      
        KEvent*     m_events [MaxEvents];
        void*       m_objects [MaxEvents];
        KWAIT_BLOCK m_wait_blocks [MaxEvents];
    } pthread_cond_t; // pthread_cond_t
    
    struct WaitHolder
    {
        WaitHolder (unsigned long& counter)
           : m_counter (counter)
        {
            ++m_counter;
        }
        
        ~WaitHolder ()
        {
            --m_counter;
        }
        
        unsigned long& m_counter;
        
      private:  
        WaitHolder& operator= (const WaitHolder&) { return *this; }
    }; // struct WaitHolder

  private:

  //
  // methods
  //
  public:
    SyncObjectEx ()
       : m_waitCount (0)
    {
        m_sync = new KMutex ();
        
        m_cond.m_events [Events::Signal]    = new KEvent (SynchronizationEvent, false); 
        m_cond.m_events [Events::Broadcast] = new KEvent (NotificationEvent, false);
        m_cond.m_events [Events::CancelSignal]    = new KEvent (SynchronizationEvent, false);
        m_cond.m_events [Events::CancelBroadcast] = new KEvent (NotificationEvent, false);


        if (NULL != m_cond.m_events [Events::Signal])
            m_cond.m_objects [Events::Signal] = (m_cond.m_events [Events::Signal])->GetSyncObject ();
        else
            m_cond.m_objects [Events::Signal] = NULL;

        if (NULL != m_cond.m_events [Events::Broadcast])
            m_cond.m_objects [Events::Broadcast] = (m_cond.m_events [Events::Broadcast])->GetSyncObject ();
        else
            m_cond.m_objects [Events::Broadcast] = NULL;

        if (NULL != m_cond.m_events [Events::CancelSignal])
            m_cond.m_objects [Events::CancelSignal] = (m_cond.m_events [Events::CancelSignal])->GetSyncObject ();
        else
            m_cond.m_objects [Events::CancelSignal] = NULL;

        if (NULL != m_cond.m_events [Events::CancelBroadcast])
            m_cond.m_objects [Events::CancelBroadcast] = (m_cond.m_events [Events::CancelBroadcast])->GetSyncObject ();
        else
            m_cond.m_objects [Events::CancelBroadcast] = NULL;
    } // SyncObjectEx
    
    virtual ~SyncObjectEx ()
    {
        if (NULL != m_cond.m_events [Events::Signal])
            delete m_cond.m_events [Events::Signal];

        if (NULL != m_cond.m_events [Events::Broadcast])
            delete m_cond.m_events [Events::Broadcast];

        if (NULL != m_cond.m_events [Events::CancelSignal])
            delete m_cond.m_events [Events::CancelSignal];

        if (NULL != m_cond.m_events [Events::CancelBroadcast])
            delete m_cond.m_events [Events::CancelBroadcast];
        
        if (NULL != m_sync)
            delete m_sync;
    } // ~SyncObjectEx
    
    virtual bool lock ()
    {
        if (NULL == m_sync)
            return false;

        return (STATUS_SUCCESS == m_sync->Lock (NULL, NULL));
    } // lock
    
    virtual bool unlock ()
    {
        if (NULL == m_sync)
            return false;

        return (STATUS_SUCCESS == m_sync->UnLock (NULL));
    } // unlock
    
    virtual wait_result_t wait ()
    {
        if (
            NULL == m_sync 
            || NULL == m_cond.m_objects [Events::Signal]
            || NULL == m_cond.m_objects [Events::Broadcast]
            || NULL == m_cond.m_objects [Events::CancelSignal]
            || NULL == m_cond.m_objects [Events::CancelBroadcast]
           )
            return wait_result_err;

        NTSTATUS         status     = STATUS_UNSUCCESSFUL;
//        KWAIT_REASON     WaitReason = Executive; 
//        KPROCESSOR_MODE  WaitMode   = KernelMode;
//        BOOLEAN          bAlertable = FALSE;
        KIRQL            kirql      = KeGetCurrentIrql ();

        if (kirql != PASSIVE_LEVEL)
            return wait_result_err;

        wait_result_t    wait_result = wait_result_ok;
        WaitHolder       waitHolder (m_waitCount);
        
        //unlock ();
        m_sync->release (true);
      
        //status = ::KeWaitForMultipleObjects (Events::MaxEvents,
        //                                  m_cond.m_objects,
        //                                  WaitAny,
        //                                  WaitReason,
        //                                  WaitMode,
        //                                  bAlertable,
        //                                  NULL,
        //                                  m_cond.m_wait_blocks);
        //status = ::KeWaitForSingleObject (
        //    m_cond.m_objects [Events::Broadcast],
        //    WaitReason,
        //    WaitMode,
        //    bAlertable,
        //    NULL
        //);
        
        status = (m_cond.m_events [Events::Broadcast])->Wait ();
      
        lock ();
        
        if (1 == m_waitCount)
            m_cond.m_events [Events::Broadcast]->Reset ();
            
        if (TRUE != NT_SUCCESS(status))
            return wait_result_err;

        // long result = static_cast <long> (status);
        
        //if (1 == m_waitCount && (Events::Signal <= result && Events::MaxEvents > result))
        //    m_cond.m_events [result]->Reset ();
        //
        //if ((Events::CancelSignal) == result || (Events::CancelBroadcast) == result)
        //    wait_result = wait_result_cancel;
        
        if (STATUS_TIMEOUT == status)
            wait_result = wait_result_timeout;
      
        return wait_result;
    } // wait
    
    //virtual bool notify ()
    //{
    //    return pulseEvent (m_cond.m_events [Events::Signal]);
    //} // notify
    
    virtual bool notifyAll ()
    {
        return pulseEvent (m_cond.m_events [Events::Broadcast]);
    } // notifyAll
    
    //virtual bool cancel ()
    //{
    //    return pulseEvent (m_cond.m_events [Events::CancelSignal]);
    //} // cancel
    //
    //virtual bool cancelAll ()
    //{
    //    return pulseEvent (m_cond.m_events [Events::CancelBroadcast]);
    //} // cancelAll

  protected:
    bool pulseEvent (KEvent* event)
    {
        bool result = true;
        
//        lock ();
        
        if (0 != m_waitCount)
            result = event->Set (0, false);
        //result = event->pulse (0, false);
        
//        unlock ();
        
        return result;
    } // pulseEvent
    
    SyncObjectEx (const SyncObjectEx& /*right*/) {};
    SyncObjectEx& operator= (const SyncObjectEx& /*right*/) { return *this; }

  private:
  
  //
  // data
  //
  public:
  protected:
    pthread_cond_t  m_cond;
    pthread_mutex_t m_sync;
    unsigned long   m_waitCount;

  private:
}; // SyncObjectEx

} // namespace kclass {

#endif //_kernel_mode_syncobjectex_h_
