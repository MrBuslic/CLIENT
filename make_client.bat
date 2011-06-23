cd Server && call make_tlb.bat release && cd ..
qmake -tp vc
devenv /build release /project Client Client.vcproj

