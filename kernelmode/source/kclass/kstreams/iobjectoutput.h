//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     iobjectoutput.h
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

#ifndef _CB_I_OBJECT_OUTPUT_H_
 #define _CB_I_OBJECT_OUTPUT_H_

#include "idataoutput.h"

namespace kstream {

class ISerializable;

class IObjectOutput : public IDataOutput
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
            IObjectOutput () : IDataOutput () {};
            IObjectOutput (const IObjectOutput& right) : IDataOutput (right) {};
   virtual ~IObjectOutput () {};

   virtual bool writeObject (const ISerializable& object) = 0;

  protected:
   IObjectOutput& operator= (const IObjectOutput& /*right*/) { return *this; }

  private:

  
  //
  // data
  //
  public:
  protected:
  private:
}; // IObjectOutput

} // namespace kstream {

#endif // _CB_I_OBJECT_OUTPUT_H_

