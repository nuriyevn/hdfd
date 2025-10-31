//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     krequestdispatcher.cpp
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

#include "krequestdispatcher.h"
#include "../ksyncobjects/klocker.h"

using namespace kclass;

KRequestDispatcher::KRequestDispatcher ()
                  : m_ptrHandlerResolver (NULL)
{

} // KRequestDispatcher

KRequestDispatcher::KRequestDispatcher (PtrToKHandlerResolver& ptrHandlerResolver)
                  : m_ptrHandlerResolver (ptrHandlerResolver)
{

} // KRequestDispatcher

KRequestDispatcher::KRequestDispatcher (const KRequestDispatcher& rKRequestDispatcher)
                  : m_ptrHandlerResolver (rKRequestDispatcher.m_ptrHandlerResolver)
{
  
} // KRequestDispatcher

KRequestDispatcher::~KRequestDispatcher ()
{

} // ~KRequestDispatcher

int KRequestDispatcher::hashCode () const
{
  return static_cast <int> ((reinterpret_cast <UINT_PTR> (this) >> 3));
} // hashCode

KRequestDispatcher::PtrToKHandlerResolver KRequestDispatcher::getHandlerResolver ()
{
  KLocker locker (&m_lockStorage);
  return m_ptrHandlerResolver;
} // GetHandlerResolver

void KRequestDispatcher::setHandlerResolver (const PtrToKHandlerResolver& ptrHandlerResolver)
{
  KLocker locker (&m_lockStorage);
  m_ptrHandlerResolver = ptrHandlerResolver;
} // SetHandlerResolver




