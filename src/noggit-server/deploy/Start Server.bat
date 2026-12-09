@echo off
rem Starts the Noggit Live Session server in this window. Settings come from
rem ServerConfig\server.json (run "Setup Server.bat" first); type "help" for server commands.
title Noggit Live Session server
cd /d "%~dp0"
noggit-server.exe %*
if errorlevel 1 pause
