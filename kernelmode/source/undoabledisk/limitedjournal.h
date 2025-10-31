//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     limitedjournal.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:13:34 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_UD_LIMITED_JOURNAL_H_
 #define _KERNEL_MODE_UD_LIMITED_JOURNAL_H_

#if (_USER_MODE_ || _CONSOLE || _WINDOWS)
 #include "tests.h"
 
 #include "commonclasses/ccriticalsection/ccriticalsection.h"
 #include "commonclasses/clocker/clocker.h"
 
 #include "ijournal.h"
 #include "journalsupport.h"
 #include "tests/journal_volume.h"
 #include "tests/safevolume.h"

 #include <kclass/kstreams.h>
 
 using namespace kstream;
 using namespace tests;
#else
 #include <kclass/kbase.h>
 #include <kclass/ksyncobjects.h>
 #include <kclass/klogging.h>

 #include "ijournal.h"
 #include "journalsupport.h"

 #include "journal_volume.h"
 #include "safevolume.h"

 #include <kclass/kstreams.h>

 using namespace kstream;
 using namespace kclass;
#endif //(_USER_MODE_ || _CONSOLE || _WINDOWS)

class LimitedJournal;
//******************************************************************//

class LimitedJournal : public IJournal
{
  //
  // type definitions
  //
  public:
   typedef s_ptr<LimitedJournal>          PtrToLimitedJournal;
   typedef s_ptr<journal_volume>          PtrToJournalVolume;
   typedef s_ptr<SafeVolume>              PtrToSafeVolume;
   typedef JournalSupport::BlockInfo      BlockInfo;

#if (!_USER_MODE_ && !_CONSOLE && !_WINDOWS)
   typedef s_ptr<KLogger>                 PtrToKLogger;
   //typedef KLocker                        Locker;
   //typedef KMRSWSync::WriteLocker         Locker;
   //typedef KMRSWSync::ReadLocker          ReadLocker;
   //typedef KMRSWSync::WriteLocker         WriteLocker;
   //typedef KMRSWSync::AnyLocker           WriteLocker;
   typedef KLocker                        WriteLocker;
#else
   //typedef CLocker                        Locker;
   typedef CLocker                        WriteLocker;
#endif   
  
  protected:
   class State : public ISerializable 
   {
     public:
      struct Const
      {
          enum c
          { 
            Signature = 0x44cc44cc,
            Version   = 0x10002000
          };
          
          typedef c const_t;
      };
      
     public:
      State ()
       : m_sygn (Const::Signature),
         m_version (Const::Version),
         m_indexOfFreeCluster (0)
      {
      } // State
      
      State (const State& right)
       : m_sygn (right.m_sygn),
         m_version (right.m_version),
         m_indexOfFreeCluster (right.m_indexOfFreeCluster)
      {
      } // State
      
      virtual ~State ()
      {
      } // ~State
      
      State& operator= (const State& right)
      {
        if (this != &right)
        {
          this->~State ();
          new (this) State (right);
        }
        return *this;
      } // operator=
      
      virtual int sizeofObject (IDataType& stream) const
      {
        int sizeofObject = 0;

        sizeofObject += stream.sizeofUInt ();      // m_sygn
        sizeofObject += stream.sizeofUInt ();      // m_version  
        sizeofObject += stream.sizeofULong ();     // m_indexOfFreeCluster
        
        return sizeofObject;
      } // sizeObject
      
      virtual bool readObject (IObjectInputStream& stream)
      {
        m_sygn = static_cast <Const::const_t> (stream.readUInt ());
        if (Const::Signature != m_sygn)
        {
          m_sygn = Const::Signature;
          return false;
        }  
   
        m_version = static_cast <Const::const_t> (stream.readUInt ());
        if (Const::Version != m_version)
        {
          m_version = Const::Version;
          return false;
        } 
        
        m_indexOfFreeCluster = stream.readULong ();
        
        return true;
      } // readObject   
      
      virtual bool writeObject (IObjectOutputStream& stream) const
      {
        stream.writeUInt (m_sygn);
        stream.writeUInt (m_version);
        stream.writeULong (m_indexOfFreeCluster);
        return true;
      } // writeObject
     
     public:
      Const::const_t m_sygn;
      Const::const_t m_version;
      unsigned long  m_indexOfFreeCluster;
   }; // State
   
  //
  // methods
  //
  public:
                     LimitedJournal (PtrToJournalVolume& journalVolume, PtrToSafeVolume& safeVolume, unsigned __int64 systemSize);
   virtual          ~LimitedJournal ();
   
           bool      isReady ();
           
           LARGE_INTEGER systemSize () const;
   
           LARGE_INTEGER size () const;
           LARGE_INTEGER freeSize () const;
           
           bool      continueJournal ();
           bool      commit ();
           bool      rollback ();
           
           NTSTATUS  read (void* buffer, ULONG& numberOfBytesToRead, const LARGE_INTEGER& startingOffset, PIRP originalIrp);
           NTSTATUS  write (void* buffer, ULONG& numberOfBytesToWrite, const LARGE_INTEGER& startingOffset, PIRP originalIrp);
   
  protected:
           bool      continueJournal (bool checkState);
           
           NTSTATUS  queryReadBlockInfo (BlockInfo& block);
           NTSTATUS  queryWriteBlockInfo (BlockInfo& block);
           bool      markMovedBlock (const BlockInfo& block, const BlockInfo& journalBlock, ULONG realSize);

           NTSTATUS  validationWindows (unsigned __int64 offsetByBits, unsigned __int64 sizeByBits);
           
           bool      writePartOfWindow (const LARGE_INTEGER& diskOffsetToTable, unsigned char* window, unsigned __int64 offsetWindowByBits, unsigned __int64 tableOffsetByBits, unsigned __int64 sizeByBits);
           NTSTATUS  readWindow (LARGE_INTEGER& diskOffset, unsigned char* tableWindow, unsigned __int64 offsetWindowByBits, unsigned __int64 sizeWindowByBits);
           NTSTATUS  writeWindow (LARGE_INTEGER& diskOffset, unsigned char* tableWindow, unsigned __int64 offsetWindowByBits, unsigned __int64 sizeWindowByBits);

           //
           // bits table window
           //
           
           void      initTableWindow ();
           NTSTATUS  validationTableWindow (unsigned __int64 offsetByBits, unsigned __int64 sizeByBits);

           //
           // addr window
           //

           void      initAddrWindow ();
           NTSTATUS  validationAddrWindow ();
           
           //
           // read/write State
           //
           
           NTSTATUS  readState (State& state, ULONG stateSize, const LARGE_INTEGER& offset, unsigned __int64 bytesPerSector);
           NTSTATUS  writeState (const State& state, ULONG stateSize, const LARGE_INTEGER& offset, unsigned __int64 bytesPerSector);
           
           bool is_data_aligned (unsigned __int64 value)
           {
             return (value == J_ROUND_TO_ALIGN (value, m_bytesPerSector));
           } // is_data_aligned

           NTSTATUS is_parameters_valid (unsigned __int64 offset, unsigned __int64 size)
           {
             if (
                    false == is_data_aligned (offset)
                 || false == is_data_aligned (size)
                )
               return STATUS_INVALID_PARAMETER;

             return STATUS_SUCCESS;
           } // is_parameters_valid
           
  private:

   LimitedJournal (const LimitedJournal& right) {};
   LimitedJournal& operator= (const LimitedJournal& right) { return *this; };

  private:
  //
  // data
  //
  public:
  protected:
#if (!_USER_MODE_ && !_CONSOLE && !_WINDOWS)
   PtrToKLogger       m_logger;
#endif   
   
   LARGE_INTEGER      m_safeVolumeSize;
   
   unsigned __int64   m_systemSize;
   unsigned __int64   m_journalSize;

   PtrToJournalVolume m_journalVolume;
   PtrToSafeVolume    m_safeVolume;

   unsigned __int64   m_bytesPerSector;

   LARGE_INTEGER      m_offsetToControlArea;
   unsigned __int64   m_controlAreaSize;

   LARGE_INTEGER      m_offsetToJournal;

   LARGE_INTEGER      m_offsetToBitsTable;
   unsigned __int64   m_bitsTableSize;

   LARGE_INTEGER      m_offsetToAddrTable;
   unsigned __int64   m_addrTableSize;

   unsigned __int64   m_clusterSize;

   unsigned char*     m_tableWindow;
   unsigned __int64   m_offsetWindowByBits;
   unsigned __int64   m_sizeWindowByBits;

   ULONG*             m_addrWindow;
   unsigned __int64   m_offsetAddrWindowByCluster;
   unsigned __int64   m_sizeAddrWindowByCluster;

   unsigned long      m_indexOfFreeCluster;
   State              m_state;

#if (_USER_MODE_ || _CONSOLE || _WINDOWS)
   mutable CCriticalSection m_sync;
#else
   mutable KMutex     m_sync;
   //mutable KMRSWSync  m_sync;
#endif   

  private:
}; // LimitedJournal

#endif // _KERNEL_MODE_UD_LIMITED_JOURNAL_H_


