#include "CQTest.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Core/AngelscriptAsyncReloadCoordinator.h"
#include "Core/AngelscriptEngine.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/GarbageCollection.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

namespace EditorHotReloadMatrixAndDebounce_Private
{
	static int32 ReadIntProp(UObject* Obj, const TCHAR* PropName)
	{
		if (Obj == nullptr)
		{
			return MIN_int32;
		}
		const FIntProperty* Prop = FindFProperty<FIntProperty>(Obj->GetClass(), FName(PropName));
		return Prop != nullptr ? Prop->GetPropertyValue_InContainer(Obj) : (MIN_int32 + 1);
	}

	static bool WriteIntProp(UObject* Obj, const TCHAR* PropName, int32 Value)
	{
		if (Obj == nullptr)
		{
			return false;
		}
		const FIntProperty* Prop = FindFProperty<FIntProperty>(Obj->GetClass(), FName(PropName));
		if (Prop == nullptr)
		{
			return false;
		}
		Prop->SetPropertyValue_InContainer(Obj, Value);
		return true;
	}

	static int32 CallIntMethod(UObject* Obj, const TCHAR* FuncName)
	{
		if (Obj == nullptr)
		{
			return MIN_int32;
		}
		UFunction* Fn = Obj->GetClass()->FindFunctionByName(FName(FuncName));
		if (Fn == nullptr)
		{
			return MIN_int32 + 1;
		}
		struct FParams
		{
			int32 ReturnValue = MIN_int32 + 2;
		} Params;
		Obj->ProcessEvent(Fn, &Params);
		return Params.ReturnValue;
	}

	struct FScopedTransientBlueprint
	{
		UBlueprint* Blueprint = nullptr;
		TStrongObjectPtr<UBlueprint> RetainedBlueprint;

		~FScopedTransientBlueprint()
		{
			Cleanup();
		}

		bool CreateAndCompile(UClass* ParentClass, const TCHAR* Suffix)
		{
			if (ParentClass == nullptr)
			{
				return false;
			}

			const FString PackagePath = FString::Printf(
				TEXT("/Temp/ASEditorHrMatrix_%s_%s"),
				Suffix,
				*FGuid::NewGuid().ToString(EGuidFormats::Digits));
			UPackage* BlueprintPackage = CreatePackage(*PackagePath);
			if (BlueprintPackage == nullptr)
			{
				return false;
			}

			BlueprintPackage->SetFlags(RF_Transient);
			const FName BlueprintName(*FPackageName::GetLongPackageAssetName(PackagePath));

			Blueprint = FKismetEditorUtilities::CreateBlueprint(
				ParentClass,
				BlueprintPackage,
				BlueprintName,
				BPTYPE_Normal,
				UBlueprint::StaticClass(),
				UBlueprintGeneratedClass::StaticClass(),
				TEXT("EditorHotReloadMatrixTest"));
			RetainedBlueprint.Reset(Blueprint);
			if (Blueprint == nullptr)
			{
				return false;
			}

			FKismetEditorUtilities::CompileBlueprint(Blueprint);
			return Blueprint->GeneratedClass != nullptr;
		}

		UClass* GetGeneratedClass() const
		{
			return Blueprint != nullptr ? Blueprint->GeneratedClass.Get() : nullptr;
		}

		void Cleanup()
		{
			if (Blueprint == nullptr)
			{
				return;
			}

			if (UClass* BpClass = Blueprint->GeneratedClass)
			{
				BpClass->MarkAsGarbage();
			}
			if (UPackage* BpPackage = Blueprint->GetOutermost())
			{
				BpPackage->MarkAsGarbage();
			}

			RetainedBlueprint.Reset();
			Blueprint->MarkAsGarbage();
			Blueprint = nullptr;
			CollectGarbage(RF_NoFlags, true);
		}
	};
}

TEST_CLASS_WITH_FLAGS(
	EditorHotReloadMatrixAndDebounce,
	"Angelscript.UnitTest.HotReload",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(RapidBurstDiskSavesConvergeViaAsyncDebounce)
	{
		using namespace EditorHotReloadMatrixAndDebounce_Private;
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/hotreload-tests/editor-debounce") / Id);
		ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*SourceRoot, true)));
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
		};

		const FString ScriptPath = SourceRoot / TEXT("DebounceActor.as");
		auto MakeScript = [](int32 Version) -> FString
		{
			return FString::Printf(
				TEXT(
					"UCLASS()\n"
					"class UDebounceMatrixObj : UObject\n"
					"{\n"
					"    UFUNCTION() int32 GetVersion() const { return %d; }\n"
					"}\n"),
				Version);
		};

		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(MakeScript(1), *ScriptPath)));

		FAngelscriptEngine Runtime;
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.SourceRoots.Add(SourceRoot);
		Req.ScriptPackageName = TEXT("/Script/ASEditorDebounce_") + Id;
		Req.bEnableModuleCache = false;
		Runtime.Start(Req);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
			CollectGarbage(RF_NoFlags, true);
		};
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));

		UClass* ScriptClass = Runtime.FindScriptClass(TEXT("UDebounceMatrixObj"));
		ASSERT_THAT(IsNotNull(ScriptClass));
		TStrongObjectPtr<UObject> Instance(NewObject<UObject>(GetTransientPackage(), ScriptClass));
		ASSERT_THAT(AreEqual(1, CallIntMethod(Instance.Get(), TEXT("GetVersion"))));

		int32 CommitCount = 0;
		uint64 LastCommittedRevision = 0;

		FAngelscriptAsyncReloadConfig Config;
		Config.bUseBackgroundTask = true;
		Config.PrepareCandidate = [](uint64 Revision, const TSharedRef<TAtomic<bool>, ESPMode::ThreadSafe>& CancelFlag)
		{
			FAngelscriptAsyncReloadCandidate Candidate;
			Candidate.SourceRevision = Revision;
			if (CancelFlag->Load())
			{
				Candidate.bCancelled = true;
				return Candidate;
			}
			Candidate.bCompileSucceeded = true;
			return Candidate;
		};
		Config.CanCommitAtSafePoint = [](bool)
		{
			return true;
		};
		Config.CommitCandidate = [&Runtime, &CommitCount, &LastCommittedRevision](const FAngelscriptAsyncReloadCandidate& Candidate)
		{
			++CommitCount;
			LastCommittedRevision = Candidate.SourceRevision;
			return Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible);
		};

		FAngelscriptAsyncReloadCoordinator Coordinator(MoveTemp(Config));

		// Simulate a rapid burst of 5 disk saves within the 0.15s debounce window
		double Now = 10.0;
		for (int32 Version = 2; Version <= 6; ++Version)
		{
			ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(MakeScript(Version), *ScriptPath)));
			Coordinator.NotifySourceChanged(Now, 0.15);
			const EAngelscriptAsyncReloadTickOutcome Outcome = Coordinator.Tick(Now + 0.01);
			ASSERT_THAT(AreEqual(int32(EAngelscriptAsyncReloadTickOutcome::WaitingForDebounce), int32(Outcome)));
			Now += 0.02;
		}
		ASSERT_THAT(AreEqual(0, CommitCount));

		// Advance past debounce window and pump until async candidate commits
		EAngelscriptAsyncReloadTickOutcome FinalOutcome = EAngelscriptAsyncReloadTickOutcome::Idle;
		for (int32 Step = 0; Step < 200; ++Step)
		{
			FinalOutcome = Coordinator.Tick(Now + 0.25 + Step * 0.01);
			if (FinalOutcome == EAngelscriptAsyncReloadTickOutcome::Committed)
			{
				break;
			}
			FPlatformProcess::Sleep(0.005f);
		}

		ASSERT_THAT(AreEqual(int32(EAngelscriptAsyncReloadTickOutcome::Committed), int32(FinalOutcome)));
		ASSERT_THAT(AreEqual(1, CommitCount));
		ASSERT_THAT(AreEqual(uint64(5), LastCommittedRevision));
		ASSERT_THAT(AreEqual(6, CallIntMethod(Instance.Get(), TEXT("GetVersion"))));
	}

	TEST_METHOD(MultiGenerationSoftAndStructuralBlueprintCDOPropagation)
	{
		using namespace EditorHotReloadMatrixAndDebounce_Private;
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/hotreload-tests/editor-bp-matrix") / Id);
		ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*SourceRoot, true)));
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
		};

		const FString ScriptPath = SourceRoot / TEXT("BpMatrixObj.as");
		const FString ScriptV1 = TEXT(
			"UCLASS(Blueprintable)\n"
			"class UBpMatrixObj : UObject\n"
			"{\n"
			"    UPROPERTY(EditAnywhere, BlueprintReadWrite)\n"
			"    int32 Power = 10;\n"
			"    UFUNCTION(BlueprintCallable)\n"
			"    int32 Compute() const { return Power; }\n"
			"}\n");
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(ScriptV1, *ScriptPath)));

		FAngelscriptEngine Runtime;
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.SourceRoots.Add(SourceRoot);
		Req.ScriptPackageName = TEXT("/Script/ASEditorBpMatrix_") + Id;
		Req.bEnableModuleCache = false;
		Runtime.Start(Req);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
			CollectGarbage(RF_NoFlags, true);
		};
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));

		UClass* ParentClass = Runtime.FindScriptClass(TEXT("UBpMatrixObj"));
		ASSERT_THAT(IsNotNull(ParentClass));

		FScopedTransientBlueprint ChildBp;
		ASSERT_THAT(IsTrue(ChildBp.CreateAndCompile(ParentClass, TEXT("Matrix"))));
		UClass* BpClass = ChildBp.GetGeneratedClass();
		ASSERT_THAT(IsNotNull(BpClass));

		// v1 baseline on Blueprint CDO and overridden instance
		UObject* CdoV1 = BpClass->GetDefaultObject();
		ASSERT_THAT(AreEqual(10, ReadIntProp(CdoV1, TEXT("Power"))));
		ASSERT_THAT(AreEqual(10, CallIntMethod(CdoV1, TEXT("Compute"))));

		TStrongObjectPtr<UObject> BpInstance(NewObject<UObject>(GetTransientPackage(), BpClass));
		ASSERT_THAT(IsTrue(WriteIntProp(BpInstance.Get(), TEXT("Power"), 100)));
		ASSERT_THAT(AreEqual(100, CallIntMethod(BpInstance.Get(), TEXT("Compute"))));

		// v2 soft reload: default value + method body change
		const FString ScriptV2 = TEXT(
			"UCLASS(Blueprintable)\n"
			"class UBpMatrixObj : UObject\n"
			"{\n"
			"    UPROPERTY(EditAnywhere, BlueprintReadWrite)\n"
			"    int32 Power = 20;\n"
			"    UFUNCTION(BlueprintCallable)\n"
			"    int32 Compute() const { return Power * 2 + 5; }\n"
			"}\n");
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(ScriptV2, *ScriptPath)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));

		ASSERT_THAT(AreEqual(100, ReadIntProp(BpInstance.Get(), TEXT("Power"))));
		ASSERT_THAT(AreEqual(205, CallIntMethod(BpInstance.Get(), TEXT("Compute"))));

		// v3 structural reload: add Shield UPROPERTY and reference it in Compute()
		const FString ScriptV3 = TEXT(
			"UCLASS(Blueprintable)\n"
			"class UBpMatrixObj : UObject\n"
			"{\n"
			"    UPROPERTY(EditAnywhere, BlueprintReadWrite)\n"
			"    int32 Power = 20;\n"
			"    UPROPERTY(EditAnywhere, BlueprintReadWrite)\n"
			"    int32 Shield = 77;\n"
			"    UFUNCTION(BlueprintCallable)\n"
			"    int32 Compute() const { return Power + Shield; }\n"
			"}\n");
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(ScriptV3, *ScriptPath)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::RequiresStructuralReload),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural))));

		UClass* UpdatedBpClass = ChildBp.GetGeneratedClass();
		ASSERT_THAT(IsNotNull(UpdatedBpClass));
		UObject* CdoV3 = UpdatedBpClass->GetDefaultObject();
		ASSERT_THAT(AreEqual(20, ReadIntProp(CdoV3, TEXT("Power"))));
		ASSERT_THAT(AreEqual(77, ReadIntProp(CdoV3, TEXT("Shield"))));
		ASSERT_THAT(AreEqual(97, CallIntMethod(CdoV3, TEXT("Compute"))));

		// Release pinned instance before Blueprint cleanup & GC
		BpInstance.Reset();
		ChildBp.Cleanup();
	}

	TEST_METHOD(ModuleCacheV2SelectiveInvalidationReusesUntouchedSibling)
	{
		using namespace EditorHotReloadMatrixAndDebounce_Private;
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString BaseDir = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/hotreload-tests/editor-cachev2") / Id);
		const FString SourceRoot = BaseDir / TEXT("Scripts");
		const FString OverlayRoot = BaseDir / TEXT("Overlay");
		const FString CookedRoot = BaseDir / TEXT("Cooked");
		ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*SourceRoot, true)));
		ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*OverlayRoot, true)));
		ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*CookedRoot, true)));
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*BaseDir, false, true);
			CollectGarbage(RF_NoFlags, true);
		};

		const FString SiblingPath = SourceRoot / TEXT("UntouchedSibling.as");
		const FString TargetPath = SourceRoot / TEXT("ModifiedTarget.as");

		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(
			TEXT(
				"UCLASS()\n"
				"class USiblingKeep : UObject\n"
				"{\n"
				"    UFUNCTION() int32 Ping() const { return 42; }\n"
				"}\n"),
			*SiblingPath)));
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(
			TEXT(
				"UCLASS()\n"
				"class UTargetEdit : UObject\n"
				"{\n"
				"    UFUNCTION() int32 Value() const { return 10; }\n"
				"}\n"),
			*TargetPath)));

		auto MakeReq = [&](int32 RunIndex)
		{
			FAngelscriptEngineStartupRequest Req;
			Req.bHostModulesReady = true;
			Req.bEngineInitialized = true;
			Req.SourceRoots.Add(SourceRoot);
			Req.ScriptPackageName = FString::Printf(TEXT("/Script/ASEditorCacheV2_%s_%d"), *Id, RunIndex);
			Req.bEnableModuleCache = true;
			Req.CacheOverlayRootOverride = OverlayRoot;
			Req.CookedCacheBaseRootOverride = CookedRoot;
			Req.bAllowCacheWrites = true;
			Req.bSynchronousCacheWrite = true;
			return Req;
		};

		// Run 1: Cold compile writes both modules to ModuleCache v2 overlay
		{
			FAngelscriptEngine Engine1;
			Engine1.Start(MakeReq(1));
			ON_SCOPE_EXIT
			{
				Engine1.Stop();
			};
			ASSERT_THAT(IsTrue(Engine1.IsReady(), *Engine1.GetDiagnostic()));

			const auto& Stats1 = Engine1.GetLastModuleCacheStats();
			ASSERT_THAT(AreEqual(2, Stats1.TotalModules));
			ASSERT_THAT(AreEqual(2, Stats1.CompiledModules));
			ASSERT_THAT(AreEqual(2, Stats1.WrittenModules));

			TStrongObjectPtr<UObject> Sibling(NewObject<UObject>(GetTransientPackage(), Engine1.FindScriptClass(TEXT("USiblingKeep"))));
			TStrongObjectPtr<UObject> Target(NewObject<UObject>(GetTransientPackage(), Engine1.FindScriptClass(TEXT("UTargetEdit"))));
			ASSERT_THAT(AreEqual(42, CallIntMethod(Sibling.Get(), TEXT("Ping"))));
			ASSERT_THAT(AreEqual(10, CallIntMethod(Target.Get(), TEXT("Value"))));
		}

		// Modify ONLY ModifiedTarget.as on disk
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(
			TEXT(
				"UCLASS()\n"
				"class UTargetEdit : UObject\n"
				"{\n"
				"    UFUNCTION() int32 Value() const { return 99; }\n"
				"}\n"),
			*TargetPath)));

		// Run 2: Warm start must reuse UntouchedSibling from cache and recompile only ModifiedTarget
		{
			FAngelscriptEngine Engine2;
			Engine2.Start(MakeReq(2));
			ON_SCOPE_EXIT
			{
				Engine2.Stop();
			};
			ASSERT_THAT(IsTrue(Engine2.IsReady(), *Engine2.GetDiagnostic()));

			const auto& Stats2 = Engine2.GetLastModuleCacheStats();
			ASSERT_THAT(AreEqual(2, Stats2.TotalModules));
			ASSERT_THAT(AreEqual(1, Stats2.HitFromOverlay));
			ASSERT_THAT(AreEqual(1, Stats2.CompiledModules));

			TStrongObjectPtr<UObject> Sibling(NewObject<UObject>(GetTransientPackage(), Engine2.FindScriptClass(TEXT("USiblingKeep"))));
			TStrongObjectPtr<UObject> Target(NewObject<UObject>(GetTransientPackage(), Engine2.FindScriptClass(TEXT("UTargetEdit"))));
			ASSERT_THAT(AreEqual(42, CallIntMethod(Sibling.Get(), TEXT("Ping"))));
			ASSERT_THAT(AreEqual(99, CallIntMethod(Target.Get(), TEXT("Value"))));

			// Follow-up live soft hot-reload on ModifiedTarget updates live instance cleanly
			ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(
				TEXT(
					"UCLASS()\n"
					"class UTargetEdit : UObject\n"
					"{\n"
					"    UFUNCTION() int32 Value() const { return 123; }\n"
					"}\n"),
				*TargetPath)));
			ASSERT_THAT(AreEqual(
				int32(EAngelscriptSourceReloadResult::Applied),
				int32(Engine2.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));
			ASSERT_THAT(AreEqual(42, CallIntMethod(Sibling.Get(), TEXT("Ping"))));
			ASSERT_THAT(AreEqual(123, CallIntMethod(Target.Get(), TEXT("Value"))));
		}
	}
};
#endif // WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
