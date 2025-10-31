//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     iobjectoutputstream.h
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

#ifndef _CB_I_OBJECT_OUTPUT_STREAM_H_
 #define _CB_I_OBJECT_OUTPUT_STREAM_H_

#include "iobjectoutput.h"
#include "ioutputstream.h"
       
namespace kstream {

class IObjectOutputStream : public IObjectOutput, public IOutputStream<unsigned char>
{
  //
  // types
  //
  public:
   typedef IOutputStream<unsigned char>  BaseStreamType;
   typedef BaseStreamType                StreamType; 

  protected:
  private:

  //
  // methods
  //
  public:
            
   virtual ~IObjectOutputStream () {};

  protected:
   IObjectOutputStream () 
    : IObjectOutput (),
      BaseStreamType ()
   {
   
   } // IObjectOutputStream
   
   IObjectOutputStream (const IObjectOutputStream& right) 
    : IObjectOutput (right),
      BaseStreamType (right)
   {
   
   } // IObjectOutputStream
   
   IObjectOutputStream& operator= (const IObjectOutputStream& /*right*/) { return *this; }

  private:

  
  //
  // data
  //
  public:
  protected:
  private:
}; // IObjectOutputStream

} // namespace kstream {

#endif // _CB_I_OBJECT_OUTPUT_STREAM_H_

