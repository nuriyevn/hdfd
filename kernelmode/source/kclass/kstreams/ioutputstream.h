//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ioutputstream.h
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

#ifndef _CB_I_OUTPUT_STREAM_H_
 #define _CB_I_OUTPUT_STREAM_H_

namespace kstream {

template <class Type>
class IOutputStream
{
  //
  // types
  //
  public:
   typedef Type              TokenType;
   typedef TokenType*        ArrayType;

  protected:
  private:

  //
  // methods
  //
  public:
            IOutputStream () {};
            IOutputStream (const IOutputStream& /*right*/) {};
   virtual ~IOutputStream () { };

   virtual  int write (Type val)
   {
     return write (&val, 1);
   } // write

   virtual  int available () const 
   { 
     return (capacity () < 0 ? capacity () : (capacity () - size ())); 
   } // available

   virtual  int write (const ArrayType pVal, int size)   = 0;
   virtual  int size () const                      = 0;
   virtual  int capacity () const                  = 0;

   virtual  int toArray (ArrayType pVal, int size) = 0;

  protected:
   IOutputStream& operator= (const IOutputStream& right) { return *this; }

  private:

  
  //
  // data
  //
  public:
  protected:
  private:
}; // IOutputStream

} // namespace kstream {

#endif // _CB_I_OUTPUT_STREAM_H_


