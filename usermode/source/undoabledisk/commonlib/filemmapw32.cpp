//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     filemmapw32.cpp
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

#include "filemmapw32.h"

using namespace commonlib::mmap;
using namespace std;

FileMMapW32::FileMMapW32 (const wstring& fileName, DWORD desiredAccess, DWORD shareMode, LPSECURITY_ATTRIBUTES securityAttributes, DWORD creationDisposition, DWORD flagsAndAttributes)
 : IFileMMap (),
   m_fileSize (0),
   m_hFile (INVALID_HANDLE_VALUE),
   m_hFileMap (NULL),
   m_viewData (NULL),
   m_offsetView (0),
   m_sizeView (0),
   m_desiredAccess (0)
{
  m_hFile = CreateFileW (fileName.c_str (), desiredAccess, shareMode, securityAttributes, creationDisposition, flagsAndAttributes, NULL);
  if (INVALID_HANDLE_VALUE != m_hFile)
  {
    LARGE_INTEGER fsize;
    fsize.LowPart = GetFileSize (m_hFile, reinterpret_cast <DWORD*> (&fsize.HighPart));
    
    m_fileSize = fsize.QuadPart;
    
    DWORD protect = 0;
    
    //if (desiredAccess & GENERIC_READ)
    if (desiredAccess & (GENERIC_READ | FILE_READ_ATTRIBUTES | FILE_READ_DATA | FILE_READ_EA | STANDARD_RIGHTS_READ))
    {
      protect         = PAGE_READONLY;
      m_desiredAccess |= FILE_MAP_READ;
    }

    //if (desiredAccess & GENERIC_WRITE)
    if (desiredAccess & (GENERIC_WRITE | FILE_APPEND_DATA | FILE_WRITE_ATTRIBUTES | FILE_WRITE_DATA | FILE_WRITE_EA | STANDARD_RIGHTS_WRITE))
    {
      protect         = PAGE_READWRITE;
      m_desiredAccess |= FILE_MAP_WRITE;
    }

    m_hFileMap = CreateFileMappingW (m_hFile, 0, protect, 0, 0, NULL);
  }
} // FileMMapW32

FileMMapW32::~FileMMapW32 ()
{
  close ();
} // ~FileMMapW32

void FileMMapW32::close ()
{
  unmap ();

  CloseHandle (m_hFileMap);

  if (INVALID_HANDLE_VALUE != m_hFile)
    CloseHandle (m_hFile);

  m_hFile    = INVALID_HANDLE_VALUE;
  m_hFileMap = NULL;            
} // close ()

#define J_ROUND_TO_ALIGN_BELOW(size, align)  ((size) & ~(align - 1))
#define J_ROUND_TO_ALIGN_ABOVE(size, align)  (((size) + align) & ~(align - 1))
         
void* FileMMapW32::map (void* start, size_t length, unsigned __int64 offset)
{
  unmap ();

  LARGE_INTEGER offset_w32;

  if (m_fileSize < offset)
    offset = m_fileSize;
  
  offset = J_ROUND_TO_ALIGN_BELOW (offset, (64*1024));
  
  if (m_fileSize < (length + offset))
    length = static_cast <size_t> (m_fileSize - offset);
  
  if (0 < length)  
  {
    offset_w32.QuadPart = offset;
    m_viewData = MapViewOfFile (m_hFileMap, m_desiredAccess, offset_w32.HighPart, offset_w32.LowPart, length);
    if (NULL != m_viewData)
    {
      m_offsetView = offset;
      m_sizeView   = length;
    }
  }
    
  return m_viewData;
} // map

void FileMMapW32::unmap (size_t length)
{
  if (NULL != m_viewData)
    UnmapViewOfFile (m_viewData);
  m_viewData   = NULL;
  m_offsetView = 0;
  m_sizeView   = 0;
} // unmap

size_t FileMMapW32::viewSize ()
{
  return m_sizeView;
} // viewSize

unsigned __int64 FileMMapW32::viewOffset ()
{
  return m_offsetView;
} // viewOffset