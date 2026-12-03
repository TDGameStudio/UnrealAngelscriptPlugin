/*
   Shared StaticJIT test suite catalog consumed by both AngelscriptJITGenTests
   and AngelscriptJITRunTests so both modules always compile and verify the exact
   same AngelscriptTestCore scripts, provider namespaces, and handoff manifest.
*/
#pragma once

#include "CoreMinimal.h"
#include "Framework/Catalog/AngelscriptTestCode.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"

namespace AngelscriptJITTestCatalog
{
	struct FCuratedTestCodeEntry
	{
		const TCHAR* CaseId;
		const TCHAR* FileTag;
		const TCHAR* VersionTag;
		const TCHAR* VirtualFilename;
	};

	inline TConstArrayView<FCuratedTestCodeEntry> GetCuratedEntries()
	{
		static const FCuratedTestCodeEntry Entries[] = {
			{ TEXT("ControlFlow_If"), TEXT("Language/ControlFlow/If"), TEXT("if"), TEXT("JITSuite_ControlFlow_If.as") },
			{ TEXT("ControlFlow_While"), TEXT("Language/ControlFlow/While"), TEXT("while"), TEXT("JITSuite_ControlFlow_While.as") },
			{ TEXT("ControlFlow_Switch"), TEXT("Language/ControlFlow/Switch"), TEXT("switch-basic"), TEXT("JITSuite_ControlFlow_Switch.as") },
			{ TEXT("TArray_Int"), TEXT("Containers/TArray/AddAndOrder"), TEXT("AddAndOrder"), TEXT("JITSuite_TArray_Int.as") },
			{ TEXT("TArray_FVector"), TEXT("Containers/TArray/AddAndOrderFVector"), TEXT("AddAndOrderFVector"), TEXT("JITSuite_TArray_FVector.as") },
			{ TEXT("TArray_FString"), TEXT("Containers/TArray/AddAndOrderFString"), TEXT("AddAndOrderFString"), TEXT("JITSuite_TArray_FString.as") },
		};
		return MakeArrayView(Entries);
	}

	inline const TCHAR* GetBytecodeNamespace() { return TEXT("ASJIT_Bytecode"); }
	inline const TCHAR* GetTypedASTNamespace() { return TEXT("ASJIT_TypedAST"); }
	inline const TCHAR* GetBytecodeProviderName() { return TEXT("AngelscriptJITTests.Bytecode"); }
	inline const TCHAR* GetTypedASTProviderName() { return TEXT("AngelscriptJITTests.TypedAST"); }

	inline FString ResolvePluginTestsDir()
	{
		FString Dir = FPaths::ConvertRelativePathToFull(
			FPaths::GetPath(ANSI_TO_TCHAR(__FILE__)) / TEXT(".."));
		FPaths::NormalizeDirectoryName(Dir);
		return Dir;
	}

	inline FString ResolveGeneratedRootDir()
	{
		return ResolvePluginTestsDir() / TEXT("AngelscriptJITRunTests/Generated");
	}

	inline FString ResolveBytecodeGeneratedDir()
	{
		return ResolveGeneratedRootDir() / TEXT("Bytecode");
	}

	inline FString ResolveTypedASTGeneratedDir()
	{
		return ResolveGeneratedRootDir() / TEXT("TypedAST");
	}

	inline FString ResolveManifestPath()
	{
		return ResolveGeneratedRootDir() / TEXT("JITGenManifest.json");
	}

	inline FString ResolveSharedScriptStageDir()
	{
		FString RepoRoot = FPaths::ConvertRelativePathToFull(
			ResolvePluginTestsDir() / TEXT("../../../.."));
		FPaths::NormalizeDirectoryName(RepoRoot);
		return RepoRoot / TEXT("Saved/AgentTemp/jit-tests/shared-scripts");
	}

	inline bool MaterializeSharedScriptsToDisk(FString& OutScriptRoot, TArray<FString>& OutCaseIds, FString& OutError)
	{
		OutScriptRoot = ResolveSharedScriptStageDir();
		IFileManager::Get().MakeDirectory(*OutScriptRoot, true);
		OutCaseIds.Reset();

		AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Catalog.IsActivated())
		{
			Catalog.ActivateRegistrations();
		}

		for (const FCuratedTestCodeEntry& Entry : GetCuratedEntries())
		{
			const AngelscriptTest::FAngelscriptTestSourceResult Result = Catalog.Get(Entry.FileTag, Entry.VersionTag);
			if (!Result.IsSuccess() || Result.GetCase() == nullptr)
			{
				OutError = FString::Printf(TEXT("Missing AngelscriptTestCore entry %s::%s"), Entry.FileTag, Entry.VersionTag);
				return false;
			}
			const AngelscriptTest::FAngelscriptTestSource Source = Result.GetCase()->GetSource();
			const TConstArrayView<uint8> SourceBytes = Source.GetBytes();
			const FString DestPath = OutScriptRoot / Entry.VirtualFilename;
			TArray<uint8> ExistingBytes;
			const bool bMatchesExisting =
				FFileHelper::LoadFileToArray(ExistingBytes, *DestPath)
				&& ExistingBytes.Num() == SourceBytes.Num()
				&& (SourceBytes.Num() == 0 || FMemory::Memcmp(ExistingBytes.GetData(), SourceBytes.GetData(), SourceBytes.Num()) == 0);
			if (!bMatchesExisting)
			{
				if (!FFileHelper::SaveArrayToFile(SourceBytes, *DestPath))
				{
					OutError = FString::Printf(TEXT("Failed to write %s"), *DestPath);
					return false;
				}
			}
			OutCaseIds.Add(Entry.CaseId);
		}
		return true;
	}
}
