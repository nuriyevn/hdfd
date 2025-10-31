
#ifndef _kernel_mode_ud_cntrl_params_h_
 #define _kernel_mode_ud_cntrl_params_h_

class ctrl_params_t;
//******************************************************************//

/** class ctrl_params_t
 *  содержит настройки и текущее состояние драйвера защиты.
 */
class ctrl_params_t
{
  //
  // type definitions
  //
  public:
  
    /** \def PASSWORD_HASH_LENGTH
     *  длина хеш-кода пароля администратора.
     */
    #define PASSWORD_HASH_LENGTH          64
   
    /** struct State
     *  содержит список состояний драйвера защиты и коды ошибок инициализации.
     */
    struct State
    {
        enum s
        {
            state_min    = -1,
            loaded       = 0,   ///< драйвер загружен, инициализация журнала не завершена
            in_work      = 1,   ///< драйвер загружен, журнал инициализирован
            error,              ///< драйвер загружен, журнал инициализировать не удалось 
            state_max
        };

        enum e
        {
            state_err_min                = -5,
            err_journal_not_ready        = -4,  ///< ошибка создания журнала
            err_init_timeout             = -3,  ///< истекло вермя ожидания инициализации томов, журнал не инициализирован
            err_bad_journal_size         = -2,  ///< неверный размер журнала, журнал не инициализирован
            err_no_control_block         = -1,  ///< ошибка чтения управляющего блока, журнал не инициализирован
            err_success                  = 0,   ///< инициализация драйвера защиты выполнена успешно
            state_err_max
        };

        typedef s state_t;
        typedef e state_error_t;
    };
   
    /** struct Mode
     *  содержит список состояний защиты данных.
     */
    struct Mode
    {
        enum m
        {
            ModeMin = -1,
            Passive = 0,        ///< защита данных выключена
            Active,             ///< защита данных включена
            ModeMax
        };

        typedef m mode_t;
    };
   
    /** struct Action
     *  содержит список действий, выполняемых драйвером защиты при старте ОС.
     */
    struct Action
    {
        enum a
        {
            ActionMin  = -1,
            Continue   = 0,         ///< продложить сессию, начатую до перезагрузки ОС
            Rollback,               ///< откатить изменения, сделанные до перезагрузки
            Commit,                 ///< перенести все изменения на защищаемый том
            PassiveProcessing,      ///< стартовать в режиме отключения защиты данных (количество рестартов в таком режиме задается счетчиком)
            OnceCommit,             ///< перенести все изменения на защищаемый том и переключить режим старта на Rollback
            OnceContinue,           ///< продложить сессию, начатую до перезагрузки ОС, и переключить режим старта на Rollback
#ifdef __JOURNAL_HISTORY__
			ContinueHistory,		///< стартовать в режиме накопления защиты (количество рестартов в таком режиме задается счетчиком)
			RollbackToHistory,      ///< откатить изменения, до заданной истории
			CommitAllHistory,		///< перенести все изменения на защищаемый том
#endif
            ActionMax
        };

        typedef a action_t;
    };

  //
  // methods
  //
  public:

    explicit ctrl_params_t (unsigned __int64 installTime);
    ctrl_params_t (const ctrl_params_t& right);

    virtual ~ctrl_params_t ();

    virtual ctrl_params_t& operator= (const ctrl_params_t& right);
   
    virtual bool compare (const ctrl_params_t& right);
   
  protected: 
    void swap (ctrl_params_t& right);
   
  //
  // data
  //
  public:
   unsigned int             m_version;                                  ///< версия управляющего блока
   unsigned __int64         m_installTime;                              ///< время инсталяции драйвера (время первого старта драйвера после инсталяции)
   Mode::mode_t             m_mode;                                     ///< текущий режим защиты данных
   Action::action_t         m_startAction;                              ///< тип действия, которое необходимо выполнить при старте ОС
#ifdef __JOURNAL_HISTORY__
   unsigned long			m_historyCounter;							///< счетчик стартов в режиме ведения историй(накопления) для журналов
   unsigned long			m_historySystemSize;						///< количество доступных историй(накоплений) для журналов
#endif
   unsigned long            m_passiveCounter;                           ///< счетчик стартов в режиме отключения защиты данных
   unsigned char            m_passwordHash [PASSWORD_HASH_LENGTH];      ///< хеш-код пароля администратора
   size_t                   m_sizeofAdminArea;                          ///< размер скрытой области данных администратора
   
   size_t                   m_trial_counter;                            ///< количество стартов драйвера защиты в активированном режиме защиты данных до регистрации ПО
   
   State::state_t           m_state;                                    ///< текущее состояние загрузки драйвера защиты
   State::state_error_t     m_state_error;                              ///< код ошибки загрузки драйвера защиты
   
  protected:
  private:
}; // ctrl_params_t

#endif // _kernel_mode_ud_cntrl_params_h_

