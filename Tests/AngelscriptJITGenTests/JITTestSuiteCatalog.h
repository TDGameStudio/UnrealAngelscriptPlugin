/*
   Shared StaticJIT test suite catalog consumed by both AngelscriptJITGenTests
   and AngelscriptJITRunTests so both modules always compile and verify the exact
   same AngelscriptTestCore scripts (single source of truth; zero inline scripts),
   provider namespaces, coverage report, and handoff manifest.
*/
#pragma once

#include "CoreMinimal.h"
#include "Framework/Catalog/AngelscriptTestCode.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace AngelscriptTest::JITMatrix
{
	ANGELSCRIPTTESTCORE_API void ForceLinkJITMatrixTestCode();
}

namespace AngelscriptJITTestCatalog
{
	struct FCuratedTestCodeEntry
	{
		const TCHAR* SuiteId;
		const TCHAR* CaseId;
		const TCHAR* FileTag;
		const TCHAR* VersionTag;
		const TCHAR* VirtualFilename;
	};

	inline TConstArrayView<FCuratedTestCodeEntry> GetCuratedEntries()
	{
		static const FCuratedTestCodeEntry Entries[] = {
			// CoreCurated (existing AngelscriptTestCore scripts)
			{ TEXT("CoreCurated"), TEXT("ControlFlow_If"), TEXT("Language/ControlFlow/If"), TEXT("if"), TEXT("JITSuite_ControlFlow_If.as") },
			{ TEXT("CoreCurated"), TEXT("ControlFlow_While"), TEXT("Language/ControlFlow/While"), TEXT("while"), TEXT("JITSuite_ControlFlow_While.as") },
			{ TEXT("CoreCurated"), TEXT("ControlFlow_Switch"), TEXT("Language/ControlFlow/Switch"), TEXT("switch-basic"), TEXT("JITSuite_ControlFlow_Switch.as") },
			{ TEXT("CoreCurated"), TEXT("TArray_Int"), TEXT("Containers/TArray/AddAndOrder"), TEXT("AddAndOrder"), TEXT("JITSuite_TArray_Int.as") },
			{ TEXT("CoreCurated"), TEXT("TArray_FVector"), TEXT("Containers/TArray/AddAndOrderFVector"), TEXT("AddAndOrderFVector"), TEXT("JITSuite_TArray_FVector.as") },
			{ TEXT("CoreCurated"), TEXT("TArray_FString"), TEXT("Containers/TArray/AddAndOrderFString"), TEXT("AddAndOrderFString"), TEXT("JITSuite_TArray_FString.as") },

			// 11-Dimension StaticJIT Matrix (registered in Source/AngelscriptTestCore/TestCode/JIT/JITMatrixTestCode.cpp)
			{ TEXT("D1_Primitives"), TEXT("D1_PrimitivesAndOperators"), TEXT("JIT/D1_Primitives"), TEXT("D1_Primitives"), TEXT("JITSuite_D1_Primitives.as") },
			{ TEXT("D2_ControlFlow"), TEXT("D2_ControlFlowAndScopes"), TEXT("JIT/D2_ControlFlow"), TEXT("D2_ControlFlow"), TEXT("JITSuite_D2_ControlFlow.as") },
			{ TEXT("D3_FunctionsABI"), TEXT("D3_FunctionsAndABI"), TEXT("JIT/D3_FunctionsABI"), TEXT("D3_FunctionsABI"), TEXT("JITSuite_D3_FunctionsABI.as") },
			{ TEXT("D4_OOP"), TEXT("D4_OOPAndPolymorphism"), TEXT("JIT/D4_OOP"), TEXT("D4_OOP"), TEXT("JITSuite_D4_OOP.as") },
			{ TEXT("D5_GlobalsStrings"), TEXT("D5_GlobalsAndStrings"), TEXT("JIT/D5_GlobalsStrings"), TEXT("D5_GlobalsStrings"), TEXT("JITSuite_D5_GlobalsStrings.as") },
			{ TEXT("D6_DelegatesEvents"), TEXT("D6_DelegatesAndEvents"), TEXT("JIT/D6_DelegatesEvents"), TEXT("D6_DelegatesEvents"), TEXT("JITSuite_D6_DelegatesEvents.as") },
			{ TEXT("D7_UEContainers"), TEXT("D7_UEContainers"), TEXT("JIT/D7_UEContainers"), TEXT("D7_UEContainers"), TEXT("JITSuite_D7_UEContainers.as") },
			{ TEXT("D8_UnrealMathReflection"), TEXT("D8_UnrealMathAndReflection"), TEXT("JIT/D8_UnrealMathReflection"), TEXT("D8_UnrealMathReflection"), TEXT("JITSuite_D8_UnrealMathReflection.as") },
			{ TEXT("D9_Exceptions"), TEXT("D9_ExceptionsAndUnwinding"), TEXT("JIT/D9_Exceptions"), TEXT("D9_Exceptions"), TEXT("JITSuite_D9_Exceptions.as") },
			{ TEXT("D10_ExpandedLanguage"), TEXT("D10_ExpandedLanguage"), TEXT("JIT/D10_ExpandedLanguage"), TEXT("D10_ExpandedLanguage"), TEXT("JITSuite_D10_ExpandedLanguage.as") },
			{ TEXT("D11_ExpandedUEAndABI"), TEXT("D11_ExpandedUEAndABI"), TEXT("JIT/D11_ExpandedUEAndABI"), TEXT("D11_ExpandedUEAndABI"), TEXT("JITSuite_D11_ExpandedUEAndABI.as") },
		};
		return MakeArrayView(Entries);
	}

	inline const TCHAR* GetBytecodeProviderName()
	{
		return TEXT("AngelscriptJITSuiteBytecode");
	}

	inline const TCHAR* GetTypedASTProviderName()
	{
		return TEXT("AngelscriptJITSuiteTypedAST");
	}

	inline const TCHAR* GetBytecodeNamespace()
	{
		return TEXT("ASJIT_Bytecode");
	}

	inline const TCHAR* GetTypedASTNamespace()
	{
		return TEXT("ASJIT_TypedAST");
	}

	inline FString ResolvePluginTestsDir()
	{
		FString Dir = FPaths::ConvertRelativePathToFull(
			FPaths::GetPath(FString(__FILE__)) / TEXT(".."));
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
		return ResolveGeneratedRootDir() / TEXT("JITTestHandoffManifest.json");
	}

	inline FString ResolveCoverageReportPath()
	{
		return ResolveGeneratedRootDir() / TEXT("JITCoverageReport.json");
	}

	inline FString ResolveSharedScriptStageDir()
	{
		FString RepoRoot = FPaths::ConvertRelativePathToFull(
			ResolvePluginTestsDir() / TEXT("../../../.."));
		FPaths::NormalizeDirectoryName(RepoRoot);
		return RepoRoot / TEXT("Saved/AgentTemp/jit-tests/shared-scripts");
	}

	inline bool WriteFileIfChanged(const FString& DestPath, TConstArrayView<uint8> SourceBytes, FString& OutError)
	{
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
		return true;
	}

	inline bool MaterializeSharedScriptsToDisk(FString& OutScriptRoot, TArray<FString>& OutCaseIds, FString& OutError)
	{
		OutScriptRoot = ResolveSharedScriptStageDir();
		IFileManager::Get().MakeDirectory(*OutScriptRoot, true);
		OutCaseIds.Reset();

		AngelscriptTest::JITMatrix::ForceLinkJITMatrixTestCode();
		AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Catalog.IsActivated())
		{
			Catalog.ActivateRegistrations();
		}

		TSet<FString> ActiveFilenames;
		for (const FCuratedTestCodeEntry& Entry : GetCuratedEntries())
		{
			const AngelscriptTest::FAngelscriptTestSourceResult Result = Catalog.Get(Entry.FileTag, Entry.VersionTag);
			if (!Result.IsSuccess() || Result.GetCase() == nullptr)
			{
				OutError = FString::Printf(TEXT("Missing AngelscriptTestCore entry %s::%s"), Entry.FileTag, Entry.VersionTag);
				return false;
			}
			const AngelscriptTest::FAngelscriptTestSource Source = Result.GetCase()->GetSource();
			const FString DestPath = OutScriptRoot / Entry.VirtualFilename;
			if (!WriteFileIfChanged(DestPath, Source.GetBytes(), OutError))
			{
				return false;
			}
			ActiveFilenames.Add(Entry.VirtualFilename);
			OutCaseIds.Add(Entry.CaseId);
		}

		// Clean any stale .as files left from previous catalog revisions
		TArray<FString> ExistingFiles;
		IFileManager::Get().FindFiles(ExistingFiles, *(OutScriptRoot / TEXT("*.as")), true, false);
		for (const FString& File : ExistingFiles)
		{
			if (!ActiveFilenames.Contains(File))
			{
				IFileManager::Get().Delete(*(OutScriptRoot / File), false, true, true);
			}
		}
		return true;
	}
}
