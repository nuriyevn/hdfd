@if "%1"=="" goto usage
@if "%2"=="" goto usage
@rem @if "%3"=="" goto usage

@set platform=%1
@set drv_ver=%2
@set dev_env=%3
@set drv_ver_short=%drv_ver:~0,3%

@if "%dev_env%"=="" @set dev_env=%VS90COMNTOOLS%..\IDE\devenv.com
@if "%drv_ver%"=="" @set drv_ver=2ffa

@echo dev_env=%dev_env%
@echo platform=%platform%
@echo drv_ver=%drv_ver%
@echo drv_ver_short=%drv_ver_short%

@rem @pause

@if "%platform%"=="wxp32" goto build_wxp32
@if "%platform%"=="wvista32" goto build_wvista32
@if "%platform%"=="wvista64" goto build_wvista64

@goto end

::
:: [start] wxp32 building
::
:build_wxp32
@if "%drv_ver_short%"=="200" goto build_wxp32_single
@if "%drv_ver_short%"=="201" goto build_wxp32_single
@if "%drv_ver_short%"=="202" goto build_wxp32_single
@if "%drv_ver_short%"=="203" goto build_wxp32_single
@if "%drv_ver_short%"=="204" goto build_wxp32_single
@if "%drv_ver_short%"=="205" goto build_wxp32_single
@if "%drv_ver_short%"=="2ff" goto build_wxp32_single

@if "%drv_ver_short%"=="3ff" goto build_wxp32_multi
@if "%drv_ver_short%"=="340" goto build_wxp32_multi

@if "%drv_ver_short%"=="600" goto build_wxp32_single
@if "%drv_ver_short%"=="601" goto build_wxp32_single
@if "%drv_ver_short%"=="602" goto build_wxp32_single
@if "%drv_ver_short%"=="603" goto build_wxp32_single
@if "%drv_ver_short%"=="604" goto build_wxp32_single
@if "%drv_ver_short%"=="605" goto build_wxp32_single
@if "%drv_ver_short%"=="6ff" goto build_wxp32_single

@if "%drv_ver_short%"=="7ff" goto build_wxp32_multi
@if "%drv_ver_short%"=="740" goto build_wxp32_multi
@goto usage


:build_wxp32_single

@set property_file="kernelmode\project\undoabledisk\winxp\ud_dev_sv_xp32.vsprops"
@set property_name="ud_dev_sv_xp32"
@call :create_property_file

::
:: driver
::
%dev_env% "kernelmode\project\ltmc\winxp\mcrypto.kernel.staticlib.msvc90.vcproj" /project "mcrypto.kernel.staticlib" /projectconfig "Release|Win32" /rebuild
%dev_env% "kernelmode\project\undoabledisk\winxp\msvc90_kclass_static_lib_xp.vcproj" /project "kclass_xp" /projectconfig "Release|Win32" /rebuild
%dev_env% "kernelmode\project\undoabledisk\winxp\msvc90_xp.vcproj" /project "ud_device_sv_xp32" /projectconfig "Release|Win32" /rebuild

::
:: application
::
%dev_env% "usermode\project\undoabledisk\win32\ud_dll_msvc90_w32.vcproj" /project "undoablediskdll_rtdll_w32" /projectconfig "Release|Win32" /rebuild
%dev_env% "usermode\project\undoabledisk\win32\ud_dll_rtstatic_msvc90_w32.vcproj" /project "undoablediskdll_rtstatic_w32" /projectconfig "Release|Win32" /rebuild
%dev_env% "usermode\project\undoabledisk\win32\ud_gui_msvc90_w32.vcproj" /project "ud_guiconsole_sv_rtdll_w32" /projectconfig "Release|Win32" /rebuild
%dev_env% "usermode\project\undoabledisk\win32\ud_msvc90_w32.vcproj" /project "undoabledisk_sv_w32" /projectconfig "Release|Win32" /rebuild

@goto end

:build_wxp32_multi

@set property_file="kernelmode\project\undoabledisk\winxp\ud_dev_mv_xp32.vsprops"
@set property_name="ud_dev_mv_xp32"
@call :create_property_file

::
:: driver
::
%dev_env% "kernelmode\project\ltmc\winxp\mcrypto.kernel.staticlib.msvc90.vcproj" /project "mcrypto.kernel.staticlib" /projectconfig "Release|Win32" /rebuild
%dev_env% "kernelmode\project\undoabledisk\winxp\msvc90_kclass_static_lib_xp.vcproj" /project "kclass_xp" /projectconfig "Release|Win32" /rebuild
%dev_env% "kernelmode\project\undoabledisk\winxp\msvc90_ud_multi_volume_xp.vcproj" /project "ud_device_mv_xp32" /projectconfig "Release|Win32" /rebuild

::
:: application
::
%dev_env% "usermode\project\undoabledisk\win32\ud_dll_msvc90_w32.vcproj" /project "undoablediskdll_rtdll_w32" /projectconfig "Release|Win32" /rebuild
%dev_env% "usermode\project\undoabledisk\win32\ud_dll_rtstatic_msvc90_w32.vcproj" /project "undoablediskdll_rtstatic_w32" /projectconfig "Release|Win32" /rebuild
%dev_env% "usermode\project\undoabledisk\win32\ud_gui_multi_vol_msvc90_w32.vcproj" /project "ud_guiconsole_mv_rtdll_w32" /projectconfig "Release|Win32" /rebuild
%dev_env% "usermode\project\undoabledisk\win32\ud_multi_vol_msvc90_w32.vcproj" /project "undoabledisk_mv_w32" /projectconfig "Release|Win32" /rebuild

@goto end
::
:: [end] wxp32 building
::

::
:: [start] wvista32 building
::
:build_wvista32
@if "%drv_ver_short%"=="200" goto build_wvista32_single
@if "%drv_ver_short%"=="201" goto build_wvista32_single
@if "%drv_ver_short%"=="202" goto build_wvista32_single
@if "%drv_ver_short%"=="203" goto build_wvista32_single
@if "%drv_ver_short%"=="204" goto build_wvista32_single
@if "%drv_ver_short%"=="205" goto build_wvista32_single
@if "%drv_ver_short%"=="2ff" goto build_wvista32_single
                             
@if "%drv_ver_short%"=="3ff" goto build_wvista32_multi
@if "%drv_ver_short%"=="340" goto build_wvista32_multi

@if "%drv_ver_short%"=="600" goto build_wvista32_single
@if "%drv_ver_short%"=="601" goto build_wvista32_single
@if "%drv_ver_short%"=="602" goto build_wvista32_single
@if "%drv_ver_short%"=="603" goto build_wvista32_single
@if "%drv_ver_short%"=="604" goto build_wvista32_single
@if "%drv_ver_short%"=="605" goto build_wvista32_single
@if "%drv_ver_short%"=="6ff" goto build_wvista32_single
                          
@if "%drv_ver_short%"=="7ff" goto build_wvista32_multi
@if "%drv_ver_short%"=="740" goto build_wvista32_multi
@goto usage


:build_wvista32_single

@set property_file="kernelmode\project\undoabledisk\win_vista32\ud_dev_sv_vista32.vsprops"
@set property_name="ud_dev_sv_vista32"
@call :create_property_file

::
:: driver
::
%dev_env% "kernelmode\project\ltmc\win_vista32\mcrypto.kernel.staticlib.vista32.msvc90.vcproj" /project "mcrypto.kernel.staticlib.vista32" /projectconfig "Release|Win32" /rebuild
%dev_env% "kernelmode\project\undoabledisk\win_vista32\msvc90_kclass_static_lib_vista32.vcproj" /project "kclass_vista32" /projectconfig "Release|Win32" /rebuild
%dev_env% "kernelmode\project\undoabledisk\win_vista32\msvc90_vista32.vcproj" /project "ud_device_sv_vista32" /projectconfig "Release|Win32" /rebuild

::
:: application
::
%dev_env% "usermode\project\undoabledisk\win32\ud_dll_msvc90_w32.vcproj" /project "undoablediskdll_rtdll_w32" /projectconfig "Release|Win32" /rebuild
%dev_env% "usermode\project\undoabledisk\win32\ud_dll_rtstatic_msvc90_w32.vcproj" /project "undoablediskdll_rtstatic_w32" /projectconfig "Release|Win32" /rebuild
%dev_env% "usermode\project\undoabledisk\win32\ud_gui_msvc90_w32.vcproj" /project "ud_guiconsole_sv_rtdll_w32" /projectconfig "Release|Win32" /rebuild
%dev_env% "usermode\project\undoabledisk\win32\ud_msvc90_w32.vcproj" /project "undoabledisk_sv_w32" /projectconfig "Release|Win32" /rebuild

@goto end

:build_wvista32_multi

@set property_file="kernelmode\project\undoabledisk\win_vista32\ud_dev_mv_vista32.vsprops"
@set property_name="ud_dev_mv_vista32"
@call :create_property_file

::
:: driver
::
%dev_env% "kernelmode\project\ltmc\win_vista32\mcrypto.kernel.staticlib.vista32.msvc90.vcproj" /project "mcrypto.kernel.staticlib.vista32" /projectconfig "Release|Win32" /rebuild
%dev_env% "kernelmode\project\undoabledisk\win_vista32\msvc90_kclass_static_lib_vista32.vcproj" /project "kclass_vista32" /projectconfig "Release|Win32" /rebuild
%dev_env% "kernelmode\project\undoabledisk\win_vista32\msvc90_ud_multi_volume_vista32.vcproj" /project "ud_device_mv_vista32" /projectconfig "Release|Win32" /rebuild

::
:: application
::
%dev_env% "usermode\project\undoabledisk\win32\ud_dll_msvc90_w32.vcproj" /project "undoablediskdll_rtdll_w32" /projectconfig "Release|Win32" /rebuild
%dev_env% "usermode\project\undoabledisk\win32\ud_dll_rtstatic_msvc90_w32.vcproj" /project "undoablediskdll_rtstatic_w32" /projectconfig "Release|Win32" /rebuild
%dev_env% "usermode\project\undoabledisk\win32\ud_gui_multi_vol_msvc90_w32.vcproj" /project "ud_guiconsole_mv_rtdll_w32" /projectconfig "Release|Win32" /rebuild
%dev_env% "usermode\project\undoabledisk\win32\ud_multi_vol_msvc90_w32.vcproj" /project "undoabledisk_mv_w32" /projectconfig "Release|Win32" /rebuild

@goto end
::
:: [end] wvista32 building
::

::
:: [start] wvista64 building
::
:build_wvista64
@if "%drv_ver_short%"=="200" goto build_wvista64_single
@if "%drv_ver_short%"=="201" goto build_wvista64_single
@if "%drv_ver_short%"=="202" goto build_wvista64_single
@if "%drv_ver_short%"=="203" goto build_wvista64_single
@if "%drv_ver_short%"=="204" goto build_wvista64_single
@if "%drv_ver_short%"=="205" goto build_wvista64_single
@if "%drv_ver_short%"=="2ff" goto build_wvista64_single
                             
@if "%drv_ver_short%"=="3ff" goto build_wvista64_multi
@if "%drv_ver_short%"=="340" goto build_wvista64_multi

@if "%drv_ver_short%"=="600" goto build_wvista64_single
@if "%drv_ver_short%"=="601" goto build_wvista64_single
@if "%drv_ver_short%"=="602" goto build_wvista64_single
@if "%drv_ver_short%"=="603" goto build_wvista64_single
@if "%drv_ver_short%"=="604" goto build_wvista64_single
@if "%drv_ver_short%"=="605" goto build_wvista64_single
@if "%drv_ver_short%"=="6ff" goto build_wvista64_single
                          
@if "%drv_ver_short%"=="7ff" goto build_wvista64_multi
@if "%drv_ver_short%"=="740" goto build_wvista64_multi
@goto usage


:build_wvista64_single

@set property_file="kernelmode\project\undoabledisk\win_vista_amd64\ud_dev_sv_vista_amd64.vsprops"
@set property_name="ud_dev_sv_vista_amd64"
@call :create_property_file

::
:: driver
::
%dev_env% "kernelmode\project\ltmc\win_vista_amd64\mcrypto.kernel.staticlib.vista_amd64.msvc90.vcproj" /project "mcrypto.kernel.staticlib.vista_amd64" /projectconfig "Release|x64" /rebuild
%dev_env% "kernelmode\project\undoabledisk\win_vista_amd64\msvc90_kclass_static_lib_vista_amd64.vcproj" /project "kclass_vista_amd64" /projectconfig "Release|x64" /rebuild
%dev_env% "kernelmode\project\undoabledisk\win_vista_amd64\msvc90_vista_adm64.vcproj" /project "ud_device_sv_vista_amd64" /projectconfig "Release|x64" /rebuild

::
:: application
::
%dev_env% "usermode\project\undoabledisk\win_vista_amd64\ud_dll_msvc90_vista_amd64.vcproj" /project "undoablediskdll_rtdll_amd64" /projectconfig "Release|x64" /rebuild
%dev_env% "usermode\project\undoabledisk\win_vista_amd64\ud_dll_rtstatic_msvc90_vista_amd64.vcproj" /project "undoablediskdll_rtstatic_amd64" /projectconfig "Release|x64" /rebuild
%dev_env% "usermode\project\undoabledisk\win_vista_amd64\ud_gui_msvc90_vista_amd64.vcproj" /project "ud_guiconsole_sv_amd64" /projectconfig "Release|x64" /rebuild
%dev_env% "usermode\project\undoabledisk\win_vista_amd64\ud_msvc90_vista_amd64.vcproj" /project "undoabledisk_sv_amd64" /projectconfig "Release|x64" /rebuild

@goto end

:build_wvista64_multi

@set property_file="kernelmode\project\undoabledisk\win_vista_amd64\ud_dev_mv_vista_amd64.vsprops"
@set property_name="ud_dev_mv_vista_amd64"
@call :create_property_file

::
:: driver
::
%dev_env% "kernelmode\project\ltmc\win_vista_amd64\mcrypto.kernel.staticlib.vista_amd64.msvc90.vcproj" /project "mcrypto.kernel.staticlib.vista_amd64" /projectconfig "Release|x64" /rebuild
%dev_env% "kernelmode\project\undoabledisk\win_vista_amd64\msvc90_kclass_static_lib_vista_amd64.vcproj" /project "kclass_vista_amd64" /projectconfig "Release|x64" /rebuild
%dev_env% "kernelmode\project\undoabledisk\win_vista_amd64\msvc90_ud_multi_volume_vista_adm64.vcproj" /project "ud_device_mv_vista_amd64" /projectconfig "Release|x64" /rebuild

::
:: application
::
%dev_env% "usermode\project\undoabledisk\win_vista_amd64\ud_dll_msvc90_vista_amd64.vcproj" /project "undoablediskdll_rtdll_amd64" /projectconfig "Release|x64" /rebuild
%dev_env% "usermode\project\undoabledisk\win_vista_amd64\ud_dll_rtstatic_msvc90_vista_amd64.vcproj" /project "undoablediskdll_rtstatic_amd64" /projectconfig "Release|x64" /rebuild
%dev_env% "usermode\project\undoabledisk\win_vista_amd64\ud_gui_multi_vol_msvc90_vista_amd64.vcproj" /project "ud_guiconsole_mv_rtdll_amd64" /projectconfig "Release|x64" /rebuild
%dev_env% "usermode\project\undoabledisk\win_vista_amd64\ud_gui_multi_vol_rtstatic_msvc90_vista_amd64.vcproj" /project "ud_guiconsole_mv_rtstatic_amd64" /projectconfig "Release|x64" /rebuild
%dev_env% "usermode\project\undoabledisk\win_vista_amd64\ud_multi_vol_msvc90_vista_amd64.vcproj" /project "undoabledisk_mv_amd64" /projectconfig "Release|x64" /rebuild

@goto end
::
:: [end] wvista64 building
::


::
:: [start] function create_property_file
::
:create_property_file
@echo ^<?xml version="1.0" encoding="windows-1251"?^> > %property_file%
@echo ^<VisualStudioPropertySheet >> %property_file%
@echo     ProjectType="Visual C++" >> %property_file%
@echo     Version="8.00" >> %property_file%
@echo     Name=%property_name% >> %property_file%
@echo     ^> >> %property_file%
@echo     ^<UserMacro >> %property_file%
@echo         Name="driver_build" >> %property_file%
@echo         Value="%drv_ver%" >> %property_file%
@echo     /^> >> %property_file%
@echo ^</VisualStudioPropertySheet^> >> %property_file%
@goto :EOF
::
:: [end] function create_property_file
::

::
:: [start] helper block
::
:usage
@echo build.bat platform drv_ver dev_env
@echo     where:
@echo         platform - "wxp32"/"wvista32"/"wvista64"
@echo         drv_ver  ------------------------------------------------------- 
@echo                     Single
@echo                     200a - bitdisk  7               XP32   Vista32/64
@echo                     201a - surfcontrol              XP32   Vista32
@echo                     202a - touchbox                 -----------------
@echo                     203a - surfcontrol offline      XP32   Vista32
@echo                     204a - bitdisk PRO              XP32   Vista32/64
@echo                     205a - bitdisk internet kiosk   -----------------             
@echo                  -------------------------------------------------------
@echo                     Multi 
@echo                     3ffa - freeware                 XP32   Vista32/64
@echo                     340a - Bitdisk Multi            XP32   Vista32/64
@echo         dev_env  - path to 'devenv.com' (e.g.: "C:\devnet\2008\Common7\IDE\devenv.com")
@goto end
::
:: [end] helper block
::

:end
