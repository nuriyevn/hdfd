//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     guardpair.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:13:35 2004
//  
// Revision History:
//  
////

#ifndef _UD_GUARD_PAIR_H_
 #define _UD_GUARD_PAIR_H_

#include "guard_pair.h"
#include "guardinfo.h"

using namespace kstream;

class GuardPair;
//******************************************************************//

class GuardPair : public guard_pair_t, public ISerializable
{
  //
  // type definitions
  //
  public:

  //
  // methods
  //
  public:

    GuardPair () 
    {
         
    } // GuardPair

    GuardPair (const GuardPair& right) 
        : guard_pair_t (right)
    {
         
    } // GuardPair
    
    GuardPair (const guard_pair_t& right) 
        : guard_pair_t (right)
    {
         
    } // GuardPair

    virtual ~GuardPair () 
    {

    } // ~GuardPair

    virtual int sizeofObject (IDataType& stream) const
    {
        int sizeofObject = 0;

        sizeofObject += GuardInfo (m_safeDiskGuard).sizeofObject (stream);
        sizeofObject += GuardInfo (m_journalDiskGuard).sizeofObject (stream);

        return sizeofObject;
    } // sizeObject
       
    virtual bool readObject (IObjectInputStream& stream)
    {
        GuardInfo gi;
        
        gi.readObject (stream);
        m_safeDiskGuard = gi;
        
        gi.readObject (stream);
        m_journalDiskGuard = gi;

        return true;
    } // readObject
       
    virtual bool writeObject (IObjectOutputStream& stream) const
    {
        GuardInfo (m_safeDiskGuard).writeObject (stream);
        GuardInfo (m_journalDiskGuard).writeObject (stream);

        return true;
    } // writeObject
   
  //
  // data
  //
  public:
  protected:
  private:
}; // GuardPair

#endif // _UD_GUARD_PAIR_H_

