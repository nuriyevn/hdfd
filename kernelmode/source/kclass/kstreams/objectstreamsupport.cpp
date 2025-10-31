//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     objectstreamsupport.cpp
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

#include "objectstreamsupport.h"

using namespace std;

namespace kstream {

int sizeofObject (IDataType& stream, const string& string)
{
  int sizeofObject = 0;

  sizeofObject += stream.sizeofInt ();   // string length
  sizeofObject += stream.sizeofCharArray (static_cast <int> (string.size ()));

  return sizeofObject;
} // sizeofObject

int sizeofInt64 (IDataType& stream)
{
  return stream.sizeofUCharArray (sizeof (__int64));
} // sizeofInt64

int sizeofUInt64 (IDataType& stream)
{
  return stream.sizeofUCharArray (sizeof (unsigned __int64));
} // sizeofUInt64

void readString (IObjectInputStream& stream, string& data)
{
  int length = stream.readInt ();
  if (0 < length)
  {
    char* buffer = new char [length];
    if (NULL != buffer)
    {
      length = stream.readChar (buffer, length);
      if (0 < length)
      {
        while (0 < length && 0 == buffer[length-1])
          --length;
        data.append (buffer, length);
      }
      delete[] buffer;
    }
    else
    {
      stream.skip (length);
    }
  }
} // readString

string readString (IObjectInputStream& stream)
{
  string data;
  readString (stream, data);
  return data;
} // readString

void writeString (IObjectOutputStream& stream, const string& data)
{
  int length = static_cast <int> (data.size ());
  if (true == stream.writeInt (length) && 0 < length)
    stream.writeChar (data.c_str (), length);
} // writeString

template<>
int read_char<char> (IObjectInputStream& stream, char* buffer, int length)
{
    return stream.readChar (buffer, length);
} // read_char<char>

template<>
int write_char<char> (IObjectOutputStream& stream, const char* buffer, int length)
{
    return stream.writeChar (buffer, length);
} // write_char<char>

template<>
int write_char<wchar_t> (IObjectOutputStream& stream, const wchar_t* buffer, int length)
{
    return stream.writeUShort (reinterpret_cast<const unsigned short*> (buffer), length);
} // write_char<wchar_t>

template<>
int read_char<wchar_t> (IObjectInputStream& stream, wchar_t* buffer, int length)
{
    return stream.readUShort (reinterpret_cast<unsigned short*> (buffer), length);
} // read_char<wchar_t>


__int64 readInt64 (IObjectInputStream& stream)
{
  __int64 data = 0;
  stream.readUChar (reinterpret_cast <unsigned char*> (&data), sizeof (__int64));
  return data;
} // readInt64

unsigned __int64 readUInt64 (IObjectInputStream& stream)
{
  unsigned __int64 data = 0;
  stream.readUChar (reinterpret_cast <unsigned char*> (&data), sizeof (unsigned __int64));
  return data;
} // readUInt64

void writeInt64 (IObjectOutputStream& stream, __int64 data)
{
  stream.writeUChar (reinterpret_cast <unsigned char*> (&data), sizeof (__int64));
} // writeInt64

void writeUInt64 (IObjectOutputStream& stream, unsigned __int64 data)
{
  stream.writeUChar (reinterpret_cast <unsigned char*> (&data), sizeof (unsigned __int64));
} // writeUInt64

} // namespace kstream {



