//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     iobjectinput.h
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

#ifndef _CB_I_OBJECT_INPUT_H_
 #define _CB_I_OBJECT_INPUT_H_

#include "idatainput.h"

namespace kstream {

class ISerializable;

class IObjectInput : public IDataInput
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
            IObjectInput () : IDataInput () {};
            IObjectInput (const IDataInput& right) : IDataInput (right) {};
   virtual ~IObjectInput () {};

   virtual bool readObject (ISerializable& object) = 0;

  protected:
   IObjectInput& operator= (const IObjectInput& /*right*/) { return *this; }

  private:

  
  //
  // data
  //
  public:
  protected:
  private:
}; // IObjectInput

} // namespace kstream {

#endif // _CB_I_OBJECT_INPUT_H_

