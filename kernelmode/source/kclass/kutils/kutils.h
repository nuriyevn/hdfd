//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kutils.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:15:04 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_UTILS_H_
 #define _KERNEL_MODE_UTILS_H_

#include "../kbase.h"

#include <string>
#include <map>

namespace kclass {

typedef 
    std::map <std::wstring, std::wstring> 
        device_names_map_t;

struct object_info
{
    enum t
    {
        any = 0,
        driver,
        device,
        symbolic_link
    };
    
    typedef t type_t;
}; // struct object_info

struct string_transform
{
    enum t
    {
        nothing = 0,
        toupper,
        tolower
    };
    
    typedef t type_t;
}; // struct string_transform

void 
KDbgPrintW(
   IN PWSTR pwszString,
   IN bool bAddEndOfLine = true
   );

ULONG 
KQuerySidFromToken (
   IN void*         pSid, 
   IN ULONG         dwSidLength,
   IN PACCESS_TOKEN pToken
   );
   
#if (VER_PRODUCTBUILD < 2195)
NTSTATUS
SeQueryInformationToken (
    IN PACCESS_TOKEN Token,
    IN TOKEN_INFORMATION_CLASS TokenInformationClass,
    OUT PVOID *TokenInformation
    );
#endif // #if (VER_PRODUCTBUILD < 2195)

NTSTATUS 
KQueryObjectName (
   IN  void* pObjectObject, 
   OUT PWSTR pwstrObjectName, 
   IN  ULONG nObjectNameNameSize
   );

std::wstring 
KQueryObjectName (
    IN void* pObject
    );

NTSTATUS 
KQueryObjectName (
   IN void* pObject, 
   IN OUT std::wstring& strDeviceName
   );

size_t 
mem2mdlcpy (
   PMDL mdlDest, 
   void* source, 
   size_t numberOfBytes
   );
   
size_t 
mdl2memcpy (
   void* dest, 
   PMDL mdlSource, 
   size_t numberOfBytes
   );
   
void* 
KGetObject (
   PCWSTR pwszName
   );
   
std::wstring 
KQuerySymLinkTargetName (
  const std::wstring& symLinkFullName,
  string_transform::type_t   transformType = string_transform::nothing
  );

bool isalnum (int c);

template<typename string_t>
size_t hex2bin (const string_t& hex, unsigned char* bin, size_t bin_length) 
{ 
    static unsigned char hexMap[] = {
        0, 1,  2,  3,  4,  5,  6,  7, 
        8, 9, 10, 11, 12, 13, 14, 15
    }; 
    
    const string_t::value_type* str        = hex.c_str ();
    size_t                      str_length = hex.length ();
    
    str_length >>= 1; // str_length/2

    if (bin_length < str_length) 
        return 0;
         
    str_length <<= 1; // restore str_length and clean zero bit
    
    unsigned char* p = bin; 
    unsigned char  byte;
    char           sym;
    
    for (size_t i=0; i < str_length; ++i)  
    { 
        byte = 0;
        sym  = static_cast<char> (*str);

        if ('0' <= sym && '9' >= sym)
        {
            byte = hexMap [sym - '0'];
        }
        else if ('a' <= sym && 'f' >= sym)
        {
            byte = hexMap [sym - 'a' + 10];
        }
        else if ('A' <= sym && 'F' >= sym)
        {
            byte = hexMap [sym - 'A' + 10];
        }
        
        if (!(i & 1))
        {
            *p = byte << 4;
        }  
        else
        {  
            *p += byte;
            ++p;
        }  
        
        ++str;
    } 
    
    return p - bin; 
} // hex2bin

template<typename string_t>
size_t bin2hex (const unsigned char* bin, size_t bin_length, string_t& hex) 
{ 
    static char hexMap[] = {
        '0', '1', '2', '3', '4', '5', '6', '7', 
        '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'
    }; 
  
    size_t size0 = hex.length ();
  
    for (size_t i=0; i < bin_length; ++i)  
    {  
        hex.append (1, static_cast<string_t::value_type> (hexMap[*bin >> 4]));
        hex.append (1, static_cast<string_t::value_type> (hexMap[*bin & 0xf]));
        ++bin;
    } 

    return hex.length () - size0; 
} // bin2hex

std::wstring& string2wstring (std::wstring& result, const std::string& source);
std::string&  wstring2string (std::string& result, const std::wstring& source);

template <typename symbol_t>
symbol_t tolower (symbol_t c)
{
    return static_cast<symbol_t> (::tolower (c));
} // tolower

template <typename symbol_t>
symbol_t toupper (symbol_t c)
{
    return static_cast<symbol_t> (::toupper (c));
} // tolower

size_t 
    get_volume_device_names (
        device_names_map_t& device_names, 
        bool scan_all_dos_dirs = false
    );

} // kclass

#endif //_KERNEL_MODE_UTILS_H_ 





