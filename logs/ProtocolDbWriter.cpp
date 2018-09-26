#include "ProtocolDbWriter.h"

void Protocol_Db_Writer::run()
{
	protocol_ctrl = std::shared_ptr<ProtocolDBController>(new MongoProtocolDBController());
	if (!protocol_ctrl->tryConnect("", "", false))
		return;
	exec();
}

void Protocol_Db_Writer::add_message_db(std::vector<MsgFromProtocolDB> _msg)
{
	protocol_ctrl->insertProtocolDataArr(_msg);
}