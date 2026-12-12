@echo off
setlocal
cd /d "%~dp0"
where clang >nul 2>&1 || exit /b 1
where lld-link >nul 2>&1 || exit /b 1
for %%L in (kernel32 user32 gdi32 advapi32 comctl32 comdlg32) do (
  lld-link /lib /def:%%L.def /machine:x64 /out:%%L.lib || exit /b 1
)
clang --target=x86_64-pc-windows-msvc -O2 -ffreestanding -fno-stack-protector -fshort-wchar -c GTX1060_RGB_v22.c -o GTX1060_RGB_v22.obj || exit /b 1
lld-link /subsystem:windows /entry:mainCRTStartup /nodefaultlib /out:..\GTX1060_RGB_Control_v22.exe GTX1060_RGB_v22.obj app.res kernel32.lib user32.lib gdi32.lib advapi32.lib comctl32.lib comdlg32.lib || exit /b 1
echo Build complete.
