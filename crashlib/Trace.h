#pragma once

#include <string>
#include <sstream>

class Trace_impl;

class
#ifdef LOGGING_EXPORTS
__declspec(dllexport)
#else
__declspec(dllimport)
#endif
Trace
{
public:
	enum MSGLVL
	{
		MSG_DEBUG = 1,
		MSG_INFO,
		MSG_WARN,
		MSG_ERROR,
		MSG_CRITICAL
	};

	Trace(const std::string& _name);
	~Trace();

	void Log(const MSGLVL lvl, const std::string& s);
	void Log(const std::string& s)
	{
		Log(MSG_INFO, s);
	};

	//////////////////////////////////////////////////////////////////////////

	static void SetOutputStream(std::ostream& oStr);
	static void SetOutputLevel(const MSGLVL lvl);

	static void DumpExecutionState();

	template<typename _T>
	Trace& operator <<(_T arg)
	{
		lineBuf << arg;
		return *this;
	};

	Trace& operator <<(MSGLVL lvl)
	{
		currentLvl = lvl;
		return *this;
	}

	typedef std::basic_ostream<char, std::char_traits<char> > CoutType;
	typedef CoutType& (*StandardEndLine)(CoutType&);
	Trace& operator<<(StandardEndLine manip)
	{
		//manip(lineBuf);
		Log(currentLvl, lineBuf.str());
		lineBuf.str("");
		return *this;
	} 

private:
	std::stringstream lineBuf;
	MSGLVL currentLvl;
	Trace_impl* pImpl;
};

