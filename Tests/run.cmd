@echo off
setlocal
pushd "%~dp0.."
if not exist build-tests mkdir build-tests
for %%t in (test_state test_motion test_hinge test_draw test_belt test_skin test_hud_visibility test_combat test_transfer test_live test_idle test_priority test_torch test_refill test_menu test_ui_input) do (
    cl /nologo /std:c++20 /EHsc /utf-8 /O2 /ISource /ITests\mock Tests\%%t.cpp /Fo:build-tests\%%t.obj /Fe:build-tests\%%t.exe || goto fail
    build-tests\%%t.exe || goto fail
)
popd
exit /b 0
:fail
popd
exit /b 1
