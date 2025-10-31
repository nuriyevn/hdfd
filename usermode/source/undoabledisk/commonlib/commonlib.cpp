//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  Rumyantsev Serge
//  
// Module Name:
//  
//     commonlib.cpp
//  
// Abstract:
//    
// Author:
//  
//    Rumyantsev Serge (mailto: cb@smtp.ru) Tue Jan  6 10:16:35 2004
//  
// Revision History:
//  
////

#include "commonlib.h" 

#include <windows.h>
#include <sddl.h>

using namespace std;

namespace commonlib {

size_t bin2hex (const unsigned char* bin, size_t binLength, char* str, size_t strLength) 
{ 
  if (strLength < (binLength*2+1)) 
    return -1; 

  static char hexMap[] = {
                            '0', '1', '2', '3', '4', '5', '6', '7', 
                            '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'
                         }; 
  char* p = str; 
  
  for (size_t i=0; i < binLength; ++i)  
  { 
    *p++ = hexMap[*bin >> 4];  
    *p++ = hexMap[*bin & 0xf]; 
    ++bin;
  } 
  *p = 0; 

  return p - str; 
} // bin2hex

size_t hex2bin (const std::string& hex, unsigned char* bin, size_t bin_length) 
{ 
  static unsigned char hexMap[] = {
    0, 1,  2,  3,  4,  5,  6,  7, 
    8, 9, 10, 11, 12, 13, 14, 15
  }; 
  
  const char*    str        = hex.c_str ();
  size_t         str_length = hex.length ();
  
  if (bin_length < (str_length/2)) 
    return -1; 
  
  unsigned char* p = bin; 
  wchar_t        sym;
  
  for (size_t i=0; i < str_length; ++i)  
  { 
    sym = 0;
    if ('0' <= *str && '9' >= *str)
    {
      sym = hexMap [*str - L'0'];
    }
    else
    {
      if ('a' <= *str && 'f' >= *str)
      {
        sym = hexMap [*str - 'a' + 10];
      }
      else
      {
        if ('A' <= *str && 'F' >= *str)
          sym = hexMap [*str - 'A' + 10];
      }
    }
    
    if (!(i & 1))
    {
      *p = sym << 4;
    }  
    else
    {  
      *p += sym;
      ++p;
    }  
    
    ++str;
  } 

  return p - bin; 
} // hex2bin

size_t bin2hex (const unsigned char* bin, size_t bin_length, std::string& hex) 
{ 
  static char hexMap[] = {
    '0', '1', '2', '3', '4', '5', '6', '7', 
    '8', '9', 'A', 'B', 'C', 'D', 'E', 'F'
  }; 
  
  size_t size0 = hex.length ();
  
  for (size_t i=0; i < bin_length; ++i)  
  { 
    hex.append (1, hexMap[*bin >> 4]);
    hex.append (1, hexMap[*bin & 0xf]);
    ++bin;
  } 

  return hex.length () - size0; 
} // bin2hex

std::wstring& trim_self (std::wstring& str)
{
  const  wchar_t* spaces = L" \t\r\n";
  
  if (0 != str.size ())
  {
    size_t p;
    
    p = str.find_last_not_of (spaces) + 1;
    str.erase (p, str.size () - p);
    p = str.find_first_not_of (spaces);
    str.erase (0, p);
  }
  
  return str;
} // trim_self

std::wstring& string2wstring (std::wstring& result, const std::string& source, std::locale const & loc)
{
  const std::ctype<wchar_t>& ct = std::use_facet<std::ctype<wchar_t> > (loc);

  std::string::const_iterator it (source.begin ());
  std::string::const_iterator end (source.end ());

  for (; it != end; ++it)
  {
    result.append (1, static_cast<wchar_t> (ct.widen (*it)));
  }    

  return result;
} // string2wstring

std::string& wstring2string (std::string& result, const std::wstring& source, std::locale const & loc)
{
  result.assign(source.begin(), source.end());
  
  return result;
} // wstring2string

//#if _DEBUG  
void _debug_string (const wchar_t* format, ...)
{
  wchar_t LogBuf [4096];
  *LogBuf = 0;

  va_list    va;
  va_start(va, format);
  int count = vswprintf (LogBuf, format, va);
  va_end(va);
  if (count > 0)
    OutputDebugStringW (LogBuf);
} // debugString
//#endif // _DEBUG  

string querySid (HANDLE processId)
{
  string sid;
  querySid (sid,  processId);
  return sid;
} // querySid

size_t querySid (string& sid,  HANDLE processId)
{
  size_t  sidSize  = sid.size ();
  HANDLE  hProcess = OpenProcess (PROCESS_QUERY_INFORMATION, FALSE, HandleToUlong(processId));

  if (NULL != hProcess)
  {
    HANDLE hToken = NULL;
    if (TRUE == OpenProcessToken (hProcess, TOKEN_QUERY, &hToken))
    {
      DWORD      size = 0;
      GetTokenInformation (hToken, TokenUser, NULL, 0, &size);
      if (0 != size)
      {
        ptr_to_byte_array buffer (new byte [size]);
        if (NULL != buffer.get () && TRUE == GetTokenInformation (hToken, TokenUser, buffer.get (), size, &size))
        {
          PTOKEN_USER user = reinterpret_cast <PTOKEN_USER> (buffer.get ());
          LPTSTR stringSID = NULL;
          if (TRUE == ConvertSidToStringSidA (user->User.Sid, &stringSID))
          {
            sid.append (stringSID);
            LocalFree (stringSID);
          }
        }
      } // if (0 != size)
      CloseHandle (hToken);
    } // if (TRUE == OpenProcessToken (hProcess, TOKEN_QUERY, &hToken))
    CloseHandle (hProcess);
  } // if (NULL != hProcess)
  
  return (sid.size () - sidSize);
} // querySid

} // namespace commonlib {

