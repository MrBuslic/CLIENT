cd Server && call make_tlb.bat release && cd ..
cd COMMonitor && call make_tlb.bat release && cd ..
qmake -tp vc
devenv /build release /project Client Client.vcproj

mkdir Directives
copy /Y Server\TZ\WordParser\directives\directive.xml Directives\directive.xml

mkdir doc\Операторы
xcopy /Y /I Server\TZ\WordParser\Операторы doc\Операторы