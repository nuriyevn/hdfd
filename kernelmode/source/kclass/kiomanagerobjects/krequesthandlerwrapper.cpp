//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     krequesthandlerwrapper.cpp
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

#include "krequesthandlerwrapper.h"
#include "krequestdispatcher.h"

using namespace kclass;

KRequestHandlerWrapper::KRequestHandlerWrapper ()
{

} // KRequestHandlerWrapper

KRequestHandlerWrapper::~KRequestHandlerWrapper ()
{
  
} // ~KRequestHandlerWrapper

int KRequestHandlerWrapper::hashCode () const
{
  return static_cast <int> ((reinterpret_cast <UINT_PTR> (this) >> 3));
} // hashCode




