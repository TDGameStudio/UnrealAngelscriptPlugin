#include "BindTestHarness.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptSettings.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "ModuleCache/AngelscriptModuleCacheStore.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace
{
	struct FModuleCacheTestFixture
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString BaseDir = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/module-cache-tests") / Id);
		const FString SourceRoot = BaseDir / TEXT("Scripts");
		const FString OverlayRoot = BaseDir / TEXT("OverlayCache");
		const FString CookedBaseRoot = BaseDir / TEXT("CookedBaseCache");
		int32 RunCounter = 0;

		FModuleCacheTestFixture()
		{
			IFileManager::Get().MakeDirectory(*SourceRoot, true);
			IFileManager::Get().MakeDirectory(*OverlayRoot, true);
			IFileManager::Get().MakeDirectory(*CookedBaseRoot, true);
		}

		~FModuleCacheTestFixture()
		{
			IFileManager::Get().DeleteDirectory(*BaseDir, false, true);
		}

		bool WriteScript(const TCHAR* RelativePath, const TCHAR* Code) const
		{
			const FString FullPath = SourceRoot / RelativePath;
			IFileManager::Get().MakeDirectory(*FPaths::GetPath(FullPath), true);
			return FFileHelper::SaveStringToFile(Code, *FullPath);
		}

		FAngelscriptEngineStartupRequest MakeRequest(
			bool bEnableCache = true,
			bool bAllowWrites = true,
			const FString* CustomOverlay = nullptr,
			const FString* CustomCooked = nullptr)
		{
			++RunCounter;
			FAngelscriptEngineStartupRequest Req;
			Req.bHostModulesReady = true;
			Req.bEngineInitialized = true;
			Req.SourceRoots.Add(SourceRoot);
			Req.ScriptPackageName = FString::Printf(TEXT("/Script/AngelscriptModCache_%s_%d"), *Id, RunCounter);
			Req.bEnableModuleCache = bEnableCache;
			Req.CacheOverlayRootOverride = CustomOverlay ? *CustomOverlay : OverlayRoot;
			Req.CookedCacheBaseRootOverride = CustomCooked ? *CustomCooked : CookedBaseRoot;
			Req.bAllowCacheWrites = bAllowWrites;
			Req.bSynchronousCacheWrite = true;
			return Req;
		}

		int32 CallIntMethod(FAngelscriptEngine& Engine, const TCHAR* ClassName, const TCHAR* FuncName) const
		{
			UClass* Class = Engine.FindScriptClass(ClassName);
			if (!Class) return -999999;
			TStrongObjectPtr<UObject> Obj(NewObject<UObject>(GetTransientPackage(), Class));
			UFunction* Fn = Class->FindFunctionByName(FuncName);
			if (!Fn) return -999998;
			struct FParams { int32 ReturnValue = -999997; } Params;
			Obj->ProcessEvent(Fn, &Params);
			return Params.ReturnValue;
		}
	};
}

TEST_CASE("AngelscriptBind.ModuleCache.ColdRestartFullHit", "[Bindings][ModuleCache]")
{
	FModuleCacheTestFixture Fx;
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("BaseLib.as"), TEXT(
		"enum ECacheMode { ModeA = 3, ModeB = 7 }\n"
		"struct FCachePair { UPROPERTY() int A = 10; UPROPERTY() int B = 20; }\n"
		"int BaseAdd(int X, int Y) { return X + Y; }\n"
	))));
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("Consumer.as"), TEXT(
		"class UCacheConsumer : UObject {\n"
		"    UFUNCTION() int Run() {\n"
		"        FCachePair P;\n"
		"        return BaseAdd(P.A, P.B) + int(ECacheMode::ModeB);\n"
		"    }\n"
		"}\n"
	))));
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("Unrelated.as"), TEXT(
		"class UCacheUnrelated : UObject {\n"
		"    UFUNCTION() int Ping() { return 42; }\n"
		"}\n"
	))));

	// Run 1: Cold compile + write cache
	{
		FAngelscriptEngine Engine1;
		Engine1.Start(Fx.MakeRequest());
		ASSERT_THAT(IsTrue(Engine1.IsReady(), *Engine1.GetDiagnostic()));
		const auto& Stats1 = Engine1.GetLastModuleCacheStats();
		ASSERT_THAT(AreEqual(3, Stats1.TotalModules));
		ASSERT_THAT(AreEqual(3, Stats1.CompiledModules));
		ASSERT_THAT(AreEqual(0, Stats1.TotalHits()));
		ASSERT_THAT(AreEqual(3, Stats1.WrittenModules));
		ASSERT_THAT(AreEqual(37, Fx.CallIntMethod(Engine1, TEXT("UCacheConsumer"), TEXT("Run"))));
		ASSERT_THAT(AreEqual(42, Fx.CallIntMethod(Engine1, TEXT("UCacheUnrelated"), TEXT("Ping"))));
		Engine1.Stop();
	}

	// Run 2: Cold restart -> 100% cache hit
	{
		FAngelscriptEngine Engine2;
		Engine2.Start(Fx.MakeRequest());
		ASSERT_THAT(IsTrue(Engine2.IsReady(), *Engine2.GetDiagnostic()));
		const auto& Stats2 = Engine2.GetLastModuleCacheStats();
		ASSERT_THAT(AreEqual(3, Stats2.TotalModules));
		ASSERT_THAT(AreEqual(3, Stats2.HitFromOverlay));
		ASSERT_THAT(AreEqual(0, Stats2.CompiledModules));
		ASSERT_THAT(AreEqual(0, Stats2.FallbackModules));
		ASSERT_THAT(AreEqual(37, Fx.CallIntMethod(Engine2, TEXT("UCacheConsumer"), TEXT("Run"))));
		ASSERT_THAT(AreEqual(42, Fx.CallIntMethod(Engine2, TEXT("UCacheUnrelated"), TEXT("Ping"))));
		Engine2.Stop();
	}
}

TEST_CASE("AngelscriptBind.ModuleCache.ImplementationOnlyEditEarlyCutoff", "[Bindings][ModuleCache]")
{
	FModuleCacheTestFixture Fx;
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("BaseLib.as"), TEXT(
		"int BaseCompute(int X) { return X + 1; }\n"
	))));
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("Consumer.as"), TEXT(
		"class UEarlyConsumer : UObject {\n"
		"    UFUNCTION() int Run() { return BaseCompute(10); }\n"
		"}\n"
	))));
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("Unrelated.as"), TEXT(
		"class UEarlyUnrelated : UObject {\n"
		"    UFUNCTION() int Ping() { return 7; }\n"
		"}\n"
	))));

	{
		FAngelscriptEngine Engine1;
		Engine1.Start(Fx.MakeRequest());
		ASSERT_THAT(IsTrue(Engine1.IsReady(), *Engine1.GetDiagnostic()));
		ASSERT_THAT(AreEqual(11, Fx.CallIntMethod(Engine1, TEXT("UEarlyConsumer"), TEXT("Run"))));
		Engine1.Stop();
	}

	// Implementation-only edit in BaseLib.as (signature unchanged)
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("BaseLib.as"), TEXT(
		"// Updated body comment\n"
		"int BaseCompute(int X) { return X * 10 + 5; }\n"
	))));

	{
		FAngelscriptEngine Engine2;
		Engine2.Start(Fx.MakeRequest());
		ASSERT_THAT(IsTrue(Engine2.IsReady(), *Engine2.GetDiagnostic()));
		const auto& Stats2 = Engine2.GetLastModuleCacheStats();
		ASSERT_THAT(AreEqual(3, Stats2.TotalModules));
		ASSERT_THAT(AreEqual(1, Stats2.CompiledModules));
		ASSERT_THAT(AreEqual(2, Stats2.HitFromOverlay));
		ASSERT_THAT(IsTrue(Stats2.EarlyCutoffHits >= 1));
		// Consumer must execute the NEW body of BaseCompute without being recompiled!
		ASSERT_THAT(AreEqual(105, Fx.CallIntMethod(Engine2, TEXT("UEarlyConsumer"), TEXT("Run"))));
		ASSERT_THAT(AreEqual(7, Fx.CallIntMethod(Engine2, TEXT("UEarlyUnrelated"), TEXT("Ping"))));
		Engine2.Stop();
	}
}

TEST_CASE("AngelscriptBind.ModuleCache.UnrelatedUpstreamSymbolAdditionEarlyCutoff", "[Bindings][ModuleCache]")
{
	FModuleCacheTestFixture Fx;
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("BaseLib.as"), TEXT(
		"int BaseCalc(int X) { return X + 2; }\n"
	))));
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("Consumer.as"), TEXT(
		"class UFineConsumer : UObject {\n"
		"    UFUNCTION() int Run() { return BaseCalc(20); }\n"
		"}\n"
	))));

	{
		FAngelscriptEngine Engine1;
		Engine1.Start(Fx.MakeRequest());
		ASSERT_THAT(IsTrue(Engine1.IsReady(), *Engine1.GetDiagnostic()));
		ASSERT_THAT(AreEqual(22, Fx.CallIntMethod(Engine1, TEXT("UFineConsumer"), TEXT("Run"))));
		Engine1.Stop();
	}

	// Add a brand-new unrelated function to BaseLib.as that Consumer never references
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("BaseLib.as"), TEXT(
		"int BaseCalc(int X) { return X + 2; }\n"
		"int CompletelyUnusedHelper(int A, int B) { return A * B; }\n"
	))));

	{
		FAngelscriptEngine Engine2;
		Engine2.Start(Fx.MakeRequest());
		ASSERT_THAT(IsTrue(Engine2.IsReady(), *Engine2.GetDiagnostic()));
		const auto& Stats2 = Engine2.GetLastModuleCacheStats();
		ASSERT_THAT(AreEqual(2, Stats2.TotalModules));
		ASSERT_THAT(AreEqual(1, Stats2.CompiledModules));
		ASSERT_THAT(AreEqual(1, Stats2.HitFromOverlay));
		ASSERT_THAT(AreEqual(1, Stats2.EarlyCutoffHits));
		ASSERT_THAT(AreEqual(22, Fx.CallIntMethod(Engine2, TEXT("UFineConsumer"), TEXT("Run"))));
		Engine2.Stop();
	}
}

TEST_CASE("AngelscriptBind.ModuleCache.InterfaceChangeInvalidatesDependentsUnderAutomaticImports", "[Bindings][ModuleCache]")
{
	FModuleCacheTestFixture Fx;
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("BaseLib.as"), TEXT(
		"int BaseVal(int X) { return X + 1; }\n"
	))));
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("Consumer.as"), TEXT(
		"class UIfaceConsumer : UObject {\n"
		"    UFUNCTION() int Run() { return int(BaseVal(10)); }\n"
		"}\n"
	))));
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("Unrelated.as"), TEXT(
		"class UIfaceUnrelated : UObject {\n"
		"    UFUNCTION() int Ping() { return 99; }\n"
		"}\n"
	))));

	{
		FAngelscriptEngine Engine1;
		Engine1.Start(Fx.MakeRequest());
		ASSERT_THAT(IsTrue(Engine1.IsReady(), *Engine1.GetDiagnostic()));
		ASSERT_THAT(AreEqual(11, Fx.CallIntMethod(Engine1, TEXT("UIfaceConsumer"), TEXT("Run"))));
		Engine1.Stop();
	}

	// Change struct layout & signature of BaseVal -> Consumer MUST recompile, Unrelated MUST stay hit
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("BaseLib.as"), TEXT(
		"float BaseVal(int X) { return float(X) + 5.0f; }\n"
	))));

	{
		FAngelscriptEngine Engine2;
		Engine2.Start(Fx.MakeRequest());
		ASSERT_THAT(IsTrue(Engine2.IsReady(), *Engine2.GetDiagnostic()));
		const auto& Stats2 = Engine2.GetLastModuleCacheStats();
		ASSERT_THAT(AreEqual(3, Stats2.TotalModules));
		ASSERT_THAT(AreEqual(2, Stats2.CompiledModules));
		ASSERT_THAT(AreEqual(1, Stats2.HitFromOverlay));
		ASSERT_THAT(AreEqual(15, Fx.CallIntMethod(Engine2, TEXT("UIfaceConsumer"), TEXT("Run"))));
		ASSERT_THAT(AreEqual(99, Fx.CallIntMethod(Engine2, TEXT("UIfaceUnrelated"), TEXT("Ping"))));
		Engine2.Stop();
	}
}

TEST_CASE("AngelscriptBind.ModuleCache.CorruptArtifactAndIndexTransparentFallback", "[Bindings][ModuleCache]")
{
	FModuleCacheTestFixture Fx;
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("Alpha.as"), TEXT(
		"class UCorruptAlpha : UObject {\n"
		"    UFUNCTION() int Value() { return 123; }\n"
		"}\n"
	))));

	// Populate valid cache
	{
		FAngelscriptEngine Engine1;
		Engine1.Start(Fx.MakeRequest());
		ASSERT_THAT(IsTrue(Engine1.IsReady(), *Engine1.GetDiagnostic()));
		ASSERT_THAT(AreEqual(123, Fx.CallIntMethod(Engine1, TEXT("UCorruptAlpha"), TEXT("Value"))));
		Engine1.Stop();
	}

	// Verify single-file ModuleCache.aspack layout and corrupt it on disk
	TArray<FString> FoundFiles;
	IFileManager::Get().FindFilesRecursive(FoundFiles, *Fx.OverlayRoot, TEXT("*"), true, false);
	ASSERT_THAT(AreEqual(1, FoundFiles.Num()));
	ASSERT_THAT(IsTrue(FoundFiles[0].EndsWith(TEXT("ModuleCache.aspack"))));
	const TArray<uint8> Garbage = { 0xDE, 0xAD, 0xBE, 0xEF, 0x01, 0x02, 0x03 };
	for (const FString& File : FoundFiles)
	{
		ASSERT_THAT(IsTrue(FFileHelper::SaveArrayToFile(Garbage, *File)));
	}

	// Restart: must transparently fall back to source compile and heal on disk
	{
		FAngelscriptEngine Engine2;
		Engine2.Start(Fx.MakeRequest());
		ASSERT_THAT(IsTrue(Engine2.IsReady(), *Engine2.GetDiagnostic()));
		const auto& Stats2 = Engine2.GetLastModuleCacheStats();
		ASSERT_THAT(AreEqual(1, Stats2.CompiledModules));
		ASSERT_THAT(AreEqual(0, Stats2.TotalHits()));
		ASSERT_THAT(AreEqual(123, Fx.CallIntMethod(Engine2, TEXT("UCorruptAlpha"), TEXT("Value"))));
		Engine2.Stop();
	}

	// Restart again: healed cache must now hit 100%
	{
		FAngelscriptEngine Engine3;
		Engine3.Start(Fx.MakeRequest());
		ASSERT_THAT(IsTrue(Engine3.IsReady(), *Engine3.GetDiagnostic()));
		const auto& Stats3 = Engine3.GetLastModuleCacheStats();
		ASSERT_THAT(AreEqual(1, Stats3.HitFromOverlay));
		ASSERT_THAT(AreEqual(0, Stats3.CompiledModules));
		ASSERT_THAT(AreEqual(123, Fx.CallIntMethod(Engine3, TEXT("UCorruptAlpha"), TEXT("Value"))));
		Engine3.Stop();
	}
}

TEST_CASE("AngelscriptBind.ModuleCache.DisableSwitchBypassesCache", "[Bindings][ModuleCache]")
{
	FModuleCacheTestFixture Fx;
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("Disabled.as"), TEXT(
		"class UDisabledCacheTest : UObject {\n"
		"    UFUNCTION() int Value() { return 55; }\n"
		"}\n"
	))));

	FAngelscriptEngine Engine;
	Engine.Start(Fx.MakeRequest(/*bEnableCache=*/ false));
	ASSERT_THAT(IsTrue(Engine.IsReady(), *Engine.GetDiagnostic()));
	ASSERT_THAT(AreEqual(55, Fx.CallIntMethod(Engine, TEXT("UDisabledCacheTest"), TEXT("Value"))));
	TArray<FString> WrittenFiles;
	IFileManager::Get().FindFilesRecursive(WrittenFiles, *Fx.OverlayRoot, TEXT("*"), true, false);
	ASSERT_THAT(AreEqual(0, WrittenFiles.Num()));
	Engine.Stop();
}

TEST_CASE("AngelscriptBind.ModuleCache.DualLayerCookedBaseAndWritableOverlay", "[Bindings][ModuleCache]")
{
	FModuleCacheTestFixture Fx;
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("Shared.as"), TEXT(
		"int SharedValue() { return 10; }\n"
	))));
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("App.as"), TEXT(
		"class UOverlayApp : UObject {\n"
		"    UFUNCTION() int Run() { return SharedValue() + 1; }\n"
		"}\n"
	))));
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("StaticMod.as"), TEXT(
		"class UStaticMod : UObject {\n"
		"    UFUNCTION() int Ping() { return 88; }\n"
		"}\n"
	))));

	// Step 1: Simulate Cook by compiling directly into CookedBaseRoot
	{
		FAngelscriptEngine CookEngine;
		CookEngine.Start(Fx.MakeRequest(/*bEnableCache=*/ true, /*bAllowWrites=*/ true, &Fx.CookedBaseRoot, &Fx.OverlayRoot));
		ASSERT_THAT(IsTrue(CookEngine.IsReady(), *CookEngine.GetDiagnostic()));
		CookEngine.Stop();
	}

	// Step 2: Packaged Runtime startup with empty OverlayRoot -> hits CookedBase 100%
	{
		FAngelscriptEngine Runtime1;
		Runtime1.Start(Fx.MakeRequest(/*bEnableCache=*/ true, /*bAllowWrites=*/ true));
		ASSERT_THAT(IsTrue(Runtime1.IsReady(), *Runtime1.GetDiagnostic()));
		const auto& Stats = Runtime1.GetLastModuleCacheStats();
		ASSERT_THAT(AreEqual(3, Stats.HitFromCookedBase));
		ASSERT_THAT(AreEqual(0, Stats.HitFromOverlay));
		ASSERT_THAT(AreEqual(0, Stats.CompiledModules));
		ASSERT_THAT(AreEqual(11, Fx.CallIntMethod(Runtime1, TEXT("UOverlayApp"), TEXT("Run"))));
		Runtime1.Stop();
	}

	// Step 3: Modify loose Shared.as on disk -> Shared recompiles & writes to Overlay,
	// App & StaticMod hit CookedBase (early cutoff!), and live execution reflects new .as!
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("Shared.as"), TEXT(
		"int SharedValue() { return 500; }\n"
	))));

	{
		FAngelscriptEngine Runtime2;
		Runtime2.Start(Fx.MakeRequest(/*bEnableCache=*/ true, /*bAllowWrites=*/ true));
		ASSERT_THAT(IsTrue(Runtime2.IsReady(), *Runtime2.GetDiagnostic()));
		const auto& Stats = Runtime2.GetLastModuleCacheStats();
		ASSERT_THAT(AreEqual(1, Stats.CompiledModules));
		ASSERT_THAT(AreEqual(2, Stats.HitFromCookedBase));
		ASSERT_THAT(AreEqual(1, Stats.WrittenModules));
		ASSERT_THAT(AreEqual(501, Fx.CallIntMethod(Runtime2, TEXT("UOverlayApp"), TEXT("Run"))));
		ASSERT_THAT(AreEqual(88, Fx.CallIntMethod(Runtime2, TEXT("UStaticMod"), TEXT("Ping"))));
		Runtime2.Stop();
	}

	// Step 4: Next restart hits Shared from Overlay and App/StaticMod from CookedBase (0 compiles!)
	{
		FAngelscriptEngine Runtime3;
		Runtime3.Start(Fx.MakeRequest(/*bEnableCache=*/ true, /*bAllowWrites=*/ true));
		ASSERT_THAT(IsTrue(Runtime3.IsReady(), *Runtime3.GetDiagnostic()));
		const auto& Stats = Runtime3.GetLastModuleCacheStats();
		ASSERT_THAT(AreEqual(0, Stats.CompiledModules));
		ASSERT_THAT(AreEqual(1, Stats.HitFromOverlay));
		ASSERT_THAT(AreEqual(2, Stats.HitFromCookedBase));
		ASSERT_THAT(AreEqual(501, Fx.CallIntMethod(Runtime3, TEXT("UOverlayApp"), TEXT("Run"))));
		Runtime3.Stop();
	}

	// Step 5: Read-only overlay degradation (bAllowWrites = false) after modifying Shared.as again
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("Shared.as"), TEXT(
		"int SharedValue() { return 777; }\n"
	))));
	{
		FAngelscriptEngine Runtime4;
		Runtime4.Start(Fx.MakeRequest(/*bEnableCache=*/ true, /*bAllowWrites=*/ false));
		ASSERT_THAT(IsTrue(Runtime4.IsReady(), *Runtime4.GetDiagnostic()));
		const auto& Stats = Runtime4.GetLastModuleCacheStats();
		ASSERT_THAT(AreEqual(1, Stats.CompiledModules));
		ASSERT_THAT(AreEqual(0, Stats.WrittenModules));
		ASSERT_THAT(AreEqual(778, Fx.CallIntMethod(Runtime4, TEXT("UOverlayApp"), TEXT("Run"))));
		Runtime4.Stop();
	}
}

TEST_CASE("AngelscriptBind.ModuleCache.TopLevelSymbolShadowingGuardUnderAutomaticImports", "[Bindings][ModuleCache]")
{
	FModuleCacheTestFixture Fx;
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("ProviderA.as"), TEXT(
		"int PickValue(int X) { return X + 1; }\n"
	))));
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("ProviderB.as"), TEXT(
		"int OtherFunc() { return 0; }\n"
	))));
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("Caller.as"), TEXT(
		"class UShadowCaller : UObject {\n"
		"    UFUNCTION() int Run() { return PickValue(10); }\n"
		"}\n"
	))));

	{
		FAngelscriptEngine Engine1;
		Engine1.Start(Fx.MakeRequest());
		ASSERT_THAT(IsTrue(Engine1.IsReady(), *Engine1.GetDiagnostic()));
		ASSERT_THAT(AreEqual(11, Fx.CallIntMethod(Engine1, TEXT("UShadowCaller"), TEXT("Run"))));
		Engine1.Stop();
	}

	// Add an overload PickValue(int, int = 100) in ProviderA -> Caller references PickValue,
	// so DeltaTopLevelNames negative-dependency guard must invalidate and recompile Caller!
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("ProviderA.as"), TEXT(
		"int PickValue(int X) { return X + 1; }\n"
		"int PickValue(int X, int Y) { return X + Y; }\n"
	))));

	{
		FAngelscriptEngine Engine2;
		Engine2.Start(Fx.MakeRequest());
		ASSERT_THAT(IsTrue(Engine2.IsReady(), *Engine2.GetDiagnostic()));
		const auto& Stats = Engine2.GetLastModuleCacheStats();
		// ProviderA (source changed) + Caller (invalidated by DeltaTopLevelNames for PickValue) recompiled;
		// ProviderB (does not reference PickValue) stays cached!
		ASSERT_THAT(AreEqual(2, Stats.CompiledModules));
		ASSERT_THAT(AreEqual(1, Stats.HitFromOverlay));
		ASSERT_THAT(AreEqual(11, Fx.CallIntMethod(Engine2, TEXT("UShadowCaller"), TEXT("Run"))));
		Engine2.Stop();
	}
}

TEST_CASE("AngelscriptBind.ModuleCache.RuntimeReloadUpdatesOverlayAndNextRestartHits", "[Bindings][ModuleCache]")
{
	FModuleCacheTestFixture Fx;
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("LiveMod.as"), TEXT(
		"class ULiveReloadMod : UObject {\n"
		"    UFUNCTION() int GetValue() { return 10; }\n"
		"}\n"
	))));

	// Step 1: Start engine (cold), modify .as on disk, reload in-place via ReloadSources()
	{
		FAngelscriptEngine Engine1;
		Engine1.Start(Fx.MakeRequest());
		ASSERT_THAT(IsTrue(Engine1.IsReady(), *Engine1.GetDiagnostic()));
		ASSERT_THAT(AreEqual(10, Fx.CallIntMethod(Engine1, TEXT("ULiveReloadMod"), TEXT("GetValue"))));

		ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("LiveMod.as"), TEXT(
			"class ULiveReloadMod : UObject {\n"
			"    UFUNCTION() int GetValue() { return 2026; }\n"
			"}\n"
		))));
		const EAngelscriptSourceReloadResult ReloadRes = Engine1.ReloadSources(EAngelscriptSourceReloadMode::Compatible);
		ASSERT_THAT(AreEqual(int32(EAngelscriptSourceReloadResult::Applied), int32(ReloadRes)));
		ASSERT_THAT(AreEqual(2026, Fx.CallIntMethod(Engine1, TEXT("ULiveReloadMod"), TEXT("GetValue"))));
		Engine1.Stop();
	}

	// Step 2: Restart brand-new engine -> MUST hit the reloaded version directly from Overlay (0 compiles!)
	{
		FAngelscriptEngine Engine2;
		Engine2.Start(Fx.MakeRequest());
		ASSERT_THAT(IsTrue(Engine2.IsReady(), *Engine2.GetDiagnostic()));
		const auto& Stats2 = Engine2.GetLastModuleCacheStats();
		ASSERT_THAT(AreEqual(1, Stats2.HitFromOverlay));
		ASSERT_THAT(AreEqual(0, Stats2.CompiledModules));
		ASSERT_THAT(AreEqual(2026, Fx.CallIntMethod(Engine2, TEXT("ULiveReloadMod"), TEXT("GetValue"))));
		Engine2.Stop();
	}
}

TEST_CASE("AngelscriptBind.ModuleCache.ExportCookedModuleCacheAndConsumeInPackagedRuntime", "[Bindings][ModuleCache]")
{
	FModuleCacheTestFixture Fx;
	ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("CookedMod.as"), TEXT(
		"class UCookedCacheMod : UObject {\n"
		"    UFUNCTION() int Run() { return 314; }\n"
		"}\n"
	))));

	const FString ExportedCookDir = Fx.BaseDir / TEXT("ExportedCook");
	const FString FreshOverlayDir = Fx.BaseDir / TEXT("FreshOverlay");

	// Step 1: Compile & export cooked cache
	{
		FAngelscriptEngine EditorEngine;
		EditorEngine.Start(Fx.MakeRequest());
		ASSERT_THAT(IsTrue(EditorEngine.IsReady(), *EditorEngine.GetDiagnostic()));
		FString ExportError;
		ASSERT_THAT(IsTrue(EditorEngine.ExportCookedModuleCache(ExportedCookDir, ExportError), *ExportError));
		EditorEngine.Stop();
	}

	// Step 2: Start Packaged Runtime with fresh empty overlay + ExportedCookDir -> 100% HitFromCookedBase
	{
		FAngelscriptEngine RuntimeEngine;
		RuntimeEngine.Start(Fx.MakeRequest(/*bEnableCache=*/ true, /*bAllowWrites=*/ false, &FreshOverlayDir, &ExportedCookDir));
		ASSERT_THAT(IsTrue(RuntimeEngine.IsReady(), *RuntimeEngine.GetDiagnostic()));
		const auto& Stats = RuntimeEngine.GetLastModuleCacheStats();
		ASSERT_THAT(AreEqual(1, Stats.HitFromCookedBase));
		ASSERT_THAT(AreEqual(0, Stats.HitFromOverlay));
		ASSERT_THAT(AreEqual(0, Stats.CompiledModules));
		ASSERT_THAT(AreEqual(314, Fx.CallIntMethod(RuntimeEngine, TEXT("UCookedCacheMod"), TEXT("Run"))));
		RuntimeEngine.Stop();
	}
}

#endif
