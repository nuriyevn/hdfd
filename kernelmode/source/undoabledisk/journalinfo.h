//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     journalinfo.h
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

#ifndef _UD_JOURNAL_INFO_H_
 #define _UD_JOURNAL_INFO_H_

#include "journal_info.h"

#include <kclass/kstreams.h>

using namespace kstream;
using namespace std;

class JournalInfo;
//******************************************************************//

class JournalInfo : public journal_info_t, public ISerializable
{
  //
  // type definitions
  //
  public:

  //
  // methods
  //
  public:

    JournalInfo () 
     : journal_info_t ()   {
      
    } // JournalInfo
    
    JournalInfo (const JournalInfo& right) 
     : journal_info_t (right)
    {
      
    } // JournalInfo
    
    JournalInfo (const journal_info_t& right) 
     : journal_info_t (right)
    {
      
    } // JournalInfo
    
    virtual ~JournalInfo () 
    {
    
    } // ~JournalInfo
    
    virtual int sizeofObject (IDataType& stream) const
    {
        int sizeofObject = 0;
      
        sizeofObject += stream.sizeofInt ();             // m_type
        sizeofObject += kstream::sizeofUInt64 (stream);  // m_systemSize
        sizeofObject += kstream::sizeofUInt64 (stream);  // m_size
        sizeofObject += kstream::sizeofUInt64 (stream);  // m_freeSize
      
        return sizeofObject;
    } // sizeObject
    
    virtual bool readObject (IObjectInputStream& stream)
    {
        m_type = static_cast <JournalType::journal_type_t> (stream.readInt ());
        if ((JournalType::TypeMin >= m_type || JournalType::TypeMax <= m_type))
        {
            m_type = JournalType::Unknown;
            return false;
        }
        
        m_systemSize = readUInt64 (stream);
        m_size       = readUInt64 (stream);
        m_freeSize   = readUInt64 (stream);
        
        return true;
    } // readObject
    
    virtual bool writeObject (IObjectOutputStream& stream) const
    {
        stream.writeInt (m_type);
        writeUInt64 (stream, m_systemSize);
        writeUInt64 (stream, m_size);
        writeUInt64 (stream, m_freeSize);
      
        return true;
    } // writeObject

  //
  // data
  //
  public:
  protected:
  private:
}; // JournalInfo

#endif // _UD_JOURNAL_INFO_H_

