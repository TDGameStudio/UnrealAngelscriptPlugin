#include "Bind_Console.h"

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

#include "AngelscriptBinds.h"
#include "AngelscriptEngine.h"
#include "AngelscriptSharedPtr.h"

#include "StartAngelscriptHeaders.h"
#include "as_context.h"
#include "as_definitions.h"
#include "as_module.h"
#include "as_objecttype.h"
#include "EndAngelscriptHeaders.h"

namespace
{
	TMap<FString, const void*> GScriptConsoleCommandOwners;

	asIScriptModule* FindConsoleCommandModule(asCScriptFunction& Caller, const FString& FunctionName)
	{
		if (Caller.module) return Caller.module;
		// Canonical global initializers belong to a definition graph rather than
		// a module shell. Resolve the callback only within that same graph.
		asIScriptModule* Module = nullptr;
		if (const asCDefinitions* Definitions = Caller.GetDefinitions())
		{
			for (asCScriptFunction* Candidate : Definitions->GetFunctions())
			{
				if (Candidate->GetObjectType() || !Candidate->module
					|| FunctionName != UTF8_TO_TCHAR(Candidate->GetName())
					|| FCStringAnsi::Strcmp(Caller.GetNamespace(), Candidate->GetNamespace()) != 0) continue;
				if (Module && Module != Candidate->module) return nullptr;
				Module = Candidate->module;
			}
		}
		return Module;
	}

	bool IsConsoleCommandCallback(asCScriptFunction& Function)
	{
		if (Function.GetObjectType() || Function.GetReturnTypeId() != asTYPEID_VOID || Function.GetParamCount() != 1) return false;
		const asCDataType* Parameter = Function.GetParameterDataType(0);
		if (!Parameter || !Parameter->IsReference() || !Parameter->IsReadOnly()
			|| Parameter->IsObjectHandle() || (Function.sourceValueParameterBorrows.GetLength()
				&& Function.sourceValueParameterBorrows[0])) return false;
		asDWORD Flags = 0;
		if (Function.GetParam(0, nullptr, &Flags) < 0 || (Flags & asTM_INOUTREF) == asTM_OUTREF) return false;
		const asCObjectType* Array = CastToObjectType(Parameter->GetTypeInfo());
		asIScriptEngine* SDK = Function.GetEngine();
		return Array && Array->GetSubTypeCount() == 1
			&& Array->GetTemplateDefinition() == SDK->GetTypeInfoByName("TArray")
			&& Array->GetSubType(0) == SDK->GetTypeInfoByName("FString");
	}

	asIScriptFunction* FindConsoleCommandCallback(asIScriptModule& Module, const FString& FunctionName, const asCScriptFunction& Caller)
	{
		asIScriptFunction* Match = nullptr;
		for (asUINT Index = 0; Index < Module.GetFunctionCount(); ++Index)
		{
			auto* Candidate = static_cast<asCScriptFunction*>(Module.GetFunctionByIndex(Index));
			if (!Candidate || FunctionName != UTF8_TO_TCHAR(Candidate->GetName())
				|| FCStringAnsi::Strcmp(Caller.GetNamespace(), Candidate->GetNamespace()) != 0
				|| Candidate->GetDefinitions() != Caller.GetDefinitions() || !IsConsoleCommandCallback(*Candidate)) continue;
			if (Match) return nullptr;
			Match = Candidate;
		}
		return Match;
	}
}

FScriptConsoleCommand::FScriptConsoleCommand(const FString& Name, const FString& FunctionName)
{
#if !UE_BUILD_SHIPPING
	auto* Context = FAngelscriptEngine::GetPreviousScriptContext();
	auto* Function = Context ? static_cast<asCScriptFunction*>(Context->GetFunction(0)) : nullptr;
	if (!Function)
	{
		return;
	}

	asIScriptModule* Module = FindConsoleCommandModule(*Function, FunctionName);

	asIScriptFunction* CallFunction = Module ? FindConsoleCommandCallback(*Module, FunctionName, *Function) : nullptr;
	if (CallFunction == nullptr)
	{
		asIScriptFunction* NamedFunction = Module ? Module->GetFunctionByName(TCHAR_TO_ANSI(*FunctionName)) : nullptr;
		const FString Message = NamedFunction == nullptr
			? FString::Printf(TEXT("Could not find global function '%s' to bind as console command."), *FunctionName)
			: FString::Printf(
				TEXT("Global function for console command must have signature `void %s(const TArray<FString>& Args)`"),
				*FunctionName);
		FAngelscriptEngine::Throw(TCHAR_TO_ANSI(*Message));
		return;
	}

	TAngelscriptSharedPtr<asIScriptFunction> FunctionPtr = CallFunction;
	if (IConsoleObject* Existing = IConsoleManager::Get().FindConsoleObject(*Name))
	{
		IConsoleManager::Get().UnregisterConsoleObject(Existing);
	}

	CommandName = Name;
	Command = IConsoleManager::Get().RegisterConsoleCommand(
		*Name,
		TEXT(""),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda(
			[FunctionPtr](const TArray<FString>& Arguments, UWorld* World)
			{
				if (!FunctionPtr.IsValid())
				{
					return;
				}

				asIScriptModule* FunctionModule = static_cast<asCScriptFunction*>(FunctionPtr.Get())->module;
				if (FunctionModule == nullptr)
				{
					return;
				}

				FAngelscriptContext ScriptContext(World, FunctionPtr->GetEngine());
				if (!PrepareAngelscriptContextWithLog(
					ScriptContext,
					FunctionPtr.Get(),
					TEXT("FScriptConsoleCommand")))
				{
					return;
				}
				ScriptContext->SetArgAddress(0, const_cast<TArray<FString>*>(&Arguments));
				ScriptContext->Execute();
			}));
	GScriptConsoleCommandOwners.Add(CommandName, this);
#endif
}

FScriptConsoleCommand::~FScriptConsoleCommand()
{
#if !UE_BUILD_SHIPPING
	const void* const* CurrentOwner = GScriptConsoleCommandOwners.Find(CommandName);
	if (CurrentOwner != nullptr && *CurrentOwner == this)
	{
		IConsoleObject* RegisteredCommand = IConsoleManager::Get().FindConsoleObject(*CommandName);
		if (RegisteredCommand == Command)
		{
			IConsoleManager::Get().UnregisterConsoleObject(Command);
		}
		GScriptConsoleCommandOwners.Remove(CommandName);
	}
#endif
}

void FAngelscriptConsoleBinds::ConstructIntVariable(
	void* Address,
	const FString& Name,
	const int32 DefaultValue,
	const FString& Help)
{
	new (Address) FScriptConsoleVariable<int32>(Name, DefaultValue, Help);
}

void FAngelscriptConsoleBinds::ConstructBoolVariable(
	void* Address,
	const FString& Name,
	const bool DefaultValue,
	const FString& Help)
{
	new (Address) FScriptConsoleVariable<bool>(Name, DefaultValue, Help);
}

void FAngelscriptConsoleBinds::ConstructFloatVariable(
	void* Address,
	const FString& Name,
	const float DefaultValue,
	const FString& Help)
{
	new (Address) FScriptConsoleVariable<float>(Name, DefaultValue, Help);
}

void FAngelscriptConsoleBinds::ConstructStringVariable(
	void* Address,
	const FString& Name,
	const FString& DefaultValue,
	const FString& Help)
{
	new (Address) FScriptConsoleVariable<FString>(Name, DefaultValue, Help);
}

void FAngelscriptConsoleBinds::DestructVariable(FScriptConsoleVariable<int32>* Address)
{
	Address->~FScriptConsoleVariable<int32>();
}

void FAngelscriptConsoleBinds::ConstructCommand(
	void* Address,
	const FString& Name,
	const FName& FunctionName)
{
	new (Address) FScriptConsoleCommand(Name, FunctionName.ToString());
}

void FAngelscriptConsoleBinds::DestructCommand(FScriptConsoleCommand* Address)
{
	Address->~FScriptConsoleCommand();
}
