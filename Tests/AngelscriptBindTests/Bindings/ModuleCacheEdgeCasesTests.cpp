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
namespace ModuleCacheEdgeCasesTests_Private
{
	struct FEdgeCacheFixture
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString BaseDir = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/module-cache-edge-tests") / Id);
		const FString SourceRoot = BaseDir / TEXT("Scripts");
		const FString OverlayRoot = BaseDir / TEXT("OverlayCache");
		const FString CookedBaseRoot = BaseDir / TEXT("CookedBaseCache");
		int32 RunCounter = 0;

		FEdgeCacheFixture()
		{
			IFileManager::Get().MakeDirectory(*SourceRoot, true);
			IFileManager::Get().MakeDirectory(*OverlayRoot, true);
			IFileManager::Get().MakeDirectory(*CookedBaseRoot, true);
		}

		~FEdgeCacheFixture()
		{
			IFileManager::Get().DeleteDirectory(*BaseDir, false, true);
		}

		bool WriteScript(const TCHAR* RelativePath, const TCHAR* Code) const
		{
			const FString FullPath = SourceRoot / RelativePath;
			IFileManager::Get().MakeDirectory(*FPaths::GetPath(FullPath), true);
			return FFileHelper::SaveStringToFile(Code, *FullPath);
		}

		bool DeleteScript(const TCHAR* RelativePath) const
		{
			const FString FullPath = SourceRoot / RelativePath;
			return IFileManager::Get().Delete(*FullPath, false, true);
		}

		FAngelscriptEngineStartupRequest MakeRequest(
			bool bEnableCache = true,
			bool bAllowWrites = true,
			bool bSyncWrite = true,
			const FString* CustomOverlay = nullptr,
			const FString* CustomCooked = nullptr)
		{
			++RunCounter;
			FAngelscriptEngineStartupRequest Req;
			Req.bHostModulesReady = true;
			Req.bEngineInitialized = true;
			Req.SourceRoots.Add(SourceRoot);
			Req.ScriptPackageName = FString::Printf(TEXT("/Script/AngelscriptModCacheEdge_%s_%d"), *Id, RunCounter);
			Req.bEnableModuleCache = bEnableCache;
			Req.CacheOverlayRootOverride = CustomOverlay ? *CustomOverlay : OverlayRoot;
			Req.CookedCacheBaseRootOverride = CustomCooked ? *CustomCooked : CookedBaseRoot;
			Req.bAllowCacheWrites = bAllowWrites;
			Req.bSynchronousCacheWrite = bSyncWrite;
			return Req;
		}

		int32 CallIntMethod(FAngelscriptEngine& Engine, const TCHAR* ClassName, const TCHAR* FuncName) const
		{
			UClass* Class = Engine.FindScriptClass(ClassName);
			if (!Class)
			{
				return -999999;
			}
			TStrongObjectPtr<UObject> Obj(NewObject<UObject>(GetTransientPackage(), Class));
			UFunction* Fn = Class->FindFunctionByName(FuncName);
			if (!Fn)
			{
				return -999998;
			}
			struct FParams
			{
				int32 ReturnValue = -999997;
			} Params;
			Obj->ProcessEvent(Fn, &Params);
			return Params.ReturnValue;
		}

		TArray<FString> FindFilesRecursive(const FString& RootDir, const TCHAR* Pattern) const
		{
			TArray<FString> Results;
			IFileManager::Get().FindFilesRecursive(Results, *RootDir, Pattern, true, false);
			return Results;
		}
	};
}

namespace AngelscriptBindTests_Bindings_ModuleCacheEdgeCasesTests
{
	using namespace ModuleCacheEdgeCasesTests_Private;

	TEST_CASE("AngelscriptBind.ModuleCacheEdge.CorruptPayloadBlake3Fallback", "[Bindings][ModuleCache]")
	{
		FEdgeCacheFixture Fx;
		ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("Alpha.as"), TEXT(
			"class UEdgeAlpha : UObject {\n"
			"    UFUNCTION() int GetVal() { return 123; }\n"
			"}\n"))));

		// Cold compile and populate overlay
		{
			FAngelscriptEngine Engine1;
			Engine1.Start(Fx.MakeRequest());
			ASSERT_THAT(IsTrue(Engine1.IsReady(), *Engine1.GetDiagnostic()));
			ASSERT_THAT(AreEqual(123, Fx.CallIntMethod(Engine1, TEXT("UEdgeAlpha"), TEXT("GetVal"))));
			Engine1.Stop();
		}

		// Flip a byte inside Alpha's module payload inside ModuleCache.aspack to trigger per-module Payload Blake3 failure
		TArray<FString> PackFiles = Fx.FindFilesRecursive(Fx.OverlayRoot, TEXT("*.aspack"));
		ASSERT_THAT(AreEqual(1, PackFiles.Num()));
		{
			UE::Angelscript::ModuleCache::FModulePackToc Toc;
			UE::Angelscript::ModuleCache::FCompatFingerprint AnyCompat;
			ASSERT_THAT(IsTrue(UE::Angelscript::ModuleCache::FModuleCacheStore::ReadPackToc(PackFiles[0], AnyCompat, Toc)));
			ASSERT_THAT(AreEqual(1, Toc.Entries.Num()));
			const auto& FirstEntry = Toc.Entries.CreateConstIterator()->Value;

			TArray<uint8> Bytes;
			ASSERT_THAT(IsTrue(FFileHelper::LoadFileToArray(Bytes, *PackFiles[0])));
			const uint64 TargetByte = FirstEntry.PayloadOffset + FirstEntry.PayloadSize / 2;
			ASSERT_THAT(IsTrue(TargetByte < static_cast<uint64>(Bytes.Num())));
			Bytes[static_cast<int32>(TargetByte)] ^= 0xA5;
			ASSERT_THAT(IsTrue(FFileHelper::SaveArrayToFile(Bytes, *PackFiles[0])));
		}

		// Restart: must reject corrupt payload, fall back to compile, and repair cache
		{
			FAngelscriptEngine Engine2;
			Engine2.Start(Fx.MakeRequest());
			ASSERT_THAT(IsTrue(Engine2.IsReady(), *Engine2.GetDiagnostic()));
			const auto& Stats2 = Engine2.GetLastModuleCacheStats();
			ASSERT_THAT(AreEqual(1, Stats2.CompiledModules));
			ASSERT_THAT(AreEqual(0, Stats2.TotalHits()));
			ASSERT_THAT(AreEqual(123, Fx.CallIntMethod(Engine2, TEXT("UEdgeAlpha"), TEXT("GetVal"))));
			Engine2.Stop();
		}

		// Third restart: repaired cache must now hit cleanly
		{
			FAngelscriptEngine Engine3;
			Engine3.Start(Fx.MakeRequest());
			ASSERT_THAT(IsTrue(Engine3.IsReady(), *Engine3.GetDiagnostic()));
			const auto& Stats3 = Engine3.GetLastModuleCacheStats();
			ASSERT_THAT(AreEqual(0, Stats3.CompiledModules));
			ASSERT_THAT(AreEqual(1, Stats3.TotalHits()));
			Engine3.Stop();
		}
	}

	TEST_CASE("AngelscriptBind.ModuleCacheEdge.SingleFilePackLayoutAndEmbeddedHostSnapshot", "[Bindings][ModuleCache]")
	{
		FEdgeCacheFixture Fx;
		ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("One.as"), TEXT(
			"class UIdxOne : UObject { UFUNCTION() int Val() { return 11; } }\n"))));
		ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("Two.as"), TEXT(
			"class UIdxTwo : UObject { UFUNCTION() int Val() { return 22; } }\n"))));
		ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("Three.as"), TEXT(
			"class UIdxThree : UObject { UFUNCTION() int Val() { return 33; } }\n"))));

		// Cold compile all 3 modules into a single ModuleCache.aspack
		{
			FAngelscriptEngine Engine1;
			Engine1.Start(Fx.MakeRequest());
			ASSERT_THAT(IsTrue(Engine1.IsReady(), *Engine1.GetDiagnostic()));
			Engine1.Stop();
		}

		// Verify strictly 1 file (ModuleCache.aspack) exists under OverlayRoot (0 scattered .asmod or ModuleIndex.bin)
		TArray<FString> AllFiles = Fx.FindFilesRecursive(Fx.OverlayRoot, TEXT("*"));
		ASSERT_THAT(AreEqual(1, AllFiles.Num()));
		ASSERT_THAT(IsTrue(AllFiles[0].EndsWith(TEXT("ModuleCache.aspack"))));

		// Verify TOC & embedded HostSnapshot are readable and Blake3-verified directly from the single pack file
		UE::Angelscript::ModuleCache::FModulePackToc Toc;
		UE::Angelscript::ModuleCache::FCompatFingerprint AnyCompat;
		ASSERT_THAT(IsTrue(UE::Angelscript::ModuleCache::FModuleCacheStore::ReadPackToc(AllFiles[0], AnyCompat, Toc)));
		ASSERT_THAT(AreEqual(3, Toc.Entries.Num()));
		ASSERT_THAT(IsTrue(Toc.HostSnapshotSize > 0));

		TArray<uint8> HostBytes;
		ASSERT_THAT(IsTrue(UE::Angelscript::ModuleCache::FModuleCacheStore::ReadHostSnapshotFromPack(AllFiles[0], Toc, HostBytes)));
		ASSERT_THAT(AreEqual(int32(Toc.HostSnapshotSize), HostBytes.Num()));

		// Restart: single pack hits 3/3 modules with 0 compiles
		{
			FAngelscriptEngine Engine2;
			Engine2.Start(Fx.MakeRequest());
			ASSERT_THAT(IsTrue(Engine2.IsReady(), *Engine2.GetDiagnostic()));
			const auto& Stats2 = Engine2.GetLastModuleCacheStats();
			ASSERT_THAT(AreEqual(0, Stats2.CompiledModules));
			ASSERT_THAT(AreEqual(3, Stats2.TotalHits()));
			ASSERT_THAT(AreEqual(11, Fx.CallIntMethod(Engine2, TEXT("UIdxOne"), TEXT("Val"))));
			ASSERT_THAT(AreEqual(22, Fx.CallIntMethod(Engine2, TEXT("UIdxTwo"), TEXT("Val"))));
			ASSERT_THAT(AreEqual(33, Fx.CallIntMethod(Engine2, TEXT("UIdxThree"), TEXT("Val"))));
			Engine2.Stop();
		}
	}

	TEST_CASE("AngelscriptBind.ModuleCacheEdge.CorruptOverlayFallsBackToCookedBase", "[Bindings][ModuleCache]")
	{
		FEdgeCacheFixture Fx;
		ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("CookedMod.as"), TEXT(
			"class UCookedFallback : UObject { UFUNCTION() int Val() { return 303; } }\n"))));

		// Cold compile into OverlayRoot and export to CookedBaseRoot
		{
			FAngelscriptEngine Engine1;
			Engine1.Start(Fx.MakeRequest());
			ASSERT_THAT(IsTrue(Engine1.IsReady(), *Engine1.GetDiagnostic()));
			FString ExportErr;
			ASSERT_THAT(IsTrue(Engine1.ExportCookedModuleCache(Fx.CookedBaseRoot, ExportErr), *ExportErr));
			Engine1.Stop();
		}

		// Corrupt the overlay ModuleCache.aspack footer/payload
		TArray<FString> OverlayPacks = Fx.FindFilesRecursive(Fx.OverlayRoot, TEXT("*.aspack"));
		ASSERT_THAT(AreEqual(1, OverlayPacks.Num()));
		for (const FString& File : OverlayPacks)
		{
			TArray<uint8> Bytes;
			ASSERT_THAT(IsTrue(FFileHelper::LoadFileToArray(Bytes, *File)));
			ASSERT_THAT(IsTrue(Bytes.Num() > 64));
			Bytes.Last() ^= 0xFF;
			ASSERT_THAT(IsTrue(FFileHelper::SaveArrayToFile(Bytes, *File)));
		}

		// Restart with read-only overlay + valid CookedBase: must hit CookedBase with 0 compiles and return 303
		{
			FAngelscriptEngine Engine2;
			Engine2.Start(Fx.MakeRequest(/*bEnableCache=*/true, /*bAllowWrites=*/false));
			ASSERT_THAT(IsTrue(Engine2.IsReady(), *Engine2.GetDiagnostic()));
			const auto& Stats2 = Engine2.GetLastModuleCacheStats();
			ASSERT_THAT(AreEqual(0, Stats2.CompiledModules));
			ASSERT_THAT(AreEqual(1, Stats2.HitFromCookedBase));
			ASSERT_THAT(AreEqual(303, Fx.CallIntMethod(Engine2, TEXT("UCookedFallback"), TEXT("Val"))));
			Engine2.Stop();
		}
	}

	TEST_CASE("AngelscriptBind.ModuleCacheEdge.ModuleDeletionKeepsUnrelatedCached", "[Bindings][ModuleCache]")
	{
		FEdgeCacheFixture Fx;
		ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("KeepMe.as"), TEXT(
			"class UKeepMe : UObject { UFUNCTION() int Val() { return 55; } }\n"))));
		ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("RemoveMe.as"), TEXT(
			"class URemoveMe : UObject { UFUNCTION() int Val() { return 99; } }\n"))));

		// Cold compile both
		{
			FAngelscriptEngine Engine1;
			Engine1.Start(Fx.MakeRequest());
			ASSERT_THAT(IsTrue(Engine1.IsReady(), *Engine1.GetDiagnostic()));
			ASSERT_THAT(AreEqual(2, Engine1.GetLastModuleCacheStats().CompiledModules));
			Engine1.Stop();
		}

		// Delete RemoveMe.as on disk
		ASSERT_THAT(IsTrue(Fx.DeleteScript(TEXT("RemoveMe.as"))));

		// Restart: KeepMe must still hit cache (0 compiles) and RemoveMe must not exist
		{
			FAngelscriptEngine Engine2;
			Engine2.Start(Fx.MakeRequest());
			ASSERT_THAT(IsTrue(Engine2.IsReady(), *Engine2.GetDiagnostic()));
			const auto& Stats2 = Engine2.GetLastModuleCacheStats();
			ASSERT_THAT(AreEqual(1, Stats2.TotalModules));
			ASSERT_THAT(AreEqual(0, Stats2.CompiledModules));
			ASSERT_THAT(AreEqual(1, Stats2.TotalHits()));
			ASSERT_THAT(AreEqual(55, Fx.CallIntMethod(Engine2, TEXT("UKeepMe"), TEXT("Val"))));
			ASSERT_THAT(IsTrue(Engine2.FindScriptClass(TEXT("URemoveMe")) == nullptr));
			Engine2.Stop();
		}
	}

	TEST_CASE("AngelscriptBind.ModuleCacheEdge.MultiHopTransitiveEarlyCutoff", "[Bindings][ModuleCache]")
	{
		FEdgeCacheFixture Fx;
		ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("ModA.as"), TEXT(
			"int FuncA(int X) { return X + 1; }\n"))));
		ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("ModB.as"), TEXT(
			"import ModA;\n"
			"int FuncB(int X) { return FuncA(X) * 2; }\n"))));
		ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("ModC.as"), TEXT(
			"import ModB;\n"
			"class UChainC : UObject { UFUNCTION() int Run() { return FuncB(10); } }\n"))));

		// Run 1: Cold compile all 3
		{
			FAngelscriptEngine Engine1;
			Engine1.Start(Fx.MakeRequest());
			ASSERT_THAT(IsTrue(Engine1.IsReady(), *Engine1.GetDiagnostic()));
			ASSERT_THAT(AreEqual(3, Engine1.GetLastModuleCacheStats().CompiledModules));
			ASSERT_THAT(AreEqual(22, Fx.CallIntMethod(Engine1, TEXT("UChainC"), TEXT("Run"))));
			Engine1.Stop();
		}

		// Run 2: Body-only change in ModA -> ONLY ModA recompiles; ModB and ModC both hit cache
		ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("ModA.as"), TEXT(
			"int FuncA(int X) { return X + 5; }\n"))));
		{
			FAngelscriptEngine Engine2;
			Engine2.Start(Fx.MakeRequest());
			ASSERT_THAT(IsTrue(Engine2.IsReady(), *Engine2.GetDiagnostic()));
			const auto& Stats2 = Engine2.GetLastModuleCacheStats();
			ASSERT_THAT(AreEqual(1, Stats2.CompiledModules));
			ASSERT_THAT(AreEqual(2, Stats2.TotalHits()));
			// (10 + 5) * 2 = 30
			ASSERT_THAT(AreEqual(30, Fx.CallIntMethod(Engine2, TEXT("UChainC"), TEXT("Run"))));
			Engine2.Stop();
		}

		// Run 3: Signature change in ModA + body update in ModB (ModB signature unchanged) -> ModC still hits cache
		ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("ModA.as"), TEXT(
			"int FuncA(int X, int Bonus) { return X + Bonus; }\n"))));
		ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("ModB.as"), TEXT(
			"import ModA;\n"
			"int FuncB(int X) { return FuncA(X, 7) * 2; }\n"))));
		{
			FAngelscriptEngine Engine3;
			Engine3.Start(Fx.MakeRequest());
			ASSERT_THAT(IsTrue(Engine3.IsReady(), *Engine3.GetDiagnostic()));
			const auto& Stats3 = Engine3.GetLastModuleCacheStats();
			ASSERT_THAT(AreEqual(2, Stats3.CompiledModules));
			ASSERT_THAT(AreEqual(1, Stats3.TotalHits()));
			// (10 + 7) * 2 = 34
			ASSERT_THAT(AreEqual(34, Fx.CallIntMethod(Engine3, TEXT("UChainC"), TEXT("Run"))));
			Engine3.Stop();
		}
	}

	TEST_CASE("AngelscriptBind.ModuleCacheEdge.CrossModuleStructLayoutChangeInvalidatesConsumer", "[Bindings][ModuleCache]")
	{
		FEdgeCacheFixture Fx;
		ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("DataTypes.as"), TEXT(
			"struct FCacheRecord { UPROPERTY() int A = 10; }\n"))));
		ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("DataUser.as"), TEXT(
			"class URecordUser : UObject {\n"
			"    UPROPERTY() FCacheRecord MemberRec;\n"
			"    UFUNCTION() int Sum() {\n"
			"        FCacheRecord R;\n"
			"        R.A = 25;\n"
			"        MemberRec = R;\n"
			"        return MemberRec.A;\n"
			"    }\n"
			"}\n"))));

		// Cold compile
		{
			FAngelscriptEngine Engine1;
			Engine1.Start(Fx.MakeRequest());
			ASSERT_THAT(IsTrue(Engine1.IsReady(), *Engine1.GetDiagnostic()));
			ASSERT_THAT(AreEqual(25, Fx.CallIntMethod(Engine1, TEXT("URecordUser"), TEXT("Sum"))));
			Engine1.Stop();
		}

		// Change FCacheRecord layout by adding a new field before A
		ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("DataTypes.as"), TEXT(
			"struct FCacheRecord { UPROPERTY() int Pad = 1; UPROPERTY() int A = 10; }\n"))));

		// Restart: DataUser must be invalidated because FCacheRecord layout changed
		{
			FAngelscriptEngine Engine2;
			Engine2.Start(Fx.MakeRequest());
			ASSERT_THAT(IsTrue(Engine2.IsReady(), *Engine2.GetDiagnostic()));
			const auto& Stats2 = Engine2.GetLastModuleCacheStats();
			ASSERT_THAT(AreEqual(2, Stats2.CompiledModules));
			ASSERT_THAT(AreEqual(0, Stats2.TotalHits()));
			ASSERT_THAT(AreEqual(25, Fx.CallIntMethod(Engine2, TEXT("URecordUser"), TEXT("Sum"))));
			Engine2.Stop();
		}
	}

	TEST_CASE("AngelscriptBind.ModuleCacheEdge.CompatFingerprintDriftIsolatesCache", "[Bindings][ModuleCache]")
	{
		FEdgeCacheFixture Fx;
		ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("OptMod.as"), TEXT(
			"class UOptMod : UObject { UFUNCTION() int Val() { return 88; } }\n"))));

		// Cold compile with default bOptimizeByteCode
		UAngelscriptSettings* Settings = GetMutableDefault<UAngelscriptSettings>();
		const bool bOrigOpt = Settings->bOptimizeByteCode;
		ON_SCOPE_EXIT
		{
			Settings->bOptimizeByteCode = bOrigOpt;
		};
		Settings->bOptimizeByteCode = false;
		{
			FAngelscriptEngine Engine1;
			Engine1.Start(Fx.MakeRequest());
			ASSERT_THAT(IsTrue(Engine1.IsReady(), *Engine1.GetDiagnostic()));
			ASSERT_THAT(AreEqual(1, Engine1.GetLastModuleCacheStats().CompiledModules));
			Engine1.Stop();
		}

		// Flip bOptimizeByteCode -> Strict Context Hash changes, must recompile cleanly (0 stale hits)
		Settings->bOptimizeByteCode = true;
		{
			FAngelscriptEngine Engine2;
			Engine2.Start(Fx.MakeRequest());
			ASSERT_THAT(IsTrue(Engine2.IsReady(), *Engine2.GetDiagnostic()));
			const auto& Stats2 = Engine2.GetLastModuleCacheStats();
			ASSERT_THAT(AreEqual(1, Stats2.CompiledModules));
			ASSERT_THAT(AreEqual(0, Stats2.TotalHits()));
			ASSERT_THAT(AreEqual(88, Fx.CallIntMethod(Engine2, TEXT("UOptMod"), TEXT("Val"))));
			Engine2.Stop();
		}

		// Second run with bOptimizeByteCode=true now hits its own isolated cache
		{
			FAngelscriptEngine Engine3;
			Engine3.Start(Fx.MakeRequest());
			ASSERT_THAT(IsTrue(Engine3.IsReady(), *Engine3.GetDiagnostic()));
			const auto& Stats3 = Engine3.GetLastModuleCacheStats();
			ASSERT_THAT(AreEqual(0, Stats3.CompiledModules));
			ASSERT_THAT(AreEqual(1, Stats3.TotalHits()));
			Engine3.Stop();
		}
	}

	TEST_CASE("AngelscriptBind.ModuleCacheEdge.AsyncCacheWriteFlushesCleanlyOnStop", "[Bindings][ModuleCache]")
	{
		FEdgeCacheFixture Fx;
		ASSERT_THAT(IsTrue(Fx.WriteScript(TEXT("AsyncMod.as"), TEXT(
			"class UAsyncCached : UObject { UFUNCTION() int Val() { return 404; } }\n"))));

		// Run 1: Asynchronous cache write, flushed by Engine1.Stop()
		{
			FAngelscriptEngine Engine1;
			Engine1.Start(Fx.MakeRequest(/*bEnableCache=*/true, /*bAllowWrites=*/true, /*bSyncWrite=*/false));
			ASSERT_THAT(IsTrue(Engine1.IsReady(), *Engine1.GetDiagnostic()));
			ASSERT_THAT(AreEqual(404, Fx.CallIntMethod(Engine1, TEXT("UAsyncCached"), TEXT("Val"))));
			Engine1.Stop();
		}

		// Run 2: Subsequent restart must observe the flushed cache and hit 1/1
		{
			FAngelscriptEngine Engine2;
			Engine2.Start(Fx.MakeRequest(/*bEnableCache=*/true, /*bAllowWrites=*/true, /*bSyncWrite=*/false));
			ASSERT_THAT(IsTrue(Engine2.IsReady(), *Engine2.GetDiagnostic()));
			const auto& Stats2 = Engine2.GetLastModuleCacheStats();
			ASSERT_THAT(AreEqual(0, Stats2.CompiledModules));
			ASSERT_THAT(AreEqual(1, Stats2.TotalHits()));
			ASSERT_THAT(AreEqual(404, Fx.CallIntMethod(Engine2, TEXT("UAsyncCached"), TEXT("Val"))));
			Engine2.Stop();
		}
	}
}
#endif // WITH_ANGELSCRIPT_TESTS
