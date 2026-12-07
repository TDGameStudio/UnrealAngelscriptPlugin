#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "ModuleCache/AngelscriptModuleCacheStore.h"
#include "ModuleCache/AngelscriptModuleCacheWriter.h"

namespace AngelscriptAsyncCachePersistTest_Private
{
	struct FScopedDir
	{
		FString Root;
		explicit FScopedDir(const TCHAR* Prefix)
		{
			Root = FPaths::ConvertRelativePathToFull(FPaths::Combine(
				FPaths::ProjectSavedDir(),
				TEXT("AgentTemp"),
				TEXT("async-cache-tests"),
				FString::Printf(TEXT("%s_%s"), Prefix, *FGuid::NewGuid().ToString(EGuidFormats::Digits))));
			IFileManager::Get().MakeDirectory(*Root, true);
		}
		~FScopedDir()
		{
			IFileManager::Get().DeleteDirectory(*Root, false, true);
		}
		bool WriteFile(const TCHAR* Rel, const FString& Content) const
		{
			return FFileHelper::SaveStringToFile(Content, *FPaths::Combine(Root, Rel));
		}
		bool DeleteFile(const TCHAR* Rel) const
		{
			return IFileManager::Get().Delete(*FPaths::Combine(Root, Rel), false, true, true);
		}
	};

	static int32 CountTempFiles(const FString& RootDir)
	{
		TArray<FString> Found;
		IFileManager::Get().FindFilesRecursive(Found, *RootDir, TEXT("*.tmp.*"), true, false);
		return Found.Num();
	}

	static int32 InvokeIntFunction(UClass* Class, const TCHAR* FuncName)
	{
		if (!Class) return MIN_int32;
		UFunction* Func = Class->FindFunctionByName(FuncName);
		if (!Func) return MIN_int32;
		UObject* Instance = NewObject<UObject>(GetTransientPackage(), Class);
		if (!Instance) return MIN_int32;
		struct FRet { int32 Value = 0; } Params;
		Instance->ProcessEvent(Func, &Params);
		return Params.Value;
	}

	static UE::Angelscript::ModuleCache::FModuleCacheArtifact MakeSyntheticArtifact(
		const FString& ModuleName,
		uint8 TagByte)
	{
		using namespace UE::Angelscript::ModuleCache;
		FModuleCacheArtifact Art;
		Art.Header.ModuleName = ModuleName;
		Art.ModuleDescBytes = { TagByte, uint8(TagByte + 1), uint8(TagByte + 2), uint8(TagByte + 3) };
		Art.DefinitionsBytes = { TagByte, 0xAA, 0xBB };
		Art.ByteCodeImageBytes = { TagByte, 0xCC, 0xDD, 0xEE };
		return Art;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptAsyncWriterCoalescingAndOrderingTest,
	"Angelscript.UnitTest.Runtime.ModuleCache.AsyncWriterCoalescingAndOrdering",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptAsyncWriterCoalescingAndOrderingTest::RunTest(const FString& Parameters)
{
	using namespace UE::Angelscript::ModuleCache;
	using namespace AngelscriptAsyncCachePersistTest_Private;

	FScopedDir OverlayDir(TEXT("WriterCoalesce"));
	FCompatFingerprint Compat = FModuleCacheStore::ComputeCompatFingerprint({});

	FModuleCacheStoreConfig Config;
	Config.WritableOverlayRoot = OverlayDir.Root;
	Config.Compat = Compat;
	Config.bAllowWrites = true;

	TSharedRef<FAsyncModuleCacheWriter, ESPMode::ThreadSafe> Writer =
		MakeShared<FAsyncModuleCacheWriter, ESPMode::ThreadSafe>();

	// Enqueue rapid burst:
	//   ModA: v1 -> v2 -> delete -> v3 (final must be v3 = 0x33)
	//   ModB: v1 -> delete (final must be deleted)
	//   ModC: delete -> v4 (final must be v4 = 0x44)
	{
		FModuleCacheWriteBatch B1;
		B1.StoreConfig = Config;
		B1.UpdatedArtifacts.Add(MakeSyntheticArtifact(TEXT("ModA"), 0x11));
		B1.UpdatedArtifacts.Add(MakeSyntheticArtifact(TEXT("ModB"), 0x21));
		B1.DeletedModules.Add(TEXT("ModC"));
		Writer->Enqueue(MoveTemp(B1), false);
	}
	{
		FModuleCacheWriteBatch B2;
		B2.StoreConfig = Config;
		B2.UpdatedArtifacts.Add(MakeSyntheticArtifact(TEXT("ModA"), 0x22));
		B2.DeletedModules.Add(TEXT("ModB"));
		Writer->Enqueue(MoveTemp(B2), false);
	}
	{
		FModuleCacheWriteBatch B3;
		B3.StoreConfig = Config;
		B3.DeletedModules.Add(TEXT("ModA"));
		B3.UpdatedArtifacts.Add(MakeSyntheticArtifact(TEXT("ModC"), 0x44));
		Writer->Enqueue(MoveTemp(B3), false);
	}
	{
		FModuleCacheWriteBatch B4;
		B4.StoreConfig = Config;
		B4.UpdatedArtifacts.Add(MakeSyntheticArtifact(TEXT("ModA"), 0x33));
		Writer->Enqueue(MoveTemp(B4), false);
	}

	Writer->Flush();
	TestFalse(TEXT("Writer idle after Flush()"), Writer->HasPendingWrites());
	TestEqual(TEXT("Zero stale .tmp.* files after Flush()"), CountTempFiles(OverlayDir.Root), 0);

	FModuleCacheStore Reader(Config);
	FModuleCacheArtifact OutA, OutB, OutC;
	TestTrue(TEXT("ModA present after coalesced burst"), Reader.ReadArtifact(TEXT("ModA"), OutA));
	TestTrue(TEXT("ModA payload reflects final v3 (0x33)"), !OutA.ModuleDescBytes.IsEmpty() && OutA.ModuleDescBytes[0] == 0x33);
	TestFalse(TEXT("ModB deleted after update->delete"), Reader.ReadArtifact(TEXT("ModB"), OutB));
	TestTrue(TEXT("ModC present after delete->update"), Reader.ReadArtifact(TEXT("ModC"), OutC));
	TestTrue(TEXT("ModC payload reflects final v4 (0x44)"), !OutC.ModuleDescBytes.IsEmpty() && OutC.ModuleDescBytes[0] == 0x44);

	// Verify dead-byte-triggered compaction (>= 1 MB dead bytes) compacts cleanly with zero stale .tmp.* files.
	{
		FModuleCacheArtifact BigV1 = MakeSyntheticArtifact(TEXT("BigCompactMod"), 0x51);
		BigV1.ByteCodeImageBytes.SetNumZeroed(1100 * 1024); // 1.1 MB (> MinCompactDeadBytes)
		BigV1.ByteCodeImageBytes[0] = 0x51;

		FModuleCacheWriteBatch BigB1;
		BigB1.StoreConfig = Config;
		BigB1.UpdatedArtifacts.Add(MoveTemp(BigV1));
		Writer->Enqueue(MoveTemp(BigB1), false);
		Writer->Flush();

		FModuleCacheArtifact BigV2 = MakeSyntheticArtifact(TEXT("BigCompactMod"), 0x52);
		BigV2.ByteCodeImageBytes.SetNumZeroed(1100 * 1024);
		BigV2.ByteCodeImageBytes[0] = 0x52;

		FModuleCacheWriteBatch BigB2;
		BigB2.StoreConfig = Config;
		BigB2.UpdatedArtifacts.Add(MoveTemp(BigV2));
		Writer->Enqueue(MoveTemp(BigB2), false);
		Writer->Flush();

		FModuleCacheArtifact BigV3 = MakeSyntheticArtifact(TEXT("BigCompactMod"), 0x53);
		BigV3.ByteCodeImageBytes.SetNumZeroed(512 * 1024);
		BigV3.ByteCodeImageBytes[0] = 0x53;

		FModuleCacheWriteBatch BigB3;
		BigB3.StoreConfig = Config;
		BigB3.UpdatedArtifacts.Add(MoveTemp(BigV3));
		Writer->Enqueue(MoveTemp(BigB3), false);
		Writer->Flush();

		FModuleCacheStore CompactReader(Config);
		FModuleCacheArtifact OutBig;
		TestTrue(TEXT("Compacted BigCompactMod readable"), CompactReader.ReadArtifact(TEXT("BigCompactMod"), OutBig));
		TestTrue(TEXT("Compacted BigCompactMod has v3 payload"), !OutBig.ByteCodeImageBytes.IsEmpty() && OutBig.ByteCodeImageBytes[0] == 0x53);
		TestEqual(TEXT("Zero stale .tmp.* files after dead-byte compaction"), CountTempFiles(OverlayDir.Root), 0);
	}

	// ClearOverlayRoot must synchronize cleanly with overlay commit lock.
	FModuleCacheStore::ClearOverlayRoot(OverlayDir.Root);
	FModuleCacheStore ReaderAfterClear(Config);
	TestFalse(TEXT("ModA absent after ClearOverlayRoot"), ReaderAfterClear.ReadArtifact(TEXT("ModA"), OutA));

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptAsyncHotReloadBurstAndTeardownSafetyTest,
	"Angelscript.UnitTest.Runtime.ModuleCache.AsyncHotReloadBurstAndTeardownSafety",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptAsyncHotReloadBurstAndTeardownSafetyTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptAsyncCachePersistTest_Private;

	FScopedDir SrcDir(TEXT("AsyncHRBurstSrc"));
	FScopedDir OverlayDir(TEXT("AsyncHRBurstCache"));

	SrcDir.WriteFile(TEXT("BurstMod.as"), TEXT(
		"UCLASS()\n"
		"class UAsyncBurstActor : UObject\n"
		"{\n"
		"\tUFUNCTION()\n"
		"\tint GetVer() const { return 1; }\n"
		"}\n"));
	SrcDir.WriteFile(TEXT("ExtraMod.as"), TEXT("int ExtraHelper() { return 10; }\n"));

	auto MakeReq = [&](const TCHAR* PkgPrefix)
	{
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.bEnableModuleCache = true;
		Req.CacheOverlayRootOverride = OverlayDir.Root;
		Req.bAllowCacheWrites = true;
		Req.bSynchronousCacheWrite = false;
		Req.SourceRoots.Add(SrcDir.Root);
		Req.ScriptPackageName = FString::Printf(TEXT("/Script/%s_%s"), PkgPrefix, *FGuid::NewGuid().ToString(EGuidFormats::Digits));
		return Req;
	};

	// 1. Cold start async + rapid v1 -> v2 -> delete ExtraMod -> v3 burst + explicit FlushPendingCacheWrites
	{
		FAngelscriptEngine Engine;
		Engine.Start(MakeReq(TEXT("ASAsyncBurst1")));
		ON_SCOPE_EXIT { Engine.Stop(); };
		if (!TestTrue(TEXT("Engine ready on async cold start"), Engine.IsReady()))
		{
			return false;
		}

		SrcDir.WriteFile(TEXT("BurstMod.as"), TEXT(
			"UCLASS()\nclass UAsyncBurstActor : UObject\n{\n\tUFUNCTION()\n\tint GetVer() const { return 2; }\n}\n"));
		const EAngelscriptSourceReloadResult ResV2 = Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible);
		TestEqual(FString::Printf(TEXT("Reload v2 applied (diag=%s)"), *Engine.GetDiagnostic()), ResV2, EAngelscriptSourceReloadResult::Applied);

		SrcDir.DeleteFile(TEXT("ExtraMod.as"));
		TestEqual(TEXT("Reload delete ExtraMod applied"), Engine.ReloadSources(EAngelscriptSourceReloadMode::Structural), EAngelscriptSourceReloadResult::Applied);

		SrcDir.WriteFile(TEXT("BurstMod.as"), TEXT(
			"UCLASS()\nclass UAsyncBurstActor : UObject\n{\n\tUFUNCTION()\n\tint GetVer() const { return 3; }\n}\n"));
		TestEqual(TEXT("Reload v3 applied"), Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible), EAngelscriptSourceReloadResult::Applied);

		Engine.FlushPendingCacheWrites();
		TestFalse(TEXT("No pending writes after FlushPendingCacheWrites"), Engine.HasPendingCacheWrites());
		TestEqual(TEXT("No stale .tmp.* files after burst"), CountTempFiles(OverlayDir.Root), 0);
	}

	// 2. Restart fresh engine: must hit overlay cache 100% and return v3 == 3.
	{
		FAngelscriptEngine Engine2;
		Engine2.Start(MakeReq(TEXT("ASAsyncBurst2")));
		ON_SCOPE_EXIT { Engine2.Stop(); };
		if (!TestTrue(TEXT("Warm restart ready"), Engine2.IsReady()))
		{
			return false;
		}
		const auto Stats = Engine2.GetLastModuleCacheStats();
		TestEqual(TEXT("Warm restart overlay hit == 1"), Stats.HitFromOverlay, 1);
		TestEqual(TEXT("Warm restart compiled == 0"), Stats.CompiledModules, 0);
		TestEqual(TEXT("Warm restart executes v3 == 3"), InvokeIntFunction(Engine2.FindScriptClass(TEXT("UAsyncBurstActor")), TEXT("GetVer")), 3);
	}

	// 3. Immediate teardown safety: enqueue async write then immediately destroy FAngelscriptEngine without explicit Flush.
	FScopedDir TeardownCacheDir(TEXT("AsyncTeardownCache"));
	{
		FAngelscriptEngine EphemeralEngine;
		FAngelscriptEngineStartupRequest Req = MakeReq(TEXT("ASAsyncTeardown"));
		Req.CacheOverlayRootOverride = TeardownCacheDir.Root;
		EphemeralEngine.Start(Req);
		TestTrue(TEXT("Ephemeral engine ready"), EphemeralEngine.IsReady());
		// Destructor runs Stop()/FlushPendingCacheWrites() cleanly without dangling pointers.
	}
	TestEqual(TEXT("Zero stale .tmp.* files after immediate teardown"), CountTempFiles(TeardownCacheDir.Root), 0);

	// Fresh engine must hydrate from TeardownCacheDir with 100% overlay hits.
	{
		FAngelscriptEngine VerifyEngine;
		FAngelscriptEngineStartupRequest Req = MakeReq(TEXT("ASAsyncTeardownVerify"));
		Req.CacheOverlayRootOverride = TeardownCacheDir.Root;
		VerifyEngine.Start(Req);
		ON_SCOPE_EXIT { VerifyEngine.Stop(); };
		TestTrue(TEXT("Verify engine after immediate teardown ready"), VerifyEngine.IsReady());
		TestEqual(TEXT("Verify engine hit overlay cache"), VerifyEngine.GetLastModuleCacheStats().HitFromOverlay, 1);
		TestEqual(TEXT("Verify engine compiled 0"), VerifyEngine.GetLastModuleCacheStats().CompiledModules, 0);
	}

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptAsyncExportCookedAndCompactionTest,
	"Angelscript.UnitTest.Runtime.ModuleCache.AsyncExportCookedAndCompaction",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptAsyncExportCookedAndCompactionTest::RunTest(const FString& Parameters)
{
	using namespace AngelscriptAsyncCachePersistTest_Private;

	FScopedDir SrcDir(TEXT("AsyncCookSrc"));
	FScopedDir OverlayDir(TEXT("AsyncCookOverlay"));
	FScopedDir CookedDir(TEXT("AsyncCookedBase"));
	FScopedDir EmptyOverlayDir(TEXT("AsyncCookEmptyOverlay"));

	for (int32 i = 0; i < 4; ++i)
	{
		SrcDir.WriteFile(
			*FString::Printf(TEXT("CookMod_%d.as"), i),
			FString::Printf(TEXT("UCLASS()\nclass UAsyncCookCls_%d : UObject\n{\n\tUFUNCTION()\n\tint Val() const { return %d; }\n}\n"), i, 100 + i));
	}

	{
		FAngelscriptEngine Engine;
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.bEnableModuleCache = true;
		Req.CacheOverlayRootOverride = OverlayDir.Root;
		Req.bAllowCacheWrites = true;
		Req.bSynchronousCacheWrite = false;
		Req.SourceRoots.Add(SrcDir.Root);
		Req.ScriptPackageName = TEXT("/Script/ASAsyncCookExport_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
		Engine.Start(Req);
		ON_SCOPE_EXIT { Engine.Stop(); };
		if (!TestTrue(TEXT("Async engine ready before ExportCookedModuleCache"), Engine.IsReady()))
		{
			return false;
		}

		// Trigger multiple async updates to exercise overlay compaction, then immediately ExportCookedModuleCache without manual Flush!
		for (int32 Rev = 1; Rev <= 3; ++Rev)
		{
			SrcDir.WriteFile(
				TEXT("CookMod_0.as"),
				FString::Printf(TEXT("UCLASS()\nclass UAsyncCookCls_0 : UObject\n{\n\tUFUNCTION()\n\tint Val() const { return %d; }\n}\n"), 200 + Rev));
			TestEqual(TEXT("Compaction reload applied"), Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible), EAngelscriptSourceReloadResult::Applied);
		}

		FString ExportError;
		const bool bExported = Engine.ExportCookedModuleCache(CookedDir.Root, ExportError);
		if (!TestTrue(FString::Printf(TEXT("ExportCookedModuleCache succeeded: %s"), *ExportError), bExported))
		{
			return false;
		}
		TestEqual(TEXT("Zero stale .tmp.* files in overlay after compaction + export"), CountTempFiles(OverlayDir.Root), 0);
		TestEqual(TEXT("Zero stale .tmp.* files in cooked dir after export"), CountTempFiles(CookedDir.Root), 0);
	}

	// Clean engine loading ONLY from CookedDir must hit 4/4 from cooked base and return updated Val() == 203.
	{
		FAngelscriptEngine CookedEngine;
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.bEnableModuleCache = true;
		Req.CacheOverlayRootOverride = EmptyOverlayDir.Root;
		Req.CookedCacheBaseRootOverride = CookedDir.Root;
		Req.bAllowCacheWrites = false;
		Req.SourceRoots.Add(SrcDir.Root);
		Req.ScriptPackageName = TEXT("/Script/ASAsyncCookVerify_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
		CookedEngine.Start(Req);
		ON_SCOPE_EXIT { CookedEngine.Stop(); };
		if (!TestTrue(TEXT("Cooked hydration ready"), CookedEngine.IsReady()))
		{
			return false;
		}
		const auto Stats = CookedEngine.GetLastModuleCacheStats();
		TestEqual(TEXT("100% cooked cache hits (4/4)"), Stats.HitFromCookedBase, 4);
		TestEqual(TEXT("0 compiled modules on cooked hydration"), Stats.CompiledModules, 0);
		TestEqual(TEXT("Cooked UAsyncCookCls_0::Val() == 203"), InvokeIntFunction(CookedEngine.FindScriptClass(TEXT("UAsyncCookCls_0")), TEXT("Val")), 203);
	}

	return !HasAnyErrors();
}
#endif
