//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     idatainput.h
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

#ifndef _CB_I_DATA_INPUT_H_
 #define _CB_I_DATA_INPUT_H_

#include "idatatype.h"

namespace kstream {

class IDataInput : public IDataType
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
            IDataInput () {};
            IDataInput (const IDataInput& /*right*/) {};
   virtual ~IDataInput () {};

   //
   // types
   //
   virtual  bool           readBool ()                                 = 0;
                                                                       
   virtual  char           readChar ()                                 = 0;
   virtual  unsigned char  readUChar ()                                = 0;
                                                                       
   virtual  short          readShort ()                                = 0;
   virtual  unsigned short readUShort ()                               = 0;
                                                                       
   virtual  int            readInt ()                                  = 0;
   virtual  unsigned int   readUInt ()                                 = 0;
                                                                       
   virtual  long           readLong ()                                 = 0;
   virtual  unsigned long  readULong ()                                = 0;

#if (_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
   virtual  float          readFloat ()                                = 0;
   virtual  double         readDouble ()                               = 0;
#endif
   
   //
   // array types
   //
   virtual  int            readBool (bool* data, int size)             = 0;

   virtual  int            readChar (char* data, int size)             = 0;
   virtual  int            readUChar (unsigned char* data, int size)   = 0;

   virtual  int            readShort (short* data, int size)           = 0;
   virtual  int            readUShort (unsigned short* data, int size) = 0;

   virtual  int            readInt (int* data, int size)               = 0;
   virtual  int            readUInt (unsigned int* data, int size)     = 0;

   virtual  int            readLong (long* data, int size)             = 0;
   virtual  int            readULong (unsigned long* data, int size)   = 0;

#if (_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
   virtual  int            readFloat (float* data, int size)           = 0;
   virtual  int            readDouble (double* data, int size)         = 0;
#endif

  protected:
   IDataInput& operator= (const IDataInput& /*right*/) { return *this; }

  private:
  
  //
  // data
  //
  public:
  protected:
  private:
}; // IDataInput

} // namespace kstream {

#endif // _CB_I_DATA_INPUT_H_

