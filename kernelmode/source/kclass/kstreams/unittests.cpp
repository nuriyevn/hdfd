//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     unittests.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:56 2004
//  
// Revision History:
//  
////

#include <new.h>
#include <stdio.h>

#include "unittests.h"

#include "memoryinputstream.h"
#include "memoryoutputstream.h"

#include "objectinputstream.h"
#include "objectoutputstream.h"

using namespace kstream;

////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////////// MemInputStreamTest /////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////

bool MemInputStreamTest::testAll ()
{
  return (
             testCreate ()
          && testSingleRead ()
          && testSingleRead1 ()
          && testIsEmpty ()
          && testArrayRead ()
          && testAvailable ()
         );
} // testAll

bool MemInputStreamTest::testCreate ()
{
  unsigned char                    buf[64];
  MemoryInputStream<unsigned char> mem_in (buf, sizeof (buf));
  
  ut_assert (sizeof (buf) == mem_in.available ());
  
  return true;
} // testCreate

bool MemInputStreamTest::testSingleRead ()
{
  unsigned char                    test;
  unsigned char                    buf[1];
  IInputStream<unsigned char>&     mem_in = MemoryInputStream<unsigned char> (buf, sizeof (buf));
  
  buf[0] = 0x55;
  
  ut_assert (sizeof (buf) == mem_in.available ());
  
  ut_assert (0x55 == mem_in.read ());
  
  ut_assert (0 == mem_in.available ());
  
  ut_assert (true == mem_in.isEmpty ());
  
  ut_assert (0 == mem_in.read (&test, 1));
  
  return true;
} // testSingleRead

bool MemInputStreamTest::testSingleRead1 ()
{
  unsigned char                    test;
  unsigned char                    result = 0;
  unsigned char                    buf[1];
  IInputStream<unsigned char>&     mem_in = MemoryInputStream<unsigned char> (buf, sizeof (buf));
  
  buf[0] = 0x55;
  
  ut_assert (sizeof (buf) == mem_in.available ());
  
  ut_assert (1 == mem_in.read (result));
  
  ut_assert (0x55 == result);
  
  ut_assert (0 == mem_in.available ());
  
  ut_assert (true == mem_in.isEmpty ());
  
  ut_assert (0 == mem_in.read (&test, 1));
  
  return true;
} // testSingleRead1

bool MemInputStreamTest::testIsEmpty ()
{
  MemoryInputStream<unsigned char> mem_in (NULL, 0);
  
  ut_assert (true == mem_in.isEmpty ());
  
  return true;
} // testIsEmpty

bool MemInputStreamTest::testArrayRead ()
{
  unsigned char                    test;
  unsigned char                    result[2] = { 0, 0};
  unsigned char                    buf[2];
  IInputStream<unsigned char>&     mem_in = MemoryInputStream<unsigned char> (buf, sizeof (buf));
  
  buf[0] = 0x55;
  buf[1] = 0xAA;
  
  ut_assert (sizeof (buf) == mem_in.available ());
  
  ut_assert (sizeof (result) == mem_in.read (result, sizeof (result)));
  
  ut_assert (0x55 == result[0] && 0xAA == result[1]);
  
  ut_assert (0 == mem_in.available ());
  
  ut_assert (true == mem_in.isEmpty ());
  
  ut_assert (0 == mem_in.read (&test, 1));
  
  return true;
} // testArrayRead

bool MemInputStreamTest::testAvailable ()
{
  unsigned char                    buf[64];
  MemoryInputStream<unsigned char> mem_in (buf, sizeof (buf));
  
  ut_assert (sizeof (buf) == mem_in.available ());
  
  return true;
} // testAvailable

////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////// End of MemInputStreamTest ///////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////


////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////// MemOutputStreamTest /////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////

bool MemOutputStreamTest::testAll ()
{
  return (
             testCreate ()
          && testSingleWrite ()
          && testAvailable ()
          && testArrayWrite()
          && testSize ()
          && testCapacity ()
          && testToArray ()
         );
} // testAll

bool MemOutputStreamTest::testCreate ()
{
  MemoryOutputStream<unsigned char> mem_out;
  
  ut_assert (-1 == mem_out.capacity ());
  
  MemoryOutputStream<unsigned char> mem_out1 (1);
  
  ut_assert (1 == mem_out1.capacity ());
  ut_assert (1 == mem_out1.available ());
  
  ut_assert (1 == static_cast <IOutputStream<unsigned char>*>(&mem_out1)->write (unsigned char (1)));
  ut_assert (0 == mem_out1.available ());
  
  ut_assert (0 == static_cast <IOutputStream<unsigned char>*>(&mem_out1)->write (unsigned char (2)));
  
  unsigned char buf[64];
  MemoryOutputStream<unsigned char> mem_out2 (buf, sizeof (buf));
  
  ut_assert (sizeof (buf) == mem_out2.capacity ());
  
  mem_out2 = mem_out1;
  
  ut_assert (1 == mem_out2.capacity ());
  
  return true;
} // testCreate

bool MemOutputStreamTest::testSingleWrite ()
{
  unsigned char                 data    = 0x55;
  IOutputStream<unsigned char>& mem_out = MemoryOutputStream<unsigned char> ();
  
  ut_assert (1 == mem_out.write (data));
  
  data = 0;
  
  ut_assert (1 == mem_out.toArray (&data, 1));
  
  ut_assert (0x55 == data);
  
  return true;
} // testSingleWrite

bool MemOutputStreamTest::testAvailable ()
{
  unsigned char                 data    = 0x55;
  IOutputStream<unsigned char>& mem_out = MemoryOutputStream<unsigned char> ();
  
  ut_assert (-1 == mem_out.available ());
  
  mem_out.write (data);
  
  ut_assert (-1 == mem_out.available ())
  
  IOutputStream<unsigned char>& mem_out1 = MemoryOutputStream<unsigned char> (1);
  
  ut_assert (1 == mem_out1.available ());
  
  mem_out1.write (data);
  
  ut_assert (0 == mem_out1.available ());
  
  ut_assert (0 == mem_out1.write (data));
  
  return true;
} // testAvailable

bool MemOutputStreamTest::testArrayWrite ()
{
  unsigned char                 data    = 0x55;
  IOutputStream<unsigned char>& mem_out = MemoryOutputStream<unsigned char> ();
  
  ut_assert (1 == mem_out.write (&data, 1));
  
  data = 0;
  
  ut_assert (1 == mem_out.toArray (&data, 1));
  
  ut_assert (0x55 == data);
  
  return true;
} // testArrayWrite

bool MemOutputStreamTest::testSize ()
{
  unsigned char                 data    = 0x55;
  IOutputStream<unsigned char>& mem_out = MemoryOutputStream<unsigned char> ();
  
  ut_assert (0 == mem_out.size ());
  
  ut_assert (1 == mem_out.write (&data, 1));
  
  ut_assert (1 == mem_out.size ());
  
  return true;
} // testSize

bool MemOutputStreamTest::testCapacity ()
{
  IOutputStream<unsigned char>& mem_out = MemoryOutputStream<unsigned char> ();
  
  ut_assert (-1 == mem_out.capacity ());
  
  IOutputStream<unsigned char>& mem_out1 = MemoryOutputStream<unsigned char> (1);
  
  ut_assert (1 == mem_out1.capacity ());
  
  return true;
} // testcapacity

bool MemOutputStreamTest::testToArray ()
{
  unsigned char                 data    = 0x55;
  IOutputStream<unsigned char>& mem_out = MemoryOutputStream<unsigned char> ();
  
  ut_assert (1 == mem_out.write (&data, 1));
  
  data = 0;
  
  ut_assert (1 == mem_out.toArray (&data, 1));
  
  ut_assert (0x55 == data);
  
  return true;
} // testToArray

////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////// End of MemOutputStreamTest /////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////// ObjInputStreamTest //////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////

bool ObjInputStreamTest::testAll ()
{
  return (
             testSingleReadBool ()
          && testSingleReadChar ()
          && testSingleReadUChar ()
          && testSingleReadShort ()
          && testSingleReadUShort ()
          && testSingleReadInt ()
          && testSingleReadUInt ()
          && testSingleReadLong ()
          && testSingleReadULong ()
          && testSingleReadFloat ()
          && testSingleReadDouble ()
          && testArrayReadBool ()
          && testArrayReadChar ()
          && testArrayReadUChar ()
          && testArrayReadShort ()
          && testArrayReadUShort ()
          && testArrayReadInt ()
          && testArrayReadUInt ()
          && testArrayReadLong ()
          && testArrayReadULong ()
          && testArrayReadFloat ()
          && testArrayReadDouble ()
         );
} // testAll

bool ObjInputStreamTest::testSingleReadBool ()
{
  unsigned char                    buf[64];
  IOutputStream<unsigned char>&    mem_out = MemoryOutputStream<unsigned char> (buf, sizeof (buf));
  ObjectOutputStream               obj_out (mem_out);
  
  obj_out.writeBool (bool (true));
  obj_out.writeBool (bool (false));
  
  IInputStream<unsigned char>&     mem_in  = MemoryInputStream<unsigned char> (buf, obj_out.size ());
  ObjectInputStream                obj_in (mem_in);
  
  ut_assert (true == obj_in.readBool () && false == obj_in.readBool ())
  
  return true;
} // testSingleReadBool
                                      
bool ObjInputStreamTest::testSingleReadChar ()
{
  unsigned char                    buf[64];
  IOutputStream<unsigned char>&    mem_out = MemoryOutputStream<unsigned char> (buf, sizeof (buf));
  ObjectOutputStream               obj_out (mem_out);
  
  obj_out.writeChar (char (0x55));
  obj_out.writeChar (char (0xaa));
  
  IInputStream<unsigned char>&     mem_in  = MemoryInputStream<unsigned char> (buf, obj_out.size ());
  ObjectInputStream                obj_in (mem_in);
  
  ut_assert (char (0x55) == obj_in.readChar () && char (0xaa) == obj_in.readChar ())
  
  return true;
} // testSingleReadChar

bool ObjInputStreamTest::testSingleReadUChar ()
{
  unsigned char                    buf[64];
  IOutputStream<unsigned char>&    mem_out = MemoryOutputStream<unsigned char> (buf, sizeof (buf));
  ObjectOutputStream               obj_out (mem_out);
  
  obj_out.writeUChar (unsigned char (0x55));
  obj_out.writeUChar (unsigned char (0xaa));
  
  IInputStream<unsigned char>&     mem_in  = MemoryInputStream<unsigned char> (buf, obj_out.size ());
  ObjectInputStream                obj_in (mem_in);
  
  ut_assert (unsigned char (0x55) == obj_in.readUChar () && unsigned char (0xaa) == obj_in.readUChar ())
  
  return true;
} // testSingleReadUChar

bool ObjInputStreamTest::testSingleReadShort ()
{
  unsigned char                    buf[64];
  IOutputStream<unsigned char>&    mem_out = MemoryOutputStream<unsigned char> (buf, sizeof (buf));
  ObjectOutputStream               obj_out (mem_out);
  
  obj_out.writeShort (short (0x55));
  obj_out.writeShort (short (0xaa));
  
  IInputStream<unsigned char>&     mem_in  = MemoryInputStream<unsigned char> (buf, obj_out.size ());
  ObjectInputStream                obj_in (mem_in);
  
  ut_assert (short (0x55) == obj_in.readShort () && short (0xaa) == obj_in.readShort ())
  
  return true;
} // testSingleReadShort

bool ObjInputStreamTest::testSingleReadUShort ()
{
  unsigned char                    buf[64];
  IOutputStream<unsigned char>&    mem_out = MemoryOutputStream<unsigned char> (buf, sizeof (buf));
  ObjectOutputStream               obj_out (mem_out);
  
  obj_out.writeUShort (unsigned short (0x55));
  obj_out.writeUShort (unsigned short (0xaa));
  
  IInputStream<unsigned char>&     mem_in  = MemoryInputStream<unsigned char> (buf, obj_out.size ());
  ObjectInputStream                obj_in (mem_in);
  
  ut_assert (unsigned short (0x55) == obj_in.readUShort () && unsigned short (0xaa) == obj_in.readUShort ())
  
  return true;
} // testSingleReadUShort

bool ObjInputStreamTest::testSingleReadInt ()
{
  unsigned char                    buf[64];
  IOutputStream<unsigned char>&    mem_out = MemoryOutputStream<unsigned char> (buf, sizeof (buf));
  ObjectOutputStream               obj_out (mem_out);
  
  obj_out.writeInt (int (0x55));
  obj_out.writeInt (int (0xaa));
  
  IInputStream<unsigned char>&     mem_in  = MemoryInputStream<unsigned char> (buf, obj_out.size ());
  ObjectInputStream                obj_in (mem_in);
  
  ut_assert (int (0x55) == obj_in.readInt () && int (0xaa) == obj_in.readInt ())
  
  return true;
} // testSingleReadInt

bool ObjInputStreamTest::testSingleReadUInt ()
{
  unsigned char                    buf[64];
  IOutputStream<unsigned char>&    mem_out = MemoryOutputStream<unsigned char> (buf, sizeof (buf));
  ObjectOutputStream               obj_out (mem_out);
  
  obj_out.writeUInt (unsigned int (0x55));
  obj_out.writeUInt (unsigned int (0xaa));
  
  IInputStream<unsigned char>&     mem_in  = MemoryInputStream<unsigned char> (buf, obj_out.size ());
  ObjectInputStream                obj_in (mem_in);
  
  ut_assert (unsigned int (0x55) == obj_in.readUInt () && unsigned int (0xaa) == obj_in.readUInt ())
  
  return true;
} // testSingleReadUInt

bool ObjInputStreamTest::testSingleReadLong ()
{
  unsigned char                    buf[64];
  IOutputStream<unsigned char>&    mem_out = MemoryOutputStream<unsigned char> (buf, sizeof (buf));
  ObjectOutputStream               obj_out (mem_out);
  
  obj_out.writeLong (long (0x55));
  obj_out.writeLong (long (0xaa));
  
  IInputStream<unsigned char>&     mem_in  = MemoryInputStream<unsigned char> (buf, obj_out.size ());
  ObjectInputStream                obj_in (mem_in);
  
  ut_assert (long (0x55) == obj_in.readLong () && long (0xaa) == obj_in.readLong ())
  
  return true;
} // testSingleReadLong

bool ObjInputStreamTest::testSingleReadULong ()
{
  unsigned char                    buf[64];
  IOutputStream<unsigned char>&    mem_out = MemoryOutputStream<unsigned char> (buf, sizeof (buf));
  ObjectOutputStream               obj_out (mem_out);
  
  obj_out.writeULong (unsigned long (0x55));
  obj_out.writeULong (unsigned long (0xaa));
  
  IInputStream<unsigned char>&     mem_in  = MemoryInputStream<unsigned char> (buf, obj_out.size ());
  ObjectInputStream                obj_in (mem_in);
  
  ut_assert (unsigned long (0x55) == obj_in.readULong () && unsigned long (0xaa) == obj_in.readULong ())
  
  return true;
} // testSingleReadULong

bool ObjInputStreamTest::testSingleReadFloat ()
{
  unsigned char                    buf[64];
  IOutputStream<unsigned char>&    mem_out = MemoryOutputStream<unsigned char> (buf, sizeof (buf));
  ObjectOutputStream               obj_out (mem_out);
  
  obj_out.writeFloat (float (1.));
  obj_out.writeFloat (float (2.));
  
  IInputStream<unsigned char>&     mem_in  = MemoryInputStream<unsigned char> (buf, obj_out.size ());
  ObjectInputStream                obj_in (mem_in);
  
  ut_assert (float (1.) == obj_in.readFloat () && float (2.) == obj_in.readFloat ())
  
  return true;
} // testSingleReadFloat

bool ObjInputStreamTest::testSingleReadDouble ()
{
  unsigned char                    buf[64];
  IOutputStream<unsigned char>&    mem_out = MemoryOutputStream<unsigned char> (buf, sizeof (buf));
  ObjectOutputStream               obj_out (mem_out);
  
  obj_out.writeDouble (double (1.));
  obj_out.writeDouble (double (2.));
  
  IInputStream<unsigned char>&     mem_in  = MemoryInputStream<unsigned char> (buf, obj_out.size ());
  ObjectInputStream                obj_in (mem_in);
  
  ut_assert (double (1.) == obj_in.readDouble () && double (2.) == obj_in.readDouble ())
  
  return true;
} // testSingleReadDouble

bool ObjInputStreamTest::testArrayReadBool ()
{
  unsigned char                    buf[64];
  IOutputStream<unsigned char>&    mem_out = MemoryOutputStream<unsigned char> (buf, sizeof (buf));
  ObjectOutputStream               obj_out (mem_out);
  
  bool res1 = true;
  bool res2 = false;
  
  ut_assert (1 == obj_out.writeBool (&res1, 1));
  ut_assert (1 == obj_out.writeBool (&res2, 1));
  
  IInputStream<unsigned char>&     mem_in  = MemoryInputStream<unsigned char> (buf, obj_out.size ());
  ObjectInputStream                obj_in (mem_in);
  
  res1 = false;
  res2 = false;
  
  ut_assert (1 == obj_in.readBool (&res1, 1));
  ut_assert (1 == obj_in.readBool (&res2, 1));
  
  ut_assert (true == res1 && false == res2)
  
  return true;
} // testArrayReadBool

bool ObjInputStreamTest::testArrayReadChar ()
{
  unsigned char                    buf[64];
  IOutputStream<unsigned char>&    mem_out = MemoryOutputStream<unsigned char> (buf, sizeof (buf));
  ObjectOutputStream               obj_out (mem_out);
  
  char res1 = char (0x55);
  char res2 = char (0xaa);
  
  ut_assert (1 == obj_out.writeChar (&res1, 1));
  ut_assert (1 == obj_out.writeChar (&res2, 1));
  
  IInputStream<unsigned char>&     mem_in  = MemoryInputStream<unsigned char> (buf, obj_out.size ());
  ObjectInputStream                obj_in (mem_in);
  
  res1 = char (0);
  res2 = char (0);
  
  ut_assert (1 == obj_in.readChar (&res1, 1));
  ut_assert (1 == obj_in.readChar (&res2, 1));
  
  ut_assert (char (0x55) == res1 && char (0xaa) == res2)
  
  return true;
} // testArrayReadChar

bool ObjInputStreamTest::testArrayReadUChar ()
{
  unsigned char                    buf[64];
  IOutputStream<unsigned char>&    mem_out = MemoryOutputStream<unsigned char> (buf, sizeof (buf));
  ObjectOutputStream               obj_out (mem_out);
  
  unsigned char res1 = unsigned char (0x55);
  unsigned char res2 = unsigned char (0xaa);
  
  ut_assert (1 == obj_out.writeUChar (&res1, 1));
  ut_assert (1 == obj_out.writeUChar (&res2, 1));
  
  IInputStream<unsigned char>&     mem_in  = MemoryInputStream<unsigned char> (buf, obj_out.size ());
  ObjectInputStream                obj_in (mem_in);
  
  res1 = unsigned char (0);
  res2 = unsigned char (0);
  
  ut_assert (1 == obj_in.readUChar (&res1, 1));
  ut_assert (1 == obj_in.readUChar (&res2, 1));
  
  ut_assert (unsigned char (0x55) == res1 && unsigned char (0xaa) == res2)
  
  return true;
} // testArrayReadUChar

bool ObjInputStreamTest::testArrayReadShort ()
{
  unsigned char                    buf[64];
  IOutputStream<unsigned char>&    mem_out = MemoryOutputStream<unsigned char> (buf, sizeof (buf));
  ObjectOutputStream               obj_out (mem_out);
  
  short res1 = short (0x55);
  short res2 = short (0xaa);
  
  ut_assert (1 == obj_out.writeShort (&res1, 1));
  ut_assert (1 == obj_out.writeShort (&res2, 1));
  
  IInputStream<unsigned char>&     mem_in  = MemoryInputStream<unsigned char> (buf, obj_out.size ());
  ObjectInputStream                obj_in (mem_in);
  
  res1 = short (0);
  res2 = short (0);
  
  ut_assert (1 == obj_in.readShort (&res1, 1));
  ut_assert (1 == obj_in.readShort (&res2, 1));
  
  ut_assert (short (0x55) == res1 && short (0xaa) == res2)
  
  return true;
} // testArrayReadShort

bool ObjInputStreamTest::testArrayReadUShort ()
{
  unsigned char                    buf[64];
  IOutputStream<unsigned char>&    mem_out = MemoryOutputStream<unsigned char> (buf, sizeof (buf));
  ObjectOutputStream               obj_out (mem_out);
  
  unsigned short res1 = unsigned short (0x55);
  unsigned short res2 = unsigned short (0xaa);
  
  ut_assert (1 == obj_out.writeUShort (&res1, 1));
  ut_assert (1 == obj_out.writeUShort (&res2, 1));
  
  IInputStream<unsigned char>&     mem_in  = MemoryInputStream<unsigned char> (buf, obj_out.size ());
  ObjectInputStream                obj_in (mem_in);
  
  res1 = unsigned short (0);
  res2 = unsigned short (0);
  
  ut_assert (1 == obj_in.readUShort (&res1, 1));
  ut_assert (1 == obj_in.readUShort (&res2, 1));
  
  ut_assert (unsigned short (0x55) == res1 && unsigned short (0xaa) == res2)
  
  return true;
} // testArrayReadUShort

bool ObjInputStreamTest::testArrayReadInt ()
{
  unsigned char                    buf[64];
  IOutputStream<unsigned char>&    mem_out = MemoryOutputStream<unsigned char> (buf, sizeof (buf));
  ObjectOutputStream               obj_out (mem_out);
  
  int res1 = int (0x55);
  int res2 = int (0xaa);
  
  ut_assert (1 == obj_out.writeInt (&res1, 1));
  ut_assert (1 == obj_out.writeInt (&res2, 1));
  
  IInputStream<unsigned char>&     mem_in  = MemoryInputStream<unsigned char> (buf, obj_out.size ());
  ObjectInputStream                obj_in (mem_in);
  
  res1 = int (0);
  res2 = int (0);
  
  ut_assert (1 == obj_in.readInt (&res1, 1));
  ut_assert (1 == obj_in.readInt (&res2, 1));
  
  ut_assert (int (0x55) == res1 && int (0xaa) == res2)
  
  return true;
} // testArrayReadInt

bool ObjInputStreamTest::testArrayReadUInt ()
{
  unsigned char                    buf[64];
  IOutputStream<unsigned char>&    mem_out = MemoryOutputStream<unsigned char> (buf, sizeof (buf));
  ObjectOutputStream               obj_out (mem_out);
  
  unsigned int res1 = unsigned int (0x55);
  unsigned int res2 = unsigned int (0xaa);
  
  ut_assert (1 == obj_out.writeUInt (&res1, 1));
  ut_assert (1 == obj_out.writeUInt (&res2, 1));
  
  IInputStream<unsigned char>&     mem_in  = MemoryInputStream<unsigned char> (buf, obj_out.size ());
  ObjectInputStream                obj_in (mem_in);
  
  res1 = unsigned int (0);
  res2 = unsigned int (0);
  
  ut_assert (1 == obj_in.readUInt (&res1, 1));
  ut_assert (1 == obj_in.readUInt (&res2, 1));
  
  ut_assert (unsigned int (0x55) == res1 && unsigned int (0xaa) == res2)
  
  return true;
} // testArrayReadUInt

bool ObjInputStreamTest::testArrayReadLong ()
{
  unsigned char                    buf[64];
  IOutputStream<unsigned char>&    mem_out = MemoryOutputStream<unsigned char> (buf, sizeof (buf));
  ObjectOutputStream               obj_out (mem_out);
  
  long res1 = long (0x55);
  long res2 = long (0xaa);
  
  ut_assert (1 == obj_out.writeLong (&res1, 1));
  ut_assert (1 == obj_out.writeLong (&res2, 1));
  
  IInputStream<unsigned char>&     mem_in  = MemoryInputStream<unsigned char> (buf, obj_out.size ());
  ObjectInputStream                obj_in (mem_in);
  
  res1 = long (0);
  res2 = long (0);
  
  ut_assert (1 == obj_in.readLong (&res1, 1));
  ut_assert (1 == obj_in.readLong (&res2, 1));
  
  ut_assert (long (0x55) == res1 && long (0xaa) == res2)
  
  return true;
} // testArrayReadLong

bool ObjInputStreamTest::testArrayReadULong ()
{
  unsigned char                    buf[64];
  IOutputStream<unsigned char>&    mem_out = MemoryOutputStream<unsigned char> (buf, sizeof (buf));
  ObjectOutputStream               obj_out (mem_out);
  
  unsigned long res1 = unsigned long (0x55);
  unsigned long res2 = unsigned long (0xaa);
  
  ut_assert (1 == obj_out.writeULong (&res1, 1));
  ut_assert (1 == obj_out.writeULong (&res2, 1));
  
  IInputStream<unsigned char>&     mem_in  = MemoryInputStream<unsigned char> (buf, obj_out.size ());
  ObjectInputStream                obj_in (mem_in);
  
  res1 = unsigned long (0);
  res2 = unsigned long (0);
  
  ut_assert (1 == obj_in.readULong (&res1, 1));
  ut_assert (1 == obj_in.readULong (&res2, 1));
  
  ut_assert (unsigned long (0x55) == res1 && unsigned long (0xaa) == res2)
  
  return true;
} // testArrayReadULong

bool ObjInputStreamTest::testArrayReadFloat ()
{
  unsigned char                    buf[64];
  IOutputStream<unsigned char>&    mem_out = MemoryOutputStream<unsigned char> (buf, sizeof (buf));
  ObjectOutputStream               obj_out (mem_out);
  
  float res1 = float (1.);
  float res2 = float (2.);
  
  ut_assert (1 == obj_out.writeFloat (&res1, 1));
  ut_assert (1 == obj_out.writeFloat (&res2, 1));
  
  IInputStream<unsigned char>&     mem_in  = MemoryInputStream<unsigned char> (buf, obj_out.size ());
  ObjectInputStream                obj_in (mem_in);
  
  res1 = float (0.);
  res2 = float (0.);
  
  ut_assert (1 == obj_in.readFloat (&res1, 1));
  ut_assert (1 == obj_in.readFloat (&res2, 1));
  
  ut_assert (float (1.) == res1 && float (2.) == res2)
  
  return true;
} // testArrayReadFloat

bool ObjInputStreamTest::testArrayReadDouble ()
{
  unsigned char                    buf[64];
  IOutputStream<unsigned char>&    mem_out = MemoryOutputStream<unsigned char> (buf, sizeof (buf));
  ObjectOutputStream               obj_out (mem_out);
  
  double res1 = double (1.);
  double res2 = double (2.);
  
  ut_assert (1 == obj_out.writeDouble (&res1, 1));
  ut_assert (1 == obj_out.writeDouble (&res2, 1));
  
  IInputStream<unsigned char>&     mem_in  = MemoryInputStream<unsigned char> (buf, obj_out.size ());
  ObjectInputStream                obj_in (mem_in);
  
  res1 = double (0.);
  res2 = double (0.);
  
  ut_assert (1 == obj_in.readDouble (&res1, 1));
  ut_assert (1 == obj_in.readDouble (&res2, 1));
  
  ut_assert (double (1.) == res1 && double (2.) == res2)
  
  return true;
} // testArrayReadDouble

////////////////////////////////////////////////////////////////////////////////////////////
/////////////////////////////// End of ObjInputStreamTest //////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////


