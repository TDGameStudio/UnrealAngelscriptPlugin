#pragma once

#include "BindTestHarness.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "angelscript.h"

namespace AngelscriptBindTest
{
struct FRuntimeTestModule
{
	FAngelscriptRuntime Runtime;
	FString ModuleName;
	FString Diagnostic;
	bool bReady = false;

	FRuntimeTestModule(FAutomationTestBase& Test, const TCHAR* InModuleName, const FString& Source)
		: ModuleName(InModuleName)
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/funclib-tests") / Id);
		if (!IFileManager::Get().MakeDirectory(*Root, true)
			|| !FFileHelper::SaveStringToFile(Source, *(Root / (ModuleName + TEXT(".as")))))
		{
			Diagnostic = TEXT("Failed to write temporary FunctionLibrary script file.");
			Test.AddError(Diagnostic);
			return;
		}

		FAngelscriptRuntimeStartupRequest Request{ true, true };
		Request.SourceRoots.Add(Root);
		Request.ScriptPackageName = TEXT("/Script/AngelscriptFuncLib_") + Id;
		Runtime.Start(Request);
		Diagnostic = Runtime.GetDiagnostic();
		bReady = Runtime.IsReady();
		if (!bReady)
		{
			Test.AddError(FString::Printf(TEXT("Module '%s' failed to compile: %s"), *ModuleName, *Diagnostic));
		}
	}

	bool IsValid() const { return bReady && Runtime.GetScriptEngine() != nullptr; }
	asIScriptEngine* GetEngine() const { return Runtime.GetScriptEngine(); }
	FAngelscriptEngine* GetRuntimeEngine() const
	{
		return Runtime.GetScriptEngine() ? FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine()) : nullptr;
	}

	asIScriptFunction* FindFunction(const TCHAR* NameOrDecl) const
	{
		if (!IsValid() || NameOrDecl == nullptr) return nullptr;
		asIScriptModule* Mod = Runtime.GetScriptEngine()->GetModule(TCHAR_TO_UTF8(*ModuleName));
		if (!Mod) return nullptr;

		FString Name(NameOrDecl);
		int32 ParenIdx = INDEX_NONE;
		if (Name.FindChar(TEXT('('), ParenIdx))
		{
			Name = Name.Left(ParenIdx).TrimEnd();
			int32 LastSpace = INDEX_NONE;
			if (Name.FindLastChar(TEXT(' '), LastSpace))
			{
				Name = Name.Mid(LastSpace + 1);
			}
		}
		if (asIScriptFunction* ByName = Mod->GetFunctionByName(TCHAR_TO_UTF8(*Name)))
		{
			return ByName;
		}
		return Mod->GetFunctionByDecl(TCHAR_TO_UTF8(NameOrDecl));
	}

	bool CallInt(const TCHAR* Decl, int32& OutValue) const
	{
		asIScriptFunction* Fn = FindFunction(Decl);
		FAngelscriptEngine* RuntimeEngine = GetRuntimeEngine();
		if (!Fn || !RuntimeEngine) return false;
		FAngelscriptEngineScope Scope(*RuntimeEngine);
		asIScriptContext* Ctx = GetEngine()->CreateContext();
		ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
		if (!Ctx || Ctx->Prepare(Fn) < 0 || Ctx->Execute() != asEXECUTION_FINISHED) return false;
		OutValue = static_cast<int32>(Ctx->GetReturnDWord());
		return true;
	}

	bool CallDouble(const TCHAR* Decl, double& OutValue) const
	{
		asIScriptFunction* Fn = FindFunction(Decl);
		FAngelscriptEngine* RuntimeEngine = GetRuntimeEngine();
		if (!Fn || !RuntimeEngine) return false;
		FAngelscriptEngineScope Scope(*RuntimeEngine);
		asIScriptContext* Ctx = GetEngine()->CreateContext();
		ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
		if (!Ctx || Ctx->Prepare(Fn) < 0 || Ctx->Execute() != asEXECUTION_FINISHED) return false;
		OutValue = Ctx->GetReturnDouble();
		return true;
	}

	template <typename TStruct>
	bool CallStruct(const TCHAR* Decl, TStruct& OutValue) const
	{
		asIScriptFunction* Fn = FindFunction(Decl);
		FAngelscriptEngine* RuntimeEngine = GetRuntimeEngine();
		if (!Fn || !RuntimeEngine) return false;
		FAngelscriptEngineScope Scope(*RuntimeEngine);
		asIScriptContext* Ctx = GetEngine()->CreateContext();
		ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
		if (!Ctx || Ctx->Prepare(Fn) < 0 || Ctx->Execute() != asEXECUTION_FINISHED) return false;
		const void* Ret = Ctx->GetReturnObject();
		if (!Ret) return false;
		OutValue = *static_cast<const TStruct*>(Ret);
		return true;
	}
};
}
