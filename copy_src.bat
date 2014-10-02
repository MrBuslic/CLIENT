SET CONF=%1
IF x%CONF% == x (
  SET CONF=Debug
) 

copy ..\\Build\\Build_%CONF%\\TLB\\comapp1.h comapp1.h /Y
copy ..\\Build\\Build_%CONF%\\TLB\\comapp1.cpp comapp1.cpp /Y
copy ..\\Build\\Build_%CONF%\\TLB\\comapp2.h comapp2.h /Y
copy ..\\Build\\Build_%CONF%\\TLB\\comapp2.cpp comapp2.cpp /Y
copy ..\\Build\\Build_%CONF%\\TLB\\comapp3.h comapp3.h /Y
copy ..\\Build\\Build_%CONF%\\TLB\\comapp3.cpp comapp3.cpp /Y
copy ..\\Build\\Build_%CONF%\\TLB\\bto_srv.h bto_srv.h /Y
copy ..\\Build\\Build_%CONF%\\TLB\\bto_srv.cpp bto_srv.cpp /Y
copy ..\\Build\\Build_%CONF%\\TLB\\common.h common.h /Y
copy ..\\Build\\Build_%CONF%\\TLB\\common.cpp common.cpp /Y
copy ..\\Build\\Build_%CONF%\\TLB\\kpa_mch2.h kpa_mch2.h /Y
copy ..\\Build\\Build_%CONF%\\TLB\\kpa_mch2.cpp kpa_mch2.cpp /Y
copy ..\\ServerSide\\src\\Tools\\log_message.hpp log_message.hpp /Y
copy ..\\Build\\Build_%CONF%\\TLB\\comapp1.cpp ..\\Build\\Build_%CONF%\\client\\comapp1.cpp /Y
copy ..\\Build\\Build_%CONF%\\TLB\\comapp2.cpp ..\\Build\\Build_%CONF%\\client\\comapp2.cpp /Y
copy ..\\Build\\Build_%CONF%\\TLB\\comapp3.cpp ..\\Build\\Build_%CONF%\\client\\comapp3.cpp /Y
copy ..\\Build\\Build_%CONF%\\TLB\\bto_srv.cpp ..\\Build\\Build_%CONF%\\client\\bto_srv.cpp /Y
copy ..\\Build\\Build_%CONF%\\TLB\\kpa_mch2.cpp ..\\Build\\Build_%CONF%\\client\\kpa_mch2.cpp /Y
mkdir ..\\Build\\Build_%CONF%\\client\\crashlib
copy ..\\vendor\\crashlib\\%CONF%\\logging.dll ..\\Build\\Build_%CONF%\\client\\%CONF%\\crashlib\\logging.dll /Y
copy ..\\vendor\\crashlib\\logging.lib ..\\Build\\Build_%CONF%\\client\\crashlib\\logging.lib /Y
mkdir ..\\Build\\Build_%CONF%\\client\\%CONF%\\directives
copy ..\\Build\\Build_%CONF%\\result\\xml\\directive.xml ..\\Build\\Build_%CONF%\\client\\%CONF%\\directives\\directive.xml /Y
copy ..\\Build\\Build_%CONF%\\result\\xml\\okdata.xml ..\\Build\\Build_%CONF%\\client\\%CONF%\\okdata.xml /Y
copy ..\\Build\\Build_%CONF%\\result\\xml\\devices_map.xml ..\\Build\\Build_%CONF%\\client\\%CONF%\\devices_map.xml /Y
copy ..\\Build\\Build_%CONF%\\result\\xml\\indicators.txt ..\\Build\\Build_%CONF%\\client\\%CONF%\\indicators.txt /Y