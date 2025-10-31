//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     iinputstream.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:15:01 2004
//  
// Revision History:
//  
////

#ifndef _CB_I_INPUT_STREAM_H_
 #define _CB_I_INPUT_STREAM_H_

namespace kstream {

template <class Type>
class IInputStream
{
  //
  // types
  //
  public:
   typedef Type          TokenType;
   typedef TokenType*    ArrayType;

  protected:
  private:

  //
  // methods
  //
  public:
            IInputStream () {};
            IInputStream (const IInputStream& /*right*/) {};
   virtual ~IInputStream () {};

   virtual  Type read ()
   {
     Type val;
     read (val);
     return val;
   } // read

   virtual  int  read (Type& val)
   {
     return read (&val, 1);
   } //read

   virtual  bool isEmpty () const 
   { 
     return (0 == available ()); 
   } // empty

   virtual  int  read (ArrayType pVal, int size) = 0;
   virtual  int  skip (int size)                 = 0;
   virtual  int  available () const              = 0;

  protected:
   IInputStream& operator= (const IInputStream& right) { return *this; }

  private:

  
  //
  // data
  //
  public:
  protected:
  private:
}; // IInputStream

} // namespace kstream {

#endif // _CB_I_INPUT_STREAM_H_

