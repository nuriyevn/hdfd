//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     krequesthandler.cpp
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
#include "krequesthandler.h"

using namespace kclass;

KRequestHandler::KRequestHandler ()
               : m_ptrRequestDispatcher (NULL)
{
//  DbgPrint ("\nKRequestHandler::KRequestHandler (): this = %08x\n", this);
} // KRequestHandler

KRequestHandler::KRequestHandler (const PtrToKRequestDispatcher& dispatcher)
               : m_ptrRequestDispatcher (dispatcher)
{
//  DbgPrint ("\nKRequestHandler::KRequestHandler (): this = %08x\n", this);
} // KRequestHandler

KRequestHandler::KRequestHandler (const KRequestHandler& rKRequestHandler)
               : m_ptrRequestDispatcher (rKRequestHandler.m_ptrRequestDispatcher)
{
//  DbgPrint ("\nKRequestHandler::KRequestHandler (): this = %08x\n", this);
} // KRequestHandler

KRequestHandler::~KRequestHandler ()
{

} // ~KRequestHandler

int KRequestHandler::hashCode () const
{
  return static_cast <int> ((reinterpret_cast <UINT_PTR> (this) >> 3));
} // hashCode

KRequestHandler::PtrToKRequestDispatcher KRequestHandler::getDispatcher () const
{
  return m_ptrRequestDispatcher;
} // GetDispatcher

void KRequestHandler::setHelper (PtrToKObjectHelper& ptrHelper)
{
  m_ptrHelper = ptrHelper;
} // SetHelper




