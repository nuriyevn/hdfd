//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     klogger.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:15:01 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_LOGGER_H_
 #define _KERNEL_MODE_LOGGER_H_

#include "../kbase.h"
#include "../ksyncobjects/kinterlockedcounter.h"
#include "../ksyncobjects/kfastmutex.h"
#include "../ksyncobjects/klocker.h"
#include "../kutils/kworkitem.h"

#include "klogcontext.h"
#include "klogrecord.h"
#include "kloghandler.h"

#include <list>

namespace kclass {

class KLogger;
//**********************************************************************//

class KLogger
{
  //
  // type definitions
  //
  public:
   typedef s_ptr<KLogger>                             PtrToKLogger;
   typedef std::list<KLogHandler::PtrToKLogHandler>   Handlers;
   typedef KLogRecord::PtrToKLogRecord                PtrToKLogRecord                            ;
   typedef KLogHandler::PtrToKLogHandler              PtrToKLogHandler;
   
  protected:
   struct DeferredPublishInfo
   {
     DeferredPublishInfo (PtrToKLogHandler& ptrHandler, const PtrToKLogRecord& ptrRecord)
       : m_ptrHandler (ptrHandler), m_ptrRecord (ptrRecord)
     {
     
     }
     
     PtrToKLogHandler m_ptrHandler;
     PtrToKLogRecord  m_ptrRecord;
   }; // DeferredPublishInfo
   
   typedef s_ptr<DeferredPublishInfo>             PtrToDeferredPublishInfo;
   typedef KWorkItem<PtrToDeferredPublishInfo>    PublishWorkItem;
  
  private:

  //
  // methods
  //
  public:
   template <class T> static   
   PtrToKLogger Instance (KLogLevel level = All)
   {
     if (false == IsValidSPtr (m_GlobalLogger))
     {
       kassert (PASSIVE_LEVEL >= KeGetCurrentIrql());
       if (PASSIVE_LEVEL >= KeGetCurrentIrql())
       {
         KLocker locker (&m_InstanceSyncObject);
         if (false == IsValidSPtr (m_GlobalLogger))
           m_GlobalLogger = KLogger::PtrToKLogger (new T (level));
       }  
     } // if (false == IsValidSPtr (m_GlobalLogger))
     return m_GlobalLogger;
   } // Instance
   static PtrToKLogger Instance () 
   { 
     kassert (true == IsValidSPtr (m_GlobalLogger));
     return m_GlobalLogger; 
   } // Instance
   
                      KLogger ();
            explicit  KLogger (KLogLevel level);
   virtual           ~KLogger ();
   
            void      setLevel (KLogLevel level);
            KLogLevel getLevel () const;

            bool      log (const PtrToKLogRecord& ptrRecord);
            
            bool      log (const KLogLevel level, const char* pszMessage);
            bool      log (const KLogLevel level, const char* pszMessage, KLogContext::PtrToKLogContext& ptrUserContext);
            
            bool      log (const KLogLevel level, size_t buffer_size, const wchar_t* format, ...);
            
            bool      log (const KLogLevel level, const wchar_t* pszMessage);
            bool      log (const KLogLevel level, const wchar_t* pszMessage, KLogContext::PtrToKLogContext& ptrUserContext);
            
            bool      addHandler (PtrToKLogHandler& ptrHandler);
            bool      removeHandler (PtrToKLogHandler& ptrHandler);
            bool      removeAllHandlers ();

   
  protected:
            void      deferredPublish (PtrToKLogHandler& ptrHandler, const PtrToKLogRecord& ptrRecord);
  private:
                      KLogger (const KLogger& /*right*/) {};
          KLogger&    operator= (const KLogger& /*right*/) { return *this; };
          
    static void       DeferredPublish (PtrToDeferredPublishInfo& ptrInfo);

  //
  // data
  //
  public:
  protected:

  private:
   KLogLevel           m_Level;
   Handlers            m_Handlers;
   mutable KInterlockedCounter m_HandlersLocker;
   
   static PtrToKLogger m_GlobalLogger;
   static KFastMutex   m_InstanceSyncObject;
}; // KLogger

} // kclass
#endif // _KERNEL_MODE_LOGGER_H_




