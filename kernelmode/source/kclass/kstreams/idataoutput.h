//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     idataoutput.h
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

#ifndef _CB_I_DATA_OUTPUT_H_
 #define _CB_I_DATA_OUTPUT_H_

#include "idatatype.h"

namespace kstream {

class IDataOutput : public IDataType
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
            IDataOutput () {};
            IDataOutput (const IDataOutput& /*right*/) {};
   virtual ~IDataOutput () {};

   //
   // types
   //
   virtual  bool  writeBool (bool data)                        = 0;
                                                               
   virtual  bool  writeChar (char data)                        = 0;
   virtual  bool  writeUChar (unsigned char data)              = 0;
                                                               
   virtual  bool  writeShort (short data)                      = 0;
   virtual  bool  writeUShort (unsigned short data)            = 0;
                                                               
   virtual  bool  writeInt (int data)                          = 0;
   virtual  bool  writeUInt (unsigned int data)                = 0;
                                                               
   virtual  bool  writeLong (long data)                        = 0;
   virtual  bool  writeULong (unsigned long data)              = 0;

#if (_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)                                        
   virtual  bool  writeFloat (float data)                      = 0;
   virtual  bool  writeDouble (double data)                    = 0;
#endif
   
   //
   // array types
   //
   virtual  int   writeBool (const bool* data, int size)             = 0;

   virtual  int   writeChar (const char* data, int size)             = 0;
   virtual  int   writeUChar (const unsigned char* data, int size)   = 0;

   virtual  int   writeShort (const short* data, int size)           = 0;
   virtual  int   writeUShort (const unsigned short* data, int size) = 0;

   virtual  int   writeInt (const int* data, int size)               = 0;
   virtual  int   writeUInt (const unsigned int* data, int size)     = 0;

   virtual  int   writeLong (const long* data, int size)             = 0;
   virtual  int   writeULong (const unsigned long* data, int size)   = 0;

#if (_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
   virtual  int   writeFloat (const float* data, int size)           = 0;
   virtual  int   writeDouble (const double* data, int size)         = 0;
#endif

  protected:
   IDataOutput& operator= (const IDataOutput& /*right*/) { return *this; }

  private:

  
  //
  // data
  //
  public:
  protected:
  private:
}; // IDataOutput

} // namespace kstream {

#endif // _CB_I_DATA_OUTPUT_H_


