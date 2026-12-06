#include "CoreMinimal.h"
#include "RequiredProgramMainCPPInclude.h"
#include "AngelscriptToolWorkspace.h"
#include "HAL/PlatformMisc.h"
#include "Misc/Paths.h"

#include <cstdio>

IMPLEMENT_APPLICATION(AngelscriptCLI, "AngelscriptCLI");

namespace UE::Angelscript::Tool::CLIPrivate
{
	static void WriteUtf8Stdout(const FString& Text)
	{
		FTCHARToUTF8 Utf8(*Text);
		if (Utf8.Length() > 0)
		{
			std::fwrite(Utf8.Get(), 1, static_cast<size_t>(Utf8.Length()), stdout);
		}
		std::fflush(stdout);
	}

	static void WriteUtf8Stderr(const FString& Text)
	{
		FTCHARToUTF8 Utf8(*Text);
		if (Utf8.Length() > 0)
		{
			std::fwrite(Utf8.Get(), 1, static_cast<size_t>(Utf8.Length()), stderr);
		}
		std::fflush(stderr);
	}

	static void PrintUsage()
	{
		const FString Usage =
			TEXT("AngelscriptCLI - Standalone UE AngelScript static checker & symbol inspector\n")
			TEXT("\n")
			TEXT("Usage:\n")
			TEXT("  AngelscriptCLI check [options] [file1.as file2.as ...]\n")
			TEXT("  AngelscriptCLI inspect <SymbolName> [options]\n")
			TEXT("  AngelscriptCLI symbols [options]\n")
			TEXT("\n")
			TEXT("Options:\n")
			TEXT("  --host <path>          Explicit path to ModuleCache.aspack or HostSnapshot.asdef\n")
			TEXT("  --cache <path>         Alias for --host\n")
			TEXT("  --script-root <dir>    Project Script/ root directory\n")
			TEXT("  --format <text|json>   Output format (default: text)\n")
			TEXT("  --static-checks        Enable AST static checks (default)\n")
			TEXT("  --no-static-checks     Disable AST static checks\n")
			TEXT("  --filter <glob>        Wildcard filter for 'symbols' (e.g. \"FVector*\")\n")
			TEXT("  --max-results <N>      Max symbols returned by 'symbols' (default: 500)\n")
			TEXT("  -D <NAME>              Add preprocessor define\n")
			TEXT("  -h, --help             Show this help message\n")
			TEXT("\n")
			TEXT("Exit codes:\n")
			TEXT("  0  Clean / success\n")
			TEXT("  1  Script check reported one or more errors (or symbol not found)\n")
			TEXT("  2  Usage, host snapshot, or infrastructure error\n");
		WriteUtf8Stdout(Usage);
	}

	static int32 EmitInfraError(const FString& Message, bool bJson)
	{
		if (bJson)
		{
			FToolCheckResult Res;
			Res.bSuccess = false;
			Res.bInfrastructureError = true;
			Res.ErrorMessage = Message;
			WriteUtf8Stdout(FAngelscriptToolWorkspace::FormatCheckResultJson(Res) + TEXT("\n"));
		}
		else
		{
			WriteUtf8Stderr(FString::Printf(TEXT("error: %s\n"), *Message));
		}
		return 2;
	}
}

INT32_MAIN_INT32_ARGC_TCHAR_ARGV()
{
	using namespace UE::Angelscript::Tool;
	using namespace UE::Angelscript::Tool::CLIPrivate;

	// Initialize minimal UE Core runtime in silent mode so UE logs never pollute stdout.
	GEngineLoop.PreInit(TEXT("-Silent -NoSplash -NoLogTimes"));

	// UE PreInit changes CWD to Binaries/Win64; resolve relative CLI paths against LaunchDir().
	const FString LaunchDir = FPlatformMisc::LaunchDir();
	auto ResolveCliPath = [&LaunchDir](const FString& InPath) -> FString
	{
		if (InPath.IsEmpty() || !FPaths::IsRelative(InPath))
		{
			return InPath;
		}
		FString Combined = FPaths::Combine(LaunchDir, InPath);
		FPaths::CollapseRelativeDirectories(Combined);
		FPaths::NormalizeFilename(Combined);
		return Combined;
	};

	TArray<FString> Args;
	Args.Reserve(ArgC > 1 ? ArgC - 1 : 0);
	for (int32 i = 1; i < ArgC; ++i)
	{
		Args.Add(FString(ArgV[i]));
	}

	if (Args.Num() == 0 || Args[0] == TEXT("-h") || Args[0] == TEXT("--help") || Args[0] == TEXT("help"))
	{
		PrintUsage();
		FEngineLoop::AppExit();
		return 0;
	}

	const FString Command = Args[0].ToLower();
	FToolWorkspaceConfig Config;
	FString Format = TEXT("text");
	bool bEnableStaticChecks = true;
	bool bVerifyMode = false;
	FString VerifyPrefix = TEXT("expected");
	FString FilterGlob;
	int32 MaxResults = 500;
	TArray<FString> Positionals;

	for (int32 i = 1; i < Args.Num(); ++i)
	{
		const FString& Arg = Args[i];
		if (Arg == TEXT("-h") || Arg == TEXT("--help"))
		{
			PrintUsage();
			FEngineLoop::AppExit();
			return 0;
		}
		else if ((Arg == TEXT("--host") || Arg == TEXT("--cache")) && i + 1 < Args.Num())
		{
			Config.ExplicitHostOrPackPath = ResolveCliPath(Args[++i]);
		}
		else if (Arg == TEXT("--script-root") && i + 1 < Args.Num())
		{
			Config.ScriptRoot = ResolveCliPath(Args[++i]);
		}
		else if (Arg == TEXT("--format") && i + 1 < Args.Num())
		{
			Format = Args[++i].ToLower();
		}
		else if (Arg == TEXT("--static-checks"))
		{
			bEnableStaticChecks = true;
		}
		else if (Arg == TEXT("--no-static-checks"))
		{
			bEnableStaticChecks = false;
		}
		else if (Arg == TEXT("--verify"))
		{
			bVerifyMode = true;
		}
		else if (Arg == TEXT("--verify-prefix") && i + 1 < Args.Num())
		{
			VerifyPrefix = Args[++i];
		}
		else if (Arg == TEXT("--filter") && i + 1 < Args.Num())
		{
			FilterGlob = Args[++i];
		}
		else if (Arg == TEXT("--max-results") && i + 1 < Args.Num())
		{
			MaxResults = FCString::Atoi(*Args[++i]);
		}
		else if (Arg == TEXT("-D") && i + 1 < Args.Num())
		{
			Config.PreprocessorDefines.Add(Args[++i]);
		}
		else if (Arg.StartsWith(TEXT("-D")) && Arg.Len() > 2)
		{
			Config.PreprocessorDefines.Add(Arg.Mid(2));
		}
		else if (Arg.StartsWith(TEXT("-")))
		{
			const int32 Code = EmitInfraError(FString::Printf(TEXT("Unknown option: %s"), *Arg), Format == TEXT("json"));
			FEngineLoop::AppExit();
			return Code;
		}
		else
		{
			Positionals.Add(Arg);
		}
	}

	const bool bJson = (Format == TEXT("json"));
	if (!bJson && Format != TEXT("text"))
	{
		const int32 Code = EmitInfraError(FString::Printf(TEXT("Unsupported --format '%s' (expected 'text' or 'json')"), *Format), false);
		FEngineLoop::AppExit();
		return Code;
	}

	if (Command != TEXT("check") && Command != TEXT("inspect") && Command != TEXT("symbols"))
	{
		const int32 Code = EmitInfraError(FString::Printf(TEXT("Unknown command: %s (expected check, inspect, or symbols)"), *Command), bJson);
		FEngineLoop::AppExit();
		return Code;
	}

	int32 ExitCode = 0;
	{
		FAngelscriptToolWorkspace Workspace;
		FString InitError;
		if (!Workspace.Initialize(Config, InitError))
		{
			ExitCode = EmitInfraError(InitError, bJson);
		}
		else if (Command == TEXT("check"))
		{
			TArray<FString> ResolvedFiles;
			ResolvedFiles.Reserve(Positionals.Num());
			for (const FString& FileArg : Positionals)
			{
				ResolvedFiles.Add(ResolveCliPath(FileArg));
			}
			const FToolCheckResult Result = bVerifyMode
				? Workspace.Verify(ResolvedFiles, bEnableStaticChecks, VerifyPrefix)
				: Workspace.Check(ResolvedFiles, bEnableStaticChecks);
			if (bJson)
			{
				WriteUtf8Stdout(FAngelscriptToolWorkspace::FormatCheckResultJson(Result) + TEXT("\n"));
			}
			else
			{
				WriteUtf8Stdout(FAngelscriptToolWorkspace::FormatCheckResultText(Result));
			}

			if (Result.bInfrastructureError)
			{
				ExitCode = 2;
			}
			else if (!Result.bSuccess)
			{
				ExitCode = 1;
			}
			else
			{
				ExitCode = 0;
			}
		}
		else if (Command == TEXT("inspect"))
		{
			if (Positionals.Num() == 0)
			{
				ExitCode = EmitInfraError(TEXT("inspect requires a <SymbolName> argument"), bJson);
			}
			else
			{
				const FToolInspectResult Result = Workspace.InspectSymbol(Positionals[0]);
				if (bJson)
				{
					WriteUtf8Stdout(FAngelscriptToolWorkspace::FormatInspectResultJson(Result) + TEXT("\n"));
				}
				else
				{
					WriteUtf8Stdout(FAngelscriptToolWorkspace::FormatInspectResultText(Result));
				}
				ExitCode = Result.bFound ? 0 : 1;
			}
		}
		else if (Command == TEXT("symbols"))
		{
			const TArray<FToolSymbolSummary> Symbols = Workspace.ListSymbols(FilterGlob, MaxResults);
			if (bJson)
			{
				WriteUtf8Stdout(FAngelscriptToolWorkspace::FormatSymbolsJson(Symbols) + TEXT("\n"));
			}
			else
			{
				WriteUtf8Stdout(FAngelscriptToolWorkspace::FormatSymbolsText(Symbols));
			}
			ExitCode = 0;
		}
	}

	FEngineLoop::AppExit();
	return ExitCode;
}
