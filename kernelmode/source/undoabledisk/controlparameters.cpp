
#include "controlparameters.h"

#define DEFAULT_ADMIN_AREA_LENGTH     512
#define CTRL_PARAMS_VERSION           0x10005000
#define DEFAULT_TRIAL_COUNTER         3

ControlParameters::ControlParameters ()
    : ctrl_params_t (static_cast<unsigned __int64> (-1)),
      m_no_check_install_time (true),
      m_sygn (Signature::Value)
{

} // ControlParameters

ControlParameters::ControlParameters (unsigned __int64 installTime) 
    : ctrl_params_t (installTime),
      m_no_check_install_time (false),
      m_sygn (Signature::Value)
{
    
} // ControlParameters

ControlParameters::ControlParameters (const ControlParameters& right) 
    : ctrl_params_t (right),
      m_no_check_install_time (right.m_no_check_install_time),
      m_sygn (right.m_sygn)
{
    
} // ControlParameters

ControlParameters::~ControlParameters () 
{

} // ~ControlParameters

ControlParameters& ControlParameters::operator= (const ControlParameters& right)
{
    if (this != &right)
        ControlParameters (right).swap (*this);
    return *this;
} // operator=

int ControlParameters::sizeofObject (IDataType& stream) const
{
    return (
          stream.sizeofUInt ()  // m_sygn
        + stream.sizeofUInt ()  // m_version  
        + sizeofUInt64 (stream) // m_installTime
        + stream.sizeofInt ()   // m_mode
        + stream.sizeofInt ()   // m_startAction
#ifdef __JOURNAL_HISTORY__
		+ stream.sizeofULong()	// m_historyCounter
		+ stream.sizeofULong()	// m_historySystemSize
#endif
        + stream.sizeofULong () // m_passiveCounter
        + stream.sizeofUCharArray (PASSWORD_HASH_LENGTH) // m_passwordHash [PASSWORD_HASH_LENGTH];
        + stream.sizeofULong () // m_sizeofAdminArea  
        + stream.sizeofULong () // m_trial_counter  
        + stream.sizeofInt ()   // m_state
        + stream.sizeofInt ()   // m_state_error;
    );
} // sizeObject
   
bool ControlParameters::readObject (IObjectInputStream& stream)
{
    m_sygn = static_cast <Signature::signature_t> (stream.readUInt ());
    if (Signature::Value != m_sygn)
    {
        m_sygn = Signature::Value;
        return false;
    }  

    m_version = stream.readUInt ();
    if (CTRL_PARAMS_VERSION != m_version)
    {
        m_version = CTRL_PARAMS_VERSION;
        return false;
    }  

    unsigned __int64 installTime = readInt64 (stream);
    if (false == m_no_check_install_time && m_installTime != installTime)
        return false;

    m_mode = static_cast <Mode::mode_t> (stream.readInt ());
    if ((Mode::ModeMin >= m_mode || Mode::ModeMax <= m_mode))
    {
        m_mode = Mode::Passive;
        return false;
    }
    
    m_startAction = static_cast <Action::action_t> (stream.readInt ());
    if ((Action::ActionMin >= m_startAction && Action::ActionMax <= m_startAction))
    {
        m_startAction = Action::Rollback;
        return false;
    }
#ifdef __JOURNAL_HISTORY__
	m_historyCounter  = stream.readULong ();
	m_historySystemSize = stream.readULong ();
#endif
    m_passiveCounter  = stream.readULong ();
    stream.readUChar (m_passwordHash, PASSWORD_HASH_LENGTH);
    m_sizeofAdminArea = stream.readULong ();
    m_trial_counter   = stream.readULong ();
    
    m_state = static_cast <State::state_t> (stream.readInt ());
    if ((State::state_min >= m_state || State::state_max <= m_state))
        m_state = State::loaded;
        
    m_state_error = static_cast <State::state_error_t> (stream.readInt ());
    if ((State::state_err_min >= m_state_error || State::state_err_max <= m_state_error))
        m_state_error = State::err_success;    
    
    return true;
} // readObject
   
bool ControlParameters::writeObject (IObjectOutputStream& stream) const
{
    stream.writeUInt (m_sygn);
    stream.writeUInt (m_version);
    writeUInt64 (stream, m_installTime);
    stream.writeInt (m_mode);
    stream.writeInt (m_startAction);
#ifdef __JOURNAL_HISTORY__
	stream.writeULong (m_historyCounter);
	stream.writeULong (m_historySystemSize);
#endif
    stream.writeULong (m_passiveCounter);
    stream.writeUChar (m_passwordHash, PASSWORD_HASH_LENGTH);
    stream.writeULong (static_cast <unsigned long> (m_sizeofAdminArea));
    stream.writeULong (static_cast <unsigned long> (m_trial_counter));
    stream.writeInt (m_state);
    stream.writeInt (m_state_error);
    return true;
} // writeObject
   
bool ControlParameters::compare (const ControlParameters& right)
{
    if (m_sygn != right.m_sygn)
        return false;
        
    if (m_no_check_install_time != right.m_no_check_install_time)    
        return false;

    return ctrl_params_t::compare (right);
} // compare

void ControlParameters::swap (ControlParameters& right)
{
    ctrl_params_t::swap (right);

    Signature::signature_t   sygn                  = m_sygn;
    bool                     no_check_install_time = m_no_check_install_time;

    //
    //
    //
    m_sygn                  = right.m_sygn;
    m_no_check_install_time = right.m_no_check_install_time;

    //
    //
    //
    right.m_sygn                  = sygn;
    right.m_no_check_install_time = no_check_install_time;
} // swap
