
#ifndef _undoable_disk_control_api_v2_h_
 #define _undoable_disk_control_api_v2_h_

#include <stdio.h>
#include <string>
#include <list>
#include <hash_map>

#include "udiskcontrolstub.h"

#include "auth_info.h"
#include "ctrl_params.h"
#include "volume_pair.h"
#include "guard_pair.h"
#include "journal_info.h"
#include "online_commit_support.h"

/** \typedef stdext::hash_map <std::string, std::string>   volume_device_names_t
 *  синоним типа для представления ассоциативного массива, содержащего имена и линки томов.
 */
typedef stdext::hash_map <std::string, std::string>   volume_device_names_t;

/** \typedef std::list<std::string>  list_of_strings;
 *  синоним типа для представления списка строк.
 */
typedef std::list<std::string>                        list_of_strings;

extern "C" {

/**
 * Позволяет получить текущий режим защиты данных для заданного защищаемого тома.
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param rMode - ссылка на переменную принимающую текущий режим защиты данных.
 * @param safe_volume - имя защищаемого тома (в случае single volume версии драйвера не используется).
 * @return true в случае успешного выполнения метода, иначе false.
 */
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE     
UDC_GetCurrentMode_v2 (
    HANDLE_UDC handle, 
    ctrl_params_t::Mode::mode_t& rMode, 
    const char* safe_volume
    );

/**
 * Позволяет получить режим защиты данных для заданного защищаемого тома, 
 * запланированный на установку при рестарте ОС.
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param rMode - ссылка на переменную принимающую запланированный режим защиты данных.
 * @param safe_volume - имя защищаемого тома (в случае single volume версии драйвера не используется).
 * @return true в случае успешного выполнения метода, иначе false.
 */    
UDC_DLL_EXPORT 
bool            
UDC_CALL_TYPE     
UDC_GetMode_v2 (
    HANDLE_UDC handle, 
    ctrl_params_t::Mode::mode_t& rMode, 
    const char* safe_volume
    );

/**
 * Позволяет получить тип действия для заданного защищаемого тома, 
 * запланированный на выполнение при старте ОС.
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param rAction - ссылка на переменную принимающую запланированный тип действия.
 * @param safe_volume - имя защищаемого тома (в случае single volume версии драйвера не используется).
 * @return true в случае успешного выполнения метода, иначе false.
 */    
UDC_DLL_EXPORT 
bool            
UDC_CALL_TYPE     
UDC_GetStartAction_v2 (
    HANDLE_UDC handle, 
    ctrl_params_t::Action::action_t& rAction, 
    const char* safe_volume
    );

/**
 * Позволяет получить количество оставшихся стартов ОС в режиме отключения защиты для заданного защищаемого тома.
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param rCounter - ссылка на переменную принимающую количество оставшихся стартов ОС в режиме отключения защиты.
 * @param safe_volume - имя защищаемого тома (в случае single volume версии драйвера не используется).
 * @return true в случае успешного выполнения метода, иначе false.
 */  
UDC_DLL_EXPORT 
bool            
UDC_CALL_TYPE     
UDC_GetPassiveCounter_v2 (
    HANDLE_UDC handle, 
    unsigned long& rCounter, 
    const char* safe_volume
    );

/**
 * Позволяет получить размер скрытой области данных администратора для заданного защищаемого тома.
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param rSize - ссылка на переменную принимающую размер скрытой области данных администратора.
 * @param safe_volume - имя защищаемого тома (в случае single volume версии драйвера не используется).
 * @return true в случае успешного выполнения метода, иначе false.
 */      
UDC_DLL_EXPORT 
bool            
UDC_CALL_TYPE     
UDC_GetSizeAdminArea_v2 (
    HANDLE_UDC handle, 
    unsigned long& rSize, 
    const char* safe_volume
    );

//@}

/** @name Getters of journal information
 *  Функции получения информации о журналах и журнальных томах.
 */
//@{

/**
 * Позволяет получить информацию о защищаемом и журнальном томах.
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param volumeInfo - ссылка на переменную принимающую информацию о томах.
 * @param safe_volume - имя защищаемого тома (в случае single volume версии драйвера не используется).
 * @return true в случае успешного выполнения метода, иначе false.
 */      
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE     
UDC_GetVolumeInfo_v2 (
    HANDLE_UDC handle, 
    volume_pair_t** volumeInfo, 
    const char* safe_volume
    );

/**
 * Освобождает память, выделенную в процессе успешного исполнения функции UDC_GetVolumeInfo_v2.
 * @param volumeInfo - переменная, содержащая указатель на объект типа volume_pair_t.
 */      
UDC_DLL_EXPORT 
void 
UDC_CALL_TYPE 
UDC_FreeVolumeInfo_v2 (
    volume_pair_t* volumeInfo
    );

/**
 * Позволяет получить информацию о дисках, на которых расположены защищаемый и журнальный тома.
 * Данный метод используется только для single volume версии драйвера.
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param guardInfo - ссылка на переменную принимающую информацию о дисках.
 * @param safe_volume - имя защищаемого тома (в случае single volume версии драйвера не используется).
 * @return true в случае успешного выполнения метода, иначе false.
 */      
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE     
UDC_GetGuardInfo_v2 (
    HANDLE_UDC handle, 
    guard_pair_t** guardInfo,
    const char* safe_volume
    );
    
/**
 * Освобождает память, выделенную в процессе успешного исполнения функции UDC_GetGuardInfo_v2.
 * @param guardInfo - переменная, содержащая указатель на объект типа guard_pair_t.
 */      
UDC_DLL_EXPORT 
void 
UDC_CALL_TYPE 
UDC_FreeGuardInfo_v2 (
    guard_pair_t* guardInfo
    );

/**
 * Позволяет получить информацию о состоянии журнала.
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param journalInfo - ссылка на переменную принимающую информацию о состоянии журнала.
 * @param safe_volume - имя защищаемого тома (в случае single volume версии драйвера не используется).
 * @return true в случае успешного выполнения метода, иначе false.
 */       
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE     
UDC_GetJournalInfo_v2 (
    HANDLE_UDC handle, 
    journal_info_t** journalInfo, 
    const char* safe_volume
    );

/**
 * Освобождает память, выделенную в процессе успешного исполнения функции UDC_GetJournalInfo_v2.
 * @param journalInfo - переменная, содержащая указатель на объект типа journal_info_t.
 */      
UDC_DLL_EXPORT 
void 
UDC_CALL_TYPE 
UDC_FreeJournalInfo_v2 (
    journal_info_t* journalInfo
    );
    
//@}

/** @name Getters of trial information
 *  Функции получения информации о состоянии лицензии.
 */
//@{

/**
 * Позволяет получить информацию о состоянии счетчика стартов драйвера защиты 
 * в активированном режиме защиты данных до регистрации ПО.
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param trial_counter - ссылка на переменную принимающую информацию о состоянии счетчика.
 * @param safe_volume - имя защищаемого тома (в случае single volume версии драйвера не используется).
 * @return true в случае успешного выполнения метода, иначе false.
 */ 
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE     
UDC_GetTrialCounter_v2 (
    HANDLE_UDC handle, 
    unsigned long& trial_counter, 
    const char* safe_volume
    );

/**
 * Позволяет получить информацию о состоянии лицензии ПО.
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param is_license_valid - ссылка на переменную принимающую информацию о статусе лицензии:
 *  - true - лицензия валидна;
 *  - false - лицензия невалидна или отсутствует.
 * @param safe_volume - имя защищаемого тома (в случае single volume версии драйвера не используется).
 * @return true в случае успешного выполнения метода, иначе false.
 */ 
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE     
UDC_IsLicenseValid_v2 (
    HANDLE_UDC handle, 
    bool& is_license_valid, 
    const char* safe_volume
    );
    
//@}

/** @name Getters of control block
 *  Функции получения управляющего блока драйвера защиты.
 */
//@{

/**
 * Позволяет получить управляющий блок драйвера защиты.
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param params - ссылка на переменную принимающую управляющий блок.
 * @param safe_volume - имя защищаемого тома (в случае single volume версии драйвера не используется).
 * @return true в случае успешного выполнения метода, иначе false.
 */ 
UDC_DLL_EXPORT 
bool            
UDC_CALL_TYPE     
UDC_GetCtrlParams_v2 (
    HANDLE_UDC handle, 
    ctrl_params_t** params, 
    const char* safe_volume
    );

/**
 * Освобождает память, выделенную в процессе успешного исполнения функции UDC_GetCtrlParams_v2.
 * @param params - переменная, содержащая указатель на объект типа ctrl_params_t.
 */      
UDC_DLL_EXPORT 
void 
UDC_CALL_TYPE 
UDC_FreeCtrlParams_v2 (
    ctrl_params_t* params
);
    
//@}

/** @name Setters of state
 *  Функции изменения состояния драйвера защиты.
 */
//@{ 

/**
 * Позволяет установить режим работы драйвера защиты.
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param mode - режим работы драйвера защиты, заданный режим будет установлен при следующей перезагрузке ОС.
 * @param safe_volume - имя защищаемого тома (в случае single volume версии драйвера не используется).
 * @return true в случае успешного выполнения метода, иначе false.
 */ 
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE
UDC_SetMode_v2 (
    HANDLE_UDC handle, 
    ctrl_params_t::Mode::mode_t mode, 
    const char* safe_volume
    );

/**
 * Позволяет установить режим старта драйвера защиты.
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param action - режим старта драйвера защиты, заданный режим используется для 
 *      указания типа действия выполняемого при старте драйвера.
 * @param safe_volume - имя защищаемого тома (в случае single volume версии драйвера не используется).
 * @return true в случае успешного выполнения метода, иначе false.
 */    
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE
UDC_SetStartAction_v2 (
    HANDLE_UDC handle, 
    ctrl_params_t::Action::action_t action, 
    const char* safe_volume
    );
    
/**
 * Позволяет установить счетчик стартов в режиме отключения защиты данных 
 * (используется совместно с ctrl_params_t::Action = PassiveProcessing).
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param counter - количество стартов в режиме отключения защиты данных. 
 * @param safe_volume - имя защищаемого тома (в случае single volume версии драйвера не используется).
 * @return true в случае успешного выполнения метода, иначе false.
 */    
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE
UDC_SetPassiveCounter_v2 (
    HANDLE_UDC handle, 
    unsigned long counter, 
    const char* safe_volume
    );
    
/**
 * Позволяет установить размер скрытой области данных администратора. 
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param size - размер скрытой области данных администратора. 
 * @param safe_volume - имя защищаемого тома (в случае single volume версии драйвера не используется).
 * @return true в случае успешного выполнения метода, иначе false.
 */    
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE
UDC_SetSizeAdminArea_v2 (
    HANDLE_UDC handle, 
    unsigned long size, 
    const char* safe_volume
    );
    
//@}

/** @name Read/Write administrator data
 *  Функции чтения/записи данных в скрытую область администраторских данных.
 */
//@{ 

/**
 * Позволяет прочитать блок данных из скрытой области администратора. 
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param readData - указатель на буфер принимающий данные. 
 * @param size - размер буфера для чтения данных. 
 * @param safe_volume - имя защищаемого тома (в случае single volume версии драйвера не используется).
 * @return количество прочитанных данных.
 */
UDC_DLL_EXPORT 
unsigned long
UDC_CALL_TYPE
UDC_ReadAdminArea_v2 (
    HANDLE_UDC handle, 
    void* readData, 
    unsigned long size, 
    const char* safe_volume
    );
    
/**
 * Позволяет записать блок данных в скрытую область администратора. 
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param writeData - указатель на буфер данных для записи. 
 * @param size - размер буфера для записи данных. 
 * @param safe_volume - имя защищаемого тома (в случае single volume версии драйвера не используется).
 * @return количество записанных данных.
 */
UDC_DLL_EXPORT 
unsigned long
UDC_CALL_TYPE
UDC_WriteAdminArea_v2 (
    HANDLE_UDC handle, 
    void* writeData, 
    unsigned long size, 
    const char* safe_volume
    );
    
//@}

/** @name Authentification methods
 *  Функции авторизации/аутентификации.
 */
//@{ 

/**
 * Устанавливает пароль, используемый для подтверждения привелегий клиента.
 * Пароль связывается с объектом HANDLE_UDC, переданным в вызове и действует до удаления данного объекта.
 * Данный вызов нужно сделать один раз после создания объекта HANDLE_UDC и до вызова любых методов,
 * меняющих состояние драйвера.
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param info - ссылка на объект, содержащий пароль. 
 * @return true в случае успешного выполнения метода, иначе false.
 */
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE
UDC_SetAuthenticationInfo_v2 (
    HANDLE_UDC handle, 
    const auth_info_t& info
    );
    
/**
 * Позволяет изменить пароль, используемый для подтверждения привелегий клиента.
 * До вызова данного метода необходимо установить текущий пароль вызовом метода UDC_SetAuthenticationInfo.
 * После успешного изменения пароля необходимо повторно вызвать UDC_SetAuthenticationInfo с новым паролем.
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param password - ссылка на строку с паролем. 
 * @param safe_volume - имя защищаемого тома (в случае single volume версии драйвера не используется).
 * @return true в случае успешного выполнения метода, иначе false.
 */
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE
UDC_ChangePassword_v2 (
    HANDLE_UDC handle, 
    const char* password, 
    const char* safe_volume
    );
    
//@}

/** @name Getter/Setter license
 *  Функции установки/запроса лицензии.
 */
//@{ 

/**
 * Позволяет сохранить лицензию в реестре, в параметрах драйвера.
 * @param license - ссылка на строку с лицензией.
 * @return true в случае успешного выполнения метода, иначе false.
 */
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE
UDC_SetLicense_v2 (
    const char* license
    );
    
/**
 * Позволяет получить лицензию из реестра, из параметров драйвера.
 * @param license - ссылка на строку принимающую лицензию.
 * @return true в случае успешного выполнения метода, иначе false.
 */
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE
UDC_GetLicense_v2 (
    std::string** license
    );


/**
 * Освобождает память, выделенную в процессе успешного исполнения функции выделяющих память под объект типа std::string.
 * @param str - переменная, содержащая указатель на объект типа std::string.
 */   
UDC_DLL_EXPORT 
void 
UDC_CALL_TYPE 
UDC_FreeString_v2 (
    std::string* str
);

/**
 * Позволяет сохранить идентификатор пользователя в реестре, в параметрах драйвера.
 * @param user_id - ссылка на строку с идентификатором пользователя.
 * @param timestamp - время изменения идентификатора пользователя.
 * @return true в случае успешного выполнения метода, иначе false.
 */
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE
UDC_SetUserId_v2 (
    const char* user_id,
    unsigned __int64& timestamp
    );
    
/**
 * Позволяет получить идентификатор пользователя из реестра, из параметров драйвера.
 * @param user_id - ссылка на строку с идентификатором пользователя.
 * @param timestamp - время изменения идентификатора пользователя.
 * @return true в случае успешного выполнения метода, иначе false; для освобождения памяти, выделенной под user_id, необходимо воспользоваться функцией UDC_FreeString_v2.
 */
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE
UDC_GetUserId_v2 (
    std::string** user_id,
    unsigned __int64& timestamp
    );
    
//@}

/** @name Installation filter
 *  Функции инсталяции фильтра.
 */
//@{ 

/**
 * Выполняет установку многотомного (multi volume) драйвера защиты.
 * После инсталяции драйвера необходимо настроить защищаемые тома, 
 * посредством вызова метода UDC_ProtectNewVolume.
 * @param infFilePath - путь до inf-файла для установки драйвера.
 * @return true в случае успешного выполнения метода, иначе false.
 */
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE
UDC_SimpleInstallFilter_v2 (
    const char* infFilePath
    );

/**
 * Выполняет установку однотомного (single volume) драйвера защиты.
 * @param infFilePath - путь до inf-файла для установки драйвера.
 * @param _safeVolume - имя защищаемого тома; возможны следующие варианты задания имени тома:
 *          - C:
 *          - \\Device\\Harddisk0\\Partition1
 *          - \\Device\\HarddiskVolume1
 * @param _journalVolume - имя тома, на котором располагается журнал 
 *          (имя задается в таком же виде как и имя защищаемого тома).
 *          Данный параметр не может совпадать с именем защищаемого тома 
 *          и задается для следующих типов журналов:
 *          - journal_type_t::Mirror
 *          - journal_type_t::Limited
 *          - journal_type_t::Mirror_v1
 *          - journal_type_t::Limited_v1
 * @param _safeDisk - имя диска, на котором расположен защищаемый том.
 *          Данный параметр позволяет включить защиту диска от удаления или переразметки тома
 *          (работает только для single volume драйвера).
 *          Имя диска задается в следующем формате:
 *          - \\Device\\Harddisk0\\Partition0
 *          - \\Device\\Harddisk0\\DR0
 * @param _journalDisk - имя диска, на котором расположен журнальный том.
 *          Данный параметр позволяет включить защиту диска от удаления или переразметки тома
 *          (работает только для single volume драйвера).
 *          Параметр не может совпадаеть с именем защищаемого диска, передаваемом в параметре _safeDisk. 
 *          Формат задания имени диска совпадает с форматом имени, передаваемом в параметре _safeDisk.
 * @param journalType - тип создаваемого журнала, может принимать следующие значения:
 *          - 1 - journal_type_t::Mirror
 *          - 2 - journal_type_t::Limited
 *          - 3 - journal_type_t::Mirror_v1
 *          - 4 - journal_type_t::Limited_v1
 *          - 5 - journal_type_t::Limited_v2
 * @param journalSize - размер журнала. Для журналом типа Mirror размер журнала не задается,
 *          однако размер журнального тома при этом должен быть на 25% больше защищаемого тома. 
 *          Для остальных типов журналов размер журнала должен быть не менее 32 Мбайт. 
 * @param journal_file_name - имя файла журнала (без пути) для журнала типа journal_type_t::Limited_v2.
 *          Параметр опционален, если не задан, то используется имя файла журнала по умолчанию ("$udjour$.$$$").
 * @return true в случае успешного выполнения метода, иначе false.
 */    
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE
UDC_InstallFilter_v2 (
    const char* infFilePath, 
    const char* _safeVolume, 
    const char* _journalVolume, 
    const char* _safeDisk, 
    const char* _journalDisk, 
    const char* journalType, 
    const char* journalSize, 
    const char* journal_file_name
);

/**
 * Выполняет установку многотомного (multi volume) драйвера защиты.
 * После инсталяции драйвера необходимо настроить защищаемые тома, 
 * посредством вызова метода UDC_ProtectNewVolume.
 * @param infFilePath - путь до inf-файла для установки драйвера.
 * @param param - параметр командной строки "RUNDLL32.EXE SETUPAPI.DLL,InstallHinfSection DefaultInstall %param%":
 *          - 0     - System provided INF.
 *          - 128   - Set the default path of the installation to the location of the INF. This is the typical setting.
 *          - +0    - Never reboot the computer.
 *          - +1    - Reboot the computer in all cases.
 *          - +2    - Always ask the users if they want to reboot.
 *          - +3    - Reboot the computer if necessary without asking user for permission.
 *          - +4    - If a reboot of the computer is necessary, ask the user for permission before rebooting.
 * @return true в случае успешного выполнения метода, иначе false.
 */
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE
UDC_SimpleInstallFilterParam_v2 (
    const char* infFilePath,
    const char* param
    );

/**
 * Выполняет установку однотомного (single volume) драйвера защиты.
 * @param infFilePath - путь до inf-файла для установки драйвера.
 * @param _safeVolume - имя защищаемого тома; возможны следующие варианты задания имени тома:
 *          - C:
 *          - \\Device\\Harddisk0\\Partition1
 *          - \\Device\\HarddiskVolume1
 * @param _journalVolume - имя тома, на котором располагается журнал 
 *          (имя задается в таком же виде как и имя защищаемого тома).
 *          Данный параметр не может совпадать с именем защищаемого тома 
 *          и задается для следующих типов журналов:
 *          - journal_type_t::Mirror
 *          - journal_type_t::Limited
 *          - journal_type_t::Mirror_v1
 *          - journal_type_t::Limited_v1
 * @param _safeDisk - имя диска, на котором расположен защищаемый том.
 *          Данный параметр позволяет включить защиту диска от удаления или переразметки тома
 *          (работает только для single volume драйвера).
 *          Имя диска задается в следующем формате:
 *          - \\Device\\Harddisk0\\Partition0
 *          - \\Device\\Harddisk0\\DR0
 * @param _journalDisk - имя диска, на котором расположен журнальный том.
 *          Данный параметр позволяет включить защиту диска от удаления или переразметки тома
 *          (работает только для single volume драйвера).
 *          Параметр не может совпадаеть с именем защищаемого диска, передаваемом в параметре _safeDisk. 
 *          Формат задания имени диска совпадает с форматом имени, передаваемом в параметре _safeDisk.
 * @param journalType - тип создаваемого журнала, может принимать следующие значения:
 *          - 1 - journal_type_t::Mirror
 *          - 2 - journal_type_t::Limited
 *          - 3 - journal_type_t::Mirror_v1
 *          - 4 - journal_type_t::Limited_v1
 *          - 5 - journal_type_t::Limited_v2
 * @param journalSize - размер журнала. Для журналом типа Mirror размер журнала не задается,
 *          однако размер журнального тома при этом должен быть на 25% больше защищаемого тома. 
 *          Для остальных типов журналов размер журнала должен быть не менее 32 Мбайт. 
 * @param journal_file_name - имя файла журнала (без пути) для журнала типа journal_type_t::Limited_v2.
 *          Параметр опционален, если не задан, то используется имя файла журнала по умолчанию ("$udjour$.$$$").
 * @param param - параметр командной строки "RUNDLL32.EXE SETUPAPI.DLL,InstallHinfSection DefaultInstall %param%":
 *          - 0     - System provided INF.
 *          - 128   - Set the default path of the installation to the location of the INF. This is the typical setting.
 *          - +0    - Never reboot the computer.
 *          - +1    - Reboot the computer in all cases.
 *          - +2    - Always ask the users if they want to reboot.
 *          - +3    - Reboot the computer if necessary without asking user for permission.
 *          - +4    - If a reboot of the computer is necessary, ask the user for permission before rebooting.
 * @return true в случае успешного выполнения метода, иначе false.
 */    
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE
UDC_InstallFilterParam_v2 (
    const char* infFilePath, 
    const char* _safeVolume, 
    const char* _journalVolume, 
    const char* _safeDisk, 
    const char* _journalDisk, 
    const char* journalType, 
    const char* journalSize, 
    const char* journal_file_name,
    const char* param
);
    
//@}

/** @name Volume information
 *  Функции запроса информации о томах.
 */
//@{ 

/**
 * Возвращает мап, содержащий имена томов, существующих в системе.
 * Мап содержит пары строк ключ-значение, где:
 *          - ключ есть имя тома вида - "C:"
 *          - значение есть имя тома вида - "\\Device\\Harddisk0\\Partition1"
 * @param device_names - ссылка на мап для заполнения данными о томах.
 * @return количество найденных томов.
 */
UDC_DLL_EXPORT 
size_t
UDC_CALL_TYPE
UDC_GetVolumeDeviceNames_v2 (
    volume_device_names_t** device_names
    );

/**
 * Освобождает память, выделенную в процессе успешного исполнения функции UDC_GetVolumeDeviceNames_v2.
 * @param device_names - переменная, содержащая указатель на объект типа volume_device_names_t.
 */      
UDC_DLL_EXPORT 
void 
UDC_CALL_TYPE 
UDC_FreeVolumeDeviceNames_v2 (
    volume_device_names_t* device_names
);
    
/**
 * Возвращает мап, содержащий имена томов, существующих в системе. 
 * Информация запрашивается через драйвер защиты томов. Используется для получения 
 * списка томов пользователем не имеющим прав администратора.
 * Мап содержит пары строк ключ-значение, где:
 *          - ключ есть имя тома вида - "C:"
 *          - значение есть имя тома вида - "\\Device\\Harddisk0\\Partition1"
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param device_names - ссылка на мап для заполнения данными о томах.
 * @return количество найденных томов.
 */
UDC_DLL_EXPORT 
size_t
UDC_CALL_TYPE
UDC_GetVolumeDeviceNamesEx_v2 (
    HANDLE_UDC handle, 
    volume_device_names_t** device_names
    );
    
//@}

/** @name Disk information
 *  Функции получения идентификатора диска.
 */
//@{

/**
 * Возвращает идентификатор диска, которому принадлежит указанный том.
 * @param volume_name - имя тома в виде:
 *          - C:
 *          - \\Device\\Harddisk0\\Partition1
 * @param disk_id - строка принимающая идентификатор диска.
 * @return если функция выполнена успешно, то возвращается длина идентификатора диска, иначе - 0; для освобождения памяти, выделенной под disk_id, необходимо воспользоваться функцией UDC_FreeString_v2
 */ 
UDC_DLL_EXPORT
size_t
UDC_CALL_TYPE
UDC_GetDiskId_v2 (
    const char* volume_name, 
    std::string** disk_id
    );
    
/**
 * Возвращает идентификатор диска, на котором расположен указанный защищаемый том. 
 * Иденетификатор диска запрашивается у драйвера защиты, данный метод используется дл отладки.
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param disk_id_array - указатель на буфер данных принимающий идентификатор диска. 
 * @param disk_id_length - размер буфера для возвращения идентификатора диска. 
 * @param safe_volume - имя защищаемого тома (в случае single volume версии драйвера не используется).
 * @return если функция выполнена успешно, то возвращается длина идентификатра диска в байтах, иначе - 0.
 */
UDC_DLL_EXPORT 
unsigned long
UDC_CALL_TYPE
UDC_GetDiskIdEx_v2 (
    HANDLE_UDC handle, 
    unsigned char* disk_id_array, 
    unsigned long disk_id_length, 
    const char* safe_volume
    );
    
//@}

/** @name Online commit
 *  Функции предназначенные для выполнения и проверки статуса выполнения операции online commit.
 */
//@{ 

/**
 * Выполняет операцию online commit для заданного защищаемого тома и 
 * переводит режим защиты для данного тома в состояние Passive (выключает защиту данных).
 * Режим отключения защиты данных продолжает действовать до следующего рестарта ОС. 
 * На время выполнения операции все запросы к тому приостанавливаются.
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param safe_volume - имя защищаемого тома (в случае single volume версии драйвера не используется).
 * @return true если функция выполнена успешно, иначе - false.
 */
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE
UDC_OnLineCommit_v2 (
    HANDLE_UDC handle, 
    const char* safe_volume
    );
    
/**
 * Позволяет получить состояние операци online commit для заданного защищаемого тома.
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param state - ссылка на переменную принимающую состояние операции online commit, 
 *          возможны следующие варианты:
 *          - state_t::not_started - операция не стартована
 *          - state_t::started - операция выполняется
 *          - finished_success - операция завершена успешно
 *          - finished_error - операция завершена с ошибкой.
 * @param safe_volume - имя защищаемого тома (в случае single volume версии драйвера не используется).
 * @return true если функция выполнена успешно, иначе - false.
 */
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE
UDC_GetOnlineCommitStatus_v2 (
    HANDLE_UDC handle, 
    online_commit::state_t& state, 
    const char* safe_volume
    );

/**
 * Позволяет выполнить блокирующее ожидание окончания выполнения операци online commit 
 * для заданного защищаемого тома.
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param state - ссылка на переменную принимающую состояние операции online commit, 
 *          возможны следующие варианты:
 *          - state_t::not_started - операция не стартована
 *          - finished_success - операция завершена успешно
 *          - finished_error - операция завершена с ошибкой.
 * @param safe_volume - имя защищаемого тома (в случае single volume версии драйвера не используется).
 * @return true если функция выполнена успешно, иначе - false.
 */    
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE
UDC_WaitOnlineCommitFinished_v2 (
    HANDLE_UDC handle, 
    online_commit::state_t& state, 
    const char* safe_volume
    );
    
//@}

/** @name Get safe volume names
 *  Функции предназначенные для получения списка защищаемых томов.
 */
//@{

/**
 * Позволяет запросить у драйвера список защищаемых им томов.
 * @param handle - объект, созданный вызовом метода UDC_CreateObject.
 * @param volume_names - список защищаемых томов.
 * @return true если функция выполнена успешно, иначе - false.
 */ 
UDC_DLL_EXPORT 
bool
UDC_CALL_TYPE
UDC_GetSafeVolumeNames_v2 (
    HANDLE_UDC handle, 
    list_of_strings** volume_names
    );

/**
 * Освобождает память, выделенную в процессе успешного исполнения функций выделяющих память под объект типа list_of_strings.
 * @param strs - переменная, содержащая указатель на объект типа list_of_strings.
 */ 
UDC_DLL_EXPORT 
void 
UDC_CALL_TYPE 
UDC_FreeListOfStrings_v2 (
    list_of_strings* strs
);
//@}

/** @name Add new volume to protect
 *  Функции предназначенные для установки защиты на выбранный том.
 */
//@{

/**
 * Позволяет добавить защиту для заданного тома (метод используется для многотомного драйвера защиты).
 * Защита начнет действовать после рестарта ОС.
 * @param config_name - имя конфигурации для записи данных в реестр (обычно используют именя защищаемого тома).
 * @param safe_volume - имя защищаемого тома; возможны следующие варианты задания имени тома:
 *          - C:
 *          - \\Device\\Harddisk0\\Partition1
 *          - \\Device\\HarddiskVolume1
 * @param journal_file_name - имя файла журнала (без пути), параметр опционален, 
 *          если не задан, то используется имя файла журнала по умолчанию ("$udjour$.$$$").
 * @param journal_size_by_mbytes - размер журнала - должен быть не менее 32 Мбайт. 
 * @param is_active_start - после рестарта ОС включить режим защиты данных для данного защищаемого тома.
 * @return true если функция выполнена успешно, иначе - false.
 */ 
UDC_DLL_EXPORT
bool
UDC_CALL_TYPE
UDC_ProtectNewVolume_v2 (
    const char* config_name, 
    const char* safe_volume, 
    const char* journal_file_name, 
    unsigned __int64 journal_size_by_mbytes, 
    bool is_active_start
    );
    
//@}

} // extern "C"

#endif //_undoable_disk_control_api_v2_h_



