@if "%1"=="" goto usage
@if "%2"=="" goto usage
@if "%3"=="" goto usage
@if "%4"=="" goto usage

@set root_dir=%1
@set platform=%2
@set drv_type=%3
@set msvc_ver=vs%4

@echo root_dir=%root_dir%
@echo platform=%platform%
@echo drv_type=%drv_type%
@echo msvc_ver=%msvc_ver%

@pause

@if "%platform%"=="x86_32"  set km_dir=

@if "%drv_type%"=="singlevol" goto set_singlevol
@if "%drv_type%"=="multivol" goto set_udmultivol 
goto end

:set_singlevol
set km_drv_dir=undoabledisk
set km_drv_inf=undoablevolume.inf
goto make_dirs

:set_udmultivol
set km_drv_dir=udmultivol
set km_drv_inf=udmultivolume.inf
goto make_dirs

:make_dirs

@md %root_dir%
@if not exist %root_dir% goto err_make_dir

@md %root_dir%\%platform%
@if not exist %root_dir%\%platform% goto err_make_dir

@md %root_dir%\%platform%\h
@if not exist %root_dir%\%platform%\h goto err_make_dir

@md %root_dir%\%platform%\%drv_type%
@if not exist %root_dir%\%platform%\%drv_type% goto err_make_dir

@md %root_dir%\%platform%\%drv_type%\release
@if not exist %root_dir%\%platform%\%drv_type%\release goto err_make_dir

@copy kernelmode\source\undoabledisk\ctrl_params.cpp /B          %root_dir%\%platform%\h\ctrl_params.cpp /B
@copy kernelmode\source\undoabledisk\ctrl_params.h /B            %root_dir%\%platform%\h\ctrl_params.h /B
@copy kernelmode\source\undoabledisk\auth_info.h /B              %root_dir%\%platform%\h\auth_info.h /B
@copy kernelmode\source\undoabledisk\guard_info.h /B             %root_dir%\%platform%\h\guard_info.h /B
@copy kernelmode\source\undoabledisk\guard_pair.h /B             %root_dir%\%platform%\h\guard_pair.h /B
@copy kernelmode\source\undoabledisk\journal_info.h /B           %root_dir%\%platform%\h\journal_info.h /B
@copy kernelmode\source\undoabledisk\online_commit_support.h /B  %root_dir%\%platform%\h\online_commit_support.h /B
@copy kernelmode\source\undoabledisk\volume_info.h /B            %root_dir%\%platform%\h\volume_info.h /B
@copy kernelmode\source\undoabledisk\volume_pair.h /B            %root_dir%\%platform%\h\volume_pair.h /B
@copy kernelmode\source\undoabledisk\%km_drv_inf% /B             %root_dir%\%platform%\h\%km_drv_inf% /B
@copy usermode\source\undoabledisk\udiskcontrolstub.h /B         %root_dir%\%platform%\h\udiskcontrolstub.h /B
@copy usermode\source\undoabledisk\udiskcontrol_api_v1.h /B      %root_dir%\%platform%\h\udiskcontrol_api_v1.h /B
@copy usermode\source\undoabledisk\udiskcontrol_api_v2.h /B      %root_dir%\%platform%\h\udiskcontrol_api_v2.h /B

@if "%platform%"=="x86_32" goto copy_x86_32
@if "%platform%"=="x86_64" goto copy_x86_64
goto end

:copy_x86_32

@copy kernelmode\build\%msvc_ver%\%km_drv_dir%\winxp\release\*.sys /B %root_dir%\%platform%\%drv_type%\release\*.* /B
@copy kernelmode\build\%msvc_ver%\%km_drv_dir%\win_vista32\release\*.sys /B %root_dir%\%platform%\%drv_type%\release\*.* /B
@copy usermode\build\%msvc_ver%\%km_drv_dir%\win32\release\*.exe /B %root_dir%\%platform%\%drv_type%\release\*.* /B
@copy usermode\build\%msvc_ver%\undoabledisk\win32\release\*.dll /B %root_dir%\%platform%\%drv_type%\release\*.* /B
@copy usermode\build\%msvc_ver%\undoabledisk\win32\release\*.lib /B %root_dir%\%platform%\%drv_type%\release\*.* /B

@goto end

:copy_x86_64

@copy kernelmode\build\%msvc_ver%\%km_drv_dir%\win_vista_amd64\release\*.sys /B %root_dir%\%platform%\%drv_type%\release\*.* /B
@copy usermode\build\%msvc_ver%\%km_drv_dir%\win_vista_amd64\release\*.exe /B %root_dir%\%platform%\%drv_type%\release\*.* /B
@copy usermode\build\%msvc_ver%\undoabledisk\win_vista_amd64\release\*.dll /B %root_dir%\%platform%\%drv_type%\release\*.* /B
@copy usermode\build\%msvc_ver%\undoabledisk\win_vista_amd64\release\*.lib /B %root_dir%\%platform%\%drv_type%\release\*.* /B

@copy usermode\build\%msvc_ver%\%km_drv_dir%\win_vista_x64\release\*.exe /B %root_dir%\%platform%\%drv_type%\release\*.* /B
@copy usermode\build\%msvc_ver%\undoabledisk\win_vista_x64\release\*.dll /B %root_dir%\%platform%\%drv_type%\release\*.* /B
@copy usermode\build\%msvc_ver%\undoabledisk\win_vista_x64\release\*.lib /B %root_dir%\%platform%\%drv_type%\release\*.* /B
@goto end

:usage
@echo create_release.bat root_dir platform drv_type msvc_ver
@echo     where:
@echo         platform - "x86_32"/"x86_64"
@echo         drv_type - "singlevol" or "multivol"
@echo         msvc_ver - 2005/2009

@goto end

:err_make_dir
@echo error make directory

@goto end

:end