//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     volumepair.h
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

#ifndef _UD_VOLUME_PAIR_H_
 #define _UD_VOLUME_PAIR_H_

#include "volume_pair.h"
#include "volumeinfo.h"

using namespace kstream;

class VolumePair;
//******************************************************************//

class VolumePair : public volume_pair_t, public ISerializable
{
  //
  // type definitions
  //
  public:

  //
  // methods
  //
  public:

    VolumePair () 
    {
      
    } // VolumePair
    
    VolumePair (const VolumePair& right) 
     : volume_pair_t (right)
    {
      
    } // VolumePair
    
    VolumePair (const volume_pair_t& right) 
     : volume_pair_t (right)
    {
      
    } // VolumePair
    
    virtual ~VolumePair () 
    {
    
    } // ~VolumePair
    
    virtual int sizeofObject (IDataType& stream) const
    {
        int sizeofObject = 0;
        
        sizeofObject += VolumeInfo (m_safeVolume).sizeofObject (stream);
        sizeofObject += VolumeInfo (m_journalVolume).sizeofObject (stream);
        
        return sizeofObject;
    } // sizeObject
    
    virtual bool readObject (IObjectInputStream& stream)
    {
        VolumeInfo vi;
      
        vi.readObject (stream);
        m_safeVolume = vi;
        
        vi.readObject (stream);
        m_journalVolume = vi;
      
        return true;
    } // readObject
    
    virtual bool writeObject (IObjectOutputStream& stream) const
    {
        VolumeInfo (m_safeVolume).writeObject (stream);
        VolumeInfo (m_journalVolume).writeObject (stream);
        
        return true;
    } // writeObject
   
  //
  // data
  //
  public:
  protected:
  private:
}; // VolumeInfo

#endif // _UD_VOLUME_PAIR_H_

