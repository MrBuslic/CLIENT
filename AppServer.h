#pragma once

#include "comapp1.h"
#include "comapp2.h"
#include "comapp3.h"
#include "bto_srv.h"
#include "common.h"
#include "kpa_mch2.h"

#include <loki/Singleton.h>
#include <boost/noncopyable.hpp>

class AppServer;

///Опредение глобального объекта связи с сервером
typedef Loki::SingletonHolder<AppServer, Loki::CreateUsingNew, Loki::NoDestroy> TheServer;

/**
 * \brief Класс доступа к функциям сервера
 *
 *	Интерфейс взаимодействия с сервером. Существует в системе в единственном числе.
 *	Используется для:
 *  - вызова операторов и директив сервера
 *  - получения сообщений об обменах по МКО
 */
class AppServer : public comapp1Lib::MApplication, public boost::noncopyable
{
	friend struct Loki::CreateUsingNew<AppServer>;
	AppServer(){};
	~AppServer(){};
};
