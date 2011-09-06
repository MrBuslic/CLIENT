cd Server && call make_tlb.bat %1 && cd ..
cd COMMonitor && call make_tlb.bat %1 && cd ..
qmake -tp vc
devenv /build %1 /project Client Client.vcproj

mkdir Directives
copy /Y Server\TZ\WordParser\directives\directive.xml Directives\directive.xml

mkdir doc\Операторы
xcopy /Y /I Server\TZ\WordParser\Операторы doc\Операторы