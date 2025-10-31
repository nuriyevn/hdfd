//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     volumeinfo.h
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

#ifndef _UD_VOLUME_INFO_H_
 #define _UD_VOLUME_INFO_H_

#include "volume_info.h"

#include <kclass/kstreams.h>

using namespace kstream;

class VolumeInfo;
//******************************************************************//

class VolumeInfo : public volume_info_t, public ISerializable
{
  //
  // type definitions
  //
  public:

  //
  // methods
  //
  public:

    VolumeInfo () 
     : volume_info_t ()
    {
      
    } // VolumeInfo
    
    VolumeInfo (const VolumeInfo& right) 
     : volume_info_t (right)
    {
      
    } // VolumeInfo

    VolumeInfo (const volume_info_t& right) 
     : volume_info_t (right)
    {
     
    } // VolumeInfo
    
    virtual ~VolumeInfo () 
    {
    
    } // ~VolumeInfo
    
    virtual int sizeofObject (IDataType& stream) const
    {
        int sizeofObject = 0;
      
        sizeofObject += kstream::sizeofObject (stream, m_name);
        sizeofObject += kstream::sizeofUInt64 (stream);
      
        return sizeofObject;
    } // sizeObject
    
    virtual bool readObject (IObjectInputStream& stream)
    {
        m_name.clear ();
        readString (stream, m_name);
        
        m_size = readUInt64 (stream);
        
        return true;
    } // readObject
    
    virtual bool writeObject (IObjectOutputStream& stream) const
    {
        writeString (stream, m_name);
        writeUInt64 (stream, m_size);
      
        return true;
    } // writeObject
   
  //
  // data
  //
  public:
  protected:
  private:
}; // VolumeInfo

#endif // _UD_VOLUME_INFO_H_

