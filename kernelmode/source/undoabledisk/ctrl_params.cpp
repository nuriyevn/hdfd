
#if (_USER_MODE_ || _CONSOLE || _WINDOWS || _WINDLL)
 #include <stddef.h>
 #include <memory.h>
 #include <string.h>
#else
 #include <kclass/kbase.h>
#endif

#include "ctrl_params.h"

#define DEFAULT_ADMIN_AREA_LENGTH     512
#define CTRL_PARAMS_VERSION           0x10005000
#define DEFAULT_TRIAL_COUNTER         10

ctrl_params_t::ctrl_params_t (unsigned __int64 installTime) 
    : m_version (CTRL_PARAMS_VERSION),
      m_installTime (installTime),
      m_mode (Mode::Passive), 
      m_startAction (Action::Rollback),
#ifdef __JOURNAL_HISTORY__
	  m_historyCounter (1),
	  m_historySystemSize (1),
#endif
      m_passiveCounter (0),
      m_sizeofAdminArea (DEFAULT_ADMIN_AREA_LENGTH),
      m_trial_counter (DEFAULT_TRIAL_COUNTER),
      m_state (State::loaded),
      m_state_error (State::err_success)
{
    memset (m_passwordHash, 0, sizeof (m_passwordHash));
} // ctrl_params_t

ctrl_params_t::ctrl_params_t (const ctrl_params_t& right) 
    : m_version (right.m_version),
      m_installTime (right.m_installTime),
      m_mode (right.m_mode), 
      m_startAction (right.m_startAction),
#ifdef __JOURNAL_HISTORY__
	  m_historyCounter (right.m_historyCounter),
	  m_historySystemSize (right.m_historySystemSize),
#endif
      m_passiveCounter (right.m_passiveCounter),
      m_sizeofAdminArea (right.m_sizeofAdminArea),
      m_trial_counter (right.m_trial_counter),
      m_state (right.m_state),
      m_state_error (right.m_state_error)
{
    memmove (m_passwordHash, right.m_passwordHash, sizeof (m_passwordHash));
} // ctrl_params_t

ctrl_params_t::~ctrl_params_t () 
{

} // ~ctrl_params_t

ctrl_params_t& ctrl_params_t::operator= (const ctrl_params_t& right)
{
    if (this != &right)
        ctrl_params_t (right).swap (*this);
    return *this;
} // operator=

bool ctrl_params_t::compare (const ctrl_params_t& right)
{
    if (m_version != right.m_version)
        return false;

    if (m_installTime != right.m_installTime)
        return false;
    
    if (m_mode != right.m_mode)
        return false;  
      
    if (m_startAction != right.m_startAction)
        return false;
      
    if (m_startAction != right.m_startAction)
        return false;
#ifdef __JOURNAL_HISTORY__
	if (m_historyCounter != right.m_historyCounter)
		return false;

	if (m_historySystemSize != right.m_historySystemSize)
		return false;
#endif      
    if (m_passiveCounter != right.m_passiveCounter)
        return false;
    
    if (m_sizeofAdminArea != right.m_sizeofAdminArea)
        return false;  

    if (m_trial_counter != right.m_trial_counter)
        return false;  
          
    if (m_state != right.m_state)
        return false;  
        
    if (m_state_error != right.m_state_error)
        return false;      
          
    return true;
} // compare

void ctrl_params_t::swap (ctrl_params_t& right)
{
    unsigned int             version         = m_version;
    unsigned __int64         installTime     = m_installTime;
    Mode::mode_t             mode            = m_mode;
    Action::action_t         startAction     = m_startAction;
#ifdef __JOURNAL_HISTORY__
	unsigned long			 historyCounter    = m_historyCounter;
	unsigned long			 historySystemSize = m_historySystemSize;
#endif
	unsigned long            passiveCounter  = m_passiveCounter;

    unsigned char            passwordHash [PASSWORD_HASH_LENGTH];
    
    size_t                   sizeofAdminArea = m_sizeofAdminArea;
    size_t                   trial_counter   = m_trial_counter;

    State::state_t           state           = m_state;
    State::state_error_t     state_error     = m_state_error;

    memmove (passwordHash, m_passwordHash, sizeof (m_passwordHash));

    //
    //
    //
    m_version               = right.m_version;  
    m_installTime           = right.m_installTime;
    m_mode                  = right.m_mode;
    m_startAction           = right.m_startAction;
#ifdef __JOURNAL_HISTORY__
	m_historyCounter		= right.m_historyCounter;
	m_historySystemSize		= right.m_historySystemSize;
#endif
    m_passiveCounter        = right.m_passiveCounter;

    memmove (m_passwordHash, right.m_passwordHash, sizeof (m_passwordHash));
    
    m_sizeofAdminArea       = right.m_sizeofAdminArea;
    m_trial_counter         = right.m_trial_counter;

    m_state                 = right.m_state;
    m_state_error           = right.m_state_error;

    //
    //
    //
    right.m_version         = version;  
    right.m_installTime     = installTime;
    right.m_mode            = mode;
    right.m_startAction     = startAction;
#ifdef __JOURNAL_HISTORY__
	right.m_historyCounter  = historyCounter;
	right.m_historySystemSize = historySystemSize;
#endif
    right.m_passiveCounter  = passiveCounter;

    memmove (right.m_passwordHash, passwordHash, sizeof (right.m_passwordHash));
    
    right.m_sizeofAdminArea = sizeofAdminArea;
    right.m_trial_counter   = trial_counter;
    
    right.m_state           = state;
    right.m_state_error     = state_error;
} // swap