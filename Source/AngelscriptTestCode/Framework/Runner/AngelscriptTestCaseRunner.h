#pragma once

#include "CoreMinimal.h"
#include "Core/AngelscriptEngine.h"
#include "Framework/Catalog/AngelscriptTestCode.h"
#include "Misc/Guid.h"
#include "Misc/ScopeExit.h"
#include "UObject/GarbageCollection.h"
#include "UObject/UnrealType.h"
#include "UObject/UObjectIterator.h"

#if __has_include("Engine/World.h")
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#define ANGELSCRIPT_RUNNER_HAS_ENGINE_WORLD 1
#else
#define ANGELSCRIPT_RUNNER_HAS_ENGINE_WORLD 0
#endif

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
		TArray<asIScriptFunction*> NamespaceZeroArg;
		const FString ExactVerify = FString::Printf(TEXT("Verify_%s"), *VersionTag);

		const asUINT FuncCount = Module->GetFunctionCount();
		for (asUINT FnIdx = 0; FnIdx < FuncCount; ++FnIdx)
		{
			asIScriptFunction* Fn = Module->GetFunctionByIndex(FnIdx);
			if (Fn == nullptr || Fn->GetParamCount() != 0)
			{
				continue;
			}
			const FString FnName = UTF8_TO_TCHAR(Fn->GetName());
			if (FnName.StartsWith(TEXT("$")) || FnName.Equals(TEXT("StaticClass"), ESearchCase::CaseSensitive))
			{
				continue;
			}
			const char* Ns = Fn->GetNamespace();
			if (Ns != nullptr && *Ns != '\0')
			{
				NamespaceZeroArg.Add(Fn);
				continue;
			}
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
		else if (!FallbackZeroArg.IsEmpty())
		{
			OutFunctions = MoveTemp(FallbackZeroArg);
		}
		else
		{
			OutFunctions = MoveTemp(NamespaceZeroArg);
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
				if (!FPlatformMisc::GetEnvironmentVariable(TEXT("AS_RUN_PER_CASE_DIAG")).IsEmpty())
				{
					UE_LOG(LogTemp, Warning, TEXT("[PER_CASE_FAIL] [%s] %s"), *Res.CaseId, *Res.Diagnostic);
				}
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

#if ANGELSCRIPT_RUNNER_HAS_ENGINE_WORLD
	inline bool VerifyObjectPropertyExpectation(
		UObject* Object,
		const FString& PropName,
		const FString& ExpectedValue,
		FString& OutDiag)
	{
		if (Object == nullptr || Object->GetClass() == nullptr)
		{
			OutDiag = TEXT("Null object for property expectation");
			return false;
		}
		FProperty* Prop = Object->GetClass()->FindPropertyByName(FName(*PropName));
		if (Prop == nullptr)
		{
			OutDiag = FString::Printf(TEXT("Property '%s' not found on class '%s'"), *PropName, *Object->GetClass()->GetName());
			return false;
		}

		const void* ValuePtr = Prop->ContainerPtrToValuePtr<void>(Object);
		FString ActualStr;
		bool bMatched = false;

		if (const FBoolProperty* BoolProp = CastField<FBoolProperty>(Prop))
		{
			const bool Actual = BoolProp->GetPropertyValue(ValuePtr);
			ActualStr = Actual ? TEXT("true") : TEXT("false");
			bMatched = ActualStr.Equals(ExpectedValue, ESearchCase::IgnoreCase)
				|| (Actual && ExpectedValue == TEXT("1"))
				|| (!Actual && ExpectedValue == TEXT("0"));
		}
		else if (const FNumericProperty* NumProp = CastField<FNumericProperty>(Prop))
		{
			if (NumProp->IsFloatingPoint())
			{
				const double Actual = NumProp->GetFloatingPointPropertyValue(ValuePtr);
				ActualStr = FString::SanitizeFloat(Actual);
				bMatched = FMath::IsNearlyEqual(Actual, FCString::Atod(*ExpectedValue), 1e-4);
			}
			else
			{
				const int64 Actual = NumProp->GetSignedIntPropertyValue(ValuePtr);
				ActualStr = FString::Printf(TEXT("%lld"), Actual);
				bMatched = (Actual == FCString::Atoi64(*ExpectedValue));
			}
		}
		else if (const FStrProperty* StrProp = CastField<FStrProperty>(Prop))
		{
			ActualStr = StrProp->GetPropertyValue(ValuePtr);
			FString Unquoted = ExpectedValue;
			if (Unquoted.Len() >= 2 && Unquoted.StartsWith(TEXT("\"")) && Unquoted.EndsWith(TEXT("\"")))
			{
				Unquoted = Unquoted.Mid(1, Unquoted.Len() - 2);
			}
			bMatched = ActualStr.Equals(Unquoted, ESearchCase::CaseSensitive);
		}
		else if (const FNameProperty* NameProp = CastField<FNameProperty>(Prop))
		{
			ActualStr = NameProp->GetPropertyValue(ValuePtr).ToString();
			FString Unquoted = ExpectedValue;
			if (Unquoted.Len() >= 2 && Unquoted.StartsWith(TEXT("\"")) && Unquoted.EndsWith(TEXT("\"")))
			{
				Unquoted = Unquoted.Mid(1, Unquoted.Len() - 2);
			}
			bMatched = ActualStr.Equals(Unquoted, ESearchCase::IgnoreCase);
		}
		else
		{
			Prop->ExportTextItem_Direct(ActualStr, ValuePtr, nullptr, Object, PPF_None);
			bMatched = ActualStr.Equals(ExpectedValue, ESearchCase::CaseSensitive);
		}

		if (!bMatched)
		{
			OutDiag = FString::Printf(TEXT("@expect %s.%s mismatch: expected '%s', actual '%s'"),
				*Object->GetClass()->GetName(), *PropName, *ExpectedValue, *ActualStr);
		}
		return bMatched;
	}

	inline FSuiteRunReport RunActorBeginPlayBatch(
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
			Request.ScriptPackageName = MakeUniquePackageName(Host.PackagePrefix + TEXT("_ActorBP"));
			Request.bEnableModuleCache = false;

			FAngelscriptInMemorySource MemSource;
			MemSource.VirtualPath = MakeVirtualPathForCase(Idx, Cases[Idx]);
			MemSource.SourceBytes.Append(Bytes.GetData(), Bytes.Num());
			Request.InMemorySources.Add(MoveTemp(MemSource));

			FAngelscriptEngine Runtime;
			Runtime.Start(Request);
			UWorld* TestWorld = nullptr;
			ON_SCOPE_EXIT
			{
				if (TestWorld != nullptr)
				{
					TestWorld->DestroyWorld(false);
					TestWorld = nullptr;
				}
				Runtime.Stop();
				if (Host.bEngineInitialized)
				{
					CollectGarbage(RF_NoFlags, true);
				}
			};

			if (!Runtime.IsReady())
			{
				Res.bPassed = false;
				Res.Diagnostic = Runtime.GetDiagnostic();
				++Report.FailedCount;
				Report.Results.Add(MoveTemp(Res));
				continue;
			}

			FAngelscriptEngineScope Scope(Runtime);
			UWorld::InitializationValues IVS;
			IVS.InitializeScenes(false);
			IVS.AllowAudioPlayback(false);
			IVS.RequiresHitProxies(false);
			IVS.CreatePhysicsScene(false);
			IVS.CreateNavigation(false);
			IVS.CreateAISystem(false);
			IVS.ShouldSimulatePhysics(false);
			IVS.EnableTraceCollision(true);
			TestWorld = UWorld::CreateWorld(
				EWorldType::Game,
				false,
				FName(*FString::Printf(TEXT("ASActorBP_%d"), Idx)),
				GetTransientPackage(),
				false,
				ERHIFeatureLevel::Num,
				&IVS);
			if (TestWorld == nullptr)
			{
				Res.bPassed = false;
				Res.Diagnostic = TEXT("Failed to create test UWorld");
				++Report.FailedCount;
				Report.Results.Add(MoveTemp(Res));
				continue;
			}
			const bool bCreatedWorldContext = (GEngine != nullptr);
			if (bCreatedWorldContext)
			{
				FWorldContext& WorldCtx = GEngine->CreateNewWorldContext(EWorldType::Game);
				WorldCtx.SetCurrentWorld(TestWorld);
			}
			ON_SCOPE_EXIT
			{
				if (bCreatedWorldContext && GEngine != nullptr)
				{
					GEngine->DestroyWorldContext(TestWorld);
				}
			};
			TestWorld->InitializeActorsForPlay(FURL());
			TestWorld->BeginPlay();

			UPackage* ScriptPkg = FindPackage(nullptr, *Request.ScriptPackageName);
			TArray<UClass*> ActorClasses;
			if (ScriptPkg != nullptr)
			{
				ForEachObjectWithPackage(ScriptPkg, [&ActorClasses](UObject* Obj)
				{
					if (UClass* Cls = Cast<UClass>(Obj))
					{
						if (Cls->IsChildOf(AActor::StaticClass()) && !Cls->HasAnyClassFlags(CLASS_Abstract))
						{
							ActorClasses.Add(Cls);
						}
					}
					return true;
				}, EGetObjectsFlags::None);
			}

			bool bAllOk = !ActorClasses.IsEmpty();
			if (!bAllOk)
			{
				Res.Diagnostic = TEXT("No concrete script AActor subclass found in case module");
			}

			TMap<FString, AActor*> SpawnedByName;
			for (UClass* ActorCls : ActorClasses)
			{
				FActorSpawnParameters SpawnParams;
				SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				AActor* Spawned = TestWorld->SpawnActor<AActor>(ActorCls, FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
				if (Spawned == nullptr)
				{
					bAllOk = false;
					Res.Diagnostic = FString::Printf(TEXT("SpawnActor returned null for %s"), *ActorCls->GetName());
					break;
				}
				if (!Spawned->HasActorBegunPlay())
				{
					Spawned->DispatchBeginPlay();
				}
				++Res.ExecutedFunctions;
				SpawnedByName.Add(ActorCls->GetName(), Spawned);
				SpawnedByName.Add(TEXT("A") + ActorCls->GetName(), Spawned);
			}

			if (bAllOk)
			{
				for (const FAngelscriptTestExpectation& Exp : Cases[Idx].GetVersionMeta().Expectations)
				{
					if (!Exp.bIsProperty)
					{
						continue;
					}
					FString ClassPart;
					FString PropPart;
					if (!Exp.Target.Split(TEXT("."), &ClassPart, &PropPart))
					{
						bAllOk = false;
						Res.Diagnostic = FString::Printf(TEXT("Invalid property @expect target '%s'"), *Exp.Target);
						break;
					}
					AActor** FoundActor = SpawnedByName.Find(ClassPart);
					if (FoundActor == nullptr && ClassPart.StartsWith(TEXT("A")))
					{
						FoundActor = SpawnedByName.Find(ClassPart.Mid(1));
					}
					if (FoundActor == nullptr || *FoundActor == nullptr)
					{
						bAllOk = false;
						Res.Diagnostic = FString::Printf(TEXT("@expect class '%s' was not spawned in case"), *ClassPart);
						break;
					}
					if (!VerifyObjectPropertyExpectation(*FoundActor, PropPart, Exp.ExpectedValue, Res.Diagnostic))
					{
						bAllOk = false;
						break;
					}
				}
			}

			Res.bPassed = bAllOk;
			if (Res.bPassed)
			{
				++Report.PassedCount;
			}
			else
			{
				++Report.FailedCount;
			}
			Report.Results.Add(MoveTemp(Res));
		}

		return Report;
	}
#endif // ANGELSCRIPT_RUNNER_HAS_ENGINE_WORLD
}
