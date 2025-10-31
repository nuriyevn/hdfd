//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     idatatype.h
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

#ifndef _CB_I_DATA_TYPE_H_
 #define _CB_I_DATA_TYPE_H_

namespace kstream {

class IDataType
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
            IDataType () {};
            IDataType (const IDataType& /*right*/) {};
   virtual ~IDataType () {};

   virtual  int sizeofBool () const    = 0;

   virtual  int sizeofChar () const    = 0;
   virtual  int sizeofUChar () const   = 0;

   virtual  int sizeofShort () const   = 0;
   virtual  int sizeofUShort () const  = 0;

   virtual  int sizeofInt () const     = 0;
   virtual  int sizeofUInt () const    = 0;

   virtual  int sizeofLong () const    = 0;
   virtual  int sizeofULong () const   = 0;

#if (_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
   virtual  int sizeofFloat () const   = 0;
   virtual  int sizeofDouble () const  = 0;
#endif

   virtual  int sizeofBoolArray (int numberOfItems) const    = 0;

   virtual  int sizeofCharArray (int numberOfItems) const    = 0;
   virtual  int sizeofUCharArray (int numberOfItems) const   = 0;

   virtual  int sizeofShortArray (int numberOfItems) const   = 0;
   virtual  int sizeofUShortArray (int numberOfItems) const  = 0;

   virtual  int sizeofIntArray (int numberOfItems) const     = 0;
   virtual  int sizeofUIntArray (int numberOfItems) const    = 0;

   virtual  int sizeofLongArray (int numberOfItems) const    = 0;
   virtual  int sizeofULongArray (int numberOfItems) const   = 0;

#if (_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
   virtual  int sizeofFloatArray (int numberOfItems) const   = 0;
   virtual  int sizeofDoubleArray (int numberOfItems) const  = 0;
#endif

  protected:
   IDataType& operator= (const IDataType& /*right*/) { return *this; }

  private:
  
  //
  // data
  //
  public:
  protected:
  private:
}; // IDataType

} // namespace kstream {

#endif // _CB_I_DATA_TYPE_H_

