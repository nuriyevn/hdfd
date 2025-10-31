//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ksyncobject.h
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

#ifndef _KERNEL_MODE_SYNCOBJECT_H_
 #define _KERNEL_MODE_SYNCOBJECT_H_

#include "../kbase.h"

namespace kclass {
 
class KSyncObject;
//**************************************************************************//

#ifndef INFINITE
 #define INFINITE 0xFFFFFFFF
#endif //INFINITE

//! абстрактный базовый класс для объектов синхронизации.

class KSyncObject
{
  public:
            KSyncObject();
   virtual ~KSyncObject();

   /*!
       выполняет ожидание и захват объекта синхронизации.

       \param pTimeout     - указатель на переменную содержащую время ожидания захвата
                             объекта в 100-наносекундных интервалах.
       \param pUserContext - указатель на пользовательские данные (интерпретируются
                             наследниками в зависимости от контекста).
       \return NTSTATUS.
   */
   virtual NTSTATUS Lock(PLARGE_INTEGER pTimeout, IN void* pUserContext) = 0;

   /*!
       выполняет освобождение ранее захваченного объекта синхронизации.
       
       \param pUserContext - указатель на пользовательские данные (интерпретируются
                             наследниками в зависимости от контекста).

       \return NTSTATUS.
   */
   virtual NTSTATUS UnLock(IN void* pUserContext) = 0;

   /*!
       синоним Lock();
   */
   virtual NTSTATUS Wait(PLARGE_INTEGER pTimeout, IN void* pUserContext);

   /*!
       возвращает объект синхронизации.
   */
   virtual void*    GetSyncObject() = 0;

   /*!
      \return true если объект находится в состоянии Signaled, иначе 
              возвращается false.
   */
   virtual bool     IsSignaled() = 0;

  private:
   KSyncObject(const KSyncObject&) {};
   KSyncObject& operator=(const KSyncObject& /*right*/) { return *this; };

  private:
};

} // namespace kclass

#endif //_KERNEL_MODE_SYNCOBJECT_H_





