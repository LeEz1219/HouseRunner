@echo off
rem Place beside the staged HouseRunner.exe. Only the launch size is overridden.
start "" "%~dp0HouseRunner.exe" -windowed -ResX=1920 -ResY=1200 -Runner1920
