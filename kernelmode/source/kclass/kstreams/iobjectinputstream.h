//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     iobjectinputstream.h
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

#ifndef _CB_I_OBJECT_INPUT_STREAM_H_
 #define _CB_I_OBJECT_INPUT_STREAM_H_

#include "iobjectinput.h"
#include "iinputstream.h"
       
namespace kstream {

class IObjectInputStream : public IObjectInput, public IInputStream<unsigned char>
{
  //
  // types
  //
  public:
   typedef IInputStream<unsigned char>  BaseStreamType;
   typedef BaseStreamType               StreamType; 

  protected:
  private:

  //
  // methods
  //
  public:
            
   virtual ~IObjectInputStream () {};

  protected:
   IObjectInputStream ()
    : IObjectInput (),
      BaseStreamType ()
   {
   
   } // IObjectInputStream
   
   IObjectInputStream (const IObjectInputStream& right) 
    : IObjectInput (right),
      BaseStreamType (right)
   {
   
   } // IObjectInputStream
   
   IObjectInputStream& operator= (const IObjectInputStream& /*right*/) { return *this; }

  private:

  
  //
  // data
  //
  public:
  protected:
  private:
}; // IObjectInputStream

} // namespace kstream {

#endif // _CB_I_OBJECT_INPUT_STREAM_H_

