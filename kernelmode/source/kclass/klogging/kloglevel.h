//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kloglevel.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:15:01 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_LOG_LEVEL_H_
 #define _KERNEL_MODE_LOG_LEVEL_H_

#include "../kbase.h"

namespace kclass {

enum KLogLevel;
//**********************************************************************//

enum KLogLevel
{
  All = 0, 
  Finest,
  Finer,
  Fine,
  Config,
  Info,
  Warning,
  Severe,
  Off
}; // KLogLevel

} // kclass
#endif // _KERNEL_MODE_LOG_LEVEL_H_




