#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptSourceProvider.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "ModuleCache/AngelscriptModuleCachePlanner.h"
#include "ModuleCache/AngelscriptModuleCacheStore.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace AngelscriptModuleCacheStatFastPathTest_Private
{
	struct FScopedDir
	{
		FString Root;
		explicit FScopedDir(const TCHAR* Prefix)
		{
			Root = FPaths::ConvertRelativePathToFull(FPaths::Combine(
				FPaths::ProjectSavedDir(),
				TEXT("AgentTemp"),
				TEXT("module-cache-stat-tests"),
				FString::Printf(TEXT("%s_%s"), Prefix, *FGuid::NewGuid().ToString(EGuidFormats::Digits))));
			IFileManager::Get().MakeDirectory(*Root, true);
		}
		~FScopedDir()
		{
			IFileManager::Get().DeleteDirectory(*Root, false, true);
		}
		FString FullPath(const TCHAR* Rel) const { return FPaths::Combine(Root, Rel); }
		bool WriteFile(const TCHAR* Rel, const FString& Content, const TOptional<FDateTime>& UtcTimestamp = {}) const
		{
			const FString Path = FullPath(Rel);
			if (!FFileHelper::SaveStringToFile(Content, *Path))
			{
				return false;
			}
			if (UtcTimestamp.IsSet())
			{
				IFileManager::Get().SetTimeStamp(*Path, *UtcTimestamp);
			}
			return true;
		}
	};

	struct FCountingDiskSourceProvider final : IAngelscriptSourceProvider
	{
		FAngelscriptDiskSourceProvider Inner;
		std::atomic<int32> StatCallCount{ 0 };
		std::atomic<int32> LoadBodyCallCount{ 0 };

		void ResetCounts()
		{
			StatCallCount.store(0);
			LoadBodyCallCount.store(0);
		}

		virtual void FindSources(
			const TArray<FAngelscriptSourceRoot>& ScriptRoots,
			bool bSkipDevelopmentScripts,
			bool bSkipEditorScripts,
			TArray<FAngelscriptSource>& OutSources) override
		{
			Inner.FindSources(ScriptRoots, bSkipDevelopmentScripts, bSkipEditorScripts, OutSources);
		}

		virtual bool LoadSourceText(const FAngelscriptSource& Source, FString& OutSourceText) override
		{
			LoadBodyCallCount.fetch_add(1);
			return Inner.LoadSourceText(Source, OutSourceText);
		}

		virtual bool LoadSourceBytes(const FAngelscriptSource& Source, TArray<uint8>& OutSourceBytes) override
		{
			LoadBodyCallCount.fetch_add(1);
			return Inner.LoadSourceBytes(Source, OutSourceBytes);
		}

		virtual bool LoadSourceUtf8(const FAngelscriptSource& Source, FUtf8String& OutSourceUtf8) override
		{
			LoadBodyCallCount.fetch_add(1);
			return Inner.LoadSourceUtf8(Source, OutSourceUtf8);
		}

		virtual bool QuerySourceState(const FAngelscriptSource& Source, FAngelscriptSourceState& OutState) override
		{
			return Inner.QuerySourceState(Source, OutState);
		}

		virtual bool QuerySourceDescriptor(const FAngelscriptSource& Source, FAngelscriptSourceProviderDescriptor& OutDescriptor) override
		{
			return Inner.QuerySourceDescriptor(Source, OutDescriptor);
		}

		virtual bool QuerySourceFileStat(const FAngelscriptSource& Source, int64& OutFileSizeBytes, int64& OutMTimeTicks) override
		{
			StatCallCount.fetch_add(1);
			return Inner.QuerySourceFileStat(Source, OutFileSizeBytes, OutMTimeTicks);
		}
	};

	static FAngelscriptEngineStartupRequest MakeCacheReq(
		const FString& SrcRoot,
		const FString& OverlayRoot,
		const TSharedPtr<IAngelscriptSourceProvider>& Provider,
		const TCHAR* Prefix,
		TOptional<bool> bStrictOverride = TOptional<bool>())
	{
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.bEnableModuleCache = true;
		Req.CacheOverlayRootOverride = OverlayRoot;
		Req.bAllowCacheWrites = true;
		Req.bSynchronousCacheWrite = true;
		Req.bStrictCacheSourceHash = bStrictOverride;
		Req.SourceProvider = Provider;
		Req.SourceRoots.Add(SrcRoot);
		Req.ScriptPackageName = FString::Printf(TEXT("/Script/%s_%s"), Prefix, *FGuid::NewGuid().ToString(EGuidFormats::Digits));
		return Req;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptModuleCacheStatSchemaAndProviderTest,
	"Angelscript.UnitTest.NativeEngine.ModuleCache.StatFastPath.SchemaAndProvider",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptModuleCacheStatSchemaAndProviderTest::RunTest(const FString& Parameters)
{
	using namespace UE::Angelscript::ModuleCache;
	using namespace AngelscriptModuleCacheStatFastPathTest_Private;

	// 1. Index version bumped to 2
	TestEqual(TEXT("CurrentIndexVersion == 2"), CurrentIndexVersion, 2u);

	// 2. FModuleCacheHeader round-trip preserves FileSizeBytes & MTimeTicks
	FModuleCacheHeader InHeader;
	InHeader.FormatVersion = CurrentFormatVersion;
	InHeader.ModuleName = TEXT("StatSchemaMod");
	FSourceFileHashEntry Entry;
	Entry.RelativePath = TEXT("StatSchemaMod.as");
	Entry.ContentHash = BuildAngelscriptSourceTextHash(TEXT("int F() { return 1; }\n"));
	Entry.FileSizeBytes = 12345;
	Entry.MTimeTicks = FDateTime(2026, 1, 2, 3, 4, 5).GetTicks();
	InHeader.SourceFileHashes.Add(Entry);

	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes, true);
	TestTrue(TEXT("SerializeHeader save"), FModuleCacheStore::SerializeHeader(Writer, InHeader));

	FModuleCacheHeader OutHeader;
	FMemoryReader Reader(Bytes, true);
	TestTrue(TEXT("SerializeHeader load"), FModuleCacheStore::SerializeHeader(Reader, OutHeader));
	TestEqual(TEXT("SourceFileHashes count"), OutHeader.SourceFileHashes.Num(), 1);
	if (OutHeader.SourceFileHashes.Num() == 1)
	{
		TestEqual(TEXT("RelativePath preserved"), OutHeader.SourceFileHashes[0].RelativePath, Entry.RelativePath);
		TestEqual(TEXT("ContentHash preserved"), OutHeader.SourceFileHashes[0].ContentHash, Entry.ContentHash);
		TestEqual(TEXT("FileSizeBytes preserved"), OutHeader.SourceFileHashes[0].FileSizeBytes, Entry.FileSizeBytes);
		TestEqual(TEXT("MTimeTicks preserved"), OutHeader.SourceFileHashes[0].MTimeTicks, Entry.MTimeTicks);
	}

	// 3. Strict mode CVar and ExplicitOverride
	if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("as.Cache.StrictSourceHash")))
	{
		const int32 PrevVal = CVar->GetInt();
		ON_SCOPE_EXIT { CVar->Set(PrevVal); };

		CVar->Set(1);
		TestTrue(TEXT("IsStrictSourceHashMode true when CVar=1"), FModuleCacheStore::IsStrictSourceHashMode());
		CVar->Set(0);
		TestFalse(TEXT("IsStrictSourceHashMode false when CVar=0"), FModuleCacheStore::IsStrictSourceHashMode());
		TestTrue(TEXT("IsStrictSourceHashMode honors ExplicitOverride=true"), FModuleCacheStore::IsStrictSourceHashMode(true));
		TestFalse(TEXT("IsStrictSourceHashMode honors ExplicitOverride=false"), FModuleCacheStore::IsStrictSourceHashMode(false));
	}

	// 4. Disk vs InMemory QuerySourceFileStat
	FScopedDir Dir(TEXT("ProviderStat"));
	const FDateTime SafeOldTime = FDateTime::UtcNow() - FTimespan::FromSeconds(30);
	const FString Code = TEXT("int DiskStatFn() { return 7; }\n");
	TestTrue(TEXT("Write disk file"), Dir.WriteFile(TEXT("DiskStat.as"), Code, SafeOldTime));

	FCountingDiskSourceProvider DiskProvider;
	const FAngelscriptSource DiskSrc = FAngelscriptSource::FromGameFile(TEXT("DiskStat.as"), Dir.FullPath(TEXT("DiskStat.as")));
	int64 SizeBytes = -1;
	int64 MTimeTicks = 0;
	TestTrue(TEXT("Disk QuerySourceFileStat succeeds"), DiskProvider.QuerySourceFileStat(DiskSrc, SizeBytes, MTimeTicks));
	TestTrue(TEXT("Disk FileSizeBytes > 0"), SizeBytes > 0);
	TestTrue(TEXT("Disk MTimeTicks > 0"), MTimeTicks > 0);
	TestEqual(TEXT("QuerySourceFileStat does not read file body"), DiskProvider.LoadBodyCallCount.load(), 0);

	FAngelscriptInMemorySource MemEntry;
	MemEntry.VirtualPath = TEXT("/Angelscript/Memory/StatTest/MemMod.as");
	MemEntry.SourceBytes = { 'i', 'n', 't', ' ', 'x', ';' };
	TSharedPtr<IAngelscriptSourceProvider> BaseDisk = MakeShared<FAngelscriptDiskSourceProvider>();
	FAngelscriptInMemorySourceProvider MemProvider({ MemEntry }, BaseDisk);
	TArray<FAngelscriptSource> FoundMem;
	MemProvider.FindSources({}, false, false, FoundMem);
	TestEqual(TEXT("Found 1 memory source"), FoundMem.Num(), 1);
	if (FoundMem.Num() == 1)
	{
		int64 MemSize = 99;
		int64 MemTicks = 99;
		TestFalse(TEXT("InMemory QuerySourceFileStat returns false for memory source"),
			MemProvider.QuerySourceFileStat(FoundMem[0], MemSize, MemTicks));
	}
	TestTrue(TEXT("InMemory QuerySourceFileStat delegates disk source to BaseProvider"),
		MemProvider.QuerySourceFileStat(DiskSrc, SizeBytes, MTimeTicks));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAngelscriptModuleCacheStatFastPathContractsTest,
	"Angelscript.UnitTest.NativeEngine.ModuleCache.StatFastPath.HitMismatchAndBoundaries",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FAngelscriptModuleCacheStatFastPathContractsTest::RunTest(const FString& Parameters)
{
	using namespace UE::Angelscript::ModuleCache;
	using namespace AngelscriptModuleCacheStatFastPathTest_Private;

	FScopedDir SrcDir(TEXT("StatContractsSrc"));
	FScopedDir OverlayDir(TEXT("StatContractsCache"));

	// Age files 30s in the past so they are safely outside the 2s racy-mtime guard window.
	const FDateTime SafeOldTime = FDateTime::UtcNow() - FTimespan::FromSeconds(30);
	TestTrue(TEXT("Write ModA"), SrcDir.WriteFile(TEXT("ModA.as"), TEXT("int StatModA() { return 1; }\n"), SafeOldTime));
	TestTrue(TEXT("Write ModB"), SrcDir.WriteFile(TEXT("ModB.as"), TEXT("int StatModB() { return 2; }\n"), SafeOldTime));
	TestTrue(TEXT("Write ModC"), SrcDir.WriteFile(TEXT("ModC.as"), TEXT("int StatModC() { return 3; }\n"), SafeOldTime));

	TSharedRef<FCountingDiskSourceProvider> Provider = MakeShared<FCountingDiskSourceProvider>();

	// 1. Cold start populates v2 cache with (FileSizeBytes, MTimeTicks, ContentHash)
	{
		Provider->ResetCounts();
		FAngelscriptEngine Engine;
		Engine.Start(MakeCacheReq(SrcDir.Root, OverlayDir.Root, Provider, TEXT("ASStatCold")));
		ON_SCOPE_EXIT { Engine.Stop(); };
		if (!TestTrue(TEXT("Cold start ready"), Engine.IsReady())) return false;
		const FModuleCacheStats& Stats = Engine.GetLastModuleCacheStats();
		TestEqual(TEXT("Cold start compiled 3"), Stats.CompiledModules, 3);
		TestEqual(TEXT("Cold start stat fast path 0"), Stats.StatFastPathFiles, 0);
		TestEqual(TEXT("Cold start hashed fallback 3"), Stats.HashedFallbackFiles, 3);
	}

	// 2. Warm start with unchanged aged files -> 100% Stat fast-path, ZERO disk body reads, ReloadSources -> NoChanges
	{
		Provider->ResetCounts();
		FAngelscriptEngine Engine;
		Engine.Start(MakeCacheReq(SrcDir.Root, OverlayDir.Root, Provider, TEXT("ASStatWarmHit")));
		ON_SCOPE_EXIT { Engine.Stop(); };
		if (!TestTrue(TEXT("Warm hit start ready"), Engine.IsReady())) return false;
		const FModuleCacheStats& Stats = Engine.GetLastModuleCacheStats();
		TestEqual(TEXT("Warm hit StatFastPathFiles == 3"), Stats.StatFastPathFiles, 3);
		TestEqual(TEXT("Warm hit HashedFallbackFiles == 0"), Stats.HashedFallbackFiles, 0);
		TestEqual(TEXT("Warm hit TotalHits == 3"), Stats.TotalHits(), 3);
		TestEqual(TEXT("Warm hit CompiledModules == 0"), Stats.CompiledModules, 0);
		TestEqual(TEXT("Warm hit zero disk body reads"), Provider->LoadBodyCallCount.load(), 0);
		TestEqual(TEXT("Subsequent ReloadSources returns NoChanges"),
			Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible),
			EAngelscriptSourceReloadResult::NoChanges);
	}

	// 3. Touch ModB mtime without changing content (git checkout simulation) -> 1 fallback hash, still 3 cache hits, 0 compiles!
	{
		const FDateTime TouchedTime = FDateTime::UtcNow() - FTimespan::FromSeconds(15);
		IFileManager::Get().SetTimeStamp(*SrcDir.FullPath(TEXT("ModB.as")), TouchedTime);

		Provider->ResetCounts();
		FAngelscriptEngine Engine;
		Engine.Start(MakeCacheReq(SrcDir.Root, OverlayDir.Root, Provider, TEXT("ASStatTouch")));
		ON_SCOPE_EXIT { Engine.Stop(); };
		if (!TestTrue(TEXT("Touch start ready"), Engine.IsReady())) return false;
		const FModuleCacheStats& Stats = Engine.GetLastModuleCacheStats();
		TestEqual(TEXT("Touch StatFastPathFiles == 2"), Stats.StatFastPathFiles, 2);
		TestEqual(TEXT("Touch HashedFallbackFiles == 1"), Stats.HashedFallbackFiles, 1);
		TestEqual(TEXT("Touch TotalHits == 3"), Stats.TotalHits(), 3);
		TestEqual(TEXT("Touch CompiledModules == 0"), Stats.CompiledModules, 0);
	}

	// 4. Modify ModC content -> 1 fallback hash + 1 recompile, 2 hits
	{
		const FDateTime ModifiedTime = FDateTime::UtcNow() - FTimespan::FromSeconds(12);
		TestTrue(TEXT("Modify ModC"), SrcDir.WriteFile(TEXT("ModC.as"), TEXT("int StatModC() { return 333; }\n"), ModifiedTime));
		// Restore ModB back to SafeOldTime so ModA & ModB match cached stat
		IFileManager::Get().SetTimeStamp(*SrcDir.FullPath(TEXT("ModB.as")), SafeOldTime);

		Provider->ResetCounts();
		FAngelscriptEngine Engine;
		Engine.Start(MakeCacheReq(SrcDir.Root, OverlayDir.Root, Provider, TEXT("ASStatModC")));
		ON_SCOPE_EXIT { Engine.Stop(); };
		if (!TestTrue(TEXT("Modified ModC start ready"), Engine.IsReady())) return false;
		const FModuleCacheStats& Stats = Engine.GetLastModuleCacheStats();
		TestEqual(TEXT("Modified StatFastPathFiles == 2"), Stats.StatFastPathFiles, 2);
		TestEqual(TEXT("Modified HashedFallbackFiles == 1"), Stats.HashedFallbackFiles, 1);
		TestEqual(TEXT("Modified TotalHits == 2"), Stats.TotalHits(), 2);
		TestEqual(TEXT("Modified CompiledModules == 1"), Stats.CompiledModules, 1);
	}

	// 5. Strict mode forces 0 StatFastPathFiles and 3 HashedFallbackFiles
	{
		Provider->ResetCounts();
		FAngelscriptEngine Engine;
		Engine.Start(MakeCacheReq(SrcDir.Root, OverlayDir.Root, Provider, TEXT("ASStatStrict"), true));
		ON_SCOPE_EXIT { Engine.Stop(); };
		if (!TestTrue(TEXT("Strict start ready"), Engine.IsReady())) return false;
		const FModuleCacheStats& Stats = Engine.GetLastModuleCacheStats();
		TestTrue(TEXT("Strict bStrictHashMode == true"), Stats.bStrictHashMode);
		TestEqual(TEXT("Strict StatFastPathFiles == 0"), Stats.StatFastPathFiles, 0);
		TestEqual(TEXT("Strict HashedFallbackFiles == 3"), Stats.HashedFallbackFiles, 3);
		TestEqual(TEXT("Strict TotalHits == 3"), Stats.TotalHits(), 3);
	}

	// 6. Racy same-second mtime guard (timestamp == UtcNow()) bypasses Stat fast-path
	{
		FScopedDir RacySrc(TEXT("StatRacySrc"));
		FScopedDir RacyCache(TEXT("StatRacyCache"));
		TestTrue(TEXT("Write RacyMod"), RacySrc.WriteFile(TEXT("RacyMod.as"), TEXT("int RacyFn() { return 1; }\n")));

		// Cold start caches current UtcNow mtime
		{
			FAngelscriptEngine Cold;
			Cold.Start(MakeCacheReq(RacySrc.Root, RacyCache.Root, Provider, TEXT("ASRacyCold")));
			ON_SCOPE_EXIT { Cold.Stop(); };
			if (!TestTrue(TEXT("Racy cold ready"), Cold.IsReady())) return false;
		}
		// Immediate warm start within 2s window MUST bypass Stat fast-path
		{
			FAngelscriptEngine Warm;
			Warm.Start(MakeCacheReq(RacySrc.Root, RacyCache.Root, Provider, TEXT("ASRacyWarm")));
			ON_SCOPE_EXIT { Warm.Stop(); };
			if (!TestTrue(TEXT("Racy warm ready"), Warm.IsReady())) return false;
			const FModuleCacheStats& Stats = Warm.GetLastModuleCacheStats();
			TestEqual(TEXT("Racy mtime bypasses StatFastPath"), Stats.StatFastPathFiles, 0);
			TestEqual(TEXT("Racy mtime falls back to hash"), Stats.HashedFallbackFiles, 1);
			TestEqual(TEXT("Racy mtime still hits cache via SHA-256"), Stats.TotalHits(), 1);
		}
	}

	// 7. Future timestamp (clock skew) bypasses Stat fast-path
	{
		FScopedDir SkewSrc(TEXT("StatSkewSrc"));
		FScopedDir SkewCache(TEXT("StatSkewCache"));
		const FDateTime FutureTime = FDateTime::UtcNow() + FTimespan::FromSeconds(120);
		TestTrue(TEXT("Write SkewMod"), SkewSrc.WriteFile(TEXT("SkewMod.as"), TEXT("int SkewFn() { return 1; }\n"), FutureTime));

		{
			FAngelscriptEngine Cold;
			Cold.Start(MakeCacheReq(SkewSrc.Root, SkewCache.Root, Provider, TEXT("ASSkewCold")));
			ON_SCOPE_EXIT { Cold.Stop(); };
			if (!TestTrue(TEXT("Skew cold ready"), Cold.IsReady())) return false;
		}
		{
			FAngelscriptEngine Warm;
			Warm.Start(MakeCacheReq(SkewSrc.Root, SkewCache.Root, Provider, TEXT("ASSkewWarm")));
			ON_SCOPE_EXIT { Warm.Stop(); };
			if (!TestTrue(TEXT("Skew warm ready"), Warm.IsReady())) return false;
			const FModuleCacheStats& Stats = Warm.GetLastModuleCacheStats();
			TestEqual(TEXT("Future mtime bypasses StatFastPath"), Stats.StatFastPathFiles, 0);
			TestEqual(TEXT("Future mtime falls back to hash"), Stats.HashedFallbackFiles, 1);
		}
	}

	// 8. Corrupted pack payload with valid TOC falls back cleanly via lazy source loading
	{
		TArray<FString> PackFiles;
		IFileManager::Get().FindFilesRecursive(PackFiles, *OverlayDir.Root, TEXT("ModuleCache.aspack"), true, false);
		TestEqual(TEXT("Found 1 overlay ModuleCache.aspack"), PackFiles.Num(), 1);
		if (PackFiles.Num() == 1)
		{
			TArray<uint8> PackBytes;
			TestTrue(TEXT("Load pack bytes"), FFileHelper::LoadFileToArray(PackBytes, *PackFiles[0]));
			// Read the live TOC so we corrupt an actual live module payload (not a dead append-only region)
			// while keeping the TOC/footer valid so Stat fast-path hits and payload Blake3 fails -> lazy load!
			const FString CompatDirName = FPaths::GetCleanFilename(FPaths::GetPath(PackFiles[0]));
			if (PackBytes.Num() > 100)
			{
				// Footer is last 52 bytes; TOC offset is uint64 at PackBytes.Num() - 44.
				uint64 TocOffset = 0;
				FMemory::Memcpy(&TocOffset, PackBytes.GetData() + PackBytes.Num() - 44, sizeof(uint64));
				if (TocOffset > 64 && TocOffset < static_cast<uint64>(PackBytes.Num()))
				{
					// Flip bytes right before the TOC (guaranteed inside the last live payload!)
					PackBytes[static_cast<int32>(TocOffset) - 8] ^= 0xFF;
					PackBytes[static_cast<int32>(TocOffset) - 4] ^= 0xFF;
					TestTrue(TEXT("Save corrupted pack"), FFileHelper::SaveArrayToFile(PackBytes, *PackFiles[0]));
				}
			}

			Provider->ResetCounts();
			FAngelscriptEngine Engine;
			Engine.Start(MakeCacheReq(SrcDir.Root, OverlayDir.Root, Provider, TEXT("ASStatCorrupt")));
			ON_SCOPE_EXIT { Engine.Stop(); };
			TestTrue(TEXT("Corrupted artifact falls back cleanly via lazy load"), Engine.IsReady());
			TestTrue(TEXT("Lazy load invoked disk body read"), Provider->LoadBodyCallCount.load() > 0);
			TestTrue(TEXT("Corrupted module recompiled"), Engine.GetLastModuleCacheStats().CompiledModules >= 1);
		}
	}

	return true;
}

#endif // WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
