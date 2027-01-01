@echo off
rem SPDX-License-Identifier: MIT
rem Run from repository root in a Visual Studio x64 Native Tools prompt.
if not exist .scratch\host-tests mkdir .scratch\host-tests
for %%N in (2 64 256) do (
  cl /nologo /W4 /WX /TC /std:c11 /DSERIAL_RX_BUFFER_SIZE=%%N tests\serial_uart_test.c /Fo.scratch\host-tests\uart%%N.obj /Fe.scratch\host-tests\uart%%N.exe
  if errorlevel 1 exit /b 1
  .scratch\host-tests\uart%%N.exe
  if errorlevel 1 exit /b 1
)
for %%N in (serial_print timing_delay) do (
  cl /nologo /W4 /WX /EHsc /I src /I arduino\hardware\uc3bduino\avr32\cores\uc3bduino /I arduino\hardware\uc3bduino\avr32\variants\uc3b0256 tests\%%N_test.cpp /Fo.scratch\host-tests\%%N.obj /Fe.scratch\host-tests\%%N.exe
  if errorlevel 1 exit /b 1
  .scratch\host-tests\%%N.exe
  if errorlevel 1 exit /b 1
)
cl /nologo /W4 /WX /TC /std:c11 tests\timing_snapshot_test.c /Fo.scratch\host-tests\snapshot.obj /Fe.scratch\host-tests\snapshot.exe
if errorlevel 1 exit /b 1
.scratch\host-tests\snapshot.exe
if errorlevel 1 exit /b 1
cl /nologo /W4 /WX /TC /std:c11 tests\adc_test.c /Fo.scratch\host-tests\adc.obj /Fe.scratch\host-tests\adc.exe
if errorlevel 1 exit /b 1
.scratch\host-tests\adc.exe
if errorlevel 1 exit /b 1
for %%N in (0 1 2) do (
  cl /nologo /W4 /WX /EHsc /DADC_TEST_MODE=%%N /I src /I arduino\hardware\uc3bduino\avr32\cores\uc3bduino /I arduino\hardware\uc3bduino\avr32\variants\uc3b0256 tests\analog_api_test.cpp /Fo.scratch\host-tests\analog%%N.obj /Fe.scratch\host-tests\analog%%N.exe
  if errorlevel 1 exit /b 1
  .scratch\host-tests\analog%%N.exe
  if errorlevel 1 exit /b 1
)
call tests\run-usb-host-tests.cmd
if errorlevel 1 exit /b 1
for %%F in (12000000 16000000) do (
  cl /nologo /W4 /WX /TC /std:c11 /DTEST_DMA_HZ=%%F tests\spi_hal_test.c /Fo.scratch\host-tests\spi_hal.obj /Fe.scratch\host-tests\spi_hal.exe
  if errorlevel 1 exit /b 1
  .scratch\host-tests\spi_hal.exe
  if errorlevel 1 exit /b 1
)
cl /nologo /W4 /WX /EHsc /I src /I arduino\hardware\uc3bduino\avr32\cores\uc3bduino /I arduino\hardware\uc3bduino\avr32\variants\uc3b0256 tests\spi_api_test.cpp /Fo.scratch\host-tests\spi_api.obj /Fe.scratch\host-tests\spi_api.exe
if errorlevel 1 exit /b 1
.scratch\host-tests\spi_api.exe
if errorlevel 1 exit /b 1
cl /nologo /W4 /WX /TC /std:c11 tests\i2c_hal_test.c /Fo.scratch\host-tests\i2c_hal.obj /Fe.scratch\host-tests\i2c_hal.exe
if errorlevel 1 exit /b 1
.scratch\host-tests\i2c_hal.exe
if errorlevel 1 exit /b 1
cl /nologo /W4 /WX /EHsc /I src /I arduino\hardware\uc3bduino\avr32\cores\uc3bduino /I arduino\hardware\uc3bduino\avr32\variants\uc3b0256 tests\wire_api_test.cpp /Fo.scratch\host-tests\wire_api.obj /Fe.scratch\host-tests\wire_api.exe
if errorlevel 1 exit /b 1
.scratch\host-tests\wire_api.exe
if errorlevel 1 exit /b 1
for %%R in (0 1 2) do (
  cl /nologo /W4 /WX /EHsc /DUC3BDUINO_SPI_ROUTE=%%R /I src /I arduino\hardware\uc3bduino\avr32\cores\uc3bduino /I arduino\hardware\uc3bduino\avr32\variants\uc3b0256 tests\spi_variant_test.cpp /Fo.scratch\host-tests\variant%%R.obj /Fe.scratch\host-tests\variant%%R.exe
  if errorlevel 1 exit /b 1
  .scratch\host-tests\variant%%R.exe
  if errorlevel 1 exit /b 1
)
cl /nologo /W4 /WX /EHsc /I src /I arduino\hardware\uc3bduino\avr32\cores\uc3bduino /I arduino\hardware\uc3bduino\avr32\variants\uc3b0256 /I arduino\hardware\uc3bduino\avr32\libraries\UC3Bduino_ILI9341\src tests\ili9341_test.cpp /Fo.scratch\host-tests\ili9341.obj /Fe.scratch\host-tests\ili9341.exe
if errorlevel 1 exit /b 1
.scratch\host-tests\ili9341.exe
if errorlevel 1 exit /b 1
cl /nologo /W4 /WX /EHsc /I arduino\hardware\uc3bduino\avr32\cores\uc3bduino tests\arduino_compat_test.cpp /Fo.scratch\host-tests\compat.obj /Fe.scratch\host-tests\compat.exe
if errorlevel 1 exit /b 1
.scratch\host-tests\compat.exe
exit /b %errorlevel%
