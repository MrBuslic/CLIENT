#include "ProtocolDbWriter.h"

void Protocol_Db_Writer::run()
{
	protocol_ctrl = std::shared_ptr<ProtocolDBController>(new MongoProtocolDBController());
	protocol_connected = protocol_ctrl->tryConnect("", "", false);
	exec();
}

void Protocol_Db_Writer::add_message_db(std::vector<MsgFromProtocolDB> _msg)
{
	if (_msg.empty())
		return;
	if (protocol_connected && protocol_ctrl->isConnected())
		protocol_ctrl->insertProtocolDataArr(_msg);
}