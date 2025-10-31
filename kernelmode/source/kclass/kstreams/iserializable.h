//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     iserializable.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:15:02 2004
//  
// Revision History:
//  
////

#ifndef _CB_I_SERIALIZABLE_OBJECT_H_
 #define _CB_I_SERIALIZABLE_OBJECT_H_

namespace kstream {

class IDataType;
class IObjectInputStream;
class IObjectOutputStream;

class ISerializable
{
  //
  // types
  //
  public:
  protected:
  private:

  //
  // methods
  //
  public:
   virtual ~ISerializable () {};

   virtual int  sizeofObject (IDataType& stream) const          = 0;
   virtual bool readObject (IObjectInputStream& stream)         = 0;
   virtual bool writeObject (IObjectOutputStream& stream) const = 0;

  protected:
   ISerializable () {};
   ISerializable (const ISerializable& /*right*/) {};
   ISerializable& operator= (const ISerializable& /*right*/) { return *this; }

  private:

  
  //
  // data
  //
  public:
  protected:
  private:
}; // ISerializable

} // namespace kstream {

#endif // _CB_I_SERIALIZABLE_OBJECT_H_

