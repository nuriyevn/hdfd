//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kdriverobject.cpp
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

#include "kdriverobject.h"
#include "../kutils/kutils.h"

using namespace kclass;

KDriverObject::KDriverObject ()
             : KRequestDispatcher(), 
               m_pDriverObject (NULL)
{

} // KDriverObject

KDriverObject::KDriverObject (PDRIVER_OBJECT pDriverObject, PtrToKHandlerResolver& ptrHandlerResolver) 
             : KRequestDispatcher (ptrHandlerResolver), 
               m_pDriverObject (pDriverObject)
{
  queryDriverName (pDriverObject);
} // KDriverObject

KDriverObject::KDriverObject (const KDriverObject& rKDriverObject)
             : KRequestDispatcher (rKDriverObject), 
               m_pDriverObject (rKDriverObject.m_pDriverObject),
               m_strDriverName (rKDriverObject.m_strDriverName)
{
  
} // KDriverObject

KDriverObject::~KDriverObject ()
{
  m_strDriverName.clear ();
} // ~KDriverObject

//PDRIVER_OBJECT KDriverObject::Object ()
void* KDriverObject::systemObject () const
{
  return m_pDriverObject;
} // SystemObject

void KDriverObject::queryDriverName (PDRIVER_OBJECT pDriverObject)
{
  KQueryObjectName (pDriverObject, m_strDriverName);
} // queryDriverName




