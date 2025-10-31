
#ifndef _cb_swdev_common_lib_h_
 #define _cb_swdev_common_lib_h_
 
#include <string> 

#include "commondefs.h"
#include "smartpointer.h"

#include <windows.h>

using namespace std;

namespace commonlib {

#define s_ptr                   commonlib::ksptr::KSmartPointer
//typedef commonlib::ksptr::KSmartPointer<typename t1, typename t2=commonlib::alloc_new<t1> >     s_ptr<t1, t2>;
typedef commonlib::ksptr::enable_shared_from_this   enable_shared_from_this;

typedef unsigned char                                  byte;
typedef s_ptr<byte, commonlib::alloc_newarray<byte> >  ptr_to_byte_array;
typedef s_ptr<char, commonlib::alloc_newarray<char> >  ptr_to_char_array;


size_t bin2hex (const unsigned char* bin, size_t binLength, char* str, size_t strLength);
size_t hex2bin (const std::string& hex, unsigned char* bin, size_t bin_length); 
size_t bin2hex (const unsigned char* bin, size_t bin_length, std::string& hex);

std::wstring& trim_self (std::wstring& str);
std::wstring& string2wstring (std::wstring& result, const std::string& source, std::locale const & loc = std::locale());
std::string&  wstring2string (std::string& result, const std::wstring& source, std::locale const & loc = std::locale());

#if _DEBUG  
 void _debug_string (const wchar_t* format, ...);
 #define debug_string(params) commonlib::_debug_string params
#else
 void _debug_string (const wchar_t* format, ...);
 #define debug_string(params)
#endif // _DEBUG  

string querySid (HANDLE processId);
size_t querySid (std::string& sid,  HANDLE processId);

} // namespace commonlib {

#endif // _cb_swdev_common_lib_h_