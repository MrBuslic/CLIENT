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
