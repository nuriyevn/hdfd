
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>

#include <stdlib.h>
#include <malloc.h>
#include <memory.h>
#include <tchar.h>
#include <stdio.h>

#include <algorithm>

#include "resource.h"
#include "../../udiskcontrol_api_v2.h"
#include "../../commonlib/commonlib.h"
#include "../../commonlib/sguard.h"


using commonlib::sguard1::scope_guard;
using commonlib::sguard1::make_guard;

#define IDT_TIMER_COMMIT_CHECKER    1

HANDLE_UDC  hDriver       = NULL;

bool        queryPassword = true;
string      password;

INT_PTR
CALLBACK 
DialogProc(
  HWND hwndDlg,  // handle to dialog box
  UINT uMsg,     // message
  WPARAM wParam, // first message parameter
  LPARAM lParam  // second message parameter
  );

void 
SetMode (
  HWND hwndDlg
  );
  
void 
SetAction (
  HWND hwndDlg
  );  

void 
SetAdminSize (
  HWND hwndDlg
  );

void 
SetCounter (
  HWND hwndDlg
  );

BOOL 
InitDialog (
  HWND hwndDlg
  );

void 
CloseDialog (
  HWND hwndDlg
  );

void 
RefreshState (
  HWND hwndDlg, 
  HANDLE_UDC hDriver
  );
  
void   
RefreshStatus (
  HWND hwndDlg, 
  bool isSuccess
  );  
  
const char* 
DecodeMode (
  ctrl_params_t::Mode::mode_t mode
  );
  
const char* 
DecodeAction (
  ctrl_params_t::Action::action_t action
  );
  
const char* 
DecodeJournalType (
  journal_info_t::JournalType::journal_type_t type
  );
 
void
CheckPassword (
  HWND hwndDlg,
  HANDLE_UDC hDriver
  );  

INT_PTR
CALLBACK 
PasswordDialogProc(
  HWND hwndDlg,  // handle to dialog box
  UINT uMsg,     // message
  WPARAM wParam, // first message parameter
  LPARAM lParam  // second message parameter
  );

void
ChangePassword (
  HWND hwndDlg
  );

INT_PTR 
CALLBACK 
ChangePasswordDialogProc (
  HWND hwndDlg,  // handle to dialog box
  UINT uMsg,     // message
  WPARAM wParam, // first message parameter
  LPARAM lParam  // second message parameter
);

void 
authorize (
  HWND hwndDlg, 
  const char* pwd
);

void
show_volumes (
    HWND hwnd_dlg,
    HANDLE_UDC driver
);

void
commit (
    HWND hwnd_dlg
);
    
void
protect_new_volume (
    HWND hwnd_dlg
);    

void 
show_commit_state (
    HWND hwnd, 
    online_commit::state_t state
);

VOID 
CALLBACK 
CommitCheckerTimerProc (
    HWND hwnd,
    UINT uMsg,
    UINT_PTR idEvent,
    DWORD dwTime
);

string 
get_current_safe_volume (
    HWND hwnd_dlg
);

INT_PTR 
CALLBACK 
ProtectNewVolumeDialogProc (
  HWND hwndDlg,  // handle to dialog box
  UINT uMsg,     // message
  WPARAM wParam, // first message parameter
  LPARAM lParam  // second message parameter
);

struct ModePair
{
  ModePair ()
   : m_mode (ctrl_params_t::Mode::ModeMin), 
     m_id (0)
   
  {
  }
  
  ModePair (ctrl_params_t::Mode::mode_t mode, int id)
   : m_mode (mode), 
     m_id (id)
   
  {
  }
  
  ctrl_params_t::Mode::mode_t m_mode;
  int                             m_id;
};

struct ActionPair
{
  ActionPair ()
   : m_action (ctrl_params_t::Action::ActionMin), 
     m_id (0)
   
  {
  }
  
  ActionPair (ctrl_params_t::Action::action_t action, int id)
   : m_action (action), 
     m_id (id)
   
  {
  }
  
  ctrl_params_t::Action::action_t m_action;
  int                                 m_id;
};

struct JournalTypePair
{
  JournalTypePair ()
   : m_type (journal_info_t::JournalType::Unknown), 
     m_id (0)
   
  {
  }
  
  JournalTypePair (journal_info_t::JournalType::journal_type_t type, int id)
   : m_type (type), 
     m_id (id)
   
  {
  }
  
  journal_info_t::JournalType::journal_type_t m_type;
  int                                      m_id;
};

static
ModePair   decodeModeArray [] = 
           { 
             ModePair (ctrl_params_t::Mode::Active, IDS_STRING_MODE_ACTIVE),
             ModePair (ctrl_params_t::Mode::Passive, IDS_STRING_MODE_PASSIVE)
           };

static
ActionPair decodeActionArray [] = 
           { 
             ActionPair (ctrl_params_t::Action::Commit, IDS_STRING_ACTION_COMMIT),
             ActionPair (ctrl_params_t::Action::Continue, IDS_STRING_ACTION_CONTINUE),
             ActionPair (ctrl_params_t::Action::Rollback, IDS_STRING_ACTION_ROLLBACK),
             ActionPair (ctrl_params_t::Action::PassiveProcessing, IDS_STRING_ACTION_PASSIVE_PROC),
             ActionPair (ctrl_params_t::Action::OnceCommit, IDS_STRING_ACTION_ONCE_COMMIT),
             ActionPair (ctrl_params_t::Action::OnceContinue, IDS_STRING_ACTION_ONCE_CONTINUE),
           };

static
JournalTypePair decodeJournalTypeArray [] = 
           { 
             JournalTypePair (journal_info_t::JournalType::Mirror, IDS_STRING_JOURNAL_TYPE_MIRROR),
             JournalTypePair (journal_info_t::JournalType::Limited, IDS_STRING_JOURNAL_TYPE_LIMITED),
             JournalTypePair (journal_info_t::JournalType::Mirror_v1, IDS_STRING_JOURNAL_TYPE_MIRROR_V1),
             JournalTypePair (journal_info_t::JournalType::Limited_v1, IDS_STRING_JOURNAL_TYPE_LIMITED_V1),
             JournalTypePair (journal_info_t::JournalType::Limited_v2, IDS_STRING_JOURNAL_TYPE_LIMITED_V2)
           };


int WINAPI WinMain (HINSTANCE hInstance,  
                    HINSTANCE hPrevInstance, 
                    LPSTR     lpCmdLine,
                    int       nCmdShow)
{
  InitCommonControls ();
  
  DialogBox (GetModuleHandle (NULL), MAKEINTRESOURCE (IDD_DIALOG_UD_CONTROL), NULL, DialogProc);
  
  return 0;
} // _tWinMain


INT_PTR 
CALLBACK 
DialogProc (
  HWND hwndDlg,  // handle to dialog box
  UINT uMsg,     // message
  WPARAM wParam, // first message parameter
  LPARAM lParam  // second message parameter
)
{
  switch(uMsg)
  {
    case WM_INITDIALOG:
         return InitDialog (hwndDlg);
    case WM_COMMAND:
         switch(wParam)
         {
           case IDOK:
                CloseDialog (hwndDlg);
                EndDialog(hwndDlg, TRUE);
                return TRUE;
           case IDC_BUTTON_REFRESH:     
                RefreshState (hwndDlg, hDriver);
                return TRUE;
           case IDC_BUTTON_SET_ALL:
                CheckPassword (hwndDlg, hDriver);
                
                SetMode (hwndDlg);
                SetAction (hwndDlg);
                SetAdminSize (hwndDlg);
                SetCounter (hwndDlg);
                
                RefreshState (hwndDlg, hDriver);
                return TRUE;
           case IDC_BUTTON_SET_PASSWORD:
                ChangePassword (hwndDlg);
                return TRUE;     
           case IDC_BUTTON_SET_MODE:
                CheckPassword (hwndDlg, hDriver);
                
                SetMode (hwndDlg);
                
                RefreshState (hwndDlg, hDriver);
                return TRUE;
           case IDC_BUTTON_SET_ACTION:
                CheckPassword (hwndDlg, hDriver);
                
                SetAction (hwndDlg);
                
                RefreshState (hwndDlg, hDriver);
                return TRUE;
           case IDC_BUTTON_SET_ADMIN_SIZE:
                CheckPassword (hwndDlg, hDriver);
                
                SetAdminSize (hwndDlg);

                RefreshState (hwndDlg, hDriver);
                return TRUE;
           case IDC_BUTTON_SET_COUNTER:
                CheckPassword (hwndDlg, hDriver);
                
                SetCounter (hwndDlg);
                  
                RefreshState (hwndDlg, hDriver);  
                return TRUE;  
                
           case IDC_BUTTON_VOLUMES:
                show_volumes (hwndDlg, hDriver);
                return TRUE;
           
           case IDC_BUTTON_COMMIT:
                commit (hwndDlg);
                return TRUE;
                
           case IDC_BUTTON_PROTECT_NEW_VOLUME:
                protect_new_volume (hwndDlg);
                return TRUE;
           default:
           {
                if (IDC_COMBOBOX_SAFE_VOL_NAME == LOWORD (wParam))
                {
                    switch (HIWORD (wParam))
                    {
                        case CBN_SELCHANGE:
                            RefreshState (hwndDlg, hDriver); 
                            return TRUE;
                    }
                }
                break;
           }
         }
         break;
    case WM_CLOSE:
         PostMessage (hwndDlg, WM_COMMAND, IDOK, 0);
         break;
  }
  return FALSE;
} // DialogProc

void SetMode (HWND hwndDlg)
{
  int                               indexSelect;
  ctrl_params_t::Mode::mode_t   mode;
  HWND                              hwndItem;
  
  hwndItem = GetDlgItem (hwndDlg, IDC_COMBOBOX_MODE);
  indexSelect = ComboBox_GetCurSel (hwndItem);
  mode = static_cast <ctrl_params_t::Mode::mode_t> (ComboBox_GetItemData (hwndItem, indexSelect));
  RefreshStatus (hwndDlg, UDC_SetMode_v2 (hDriver, mode, get_current_safe_volume (hwndDlg).c_str ()));
} // SetMode

void SetAction (HWND hwndDlg)
{
  int                                 indexSelect;
  ctrl_params_t::Action::action_t action;
  HWND                                hwndItem;
  
  hwndItem = GetDlgItem (hwndDlg, IDC_COMBOBOX_ACTION);
  indexSelect = ComboBox_GetCurSel (hwndItem);
  action = static_cast <ctrl_params_t::Action::action_t> (ComboBox_GetItemData (hwndItem, indexSelect));
  RefreshStatus (hwndDlg, UDC_SetStartAction_v2 (hDriver, action, get_current_safe_volume (hwndDlg).c_str ()));
} // SetAction

void SetAdminSize (HWND hwndDlg)
{
  char buffer [1024];
  
  buffer [0] = 0;
  if (0 < GetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_ADMIN_SIZE), buffer, sizeof (buffer)))
    RefreshStatus (hwndDlg, UDC_SetSizeAdminArea_v2 (hDriver, atol (buffer), get_current_safe_volume (hwndDlg).c_str ()));
  else
    RefreshStatus (hwndDlg, false);
} // SetAdminSize

void SetCounter (HWND hwndDlg)
{
  char buffer [1024];
  
  buffer [0] = 0;
  if (0 < GetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_COUNTER), buffer, sizeof (buffer)))
    RefreshStatus (hwndDlg, UDC_SetPassiveCounter_v2 (hDriver, atol (buffer), get_current_safe_volume (hwndDlg).c_str ()));
  else
    RefreshStatus (hwndDlg, false);  
} // SetCounter

BOOL InitDialog (HWND hwndDlg)
{
  hDriver = UDC_CreateObject ();
  RefreshState (hwndDlg, hDriver);

  return TRUE;
} // InitDialog

void CloseDialog (HWND hwndDlg)
{

} // CloseDialog

void RefreshState (HWND hwndDlg, HANDLE_UDC hDriver)
{
  TCHAR                     buffer [1024];
  TCHAR                     format [1024];
  DWORD                     version   = 0;
  ctrl_params_t::Mode::mode_t     currentMode = ctrl_params_t::Mode::ModeMin;
  ctrl_params_t::Mode::mode_t     mode        = ctrl_params_t::Mode::ModeMin;
  ctrl_params_t::Action::action_t action      = ctrl_params_t::Action::ActionMin;
  unsigned long             counter       = 0;
  unsigned long             adminSize     = 0;
  unsigned long             trial_counter = 0;
  bool                      is_license_valid = false;
  volume_pair_t*            volumeInfo = NULL;
  guard_pair_t*             guardInfo = NULL;
  journal_info_t*           journalInfo = NULL;
  std::string*              license;
  ctrl_params_t*            ctrl_params;
  list_of_strings*          safe_volume_names = NULL;
  string                    current_safe_volume_name = get_current_safe_volume (hwndDlg);
  int                       indexSelect = 0;
  int                       index = 0;  
  
  if (NULL == hDriver)
  {
    buffer [0] = 0;
    LoadString (GetModuleHandle (NULL), IDS_STRING_ERROR_LOAD_DRIVER, buffer, sizeof (buffer));
    SetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_VERSION), buffer);
    return;
  }
  
  UDC_GetVersion (hDriver, version);

  LoadString (GetModuleHandle (NULL), IDS_STRING_DRIVER_VERSION, format, sizeof (format));
  wsprintf (buffer, format, version);
  SetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_VERSION), buffer); 
    
  if (true == UDC_GetSafeVolumeNames_v2 (hDriver, &safe_volume_names))
  {        
      list_of_strings::iterator iter;
  
      HWND hwndSVolName = GetDlgItem (hwndDlg, IDC_COMBOBOX_SAFE_VOL_NAME);
      ComboBox_ResetContent (hwndSVolName);
      for (iter = safe_volume_names->begin (), index = 0, indexSelect = 0; iter != safe_volume_names->end (); ++iter, ++index)
      {
        ComboBox_InsertString (hwndSVolName, index, (*iter).c_str ());
        if (0 == current_safe_volume_name.compare (*iter))
          indexSelect = index;
      }
      ComboBox_SetCurSel (hwndSVolName, indexSelect);
      current_safe_volume_name = get_current_safe_volume (hwndDlg);
      
      UDC_FreeListOfStrings_v2 (safe_volume_names);
      safe_volume_names = NULL;
  }
  
  UDC_GetCurrentMode_v2 (hDriver, currentMode, current_safe_volume_name.c_str ());
  UDC_GetMode_v2 (hDriver, mode, current_safe_volume_name.c_str ());
  UDC_GetStartAction_v2 (hDriver, action, current_safe_volume_name.c_str ());
  UDC_GetPassiveCounter_v2 (hDriver, counter, current_safe_volume_name.c_str ());
  UDC_GetSizeAdminArea_v2 (hDriver, adminSize, current_safe_volume_name.c_str ());
  
  UDC_GetVolumeInfo_v2 (hDriver, &volumeInfo, current_safe_volume_name.c_str ());
  scope_guard vi_guard1 = make_guard (volumeInfo, &UDC_FreeVolumeInfo_v2, (NULL == volumeInfo));

  UDC_GetGuardInfo_v2 (hDriver, &guardInfo, current_safe_volume_name.c_str ());
  scope_guard gi_guard1 = make_guard (guardInfo, &UDC_FreeGuardInfo_v2, (NULL == guardInfo));
  
  UDC_GetJournalInfo_v2 (hDriver, &journalInfo, current_safe_volume_name.c_str ());
  scope_guard ji_guard1 = make_guard (journalInfo, &UDC_FreeJournalInfo_v2, (NULL == journalInfo));
  
  UDC_GetTrialCounter_v2 (hDriver, trial_counter, current_safe_volume_name.c_str ());
  UDC_IsLicenseValid_v2 (hDriver, is_license_valid, current_safe_volume_name.c_str ());
  
  UDC_GetCtrlParams_v2 (hDriver, &ctrl_params, current_safe_volume_name.c_str ());
  scope_guard cp_guard1 = make_guard (ctrl_params, &UDC_FreeCtrlParams_v2, (NULL == ctrl_params));
  
  UDC_GetLicense_v2 (&license);
  scope_guard lic_guard1 = make_guard (license, &UDC_FreeString_v2, (NULL == license));
  
  unsigned long disk_id_length = UDC_GetDiskIdEx_v2 (hDriver, NULL, 0, current_safe_volume_name.c_str ());
  if (0 < disk_id_length)
  {
    unsigned char* disk_id = new unsigned char [disk_id_length + 3];
    if (NULL != disk_id)
    {
      disk_id[0] = '[';
      
      disk_id_length = UDC_GetDiskIdEx_v2 (hDriver, &disk_id[1], disk_id_length, current_safe_volume_name.c_str ());
      
      disk_id[1+disk_id_length] = ']';
      disk_id[2+disk_id_length] = 0;
      
      SetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_SAFE_DISK_ID), reinterpret_cast<LPCSTR> (disk_id));
          
      delete[] disk_id;
    }
  }
  
  if (NULL != ctrl_params)
  {
    wsprintf (buffer, _T("%s (%d[%d])"), DecodeMode (currentMode), ctrl_params->m_state, ctrl_params->m_state_error);
    SetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_CUR_MODE), buffer);  
  }
  
  if (NULL != license)
    SetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_LICENSE), license->c_str ());
  CheckDlgButton (hwndDlg, IDC_CHECK_LICENSE_VALID, (true == is_license_valid) ? BST_CHECKED : BST_UNCHECKED);
  
  wsprintf (buffer, _T("%u"), trial_counter);
  SetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_TRIAL_COUNTER), buffer);  
  
  if (NULL != volumeInfo)
  {
    SetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_JOURNAL_VOL_NAME), volumeInfo->m_journalVolume.m_name.c_str ());  
//    SetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_SAFE_VOL_NAME), volumeInfo->m_safeVolume.m_name.c_str ());  

    wsprintf (buffer, _T("%I64d"), volumeInfo->m_journalVolume.m_size);
    SetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_JOURNAL_VOL_SIZE), buffer);  
  
    wsprintf (buffer, _T("%I64d"), volumeInfo->m_safeVolume.m_size);
    SetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_SAFE_VOL_SIZE), buffer);  
  }
  
  if (NULL != guardInfo)
  {
    SetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_JOURNAL_DISK_NAME), guardInfo->m_journalDiskGuard.m_name.c_str ());  
    SetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_SAFE_DISK_NAME), guardInfo->m_safeDiskGuard.m_name.c_str ());  
  }
  
  wsprintf (buffer, _T("%u"), counter);
  SetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_COUNTER), buffer);  
  
  wsprintf (buffer, _T("%u"), adminSize);
  SetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_ADMIN_SIZE), buffer);  
  
  if (NULL != journalInfo)
  {
    SetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_JOURNAL_TYPE), DecodeJournalType (journalInfo->m_type));  

    wsprintf (buffer, _T("%I64d"), journalInfo->m_systemSize);
    SetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_JOURNAL_SYS_SIZE), buffer);  

    wsprintf (buffer, _T("%I64d"), journalInfo->m_size);
    SetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_JOURNAL_SIZE), buffer);  

    wsprintf (buffer, _T("%I64d"), journalInfo->m_freeSize);
    SetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_JOURNAL_FREE_SIZE), buffer);  
  }
  
  int i;
  
  HWND hwndMode = GetDlgItem (hwndDlg, IDC_COMBOBOX_MODE);
  ComboBox_ResetContent (hwndMode);
  for (i=ctrl_params_t::Mode::ModeMin, index = 0, indexSelect = 0; i<ctrl_params_t::Mode::ModeMax; ++i, ++index)
  {
    ComboBox_InsertString (hwndMode, index, DecodeMode (static_cast <ctrl_params_t::Mode::mode_t> (i)));
    ComboBox_SetItemData (hwndMode, index, (LPARAM) i);
    if (mode == static_cast <ctrl_params_t::Mode::mode_t> (i))
      indexSelect = index;
  }
  ComboBox_SetCurSel (hwndMode, indexSelect);
  
  HWND hwndAction = GetDlgItem (hwndDlg, IDC_COMBOBOX_ACTION);
  ComboBox_ResetContent (hwndAction);
  for (i=ctrl_params_t::Action::ActionMin, index = 0, indexSelect = 0; i<ctrl_params_t::Action::ActionMax; ++i, ++index)
  {
    ComboBox_InsertString (hwndAction, index, DecodeAction (static_cast <ctrl_params_t::Action::action_t> (i)));
    ComboBox_SetItemData (hwndAction, index, (LPARAM) i);
    if (action == static_cast <ctrl_params_t::Action::action_t> (i))
      indexSelect = index;
  }
  ComboBox_SetCurSel (hwndAction, indexSelect);
  
  online_commit::state_t state = online_commit::state::state_min;
    
  if (true == UDC_GetOnlineCommitStatus_v2 (hDriver, state, current_safe_volume_name.c_str ()))
  {
      show_commit_state (hwndDlg, state);
      
      if (online_commit::state::started == state)
      {
          SetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_COMMIT_STATUS), "Pend");  
          EnableWindow (GetDlgItem (hwndDlg, IDC_BUTTON_COMMIT), FALSE);
          SetTimer (hwndDlg, IDT_TIMER_COMMIT_CHECKER, 1000, &CommitCheckerTimerProc);
      }
  }
} // RefreshState

void RefreshStatus (HWND hwndDlg, bool isSuccess)
{
  TCHAR buffer [1024];

  if (true == isSuccess)
    LoadString (GetModuleHandle (NULL), IDS_STRING_COMMAND_SUCCESS, buffer, sizeof (buffer));
  else
    LoadString (GetModuleHandle (NULL), IDS_STRING_COMMAND_ERROR, buffer, sizeof (buffer));
    
  SetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_LAST_OP_STATUS), buffer);  
} // RefreshStatus

const char* DecodeMode (ctrl_params_t::Mode::mode_t mode)
{
  static char buffer [1024];
  
  LoadString (GetModuleHandle (NULL), IDS_STRING_UNKNOWN, buffer, sizeof (buffer));
  
  for (int i=0; i<sizeof (decodeModeArray) / sizeof (ModePair); ++i)
  {
    if (decodeModeArray[i].m_mode == mode)
    {
      LoadString (GetModuleHandle (NULL), decodeModeArray[i].m_id, buffer, sizeof (buffer));
      break;
    }  
  }
  
  return buffer;
} // decodeMode

const char* DecodeAction (ctrl_params_t::Action::action_t action)
{
  static char buffer [1024];
  
  LoadString (GetModuleHandle (NULL), IDS_STRING_UNKNOWN, buffer, sizeof (buffer));
  
  for (int i=0; i<sizeof (decodeActionArray) / sizeof (ActionPair); ++i)
  {
    if (decodeActionArray[i].m_action == action)
    {
      LoadString (GetModuleHandle (NULL), decodeActionArray[i].m_id, buffer, sizeof (buffer));
      break;
    }  
  }
  
  return buffer;
} // decodeAction

const char* DecodeJournalType (journal_info_t::JournalType::journal_type_t type)
{
  static char buffer [1024];
  
  LoadString (GetModuleHandle (NULL), IDS_STRING_UNKNOWN, buffer, sizeof (buffer));
  
  for (int i=0; i<sizeof (decodeJournalTypeArray) / sizeof (JournalTypePair); ++i)
  {
    if (decodeJournalTypeArray[i].m_type == type)
    {
      LoadString (GetModuleHandle (NULL), decodeJournalTypeArray[i].m_id, buffer, sizeof (buffer));
      break;
    }  
  }
  
  return buffer;
} // DecodeJournalType

void CheckPassword (HWND hwndDlg, HANDLE_UDC hDriver)
{
  if (true == queryPassword)
  {
    if (TRUE == DialogBox (GetModuleHandle (NULL), MAKEINTRESOURCE (IDD_DIALOG_PASSWORD), hwndDlg, PasswordDialogProc))
    {
      auth_info_t info;
      info.m_password = password;
    
      UDC_SetAuthenticationInfo_v2 (hDriver, info);
      queryPassword = false;
    }
  }
} // CheckPassword

INT_PTR 
CALLBACK 
PasswordDialogProc (
  HWND hwndDlg,  // handle to dialog box
  UINT uMsg,     // message
  WPARAM wParam, // first message parameter
  LPARAM lParam  // second message parameter
)
{
  switch(uMsg)
  {
    case WM_INITDIALOG:
         return TRUE;
    case WM_COMMAND:
         switch(wParam)
         {
           case IDOK:
           {
                char buffer [255];
                
                buffer [0] = 0;
                GetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_PASSWORD), buffer, sizeof (buffer));  
                password.clear ();
                password.assign (buffer);
                CloseDialog (hwndDlg);
                EndDialog(hwndDlg, TRUE);
                return TRUE;
           }
           case IDCANCEL:
                CloseDialog (hwndDlg);
                EndDialog(hwndDlg, FALSE);
                return TRUE;     
         }
         break;
    case WM_CLOSE:
         PostMessage (hwndDlg, WM_COMMAND, IDOK, 0);
         break;
  }
  return FALSE;
} // DialogProc

void ChangePassword (HWND hwndDlg)
{
  DialogBox (GetModuleHandle (NULL), MAKEINTRESOURCE (IDD_DIALOG_CHANGE_PASSWORD), hwndDlg, ChangePasswordDialogProc);
} // ChangePassword


void authorize (HWND hwndDlg, const char* pwd)
{
  password.clear ();
  password.assign (pwd);
  auth_info_t info;
  info.m_password = password;
  UDC_SetAuthenticationInfo_v2 (hDriver, info);
  //RefreshStatus (GetParent (hwndDlg), UDC_SetAuthenticationInfo (hDriver, info));
} // authorize

INT_PTR 
CALLBACK 
ChangePasswordDialogProc (
  HWND hwndDlg,  // handle to dialog box
  UINT uMsg,     // message
  WPARAM wParam, // first message parameter
  LPARAM lParam  // second message parameter
)
{
  switch(uMsg)
  {
    case WM_INITDIALOG:
         SetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_OLD_PASSWORD), password.c_str ());  
         return TRUE;
    case WM_COMMAND:
         switch(wParam)
         {
           case IDOK:
           {
                char   buffer [1024];
                string newPaswd;
                string newPaswdRepeat;
                
                buffer [0] = 0;
                GetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_OLD_PASSWORD), buffer, sizeof (buffer));  
                authorize (hwndDlg, buffer);
                
                buffer [0] = 0;
                GetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_NEW_PASSWORD), buffer, sizeof (buffer));  
                newPaswd.assign (buffer);
                
                buffer [0] = 0;
                GetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_NEW_PASSWORD_REPEAT), buffer, sizeof (buffer));  
                newPaswdRepeat.assign (buffer);
                
                if (0 == newPaswdRepeat.compare (newPaswd))
                {
                  if (true == UDC_ChangePassword_v2 (hDriver, newPaswd.c_str (), get_current_safe_volume (GetParent (hwndDlg)).c_str ()))
                  {
                    authorize (hwndDlg, newPaswd.c_str ());
                    RefreshStatus (GetParent (hwndDlg), true);
                  }
                  else
                  {
                    RefreshStatus (GetParent (hwndDlg), false);
                  }  
                }
                else
                {
                  char   errBuf [1024];
                  string errText;
                  string errCaption;
                  
                  LoadString (GetModuleHandle (NULL), IDS_STRING_ERROR_PASSWD_EQUAL, errBuf, sizeof (errBuf));
                  errText.assign (errBuf);
                  
                  LoadString (GetModuleHandle (NULL), IDS_STRING_ERROR, errBuf, sizeof (errBuf));
                  errCaption.assign (errBuf);
                  
                  MessageBox (hwndDlg, errText.c_str (), errCaption.c_str (), MB_ICONERROR | MB_OK);
                }
                
                CloseDialog (hwndDlg);
                EndDialog(hwndDlg, TRUE);
                return TRUE;
           }
           case IDCANCEL:
                CloseDialog (hwndDlg);
                EndDialog(hwndDlg, FALSE);
                return TRUE;     
         }
         break;
    case WM_CLOSE:
         PostMessage (hwndDlg, WM_COMMAND, IDCANCEL/*IDOK*/, 0);
         break;
  }
  return FALSE;
} // DialogProc


void show_volumes (HWND hwnd_dlg, HANDLE_UDC driver)
{
    volume_device_names_t*  dev_names;
    size_t                  dev_count;// = UDC_GetVolumeDeviceNamesEx (driver, dev_names);
    
    if (0 == (dev_count = UDC_GetVolumeDeviceNamesEx_v2 (driver, &dev_names)))
        dev_count = UDC_GetVolumeDeviceNames_v2 (&dev_names);
    scope_guard vdn_guard1 = make_guard (dev_names, &UDC_FreeVolumeDeviceNames_v2, (NULL == dev_names));
    
    char   buf [1024];
    string caption;
    string volumes;
    
    LoadString (GetModuleHandle (NULL), IDS_STRING_VOLUME_NAMES_CAPTION, buf, sizeof (buf));
    caption.assign (buf);
    
    if (0 < dev_count && NULL != dev_names)
    {
        for (volume_device_names_t::iterator i = dev_names->begin (); i != dev_names->end (); ++i)
        {
            volumes.append ((*i).first);
            
            //size_t  tabs = ((*i).first.size ()/4);
            //
            //tabs = (6 < tabs) ? tabs - 5 : 3;
            //for (size_t t=0; t<tabs; ++t)
            //    volumes.append ("\t");
                
            volumes.append ("\t\t=>\t").append ((*i).second);
            volumes.append ("\t\t\n");
        }
    }
    else
    {
        LoadString (GetModuleHandle (NULL), IDS_STRING_VOLUME_NAMES_NOT_FOUND, buf, sizeof (buf));
        volumes.assign (buf);
    }
    
    MessageBox (hwnd_dlg, volumes.c_str (), caption.c_str (), MB_ICONINFORMATION | MB_OK);
} // show_volumes

void commit (HWND hwnd_dlg)
{
    string current_safe_volume = get_current_safe_volume (hwnd_dlg);
    
    if (true == UDC_OnLineCommit_v2 (hDriver, current_safe_volume.c_str ()))
    {
        SetWindowText (GetDlgItem (hwnd_dlg, IDC_EDIT_COMMIT_STATUS), "Pend");  
        EnableWindow (GetDlgItem (hwnd_dlg, IDC_BUTTON_COMMIT), FALSE);
        SetTimer (hwnd_dlg, IDT_TIMER_COMMIT_CHECKER, 1000, &CommitCheckerTimerProc);
    }
    else    
    {
        SetWindowText (GetDlgItem (hwnd_dlg, IDC_EDIT_COMMIT_STATUS), "Err");
    }
} // commit

void show_commit_state (HWND hwnd, online_commit::state_t state)
{
    switch (state)
    {
        case online_commit::state::not_started:
            SetWindowText (GetDlgItem (hwnd, IDC_EDIT_COMMIT_STATUS), "");
            break;
        case online_commit::state::started:
            SetWindowText (GetDlgItem (hwnd, IDC_EDIT_COMMIT_STATUS), "Pend");
            break;
        case online_commit::state::finished_success:
            SetWindowText (GetDlgItem (hwnd, IDC_EDIT_COMMIT_STATUS), "Fin");
            break;
        case online_commit::state::finished_error:
            SetWindowText (GetDlgItem (hwnd, IDC_EDIT_COMMIT_STATUS), "FinErr");
            break;
        default:
            SetWindowText (GetDlgItem (hwnd, IDC_EDIT_COMMIT_STATUS), "Fin");        
            break;
    }
} // show_commit_state

VOID 
CALLBACK 
CommitCheckerTimerProc (
    HWND hwnd,
    UINT uMsg,
    UINT_PTR idEvent,
    DWORD dwTime
)
{
    string current_safe_volume = get_current_safe_volume (hwnd);
    
    online_commit::state_t state = online_commit::state::state_min;
    
    if (true == UDC_GetOnlineCommitStatus_v2 (hDriver, state, current_safe_volume.c_str ()))
    {
        if (online_commit::state::started != state)
        {
            show_commit_state (hwnd, state);
            
            EnableWindow (GetDlgItem (hwnd, IDC_BUTTON_COMMIT), TRUE);
            KillTimer (hwnd, idEvent);
            RefreshState (hwnd, hDriver);
        }
    }
    else
    {
        SetWindowText (GetDlgItem (hwnd, IDC_EDIT_COMMIT_STATUS), "Err");  
        EnableWindow (GetDlgItem (hwnd, IDC_BUTTON_COMMIT), TRUE);
        KillTimer (hwnd, idEvent);
        RefreshState (hwnd, hDriver);
    }
} // CommitCheckerTimerProc

string get_current_safe_volume (HWND hwnd_dlg)
{
    int                               indexSelect;
    HWND                              hwndItem;
    LRESULT                           text_length;
    string                            safe_volume_name;

commonlib::_debug_string(L"\nUD_GUI::get_current_safe_volume(): [0]");

    hwndItem    = GetDlgItem (hwnd_dlg, IDC_COMBOBOX_SAFE_VOL_NAME);
    indexSelect = ComboBox_GetCurSel (hwndItem);
    text_length = ComboBox_GetLBTextLen (hwndItem, indexSelect);
    
    if (CB_ERR == text_length || 0 == text_length)
    {
commonlib::_debug_string(L"\nUD_GUI::get_current_safe_volume(): [1], %08x", text_length);
        return safe_volume_name;
    }    
    
    char* text = new char [text_length];
    if (NULL == text)
    {
commonlib::_debug_string(L"\nUD_GUI::get_current_safe_volume(): [2]");
        return safe_volume_name;
    }    
    
    ComboBox_GetLBText (hwndItem, indexSelect, text);
    if (CB_ERR == ComboBox_GetLBText (hwndItem, indexSelect, text))
    {
commonlib::_debug_string(L"\nUD_GUI::get_current_safe_volume(): [3]");
        return safe_volume_name;
    }     
    
commonlib::_debug_string(L"\nUD_GUI::get_current_safe_volume(): text = %S", text);
    
    safe_volume_name.assign (text, text_length);
    
    delete[] text;

commonlib::_debug_string(L"\nUD_GUI::get_current_safe_volume(): safe_volume_name = %S", safe_volume_name.c_str ());

    return safe_volume_name;        
} // get_current_safe_volume

void protect_new_volume (HWND hwnd_dlg)
{
    DialogBox (GetModuleHandle (NULL), MAKEINTRESOURCE (IDD_DIALOG_PROTECT_NEW_VOLUME), hwnd_dlg, ProtectNewVolumeDialogProc);
} // protect_new_volume

string get_selected_volume (HWND hwnd_dlg)
{
    int                               indexSelect;
    HWND                              hwndItem;
    LRESULT                           text_length;
    string                            safe_volume_name;

commonlib::_debug_string(L"\nUD_GUI::get_selected_volume(): [0]");

    hwndItem    = GetDlgItem (hwnd_dlg, IDC_COMBO_VOLUME_NAME);
    indexSelect = ComboBox_GetCurSel (hwndItem);
    text_length = ComboBox_GetLBTextLen (hwndItem, indexSelect);
    
    if (CB_ERR == text_length || 0 == text_length)
    {
commonlib::_debug_string(L"\nUD_GUI::get_selected_volume(): [1], %08x", text_length);
        return safe_volume_name;
    }    
    
    char* text = new char [text_length];
    if (NULL == text)
    {
commonlib::_debug_string(L"\nUD_GUI::get_selected_volume(): [2]");
        return safe_volume_name;
    }    
    
    ComboBox_GetLBText (hwndItem, indexSelect, text);
    if (CB_ERR == ComboBox_GetLBText (hwndItem, indexSelect, text))
    {
commonlib::_debug_string(L"\nUD_GUI::get_selected_volume(): [3]");
        return safe_volume_name;
    }     
    
commonlib::_debug_string(L"\nUD_GUI::get_selected_volume(): text = %S", text);
    
    safe_volume_name.assign (text, text_length);
    
    delete[] text;

commonlib::_debug_string(L"\nUD_GUI::get_selected_volume(): safe_volume_name = %S", safe_volume_name.c_str ());

    return safe_volume_name;        
} // get_current_safe_volume

void init_protect_new_volume_dialog (HWND hwnd_dlg, HANDLE_UDC driver)
{
    list_of_strings*        safe_volume_names;
    volume_device_names_t*  dev_names;
    size_t                  dev_count; // = UDC_GetVolumeDeviceNames (dev_names);
    
    if (0 == (dev_count = UDC_GetVolumeDeviceNamesEx_v2 (driver, &dev_names)))
        dev_count = UDC_GetVolumeDeviceNames_v2 (&dev_names);
    scope_guard vdn_guard1 = make_guard (dev_names, &UDC_FreeVolumeDeviceNames_v2, (NULL == dev_names));
    
    UDC_GetSafeVolumeNames_v2 (driver, &safe_volume_names);
    scope_guard svn_guard1 = make_guard (safe_volume_names, &UDC_FreeListOfStrings_v2, (NULL == safe_volume_names));
    
    SetWindowText (GetDlgItem (hwnd_dlg, IDC_EDIT_CONFIG_NAME), "enter new config name");  
    
    if (0 < dev_count && NULL != dev_names && NULL != safe_volume_names)
    {
        int  index         = 0;
        HWND hwnd_vol_name = GetDlgItem (hwnd_dlg, IDC_COMBO_VOLUME_NAME);
        
        ComboBox_ResetContent (hwnd_vol_name);
            
        for (volume_device_names_t::iterator i = dev_names->begin (); i != dev_names->end (); ++i)
        {
            if (safe_volume_names->end () != std::find (safe_volume_names->begin (), safe_volume_names->end (), (*i).first))
                continue;
                
            ComboBox_InsertString (hwnd_vol_name, index, ((*i).first).c_str ());
            ++index;
        }
        
        if (0 != index)
            ComboBox_SetCurSel (hwnd_vol_name, 0);
    }
} // init_protect_new_volume_dialog

INT_PTR 
CALLBACK 
ProtectNewVolumeDialogProc (
  HWND hwndDlg,  // handle to dialog box
  UINT uMsg,     // message
  WPARAM wParam, // first message parameter
  LPARAM lParam  // second message parameter
)
{
  switch(uMsg)
  {
    case WM_INITDIALOG:
    {
         init_protect_new_volume_dialog (hwndDlg, hDriver);
         return TRUE;
    }
    case WM_COMMAND:
         switch(wParam)
         {
           case IDOK:
           {
                char             buffer [4096];
                string           config_name;
                string           journal_file_name;
                string           journal_size;
                bool             is_active_start        = false;
                unsigned __int64 journal_size_by_mbytes = 0;
                string           volume_name            = get_selected_volume (hwndDlg);
                
                buffer [0] = 0;
                GetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_CONFIG_NAME), buffer, sizeof (buffer));  
                config_name.assign (buffer);
                
                buffer [0] = 0;
                GetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_JOURNAL_FILE), buffer, sizeof (buffer));  
                journal_file_name.assign (buffer);
                
                is_active_start = (BST_CHECKED == IsDlgButtonChecked (hwndDlg, IDC_CHECK_IS_ACTIVE_START));
                
                buffer [0] = 0;
                GetWindowText (GetDlgItem (hwndDlg, IDC_EDIT_JOURNAL_SIZE), buffer, sizeof (buffer));
                journal_size.assign (buffer);
                
                if (0 < journal_size.size ())
                    journal_size_by_mbytes = _atoi64 (journal_size.c_str ());
                
                if (   
                       0 < config_name.size () 
                    && 0 < volume_name.size ()
                   )
                {   
                    if (true == UDC_ProtectNewVolume_v2 (config_name.c_str (), volume_name.c_str (), journal_file_name.c_str (), journal_size_by_mbytes, is_active_start))
                        MessageBox (hwndDlg, "Protect new volume success. Please reboot OS!!!", "Success", MB_ICONINFORMATION | MB_OK);
                    else
                        MessageBox (hwndDlg, "Protect new volume error!!!", "Error", MB_ICONERROR | MB_OK);    
                }
                else
                {
                    MessageBox (hwndDlg, "Config name and volume name must be set!!!", "Error", MB_ICONERROR | MB_OK);
                    return TRUE;    
                }
                
                CloseDialog (hwndDlg);
                EndDialog(hwndDlg, TRUE);
                return TRUE;
           }
           case IDCANCEL:
                CloseDialog (hwndDlg);
                EndDialog(hwndDlg, FALSE);
                return TRUE;     
         }
         break;
    case WM_CLOSE:
         PostMessage (hwndDlg, WM_COMMAND, IDCANCEL, 0);
         break;
  }
  return FALSE;
} // DialogProc