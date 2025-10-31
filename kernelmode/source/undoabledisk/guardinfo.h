//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     guardinfo.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:13:35 2004
//  
// Revision History:
//  
////

#ifndef _UD_GUARD_INFO_H_
 #define _UD_GUARD_INFO_H_

#include <kclass/kstreams.h>

#include "guard_info.h"

using namespace kstream;

class GuardInfo;
//******************************************************************//

class GuardInfo : public guard_info_t, public ISerializable
{
  //
  // type definitions
  //
  public:

  //
  // methods
  //
  public:

   GuardInfo () 
   {
     
   } // GuardInfo

   GuardInfo (const GuardInfo& right) 
    : guard_info_t (right)
   {
     
   } // GuardInfo
   
   GuardInfo (const guard_info_t& right) 
    : guard_info_t (right)
   {
     
   } // GuardInfo

   virtual ~GuardInfo () 
   {

   } // ~GuardInfo

   virtual int sizeofObject (IDataType& stream) const
   {
     int sizeofObject = 0;

     sizeofObject += kstream::sizeofObject (stream, m_name);

     return sizeofObject;
   } // sizeObject
   
   virtual bool readObject (IObjectInputStream& stream)
   {
     m_name.clear ();
     readString (stream, m_name);

     return true;
   } // readObject
   
   virtual bool writeObject (IObjectOutputStream& stream) const
   {
     writeString (stream, m_name);

     return true;
   } // writeObject
   
  //
  // data
  //
  public:
  protected:
  private:
}; // GuardInfo

#endif // _UD_GUARD_INFO_H_

