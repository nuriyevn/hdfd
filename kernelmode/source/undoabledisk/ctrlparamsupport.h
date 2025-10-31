//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ctrlparamsupport.h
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

#ifndef _KERNEL_MODE_CONTROL_PARAMETERS_SUPPORT_H_
 #define _KERNEL_MODE_CONTROL_PARAMETERS_SUPPORT_H_

#include <stddef.h>

#include "ctrl_params.h"

class CtrlParamSupport;
//******************************************************************//

class CtrlParamSupport
{
  //
  // type definitions
  //
  public:
  protected:
  private:


  //
  // methods
  //
  public:

   static   const char* decodeMode (ctrl_params_t::Mode::mode_t mode);
   static   const char* decodeAction (ctrl_params_t::Action::action_t action);

  protected:
  private:
            CtrlParamSupport () {};
           ~CtrlParamSupport () {};
            CtrlParamSupport (const CtrlParamSupport& right);
            CtrlParamSupport& operator= (const CtrlParamSupport& /*right*/) { return *this; };
            
  //
  // data
  //
  public:
  protected:
  private:
}; // CtrlParamSupport


#endif // _KERNEL_MODE_CONTROL_PARAMETERS_SUPPORT_H_



