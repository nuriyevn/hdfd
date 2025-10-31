//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     unittests.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:15:03 2004
//  
// Revision History:
//  
////

#ifndef _CB_STREAM_UNIT_TESTS_H_
 #define _CB_STREAM_UNIT_TESTS_H_

namespace kstream {

#define ut_assert(exp) { if (false == (exp)) { printf ("%s (%d)\nERROR => %s", __FILE__, __LINE__, #exp); } }

class MemInputStreamTest
{
  public:
   MemInputStreamTest () {};
   virtual ~MemInputStreamTest () {};
   
   bool testAll ();
   
   bool testCreate ();
   bool testSingleRead ();
   bool testSingleRead1 ();
   bool testIsEmpty ();
   bool testArrayRead ();
   bool testAvailable ();
}; // MemInputStreamTest


class MemOutputStreamTest
{
  public:
   MemOutputStreamTest () {};
   virtual ~MemOutputStreamTest () {};
   
   bool testAll ();
   
   bool testCreate ();
   bool testSingleWrite ();
   bool testAvailable ();
   bool testArrayWrite ();
   bool testSize ();
   bool testCapacity ();
   bool testToArray ();
}; // MemOutputStreamTest

class ObjInputStreamTest
{
  public:
   ObjInputStreamTest () {};
   virtual ~ObjInputStreamTest () {};
   
   bool testAll ();
   
   bool testSingleReadBool ();
                                      
   bool testSingleReadChar ();
   bool testSingleReadUChar ();
                                        
   bool testSingleReadShort ();
   bool testSingleReadUShort ();
                                        
   bool testSingleReadInt ();
   bool testSingleReadUInt ();
                                        
   bool testSingleReadLong ();
   bool testSingleReadULong ();
                                        
   bool testSingleReadFloat ();
   bool testSingleReadDouble ();

   bool testArrayReadBool ();
                                              
   bool testArrayReadChar ();
   bool testArrayReadUChar ();
                                              
   bool testArrayReadShort ();
   bool testArrayReadUShort ();
                                              
   bool testArrayReadInt ();
   bool testArrayReadUInt ();
                                              
   bool testArrayReadLong ();
   bool testArrayReadULong ();
                                              
   bool testArrayReadFloat ();
   bool testArrayReadDouble ();
}; // ObjInputStreamTest

class ObjOutputStreamTest
{
  public:
   ObjOutputStreamTest () {};
   virtual ~ObjOutputStreamTest () {};
   
   bool testAll ();
   
   bool testSingleWriteBool ();
                                      
   bool testSingleWriteChar ();
   bool testSingleWriteUChar ();
                                        
   bool testSingleWriteShort ();
   bool testSingleWriteUShort ();
                                        
   bool testSingleWriteInt ();
   bool testSingleWriteUInt ();
                                        
   bool testSingleWriteLong ();
   bool testSingleWriteULong ();
                                        
   bool testSingleWriteFloat ();
   bool testSingleWriteDouble ();

   bool testArrayWriteBool ();
                                              
   bool testArrayWriteChar ();
   bool testArrayWriteUChar ();
                                              
   bool testArrayWriteShort ();
   bool testArrayWriteUShort ();
                                              
   bool testArrayWriteInt ();
   bool testArrayWriteUInt ();
                                              
   bool testArrayWriteLong ();
   bool testArrayWriteULong ();
                                              
   bool testArrayWriteFloat ();
   bool testArrayWriteDouble ();
}; // ObjOutputStreamTest

} // namespace kstream {

#endif // _CB_STREAM_UNIT_TESTS_H_


