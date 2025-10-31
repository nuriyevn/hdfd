//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     objectstreamsupport.h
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

#ifndef _CB_OBJECT_STREAM_SUPPORT_H_
 #define _CB_OBJECT_STREAM_SUPPORT_H_

#include "idatatype.h"
#include "iobjectinputstream.h"
#include "iobjectoutputstream.h"

#pragma warning(push, 3)
#include <string>
#pragma warning(pop)

using namespace std;

namespace kstream {
        
int     sizeofObject (IDataType& stream, const string& string);

int     sizeofInt64 (IDataType& stream);
int     sizeofUInt64 (IDataType& stream);

void    readString (IObjectInputStream& stream, string& data);
string  readString (IObjectInputStream& stream);
void    writeString (IObjectOutputStream& stream, const string& data);

template<typename char_t>
int read_char (IObjectInputStream& stream, char_t* buffer, int length)
{
    char_t t[0]; // need specialization
    return 0;
}

template<>
int read_char<char> (IObjectInputStream& stream, char* buffer, int length);

template<>
int read_char<wchar_t> (IObjectInputStream& stream, wchar_t* buffer, int length);

template<typename string_t>
void    readString (IObjectInputStream& stream, string_t& data)
{
    int length = stream.readInt ();
    if (0 < length)
    {
        string_t::value_type* buffer = new string_t::value_type [length];
        if (NULL != buffer)
        {
            length = read_char (stream, buffer, length);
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

template<typename char_t>
int write_char (IObjectOutputStream& stream, const char_t* buffer, int length)
{
    char_t t[0]; // need specialization
    return 0;
}

template<>
int write_char<char> (IObjectOutputStream& stream, const char* buffer, int length);

template<>
int write_char<wchar_t> (IObjectOutputStream& stream, const wchar_t* buffer, int length);

template<typename string_t>
void    writeString (IObjectOutputStream& stream, const string_t& data)
{
    int length = static_cast <int> (data.size ());
    if (true == stream.writeInt (length) && 0 < length)
        write_char (stream, data.c_str (), length);
} // writeString

__int64 readInt64 (IObjectInputStream& stream);
unsigned __int64 readUInt64 (IObjectInputStream& stream);

void    writeInt64 (IObjectOutputStream& stream, __int64 data);
void    writeUInt64 (IObjectOutputStream& stream, unsigned __int64 data);

} // namespace kstream {


#endif // _CB_OBJECT_STREAM_SUPPORT_H_

