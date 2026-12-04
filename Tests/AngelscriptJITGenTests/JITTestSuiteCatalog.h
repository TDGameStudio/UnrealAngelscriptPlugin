/*
   StaticJIT test suite catalog wrapper delegating shared AngelscriptTestCode
   corpus discovery to Framework/JIT/AngelscriptJITTestCatalog.h.
*/
#pragma once

#include "Framework/JIT/AngelscriptJITTestCatalog.h"
#include "Misc/Paths.h"

namespace AngelscriptJITTestCatalog
{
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

	inline FString ResolvePerfReportPath()
	{
		return ResolveGeneratedRootDir() / TEXT("JITPerfReport.json");
	}

	inline FString ResolvePinnedCorpusPath()
	{
		return ResolvePluginTestsDir() / TEXT("AngelscriptJITGenTests/StaticJITTestCase.json");
	}

	inline FString ResolveAdmissionCacheDir()
	{
		FString RepoRoot = FPaths::ConvertRelativePathToFull(
			ResolvePluginTestsDir() / TEXT("../../../.."));
		FPaths::NormalizeDirectoryName(RepoRoot);
		return RepoRoot / TEXT("Saved/AgentTemp/jit-tests");
	}
}
