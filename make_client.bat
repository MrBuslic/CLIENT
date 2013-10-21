rem cd ServerSide\Build
rem call build.bat %1 
rem cd ..\.. 
rem call copy_src.bat
qmake -tp vc 
chcp 1251
devenv /build %1 /project Client Client.vcxproj 
mkdir Directives 
copy /Y ServerSide\Generator\result\xml\directive.xml Directives\directive.xml 
copy /Y ServerSide\Generator\result\xml\devices_map.xml devices_msg.xml 
mkdir doc\Операторы 
xcopy /Y /I ServerSide\Generator\result\js\Операторы doc\Операторы