//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     klogformatter.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:14:55 2004
//  
// Revision History:
//  
////

#include "klogformatter.h"

using namespace kclass;

KLogFormatter::KLogFormatter ()
{

} // KLogFormatter

KLogFormatter::KLogFormatter (const KLogFormatter& /*right*/)
{

} // KLogFormatter

KLogFormatter::~KLogFormatter ()
{
DbgPrintMain(("\nKLogFormatter::~KLogFormatter ()\n"));
} // ~KLogFormatter

KLogFormatter& KLogFormatter::operator= (const KLogFormatter& /*right*/)
{
  //if (this != &right)
  //{
  //  this->~KLogFormatter ();
  //  new (this) KLogFormatter (right);
  //}
  return *this;
} // operator=




