@echo off
setlocal
if not defined F4SE_ROOT (
 echo Set F4SE_ROOT to the source directory containing f4se, f4se_common and xbyak. 1>&2
 exit /b 1
)
if not defined IA_PYTHON set "IA_PYTHON=python"
pushd "%~dp0" || exit /b 1
"%IA_PYTHON%" -B make_v14_menu.py
if errorlevel 1 goto failed
set "OUT=..\_v14_test\F4SE\Plugins"
cl /nologo /utf-8 /std:c++17 /LD /EHsc /O2 /W3 /MT /I "%F4SE_ROOT%\f4se" /I "%F4SE_ROOT%" /Fe:"%OUT%\IsolatedAwareness.dll" IsolatedAwareness_v14.cpp /link /DEF:IsolatedAwareness.def /IMPLIB:IsolatedAwareness_v14.lib
if errorlevel 1 goto failed
popd
exit /b 0
:failed
popd
exit /b 1
