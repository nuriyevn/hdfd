//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kmrswsync.h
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

#ifndef _KERNEL_MODE_MRSW_SYNC_H_
 #define _KERNEL_MODE_MRSW_SYNC_H_

#include "ksyncobject.h"
#include "kinterlockedcounter.h"
#include "kmutex.h"
#include "kevent.h"

namespace kclass {

class KMRSWSync;
//**************************************************************************//

class KMRSWSync : public KSyncObject
{
  protected:
   struct locker_any_tag {};
   struct locker_reader_tag {};
   struct locker_writer_tag {};

   template <typename LockerType>
   class Locker
   {
     public:
      Locker (KMRSWSync& sync)
       : m_sync (sync)
      {
        lock (m_sync, LockerType ());
      }

      ~Locker ()
      {
        unlock (m_sync, LockerType ());
      }

      template <typename TagType>
      void lock (KMRSWSync& sync, TagType)
      {
        STATIC_ASSERT (false);
      } // lock

      template <>
      void lock <locker_any_tag> (KMRSWSync& sync, locker_any_tag)
      {
        sync.Lock ();
      } // lock
      
      template <>
      void lock <locker_reader_tag> (KMRSWSync& sync, locker_reader_tag)
      {
        sync.readerLock ();
      } // lock

      template <>
      void lock <locker_writer_tag> (KMRSWSync& sync, locker_writer_tag)
      {
        sync.writerLock ();
      } // lock

      template <typename TagType>
      void unlock (KMRSWSync& sync, TagType)
      {
        STATIC_ASSERT (false);
      } // unlock

      template <>
      void unlock <locker_any_tag> (KMRSWSync& sync, locker_any_tag)
      {
        sync.UnLock ();
      } // unlock
      
      template <>
      void unlock <locker_reader_tag> (KMRSWSync& sync, locker_reader_tag)
      {
        sync.readerUnlock ();
      } // unlock

      template <>
      void unlock <locker_writer_tag> (KMRSWSync& sync, locker_writer_tag)
      {
        sync.writerUnlock ();
      } // unlock

     protected:
              Locker (const Locker& right) : m_sync (right.m_sync) {};
      Locker& operator= (const Locker& right) { return *this; }

     private:
      KMRSWSync& m_sync;
   }; // Locker
   
  public:
   typedef Locker<locker_any_tag>     AnyLocker;
   typedef Locker<locker_reader_tag>  ReadLocker;
   typedef Locker<locker_writer_tag>  WriteLocker;

  public:
   KMRSWSync ()
    : m_noReadersEvent (NotificationEvent, true)
   {
   } // KMRSWSync

   virtual ~KMRSWSync ()
   {
   } // ~KMRSWSync

   virtual NTSTATUS Lock (PLARGE_INTEGER pTimeout = NULL, IN void* pUserContext = NULL)
   {
     return m_sync.Lock (pTimeout, pUserContext);
   } // Lock

   virtual NTSTATUS UnLock (IN void* pUserContext = NULL)
   {
     return m_sync.UnLock (pUserContext);
   } // UnLock

   virtual NTSTATUS Wait (PLARGE_INTEGER pTimeout = NULL, IN void* pUserContext = NULL)
   {
     return m_sync.Wait (pTimeout, pUserContext);
   } // Wait

   virtual void* GetSyncObject ()
   {
     return m_sync.GetSyncObject ();
   } // GetSyncObject

   virtual bool IsSignaled ()
   {
     return m_sync.IsSignaled ();
   } // IsSignaled

   void readerLock ()
   {
     Lock ();
     if (1 == m_readers.Increment ())
       m_noReadersEvent.Reset ();
     UnLock ();
   } // readerLock

   void readerUnlock ()
   {
     if (0 == m_readers.Decrement ())
       m_noReadersEvent.Set (0, false);
   } // readerUnlock

   void writerLock ()
   {
     Lock ();
     if (STATUS_SUCCESS != m_noReadersEvent.Wait ())
       UnLock ();
   } // writerLock

   void writerUnlock ()
   {
     UnLock ();
   } // writerUnlock

  private:
   KMRSWSync (const KMRSWSync&) {};
   KMRSWSync& operator= (const KMRSWSync& /*right*/) { return *this; };

  private:
   KInterlockedCounter  m_readers;
   KMutex               m_sync;
   KEvent               m_noReadersEvent;
};

} // namespace kclass

#endif //_KERNEL_MODE_MRSW_SYNC_H_





