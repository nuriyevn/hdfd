//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ksyncobjectex_v1.h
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

#ifndef _kernel_mode_syncobjectex_v1_h_
 #define _kernel_mode_syncobjectex_v1_h_

#include "../kbase.h"

#include "ksemaphore.h"
#include "kmutex.h"

namespace kclass {

class SyncObjectEx_v1;

class SyncObjectEx_v1
{
  //
  // types
  //
  public:
    class Locker
    {
      public:
       Locker (SyncObjectEx_v1& sync)
        : m_sync (sync)
       {
#ifdef _DEBUG           
           bool result = m_sync.lock ();
           if (false == result)
               DbgPrintMain (("\nSyncObjectEx_v1::Locker (): lock error\n"));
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
       SyncObjectEx_v1& m_sync;
    }; // Locker
    
    enum wait_result_t
    {
        wait_result_err = -1,
        wait_result_ok  = 0,
        wait_result_cancel,
        wait_result_timeout
    }; // enum wait_result_t

  protected:
    typedef KMutex pthread_mutex_t;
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
      
        KSemaphore m_signal;
    } pthread_cond_t; // pthread_cond_t
    
  private:

  //
  // methods
  //
  public:
    SyncObjectEx_v1 ()
       : m_waitCount (0)
    {

    } // SyncObjectEx_v1
    
    virtual ~SyncObjectEx_v1 ()
    {

    } // ~SyncObjectEx_v1
    
    virtual bool lock ()
    {
        if (NULL == m_sync.GetSyncObject ())
            return false;
            
        return (STATUS_SUCCESS == m_sync.Lock (NULL, NULL));
    } // lock
    
    virtual bool unlock ()
    {
        if (NULL == m_sync.GetSyncObject ())
            return false;
        
        return (STATUS_SUCCESS == m_sync.UnLock (NULL));
    } // unlock
    
    virtual wait_result_t wait ()
    {
        if (
            NULL == m_sync.GetSyncObject () 
            || NULL == m_cond.m_signal.GetSyncObject ()
           )
            return wait_result_err;

        NTSTATUS         status     = STATUS_UNSUCCESSFUL;
        KIRQL            kirql      = KeGetCurrentIrql ();

        if (kirql != PASSIVE_LEVEL)
            return wait_result_err;

        wait_result_t wait_result = wait_result_ok;
        
        ++m_waitCount;
        
        //unlock ();
        m_sync.release (false);
      
        status = m_cond.m_signal.Wait ();
      
        lock ();
        
        if (STATUS_SUCCESS != status)
            --m_waitCount;
        
        if (TRUE != NT_SUCCESS(status))
            return wait_result_err;

        if (STATUS_TIMEOUT == status)
            wait_result = wait_result_timeout;
      
        return wait_result;
    } // wait
    
    virtual bool notify ()
    {
        if (NULL == m_cond.m_signal.GetSyncObject ())
            return false;
        
        if (0 != m_waitCount)
        {
            if (STATUS_SUCCESS == m_cond.m_signal.UnLock ())
            {
                --m_waitCount;
                return true;
            }
            
            return false;
        }   
        
        return true; 
    } // notify
    
    virtual bool notifyAll ()
    {
        if (NULL == m_cond.m_signal.GetSyncObject ())
            return false;
            
        if (0 != m_waitCount)
        {
            if (STATUS_SUCCESS == m_cond.m_signal.release (static_cast<long> (m_waitCount), false))
            {
                m_waitCount = 0;
                return true;
            }
            
            return false;
        } // if (0 != m_waitCount)
        
        return true;
    } // notifyAll
    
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
    
    SyncObjectEx_v1 (const SyncObjectEx_v1& /*right*/) {};
    SyncObjectEx_v1& operator= (const SyncObjectEx_v1& /*right*/) { return *this; }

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
}; // SyncObjectEx_v1

} // namespace kclass {

#endif //_kernel_mode_syncobjectex_v1_h_
