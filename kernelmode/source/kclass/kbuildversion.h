//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kbuildversion.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:57 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_CLASS_BUILD_VERSION_H_
 #define _KERNEL_MODE_CLASS_BUILD_VERSION_H_

namespace kclass {

class KBuildVersion;
//**********************************************************************//

class KBuildVersion
{
//Major Version
//Minor Version 
//Build Number
//Revision
  public:
   static const char*  GetFullVersion ();
   static const char*  GetMajorVersion ();
   static const char*  GetMinorVersion ();
   static const char*  GetRevision ();
   static const char*  GetBuildDate ();

  public:
   #define MAJOR_VERSION        "1"
   #define MINOR_VERSION        "001"
   #define REVISION             "4"
   #define BUILD_DATE           __DATE__ " " __TIME__
   
   
   static const char*  m_szFullVersion;
}; // KBuildVersion

} // namespace kclass

#endif //_KERNEL_MODE_CLASS_BUILD_VERSION_H_




