@echo off
setlocal
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
node tests/logic.cjs || exit /b 1
cl /nologo /O2 /LD /std:c17 /I"%JAVA_HOME%\include" /I"%JAVA_HOME%\include\win32" /Fo:build\ native\game_api.c native\bridge.c /link /OUT:build\arrow.dll /IMPLIB:build\arrow.lib || exit /b 1
javac -d build src/Engine.java tests/Check.java || exit /b 1
java -Djava.library.path=build -cp build cn.jieguo.mobile.Check
