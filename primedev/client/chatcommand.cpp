#include "core/convar/convar.h"
#include "core/convar/concommand.h"
#include "localchatwriter.h"

// note: isIngameChat is an int64 because the whole register the arg is stored in needs to be 0'd out to work
// if isIngameChat is false, we use network chat instead
void(__fastcall* o_ClientSayText)(void* a1, const char* message, uint64_t isIngameChat, bool isTeamChat);

static void h_ClientSayText(void* a1, const char* message, uint64_t isIngameChat, bool isTeamChat) {
	std::string processedMessage = message;

	spdlog::info("h_ClientSayText called with {}", processedMessage);

	if (g_pSquirrel<ScriptContext::CLIENT> && g_pSquirrel<ScriptContext::CLIENT>->m_pSQVM) {
		spdlog::info("Squirrel VM available, calling ProcessChatMessage");

		SQRESULT callResult = g_pSquirrel<ScriptContext::CLIENT>->Call("ProcessChatMessage", processedMessage, isTeamChat);

		spdlog::info("ProcessChatMessage SQRESULT: {}", callResult);

		SQObject* ret_val =
			&g_pSquirrel<ScriptContext::CLIENT>->m_pSQVM->sqvm->_stack[g_pSquirrel<ScriptContext::CLIENT>->m_pSQVM->sqvm->_top - 1];

		spdlog::info("ProcessChatMessage ret_val: {}", ret_val->_VAL.asString->_val);

		processedMessage = ret_val->_VAL.asString->_val;
	}

	spdlog::info("Running native ClientSayText");

	o_ClientSayText(a1, processedMessage.c_str(), isIngameChat, isTeamChat);
}

void ClientSayText(void* a1, const char* message, uint64_t isIngameChat, bool isTeamChat) {
	spdlog::info("Running h_ClientSayText with: {}", message);
	h_ClientSayText(a1, message, isIngameChat, isTeamChat);
}

void ConCommand_say(const CCommand& args)
{
	if (args.ArgC() >= 2)
		ClientSayText(nullptr, args.ArgS(), true, false);
}

void ConCommand_say_team(const CCommand& args)
{
	if (args.ArgC() >= 2)
		ClientSayText(nullptr, args.ArgS(), true, true);
}

void ConCommand_log(const CCommand& args)
{
	if (args.ArgC() >= 2)
	{
		LocalChatWriter(LocalChatWriter::GameContext).WriteLine(args.ArgS());
	}
}

ON_DLL_LOAD_CLIENT_RELIESON("engine.dll", ClientChatCommand, ConCommand, (CModule module))
{
	o_ClientSayText =
		module.Offset(0x54780).RCast<void(__fastcall*)(void* a1, const char* message, uint64_t isIngameChat, bool isTeamChat)>();
	HookAttach(&(PVOID&)o_ClientSayText, (PVOID)h_ClientSayText);
	RegisterConCommand("say", ConCommand_say, "Enters a message in public chat", FCVAR_CLIENTDLL);
	RegisterConCommand("say_team", ConCommand_say_team, "Enters a message in team chat", FCVAR_CLIENTDLL);
	RegisterConCommand("log", ConCommand_log, "Log a message to the local chat window", FCVAR_CLIENTDLL);
}
