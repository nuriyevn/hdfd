//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     ctrlparamsupport.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:13:33 2004
//  
// Revision History:
//  
////

#if (_USER_MODE_ || _CONSOLE || _WINDOWS)
 #include <new.h>
#else
 #include <kclass/kmemory.h>  
#endif

#include "ctrlparamsupport.h"

const char* CtrlParamSupport::decodeMode (ctrl_params_t::Mode::mode_t m)
{ 
  static const char* mode [] = 
  {
    "Passive",
    "Active",
    "Unknown"
  };
  
  return ((ctrl_params_t::Mode::ModeMax <= m) || (ctrl_params_t::Mode::ModeMin >= m)) ? mode [2] : mode [m];
} // decodeMode

const char* CtrlParamSupport::decodeAction (ctrl_params_t::Action::action_t a)
{
  static const char* action [] =
  {
    "Continue",
    "Rollback",
    "Commit",
    "PassiveProcessing",
    "OnceCommit",
    "OnceContinue",
#ifdef __JOURNAL_HISTORY__
	"ContinueHistory",
	"RollbackToHistory",
	"CommitAllHistory",
#endif
    "Unknown"
  };
        
  return ((ctrl_params_t::Action::ActionMax <= a) || (ctrl_params_t::Action::ActionMin >= a)) ? action [4] : action [a];
} // decodeAction


