//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  Rumyantsev Serge
//  
// Module Name:
//  
//     kmutex.h
//  
// Abstract:
//    
// Author:
//  
//    Rumyantsev Serge (mailto: 2cb@smtp.ru) Tue Jan  6 10:16:41 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_MUTEXT_H_
 #define _KERNEL_MODE_MUTEXT_H_

#include "kdispatchobject.h"

namespace kclass {

class KMutex;
//**************************************************************************//

class KMutex : public KDispatchObject
{
  public:
            KMutex ();
   explicit KMutex (IN ULONG nLevel);
   virtual ~KMutex ();

   virtual  NTSTATUS UnLock (IN void* pUserContext = NULL);
   virtual  void*    GetSyncObject ();
   virtual  bool     IsSignaled ();

            bool     GetState ();
   
            NTSTATUS release (bool wait);

  private:
   KMutex(const KMutex&) {};
   KMutex& operator=(const KMutex& /*right*/) { return *this; };

  private:
   KMUTEX   m_mutex;
};

} // namespace kclass

#endif //_KERNEL_MODE_MUTEXT_H_



