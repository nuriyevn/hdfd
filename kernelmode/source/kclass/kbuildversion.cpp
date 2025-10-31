//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kbuildversion.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:54 2004
//  
// Revision History:
//  
////

#include "kbuildversion.h"

using namespace kclass;

const char* KBuildVersion::m_szFullVersion = "Build date: " BUILD_DATE ", version: " MAJOR_VERSION "." MINOR_VERSION ", revision: " REVISION;

const char* KBuildVersion::GetFullVersion ()
{
  return m_szFullVersion;
} // GetFullVersion

const char* KBuildVersion::GetMajorVersion ()
{
  return MAJOR_VERSION;
} // GetMajorVersion

const char* KBuildVersion::GetMinorVersion ()
{
  return MINOR_VERSION;
} // GetMinorVersion

const char* KBuildVersion::GetRevision ()
{
  return REVISION;
} // GetRevision

const char* KBuildVersion::GetBuildDate ()
{
  return BUILD_DATE;
} // GetBuildDate




