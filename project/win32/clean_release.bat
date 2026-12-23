@echo off
rem Deletes ALL compiled files of the Release configuration so that the next build compiles every .cpp from scratch.
rem Close Visual Studio first.
if exist "%~dp0Release" (
  rmdir /s /q "%~dp0Release"
  echo Release folder deleted. Now open the solution in Visual Studio and press Build Solution.
) else (
  echo Release folder not found - nothing to delete.
)
pause
