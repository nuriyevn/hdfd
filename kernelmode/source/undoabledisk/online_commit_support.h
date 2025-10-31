
#ifndef _ud_online_commit_support_h_
 #define _ud_online_commit_support_h_

//******************************************************************//

namespace online_commit
{
    /** struct state
     *  содержит список состояний операции online commit.
     */
    struct state
    {
        enum s
        {
            state_min        = -1,
            not_started      = 0,       ///< операция не запущена 
            started          = 1,       ///< операция выполняется 
            finished_success,           ///< операция успешно завершена 
            finished_error,             ///< операция завершена с ошибкой 
            state_max
        };
    }; 
    
    typedef state::s state_t;           ///< синоним для списка состояний 
} // namespace online_commit

#endif // _ud_online_commit_support_h_

