//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     csynchroobject.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:11:58 2004
//  
// Revision History:
//  
////

#ifndef __CSYNCHROOBJECT_H
 #define __CSYNCHROOBJECT_H


class CSynchroObject;
//**************************************************************************//

#ifndef INFINITE
 #define INFINITE 0xFFFFFFFF
#endif //INFINITE

class CSynchroObject
{
  public:
   explicit
   CSynchroObject();
   virtual ~CSynchroObject();

   virtual bool        Lock(int nTimeout = INFINITE) = 0;
   virtual bool        UnLock() = 0;

   virtual bool        Wait(int nTimeout = INFINITE) = 0;

   virtual void*       GetSynchObject() = 0;

  private:
   CSynchroObject(const CSynchroObject&);
   CSynchroObject& operator=(const CSynchroObject& right);

  private:
};

#endif //__CSYNCHROOBJECT_H





