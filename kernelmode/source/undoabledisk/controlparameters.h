//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     controlparameters.h
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:13:34 2004
//  
// Revision History:
//  
////

#ifndef _KERNEL_MODE_UD_CONTROL_PARAMETERS_H_
 #define _KERNEL_MODE_UD_CONTROL_PARAMETERS_H_

#include <kclass/kstreams.h>

#include "ctrl_params.h"

using namespace kstream;

class ControlParameters;
//******************************************************************//

class ControlParameters : public ctrl_params_t, public ISerializable
{
  //
  // type definitions
  //
  public:
   struct Signature
   {
       enum s
       { 
           Value = 0x55aa55aa
       };
       
       typedef s signature_t;
   };

  //
  // methods
  //
  public:

   explicit ControlParameters (); // no_check_install_time = true
   explicit ControlParameters (unsigned __int64 installTime);
   ControlParameters (const ControlParameters& right);

   virtual ~ControlParameters ();

   virtual ControlParameters& operator= (const ControlParameters& right);
   
   virtual int sizeofObject (IDataType& stream) const;
   virtual bool readObject (IObjectInputStream& stream);
   virtual bool writeObject (IObjectOutputStream& stream) const;
   
   virtual bool compare (const ControlParameters& right);
   
  protected: 
    void swap (ControlParameters& right);
   
  //
  // data
  //
  public:
   bool                     m_no_check_install_time;
   Signature::signature_t   m_sygn;
   
  protected:
  private:
}; // ControlParameters

#endif // _KERNEL_MODE_UD_CONTROL_PARAMETERS_H_

