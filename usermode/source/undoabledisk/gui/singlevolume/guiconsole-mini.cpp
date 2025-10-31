//// BUILD Version: 0001    // Increment this if a change has global effects 
//  
// Copyright (c) 1998-2004  cb
//  
// Module Name:
//  
//     guiconsole.cpp
//  
// Abstract:
//    
// Author:
//  
//    cb (mailto: 2cb@smtp.ru) Sat Sep  4 12:11:58 2004
//  
// Revision History:
//  
////

#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>

#include <stdlib.h>
#include <malloc.h>
#include <memory.h>
#include <tchar.h>
#include <stdio.h>

#include "resource.h"
#include "../../udiskcontrol_api_v1.h"

#define IDT_TIMER_COMMIT_CHECKER    1

using namespace std;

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

__declspec(dllimport) HANDLE_UDC UDC_CALL_TYPE UDC_CreateObject ();

int foo();

int WINAPI WinMain (HINSTANCE hInstance,  
                    HINSTANCE hPrevInstance, 
                    LPSTR     lpCmdLine,
                    int       nCmdShow)
{

  hDriver = UDC_CreateObject();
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
    /*case WM_INITDIALOG:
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
         }
         break;*/
    case WM_CLOSE:
         PostMessage (hwndDlg, WM_COMMAND, IDOK, 0);
         break;
  }
  return FALSE;
} // DialogProc
