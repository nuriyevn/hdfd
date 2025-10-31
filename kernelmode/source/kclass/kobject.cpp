//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     kobject.cpp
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

#include "kobject.h"

using namespace kclass;

KObject::KObject () 
       : m_ReferenceCount (1)
{

}

KObject::KObject (const KObject& rKObject) 
       : m_ReferenceCount (1)
{
  
} // KObject

KObject::~KObject ()
{

} // ~KObject

unsigned long KObject::GetReferenceCount ()
{
  return m_ReferenceCount.Value ();
} // GetReferenceCount

void KObject::ReferenceObject ()
{
  ++m_ReferenceCount;
} // ReferenceObject

void KObject::DereferenceObject ()
{
  if (m_ReferenceCount.Decrement () == 0)
  {
//DbgPrint ("\nKObject::DereferenceObject () (DESTR): %08x\n", this);      
    delete this;
    return;
  }
} // DereferenceObject

NTSTATUS KObject::Lock ()
{
  return m_SyncObject.Lock ();
} // Lock

NTSTATUS KObject::UnLock ()
{
  return m_SyncObject.UnLock ();
} // UnLock

int KObject::hashCode () const
{
  return static_cast <int> ((reinterpret_cast <UINT_PTR> (this) >> 3));
} // hashCode

KObject& KObject::operator=(const KObject& rKObject)
{ 
  if (this != &rKObject)
  {
    this->~KObject ();
    new (this) KObject (rKObject);
  }
  return *this;
} // operator=




