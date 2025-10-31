//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     authenticationinfo.h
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

#ifndef _UD_AUTHENTICATION_INFO_H_
 #define _UD_AUTHENTICATION_INFO_H_

#include <string>

#include <kclass/kstreams.h>

#include "auth_info.h"

using namespace kstream;
using namespace std;

class AuthenticationInfo;
//******************************************************************//

class AuthenticationInfo : public auth_info_t, public ISerializable
{
  //
  // type definitions
  //
  public:

  //
  // methods
  //
  public:

   AuthenticationInfo () 
   {
     
   } // AuthenticationInfo

   AuthenticationInfo (const AuthenticationInfo& right) 
    : auth_info_t (right)
   {
     
   } // AuthenticationInfo

   AuthenticationInfo (const auth_info_t& right)
    : auth_info_t (right)
   {
   
   }

   virtual ~AuthenticationInfo () 
   {

   } // ~AuthenticationInfo

   virtual int sizeofObject (IDataType& stream) const
   {
     int sizeofObject = 0;

     sizeofObject += kstream::sizeofObject (stream, m_password);

     return sizeofObject;
   } // sizeObject
   
   virtual bool readObject (IObjectInputStream& stream)
   {
     m_password.clear ();
     readString (stream, m_password);

     return true;
   } // readObject
   
   virtual bool writeObject (IObjectOutputStream& stream) const
   {
     writeString (stream, m_password);

     return true;
   } // writeObject
   
  //
  // data
  //
  public:
  protected:
  private:
}; // AuthenticationInfo

#endif // _UD_AUTHENTICATION_INFO_H_

