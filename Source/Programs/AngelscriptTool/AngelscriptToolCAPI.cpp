#define ANGELSCRIPTTOOL_EXPORTS 1
#include "AngelscriptToolCAPI.h"

#include "CoreMinimal.h"
#include "RequiredProgramMainCPPInclude.h"
#include "AngelscriptToolWorkspace.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

#include <cstdlib>
#include <cstring>
#include <mutex>

IMPLEMENT_APPLICATION(AngelscriptTool, "AngelscriptTool");

namespace UE::Angelscript::Tool::CAPIPrivate
{
	static std::once_flag GToolRuntimeInitOnce;

	static void EnsureToolRuntimeInitialized()
	{
		std::call_once(GToolRuntimeInitOnce, []()
		{
			GEngineLoop.PreInit(TEXT("-Silent -NoSplash -NoLogTimes -SingleThread"));
			std::atexit([]()
			{
				FEngineLoop::AppExit();
			});
		});
	}

	static char* AllocUtf8String(const FString& InStr)
	{
		FTCHARToUTF8 Utf8(*InStr);
		const size_t ByteLen = static_cast<size_t>(Utf8.Length());
		char* Buffer = static_cast<char*>(std::malloc(ByteLen + 1));
		if (!Buffer)
		{
			return nullptr;
		}
		if (ByteLen > 0)
		{
			std::memcpy(Buffer, Utf8.Get(), ByteLen);
		}
		Buffer[ByteLen] = '\0';
		return Buffer;
	}

	static FString FromUtf8(const char* Str)
	{
		if (!Str || Str[0] == '\0')
		{
			return FString();
		}
		return FString(UTF8_TO_TCHAR(Str));
	}

	static bool ParseTargetFilesJson(const char* TargetFilesJson, TArray<FString>& OutFiles, FString& OutError)
	{
		OutFiles.Reset();
		if (!TargetFilesJson || TargetFilesJson[0] == '\0')
		{
			return true;
		}

		const FString JsonStr = FromUtf8(TargetFilesJson).TrimStartAndEnd();
		if (JsonStr.IsEmpty() || JsonStr == TEXT("[]"))
		{
			return true;
		}

		TArray<TSharedPtr<FJsonValue>> JsonArray;
		TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonStr);
		if (!FJsonSerializer::Deserialize(Reader, JsonArray))
		{
			OutError = TEXT("Invalid TargetFilesJson: expected JSON array of strings");
			return false;
		}

		OutFiles.Reserve(JsonArray.Num());
		for (const TSharedPtr<FJsonValue>& Val : JsonArray)
		{
			FString Path;
			if (!Val.IsValid() || !Val->TryGetString(Path))
			{
				OutError = TEXT("Invalid TargetFilesJson: all elements must be strings");
				return false;
			}
			OutFiles.Add(MoveTemp(Path));
		}
		return true;
	}
}

extern "C"
{
	AS_TOOL_CAPI void* as_tool_create(const char* HostOrPackPath, const char* ScriptRoot, char** OutError)
	{
		using namespace UE::Angelscript::Tool;
		using namespace UE::Angelscript::Tool::CAPIPrivate;

		EnsureToolRuntimeInitialized();

		if (OutError)
		{
			*OutError = nullptr;
		}

		FToolWorkspaceConfig Config;
		Config.ExplicitHostOrPackPath = FromUtf8(HostOrPackPath);
		Config.ScriptRoot = FromUtf8(ScriptRoot);

		TUniquePtr<FAngelscriptToolWorkspace> Workspace = MakeUnique<FAngelscriptToolWorkspace>();
		FString InitError;
		if (!Workspace->Initialize(Config, InitError))
		{
			if (OutError)
			{
				*OutError = AllocUtf8String(InitError);
			}
			return nullptr;
		}

		return Workspace.Release();
	}

	AS_TOOL_CAPI char* as_tool_check(void* Handle, const char* TargetFilesJson, int bEnableStaticChecks)
	{
		using namespace UE::Angelscript::Tool;
		using namespace UE::Angelscript::Tool::CAPIPrivate;

		if (!Handle)
		{
			FToolCheckResult Res;
			Res.bSuccess = false;
			Res.bInfrastructureError = true;
			Res.ErrorMessage = TEXT("Null workspace handle");
			return AllocUtf8String(FAngelscriptToolWorkspace::FormatCheckResultJson(Res));
		}

		TArray<FString> TargetFiles;
		FString ParseError;
		if (!ParseTargetFilesJson(TargetFilesJson, TargetFiles, ParseError))
		{
			FToolCheckResult Res;
			Res.bSuccess = false;
			Res.bInfrastructureError = true;
			Res.ErrorMessage = ParseError;
			return AllocUtf8String(FAngelscriptToolWorkspace::FormatCheckResultJson(Res));
		}

		const FAngelscriptToolWorkspace* Workspace = static_cast<const FAngelscriptToolWorkspace*>(Handle);
		const FToolCheckResult Result = Workspace->Check(TargetFiles, bEnableStaticChecks != 0);
		return AllocUtf8String(FAngelscriptToolWorkspace::FormatCheckResultJson(Result));
	}

	AS_TOOL_CAPI char* as_tool_inspect(void* Handle, const char* SymbolName)
	{
		using namespace UE::Angelscript::Tool;
		using namespace UE::Angelscript::Tool::CAPIPrivate;

		if (!Handle)
		{
			FToolInspectResult Res;
			Res.bFound = false;
			Res.Query = FromUtf8(SymbolName);
			return AllocUtf8String(FAngelscriptToolWorkspace::FormatInspectResultJson(Res));
		}

		const FAngelscriptToolWorkspace* Workspace = static_cast<const FAngelscriptToolWorkspace*>(Handle);
		const FToolInspectResult Result = Workspace->InspectSymbol(FromUtf8(SymbolName));
		return AllocUtf8String(FAngelscriptToolWorkspace::FormatInspectResultJson(Result));
	}

	AS_TOOL_CAPI char* as_tool_symbols(void* Handle, const char* FilterGlob, int MaxResults)
	{
		using namespace UE::Angelscript::Tool;
		using namespace UE::Angelscript::Tool::CAPIPrivate;

		if (!Handle)
		{
			return AllocUtf8String(FAngelscriptToolWorkspace::FormatSymbolsJson(TArray<FToolSymbolSummary>()));
		}

		const FAngelscriptToolWorkspace* Workspace = static_cast<const FAngelscriptToolWorkspace*>(Handle);
		const TArray<FToolSymbolSummary> Symbols = Workspace->ListSymbols(FromUtf8(FilterGlob), MaxResults > 0 ? MaxResults : 500);
		return AllocUtf8String(FAngelscriptToolWorkspace::FormatSymbolsJson(Symbols));
	}

	AS_TOOL_CAPI void as_tool_free_string(char* Str)
	{
		if (Str)
		{
			std::free(Str);
		}
	}

	AS_TOOL_CAPI void as_tool_destroy(void* Handle)
	{
		using namespace UE::Angelscript::Tool;

		if (Handle)
		{
			delete static_cast<FAngelscriptToolWorkspace*>(Handle);
		}
	}
}
