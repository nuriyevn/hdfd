//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     filemmapw32.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: cb@smtp.ru) Tue Jan  6 10:16:35 2004
//  
// Revision History:
//  
////

#ifndef _FILE_MEMORY_MAPPING_W32_H_
 #define _FILE_MEMORY_MAPPING_W32_H_

#include <windows.h>

#include <string>

#include "ifilemmap.h"

using namespace std;
 
namespace commonlib {

namespace mmap {

class FileMMapW32 : public IFileMMap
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
            FileMMapW32 (const wstring& fileName, DWORD desiredAccess, DWORD shareMode, LPSECURITY_ATTRIBUTES securityAttributes = NULL, DWORD creationDisposition = OPEN_EXISTING, DWORD flagsAndAttributes = FILE_ATTRIBUTE_NORMAL);
   virtual ~FileMMapW32 ();
   
   virtual  void      close ();
   virtual  void*     map (void* start, size_t length, unsigned __int64 offset);
   virtual  void      unmap (size_t length = 0);
   
   virtual  size_t            viewSize ();
   virtual  unsigned __int64  viewOffset ();
   

  protected:
               FileMMapW32 (const FileMMapW32& right) {};
   FileMMapW32& operator= (const FileMMapW32& right) { return *this; }

  private:
  
  //
  // data
  //
  public:
  protected:
  private:
   unsigned __int64 m_fileSize;
   HANDLE           m_hFile;
   HANDLE           m_hFileMap;
   void*            m_viewData;
   unsigned __int64 m_offsetView;
   size_t           m_sizeView;
   DWORD            m_desiredAccess;
}; // FileMMapW32

} // namespace mmap {

} // namespace commonlib {

#endif // _FILE_MEMORY_MAPPING_W32_H_