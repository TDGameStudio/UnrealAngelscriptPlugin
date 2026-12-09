#pragma once

#include "CoreMinimal.h"
#include "Core/AngelscriptEngine.h"
#include "Framework/Catalog/AngelscriptTestCode.h"
#include "Misc/Guid.h"
#include "Misc/ScopeExit.h"
#include "UObject/GarbageCollection.h"

#include "StartAngelscriptHeaders.h"
#include "AngelscriptInclude.h"
#include "EndAngelscriptHeaders.h"

namespace AngelscriptTest::Runner
{
	struct FCaseRunResult
	{
		FString FileTag;
		FString VersionTag;
		FString CaseId;
		bool bPassed = false;
		int32 ExecutedFunctions = 0;
		FString Diagnostic;
	};

	struct FSuiteRunReport
	{
		bool bQuerySucceeded = false;
		bool bBatchCompiled = false;
		FString BatchDiagnostic;
		TArray<FCaseRunResult> Results;
		int32 PassedCount = 0;
		int32 FailedCount = 0;

		bool IsAllPassed() const
		{
			return bQuerySucceeded && bBatchCompiled && FailedCount == 0;
		}
	};

	struct FHostConfig
	{
		bool bHostModulesReady = true;
		bool bEngineInitialized = true;
		FString PackagePrefix = TEXT("AuthoredTest");
	};

	inline FString MakeUniquePackageName(const FString& Prefix)
	{
		return FString::Printf(TEXT("/Script/AS_%s_%s"),
			*Prefix,
			*FGuid::NewGuid().ToString(EGuidFormats::Digits));
	}

	inline FString SanitizeModuleStem(const FString& In)
	{
		FString Out;
		Out.Reserve(In.Len());
		for (TCHAR Ch : In)
		{
			if (FChar::IsAlnum(Ch) || Ch == TEXT('_'))
			{
				Out.AppendChar(Ch);
			}
			else
			{
				Out.AppendChar(TEXT('_'));
			}
		}
		return Out;
	}

	inline FString MakeVirtualPathForCase(int32 Index, const FAngelscriptTestSourceCase& SourceCase)
	{
		return FString::Printf(TEXT("Case_%04d_%s.as"),
			Index,
			*SanitizeModuleStem(SourceCase.GetVersionMeta().Tag));
	}

	inline asIScriptModule* FindModuleForVirtualPath(asIScriptEngine* ScriptEngine, const FString& VirtualPath)
	{
		if (ScriptEngine == nullptr)
		{
			return nullptr;
		}
		const FString Stem = FPaths::GetBaseFilename(VirtualPath);
		const asUINT ModuleCount = ScriptEngine->GetModuleCount();
		for (asUINT Idx = 0; Idx < ModuleCount; ++Idx)
		{
			asIScriptModule* Module = ScriptEngine->GetModuleByIndex(Idx);
			if (Module == nullptr)
			{
				continue;
			}
			const FString ModName = UTF8_TO_TCHAR(Module->GetName());
			if (ModName.Equals(Stem, ESearchCase::IgnoreCase)
				|| ModName.EndsWith(TEXT(".") + Stem, ESearchCase::IgnoreCase)
				|| ModName.EndsWith(TEXT("/") + Stem, ESearchCase::IgnoreCase))
			{
				return Module;
			}
		}
		return nullptr;
	}

	inline void CollectEntryFunctions(
		asIScriptModule* Module,
		const FString& VersionTag,
		TArray<asIScriptFunction*>& OutFunctions)
	{
		OutFunctions.Reset();
		if (Module == nullptr)
		{
			return;
		}

		// 1. Prefer explicit Verify_<VersionTag>() or Verify_*() zero-arg top-level drivers.
		TArray<asIScriptFunction*> VerifyDrivers;
		TArray<asIScriptFunction*> FallbackZeroArg;
		const FString ExactVerify = FString::Printf(TEXT("Verify_%s"), *VersionTag);

		const asUINT FuncCount = Module->GetFunctionCount();
		for (asUINT FnIdx = 0; FnIdx < FuncCount; ++FnIdx)
		{
			asIScriptFunction* Fn = Module->GetFunctionByIndex(FnIdx);
			if (Fn == nullptr || Fn->GetParamCount() != 0)
			{
				continue;
			}
			const char* Ns = Fn->GetNamespace();
			if (Ns != nullptr && *Ns != '\0')
			{
				continue;
			}
			const FString FnName = UTF8_TO_TCHAR(Fn->GetName());
			if (FnName.Equals(ExactVerify, ESearchCase::IgnoreCase))
			{
				OutFunctions.Add(Fn);
				return;
			}
			if (FnName.StartsWith(TEXT("Verify_"), ESearchCase::IgnoreCase))
			{
				VerifyDrivers.Add(Fn);
			}
			else
			{
				FallbackZeroArg.Add(Fn);
			}
		}

		if (!VerifyDrivers.IsEmpty())
		{
			OutFunctions = MoveTemp(VerifyDrivers);
		}
		else
		{
			OutFunctions = MoveTemp(FallbackZeroArg);
		}
	}

	inline bool EnsureCatalogActivated(FString& OutError)
	{
		FAngelscriptTestCode& Catalog = FAngelscriptTestCode::GetInstance();
		if (!Catalog.IsActivated())
		{
			const FAngelscriptTestStatus Status = Catalog.ActivateRegistrations();
			if (!Status.IsSuccess())
			{
				OutError = TEXT("Failed to activate FAngelscriptTestCode registrations.");
				return false;
			}
		}
		return true;
	}

	inline bool CaseHasTopic(const FAngelscriptTestSourceCase& SourceCase, const TCHAR* TopicName)
	{
		const auto Matches = [TopicName](const FString& Topic)
		{
			return Topic.Equals(TopicName, ESearchCase::IgnoreCase);
		};
		return SourceCase.GetFileMeta().Topics.ContainsByPredicate(Matches)
			|| SourceCase.GetVersionMeta().Topics.ContainsByPredicate(Matches);
	}

	inline void RunPositiveEngineGroup(
		TConstArrayView<FAngelscriptTestSourceCase> GroupCases,
		const FHostConfig& Host,
		const FString& PackageSuffix,
		FSuiteRunReport& InOutReport)
	{
		if (GroupCases.IsEmpty())
		{
			return;
		}

		FAngelscriptEngineStartupRequest Request;
		Request.bHostModulesReady = Host.bHostModulesReady;
		Request.bEngineInitialized = Host.bEngineInitialized;
		Request.ScriptPackageName = MakeUniquePackageName(Host.PackagePrefix + PackageSuffix);
		Request.bEnableModuleCache = false;

		TArray<FString> VirtualPaths;
		VirtualPaths.Reserve(GroupCases.Num());
		for (int32 Idx = 0; Idx < GroupCases.Num(); ++Idx)
		{
			const FString VPath = MakeVirtualPathForCase(Idx, GroupCases[Idx]);
			VirtualPaths.Add(VPath);

			const FAngelscriptTestSource Source = GroupCases[Idx].GetSource();
			const TConstArrayView<uint8> Bytes = Source.GetBytes();

			FAngelscriptInMemorySource MemSource;
			MemSource.VirtualPath = VPath;
			MemSource.SourceBytes.Append(Bytes.GetData(), Bytes.Num());
			Request.InMemorySources.Add(MoveTemp(MemSource));
		}

		FAngelscriptEngine Runtime;
		Runtime.Start(Request);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
			if (Host.bEngineInitialized)
			{
				CollectGarbage(RF_NoFlags, true);
			}
		};

		if (!Runtime.IsReady())
		{
			InOutReport.bBatchCompiled = false;
			if (!InOutReport.BatchDiagnostic.IsEmpty())
			{
				InOutReport.BatchDiagnostic += TEXT("\n");
			}
			InOutReport.BatchDiagnostic += Runtime.GetDiagnostic();
			InOutReport.FailedCount += GroupCases.Num();
			return;
		}

		FAngelscriptEngineScope Scope(Runtime);
		asIScriptEngine* ScriptEngine = Runtime.GetScriptEngine();
		if (ScriptEngine == nullptr)
		{
			InOutReport.bBatchCompiled = false;
			InOutReport.BatchDiagnostic = TEXT("ScriptEngine is null after Start.");
			InOutReport.FailedCount += GroupCases.Num();
			return;
		}

		for (int32 Idx = 0; Idx < GroupCases.Num(); ++Idx)
		{
			FCaseRunResult Res;
			Res.FileTag = GroupCases[Idx].GetFileMeta().Tag;
			Res.VersionTag = GroupCases[Idx].GetVersionMeta().Tag;
			Res.CaseId = FString::Printf(TEXT("%s::%s"), *Res.FileTag, *Res.VersionTag);

			asIScriptModule* Module = FindModuleForVirtualPath(ScriptEngine, VirtualPaths[Idx]);
			if (Module == nullptr)
			{
				Res.bPassed = false;
				Res.Diagnostic = FString::Printf(TEXT("Module not found for %s"), *VirtualPaths[Idx]);
				++InOutReport.FailedCount;
				InOutReport.Results.Add(MoveTemp(Res));
				continue;
			}

			TArray<asIScriptFunction*> EntryFns;
			CollectEntryFunctions(Module, Res.VersionTag, EntryFns);

			bool bAllFnsPassed = true;
			for (asIScriptFunction* Fn : EntryFns)
			{
				asIScriptContext* Ctx = ScriptEngine->CreateContext();
				if (Ctx == nullptr)
				{
					bAllFnsPassed = false;
					Res.Diagnostic = TEXT("CreateContext returned null");
					break;
				}
				ON_SCOPE_EXIT { Ctx->Release(); };

				const int Prep = Ctx->Prepare(Fn);
				if (Prep < 0)
				{
					bAllFnsPassed = false;
					Res.Diagnostic = FString::Printf(TEXT("Prepare failed for %s: %d"), UTF8_TO_TCHAR(Fn->GetName()), Prep);
					break;
				}

				const int ExecStatus = Ctx->Execute();
				++Res.ExecutedFunctions;
				if (ExecStatus != asEXECUTION_FINISHED)
				{
					const char* Exc = Ctx->GetExceptionString();
					bAllFnsPassed = false;
					Res.Diagnostic = FString::Printf(TEXT("%s threw: %s"),
						UTF8_TO_TCHAR(Fn->GetName()),
						Exc ? UTF8_TO_TCHAR(Exc) : TEXT("ScriptException"));
					break;
				}
				if (Fn->GetReturnTypeId() == asTYPEID_BOOL && Ctx->GetReturnByte() == 0)
				{
					bAllFnsPassed = false;
					Res.Diagnostic = FString::Printf(TEXT("%s returned false"), UTF8_TO_TCHAR(Fn->GetName()));
					break;
				}
			}

			Res.bPassed = bAllFnsPassed;
			if (Res.bPassed)
			{
				++InOutReport.PassedCount;
			}
			else
			{
				++InOutReport.FailedCount;
			}
			InOutReport.Results.Add(MoveTemp(Res));
		}
	}

	inline FSuiteRunReport RunPositiveBatch(
		const FAngelscriptTestCaseQuery& Query,
		const FHostConfig& Host = FHostConfig{})
	{
		FSuiteRunReport Report;
		if (!EnsureCatalogActivated(Report.BatchDiagnostic))
		{
			return Report;
		}

		TArray<FAngelscriptTestSourceCase> Cases;
		const FAngelscriptTestStatus QueryStatus = FAngelscriptTestCode::GetInstance().QueryCases(Query, Cases);
		if (!QueryStatus.IsSuccess())
		{
			Report.BatchDiagnostic = TEXT("QueryCases failed.");
			return Report;
		}
		Report.bQuerySucceeded = true;
		Report.bBatchCompiled = true;
		if (Cases.IsEmpty())
		{
			return Report;
		}

		TArray<FAngelscriptTestSourceCase> SharedCases;
		TArray<FAngelscriptTestSourceCase> IsolatedCases;
		for (const FAngelscriptTestSourceCase& Case : Cases)
		{
			if (CaseHasTopic(Case, TEXT("IsolatedEngine")))
			{
				IsolatedCases.Add(Case);
			}
			else
			{
				SharedCases.Add(Case);
			}
		}

		Report.Results.Reserve(Cases.Num());
		RunPositiveEngineGroup(SharedCases, Host, TEXT("_Pos"), Report);
		for (int32 IsoIdx = 0; IsoIdx < IsolatedCases.Num(); ++IsoIdx)
		{
			TArray<FAngelscriptTestSourceCase> Single;
			Single.Add(IsolatedCases[IsoIdx]);
			RunPositiveEngineGroup(Single, Host, FString::Printf(TEXT("_Iso%d"), IsoIdx), Report);
		}
		return Report;
	}

	inline FSuiteRunReport RunRuntimeFailBatch(
		const FAngelscriptTestCaseQuery& Query,
		const FHostConfig& Host = FHostConfig{})
	{
		FSuiteRunReport Report;
		if (!EnsureCatalogActivated(Report.BatchDiagnostic))
		{
			return Report;
		}

		TArray<FAngelscriptTestSourceCase> Cases;
		const FAngelscriptTestStatus QueryStatus = FAngelscriptTestCode::GetInstance().QueryCases(Query, Cases);
		if (!QueryStatus.IsSuccess())
		{
			Report.BatchDiagnostic = TEXT("QueryCases failed.");
			return Report;
		}
		Report.bQuerySucceeded = true;
		if (Cases.IsEmpty())
		{
			Report.bBatchCompiled = true;
			return Report;
		}

		FAngelscriptEngineStartupRequest Request;
		Request.bHostModulesReady = Host.bHostModulesReady;
		Request.bEngineInitialized = Host.bEngineInitialized;
		Request.ScriptPackageName = MakeUniquePackageName(Host.PackagePrefix + TEXT("_RFail"));
		Request.bEnableModuleCache = false;

		TArray<FString> VirtualPaths;
		VirtualPaths.Reserve(Cases.Num());
		for (int32 Idx = 0; Idx < Cases.Num(); ++Idx)
		{
			const FString VPath = MakeVirtualPathForCase(Idx, Cases[Idx]);
			VirtualPaths.Add(VPath);

			const FAngelscriptTestSource Source = Cases[Idx].GetSource();
			const TConstArrayView<uint8> Bytes = Source.GetBytes();

			FAngelscriptInMemorySource MemSource;
			MemSource.VirtualPath = VPath;
			MemSource.SourceBytes.Append(Bytes.GetData(), Bytes.Num());
			Request.InMemorySources.Add(MoveTemp(MemSource));
		}

		FAngelscriptEngine Runtime;
		Runtime.Start(Request);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
			if (Host.bEngineInitialized)
			{
				CollectGarbage(RF_NoFlags, true);
			}
		};

		Report.bBatchCompiled = Runtime.IsReady();
		if (!Report.bBatchCompiled)
		{
			Report.BatchDiagnostic = Runtime.GetDiagnostic();
			Report.FailedCount = Cases.Num();
			return Report;
		}

		FAngelscriptEngineScope Scope(Runtime);
		asIScriptEngine* ScriptEngine = Runtime.GetScriptEngine();
		if (ScriptEngine == nullptr)
		{
			Report.BatchDiagnostic = TEXT("ScriptEngine is null after Start.");
			Report.bBatchCompiled = false;
			Report.FailedCount = Cases.Num();
			return Report;
		}

		Report.Results.Reserve(Cases.Num());
		for (int32 Idx = 0; Idx < Cases.Num(); ++Idx)
		{
			FCaseRunResult Res;
			Res.FileTag = Cases[Idx].GetFileMeta().Tag;
			Res.VersionTag = Cases[Idx].GetVersionMeta().Tag;
			Res.CaseId = FString::Printf(TEXT("%s::%s"), *Res.FileTag, *Res.VersionTag);

			asIScriptModule* Module = FindModuleForVirtualPath(ScriptEngine, VirtualPaths[Idx]);
			if (Module == nullptr)
			{
				Res.bPassed = false;
				Res.Diagnostic = FString::Printf(TEXT("Module not found for %s"), *VirtualPaths[Idx]);
				++Report.FailedCount;
				Report.Results.Add(MoveTemp(Res));
				continue;
			}

			TArray<asIScriptFunction*> EntryFns;
			CollectEntryFunctions(Module, Res.VersionTag, EntryFns);

			bool bThrewException = false;
			for (asIScriptFunction* Fn : EntryFns)
			{
				asIScriptContext* Ctx = ScriptEngine->CreateContext();
				if (Ctx == nullptr)
				{
					Res.Diagnostic = TEXT("CreateContext returned null");
					break;
				}
				ON_SCOPE_EXIT { Ctx->Release(); };

				if (Ctx->Prepare(Fn) < 0)
				{
					continue;
				}
				const int ExecStatus = Ctx->Execute();
				++Res.ExecutedFunctions;
				if (ExecStatus != asEXECUTION_FINISHED)
				{
					bThrewException = true;
					break;
				}
			}

			Res.bPassed = bThrewException;
			if (Res.bPassed)
			{
				++Report.PassedCount;
			}
			else
			{
				Res.Diagnostic = TEXT("Expected runtime exception but case completed without throwing.");
				++Report.FailedCount;
			}
			Report.Results.Add(MoveTemp(Res));
		}

		return Report;
	}

	inline FSuiteRunReport RunCompileFailEach(
		const FAngelscriptTestCaseQuery& Query,
		const FHostConfig& Host = FHostConfig{})
	{
		FSuiteRunReport Report;
		if (!EnsureCatalogActivated(Report.BatchDiagnostic))
		{
			return Report;
		}

		TArray<FAngelscriptTestSourceCase> Cases;
		const FAngelscriptTestStatus QueryStatus = FAngelscriptTestCode::GetInstance().QueryCases(Query, Cases);
		if (!QueryStatus.IsSuccess())
		{
			Report.BatchDiagnostic = TEXT("QueryCases failed.");
			return Report;
		}
		Report.bQuerySucceeded = true;
		Report.bBatchCompiled = true;

		Report.Results.Reserve(Cases.Num());
		for (int32 Idx = 0; Idx < Cases.Num(); ++Idx)
		{
			FCaseRunResult Res;
			Res.FileTag = Cases[Idx].GetFileMeta().Tag;
			Res.VersionTag = Cases[Idx].GetVersionMeta().Tag;
			Res.CaseId = FString::Printf(TEXT("%s::%s"), *Res.FileTag, *Res.VersionTag);

			const FAngelscriptTestSource Source = Cases[Idx].GetSource();
			const TConstArrayView<uint8> Bytes = Source.GetBytes();

			FAngelscriptEngineStartupRequest Request;
			Request.bHostModulesReady = Host.bHostModulesReady;
			Request.bEngineInitialized = Host.bEngineInitialized;
			Request.ScriptPackageName = MakeUniquePackageName(Host.PackagePrefix + TEXT("_CFail"));
			Request.bEnableModuleCache = false;

			FAngelscriptInMemorySource MemSource;
			MemSource.VirtualPath = MakeVirtualPathForCase(Idx, Cases[Idx]);
			MemSource.SourceBytes.Append(Bytes.GetData(), Bytes.Num());
			Request.InMemorySources.Add(MoveTemp(MemSource));

			FAngelscriptEngine Runtime;
			Runtime.Start(Request);
			const bool bCompiled = Runtime.IsReady();
			const FString Diag = Runtime.GetDiagnostic();
			Runtime.Stop();
			if (Host.bEngineInitialized)
			{
				CollectGarbage(RF_NoFlags, true);
			}

			if (!bCompiled && !Diag.IsEmpty())
			{
				Res.bPassed = true;
				++Report.PassedCount;
			}
			else if (bCompiled)
			{
				Res.bPassed = false;
				Res.Diagnostic = TEXT("Expected compile failure, but script compiled cleanly.");
				++Report.FailedCount;
			}
			else
			{
				Res.bPassed = false;
				Res.Diagnostic = TEXT("Failed to start without a compiler diagnostic.");
				++Report.FailedCount;
			}
			Report.Results.Add(MoveTemp(Res));
		}

		return Report;
	}
}
