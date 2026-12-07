#include "ModuleCache/AngelscriptModuleCacheStore.h"

#include "ModuleCache/AngelscriptModuleDescCodec.h"
#include "as_bytecode_image_codec.h"
#include "as_definitions_codec.h"

#include "Async/Async.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTLS.h"
#include "Hash/Blake3.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

DEFINE_LOG_CATEGORY_STATIC(LogAngelscriptModuleCache, Log, All);

static TAutoConsoleVariable<int32> CVarAngelscriptCacheEnabled(
	TEXT("as.Cache.Enabled"),
	1,
	TEXT("Enable AngelScript module-level compilation cache (1 = enabled, 0 = disabled). Overridden by -NoAngelscriptCache."),
	ECVF_Default);

static TAutoConsoleVariable<int32> CVarAngelscriptCacheStrictSourceHash(
	TEXT("as.Cache.StrictSourceHash"),
	0,
	TEXT("Force full disk read + SHA-256 verification for ModuleCache instead of (FileSize, MTime) Stat fast-path (1 = strict, 0 = fast-path)."),
	ECVF_Default);

static FAutoConsoleCommand CmdAngelscriptCacheClear(
	TEXT("as.Cache.Clear"),
	TEXT("Clear the local AngelScript module compilation cache directory (Saved/AngelscriptCache)."),
	FConsoleCommandDelegate::CreateLambda([]()
	{
		const FString Root = UE::Angelscript::ModuleCache::FModuleCacheStore::GetDefaultWritableOverlayRoot();
		UE::Angelscript::ModuleCache::FModuleCacheStore::ClearOverlayRoot(Root);
		UE_LOG(LogAngelscriptModuleCache, Log, TEXT("Cleared AngelScript module cache at '%s'."), *Root);
	}));

namespace UE::Angelscript::ModuleCache
{
	namespace ModuleCacheStore_Private
	{
		static constexpr uint8 PackMagic[4] = { 'A', 'S', 'P', 'K' };
		static constexpr uint8 TocMagic[4] = { 'A', 'S', 'T', 'C' };
		static constexpr uint8 FooterMagic[4] = { 'A', 'S', 'P', 'F' };
		static constexpr uint32 CurrentPackVersion = 1;
		static constexpr uint32 PackHeaderSize = 4 + 4 + 4 + 32; // 44 bytes
		static constexpr uint32 PackFooterSize = 4 + 4 + 8 + 4 + 32; // 52 bytes
		static constexpr int32 MaxHeaderArrayCount = 1 << 18;
		static constexpr uint64 MinCompactDeadBytes = 1024 * 1024; // 1 MB floor before auto-compacting

		static AS_NAMESPACE_QUALIFIER asSFingerprintDigest HashBlake3(TConstArrayView<uint8> Bytes)
		{
			const FBlake3Hash Hash = FBlake3::HashBuffer(Bytes.GetData(), static_cast<uint64>(Bytes.Num()));
			AS_NAMESPACE_QUALIFIER asSFingerprintDigest Digest;
			AS_NAMESPACE_QUALIFIER asSFingerprintDigest::TryCreate(TConstArrayView<uint8>(Hash.GetBytes(), 32), Digest);
			return Digest;
		}

		static void SerializeDigest(FArchive& Ar, AS_NAMESPACE_QUALIFIER asSFingerprintDigest& Digest)
		{
			if (Ar.IsSaving())
			{
				const TConstArrayView<uint8> Bytes = Digest.GetBytes();
				Ar.Serialize(const_cast<uint8*>(Bytes.GetData()), Bytes.Num());
			}
			else
			{
				uint8 Raw[AS_NAMESPACE_QUALIFIER asSFingerprintDigest::ByteCount] = {};
				Ar.Serialize(Raw, sizeof(Raw));
				AS_NAMESPACE_QUALIFIER asSFingerprintDigest::TryCreate(TConstArrayView<uint8>(Raw, sizeof(Raw)), Digest);
			}
		}

		static void SerializeStableKey(FArchive& Ar, AS_NAMESPACE_QUALIFIER asSStableKey& Key)
		{
			if (Ar.IsSaving())
			{
				const TConstArrayView<uint8> Bytes = Key.GetBytes();
				Ar.Serialize(const_cast<uint8*>(Bytes.GetData()), Bytes.Num());
			}
			else
			{
				uint8 Raw[AS_NAMESPACE_QUALIFIER asSStableKey::ByteCount] = {};
				Ar.Serialize(Raw, sizeof(Raw));
				AS_NAMESPACE_QUALIFIER asSStableKey::TryCreate(TConstArrayView<uint8>(Raw, sizeof(Raw)), Key);
			}
		}

		static void SerializeHeaderFields(FArchive& Ar, FModuleCacheHeader& H)
		{
			Ar << H.FormatVersion;
			uint8 Comp = static_cast<uint8>(H.Compression);
			Ar << Comp;
			if (Ar.IsLoading())
			{
				H.Compression = static_cast<ECompressionKind>(Comp);
			}
			SerializeDigest(Ar, H.Compat.Digest);
			Ar << H.ModuleName;

			int32 SrcCount = H.SourceFileHashes.Num();
			Ar << SrcCount;
			if (SrcCount < 0 || SrcCount > MaxHeaderArrayCount)
			{
				Ar.SetError();
				return;
			}
			if (Ar.IsLoading())
			{
				H.SourceFileHashes.SetNum(SrcCount);
			}
			for (int32 i = 0; i < SrcCount; ++i)
			{
				Ar << H.SourceFileHashes[i].RelativePath;
				Ar << H.SourceFileHashes[i].ContentHash.Value;
				Ar << H.SourceFileHashes[i].FileSizeBytes;
				Ar << H.SourceFileHashes[i].MTimeTicks;
			}

			SerializeDigest(Ar, H.ExportedInterfaceHash);
			Ar << H.TopLevelSymbolNames;
			Ar << H.ReferencedSymbolNames;

			if (Ar.IsSaving())
			{
				int32 ContractCount = H.ExportedSymbolContracts.Num();
				Ar << ContractCount;
				for (const auto& Pair : H.ExportedSymbolContracts)
				{
					AS_NAMESPACE_QUALIFIER asSStableKey K = Pair.Key;
					AS_NAMESPACE_QUALIFIER asSFingerprintDigest D = Pair.Value;
					SerializeStableKey(Ar, K);
					SerializeDigest(Ar, D);
				}
			}
			else
			{
				int32 ContractCount = 0;
				Ar << ContractCount;
				if (ContractCount < 0 || ContractCount > MaxHeaderArrayCount)
				{
					Ar.SetError();
					return;
				}
				H.ExportedSymbolContracts.Empty(ContractCount);
				for (int32 i = 0; i < ContractCount; ++i)
				{
					AS_NAMESPACE_QUALIFIER asSStableKey K;
					AS_NAMESPACE_QUALIFIER asSFingerprintDigest D;
					SerializeStableKey(Ar, K);
					SerializeDigest(Ar, D);
					H.ExportedSymbolContracts.Add(K, D);
				}
			}

			Ar << H.ExplicitImportedModules;

			int32 DepCount = H.ResolvedDependencies.Num();
			Ar << DepCount;
			if (DepCount < 0 || DepCount > MaxHeaderArrayCount)
			{
				Ar.SetError();
				return;
			}
			if (Ar.IsLoading())
			{
				H.ResolvedDependencies.SetNum(DepCount);
			}
			for (int32 i = 0; i < DepCount; ++i)
			{
				Ar << H.ResolvedDependencies[i].ModuleName;
				SerializeDigest(Ar, H.ResolvedDependencies[i].ExportedInterfaceHash);
			}

			int32 SymReqCount = H.SymbolRequirements.Num();
			Ar << SymReqCount;
			if (SymReqCount < 0 || SymReqCount > MaxHeaderArrayCount)
			{
				Ar.SetError();
				return;
			}
			if (Ar.IsLoading())
			{
				H.SymbolRequirements.SetNum(SymReqCount);
			}
			for (int32 i = 0; i < SymReqCount; ++i)
			{
				Ar << H.SymbolRequirements[i].ProviderModuleName;
				SerializeStableKey(Ar, H.SymbolRequirements[i].SymbolKey);
				SerializeDigest(Ar, H.SymbolRequirements[i].ContractDigest);
			}

			Ar << H.PayloadSize;
			SerializeDigest(Ar, H.PayloadBlake3);
		}
	}

	bool FModuleCacheStore::IsCacheEnabledByGlobalConfig()
	{
		if (FParse::Param(FCommandLine::Get(), TEXT("NoAngelscriptCache")))
		{
			return false;
		}
		return CVarAngelscriptCacheEnabled.GetValueOnAnyThread() != 0;
	}

	bool FModuleCacheStore::IsStrictSourceHashMode(TOptional<bool> ExplicitOverride)
	{
#if UE_BUILD_SHIPPING
		return true;
#else
		if (IsRunningCommandlet() || IsRunningCookCommandlet())
		{
			return true;
		}
		if (FParse::Param(FCommandLine::Get(), TEXT("AngelscriptStrictCacheHash")))
		{
			return true;
		}
		if (ExplicitOverride.IsSet())
		{
			return *ExplicitOverride;
		}
		return CVarAngelscriptCacheStrictSourceHash.GetValueOnAnyThread() != 0;
#endif
	}

	bool FModuleCacheStore::SerializeHeader(FArchive& Ar, FModuleCacheHeader& Header)
	{
		ModuleCacheStore_Private::SerializeHeaderFields(Ar, Header);
		return !Ar.IsError();
	}

	FCompatFingerprint FModuleCacheStore::ComputeCompatFingerprint(const FCompatFingerprintInput& Input)
	{
		FBlake3 Hasher;
		const char DomainTag[] = "UE-Angelscript-ModuleCache-Compat-v2-ASPK";
		Hasher.Update(DomainTag, sizeof(DomainTag) - 1);

		const uint32 PackVer = ModuleCacheStore_Private::CurrentPackVersion;
		const uint32 FormatVer = CurrentFormatVersion;
		const uint32 IndexVer = CurrentIndexVersion;
		const uint32 PtrBytes = sizeof(void*);
		Hasher.Update(&PackVer, sizeof(PackVer));
		Hasher.Update(&FormatVer, sizeof(FormatVer));
		Hasher.Update(&IndexVer, sizeof(IndexVer));
		Hasher.Update(&PtrBytes, sizeof(PtrBytes));

		uint8 Flags = 0;
#if WITH_EDITOR
		Flags |= 1 << 0;
#endif
		// Automatic cross-module visibility is always active (preserve historical flag bit 1).
		Flags |= 1 << 1;
		if (Input.bOptimizeByteCode)
		{
			Flags |= 1 << 2;
		}
		if (Input.bFloatIsFloat64)
		{
			Flags |= 1 << 3;
		}
		if (Input.bExpandDefaultArrayToTemplate)
		{
			Flags |= 1 << 4;
		}
		if (Input.bIncludeJITInstructions)
		{
			Flags |= 1 << 5;
		}
		Hasher.Update(&Flags, sizeof(Flags));

		TArray<FString> SortedDefines = Input.ActivePreprocessorDefines;
		SortedDefines.Sort();
		const uint32 DefCount = static_cast<uint32>(SortedDefines.Num());
		Hasher.Update(&DefCount, sizeof(DefCount));
		for (const FString& Def : SortedDefines)
		{
			FTCHARToUTF8 Utf8(*Def);
			const uint32 Len = static_cast<uint32>(Utf8.Length());
			Hasher.Update(&Len, sizeof(Len));
			if (Len > 0)
			{
				Hasher.Update(Utf8.Get(), Len);
			}
		}

		if (Input.HostDefinitions)
		{
			AS_NAMESPACE_QUALIFIER asSFingerprintDigest HostDigest;
			if (asCDefinitionsCodec::ComputeHostDefinitionsDigest(*Input.HostDefinitions, HostDigest) == asEDefinitionsCodecStatus::Succeeded)
			{
				Hasher.Update(HostDigest.GetBytes().GetData(), 32);
			}
		}

		const FBlake3Hash Final = Hasher.Finalize();
		FCompatFingerprint Out;
		AS_NAMESPACE_QUALIFIER asSFingerprintDigest::TryCreate(TConstArrayView<uint8>(Final.GetBytes(), 32), Out.Digest);
		return Out;
	}

	FString FModuleCacheStore::GetDefaultWritableOverlayRoot()
	{
		return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("AngelscriptCache"));
	}

	FString FModuleCacheStore::GetDefaultCookedBaseRoot()
	{
		return FPaths::Combine(FPaths::ProjectContentDir(), TEXT("ScriptCache"));
	}

	FModuleCacheStore::FModuleCacheStore(const FModuleCacheStoreConfig& InConfig)
		: Config(InConfig)
	{
	}

	FString FModuleCacheStore::GetOverlayCompatDir() const
	{
		if (Config.WritableOverlayRoot.IsEmpty() || !Config.Compat.IsValid())
		{
			return FString();
		}
		return FPaths::Combine(Config.WritableOverlayRoot, Config.Compat.ToShortDirName());
	}

	FString FModuleCacheStore::GetCookedBaseCompatDir() const
	{
		if (Config.ReadOnlyCookedBaseRoot.IsEmpty() || !Config.Compat.IsValid())
		{
			return FString();
		}
		return FPaths::Combine(Config.ReadOnlyCookedBaseRoot, Config.Compat.ToShortDirName());
	}

	FString FModuleCacheStore::GetOverlayPackPath() const
	{
		const FString Dir = GetOverlayCompatDir();
		return Dir.IsEmpty() ? FString() : FPaths::Combine(Dir, PackFilename);
	}

	FString FModuleCacheStore::GetCookedBasePackPath() const
	{
		const FString Dir = GetCookedBaseCompatDir();
		return Dir.IsEmpty() ? FString() : FPaths::Combine(Dir, PackFilename);
	}

	void FModuleCacheStore::InvalidateCachedTocs() const
	{
		FScopeLock Lock(&TocCacheMutex);
		bOverlayTocLoaded = false;
		bOverlayTocValid = false;
		CachedOverlayToc = FModulePackToc{};
		bCookedTocLoaded = false;
		bCookedTocValid = false;
		CachedCookedToc = FModulePackToc{};
	}

	bool FModuleCacheStore::EnsureOverlayTocLocked() const
	{
		if (!bOverlayTocLoaded)
		{
			bOverlayTocLoaded = true;
			const FString Path = GetOverlayPackPath();
			bOverlayTocValid = !Path.IsEmpty() && ReadPackToc(Path, Config.Compat, CachedOverlayToc);
		}
		return bOverlayTocValid;
	}

	bool FModuleCacheStore::EnsureCookedTocLocked() const
	{
		if (!bCookedTocLoaded)
		{
			bCookedTocLoaded = true;
			const FString Path = GetCookedBasePackPath();
			bCookedTocValid = !Path.IsEmpty() && ReadPackToc(Path, Config.Compat, CachedCookedToc);
		}
		return bCookedTocValid;
	}

	bool FModuleCacheStore::EncodePayloadBytes(
		const FModuleCacheArtifact& Artifact,
		TArray<uint8>& OutPayload,
		AS_NAMESPACE_QUALIFIER asSFingerprintDigest& OutBlake3)
	{
		OutPayload.Reset();
		FMemoryWriter PayloadWriter(OutPayload, true);
		int32 DescLen = Artifact.ModuleDescBytes.Num();
		int32 DefsLen = Artifact.DefinitionsBytes.Num();
		int32 BcLen = Artifact.ByteCodeImageBytes.Num();
		PayloadWriter << DescLen;
		if (DescLen > 0)
		{
			PayloadWriter.Serialize(const_cast<uint8*>(Artifact.ModuleDescBytes.GetData()), DescLen);
		}
		PayloadWriter << DefsLen;
		if (DefsLen > 0)
		{
			PayloadWriter.Serialize(const_cast<uint8*>(Artifact.DefinitionsBytes.GetData()), DefsLen);
		}
		PayloadWriter << BcLen;
		if (BcLen > 0)
		{
			PayloadWriter.Serialize(const_cast<uint8*>(Artifact.ByteCodeImageBytes.GetData()), BcLen);
		}
		if (PayloadWriter.IsError())
		{
			return false;
		}
		OutBlake3 = ModuleCacheStore_Private::HashBlake3(OutPayload);
		return true;
	}

	bool FModuleCacheStore::DecodePayloadBytes(
		TConstArrayView<uint8> Payload,
		const FModuleCacheHeader& Header,
		FModuleCacheArtifact& OutArtifact)
	{
		if (static_cast<uint32>(Payload.Num()) != Header.PayloadSize)
		{
			return false;
		}
		if (ModuleCacheStore_Private::HashBlake3(Payload) != Header.PayloadBlake3)
		{
			return false;
		}

		FMemoryReaderView Reader(Payload, true);
		int32 DescLen = 0;
		Reader << DescLen;
		if (Reader.IsError() || DescLen < 0 || Reader.Tell() + DescLen > Payload.Num())
		{
			return false;
		}
		OutArtifact.ModuleDescBytes.SetNumUninitialized(DescLen);
		if (DescLen > 0)
		{
			Reader.Serialize(OutArtifact.ModuleDescBytes.GetData(), DescLen);
		}

		int32 DefsLen = 0;
		Reader << DefsLen;
		if (Reader.IsError() || DefsLen < 0 || Reader.Tell() + DefsLen > Payload.Num())
		{
			return false;
		}
		OutArtifact.DefinitionsBytes.SetNumUninitialized(DefsLen);
		if (DefsLen > 0)
		{
			Reader.Serialize(OutArtifact.DefinitionsBytes.GetData(), DefsLen);
		}

		int32 BcLen = 0;
		Reader << BcLen;
		if (Reader.IsError() || BcLen < 0 || Reader.Tell() + BcLen > Payload.Num())
		{
			return false;
		}
		OutArtifact.ByteCodeImageBytes.SetNumUninitialized(BcLen);
		if (BcLen > 0)
		{
			Reader.Serialize(OutArtifact.ByteCodeImageBytes.GetData(), BcLen);
		}

		if (Reader.IsError() || Reader.Tell() != Payload.Num())
		{
			return false;
		}

		OutArtifact.Header = Header;
		return true;
	}

	void FModuleCacheStore::BuildPackHeaderBytes(const FCompatFingerprint& Compat, TArray<uint8>& OutBytes)
	{
		FMemoryWriter Writer(OutBytes, true);
		uint8 Magic[4];
		FMemory::Memcpy(Magic, ModuleCacheStore_Private::PackMagic, 4);
		Writer.Serialize(Magic, 4);
		uint32 Version = ModuleCacheStore_Private::CurrentPackVersion;
		uint32 Reserved = 0;
		Writer << Version;
		Writer << Reserved;
		AS_NAMESPACE_QUALIFIER asSFingerprintDigest Digest = Compat.Digest;
		ModuleCacheStore_Private::SerializeDigest(Writer, Digest);
	}

	void FModuleCacheStore::BuildTocAndFooterBytes(const FModulePackToc& Toc, uint64 TocOffset, TArray<uint8>& OutBytes)
	{
		TArray<uint8> TocBytes;
		{
			FMemoryWriter Writer(TocBytes, true);
			uint8 Magic[4];
			FMemory::Memcpy(Magic, ModuleCacheStore_Private::TocMagic, 4);
			Writer.Serialize(Magic, 4);

			uint64 HostOffset = Toc.HostSnapshotOffset;
			uint32 HostSize = Toc.HostSnapshotSize;
			AS_NAMESPACE_QUALIFIER asSFingerprintDigest HostHash = Toc.HostSnapshotBlake3;
			Writer << HostOffset;
			Writer << HostSize;
			ModuleCacheStore_Private::SerializeDigest(Writer, HostHash);

			TArray<FString> SortedNames;
			Toc.Entries.GetKeys(SortedNames);
			SortedNames.Sort();
			uint32 Count = static_cast<uint32>(SortedNames.Num());
			Writer << Count;
			for (const FString& Name : SortedNames)
			{
				const FModulePackTocEntry& Entry = Toc.Entries.FindChecked(Name);
				FModuleCacheHeader HeaderCopy = Entry.Header;
				uint64 PayloadOffset = Entry.PayloadOffset;
				uint32 PayloadSize = Entry.PayloadSize;
				ModuleCacheStore_Private::SerializeHeaderFields(Writer, HeaderCopy);
				Writer << PayloadOffset;
				Writer << PayloadSize;
			}
		}

		const uint32 TocSize = static_cast<uint32>(TocBytes.Num());
		AS_NAMESPACE_QUALIFIER asSFingerprintDigest TocBlake3 = ModuleCacheStore_Private::HashBlake3(TocBytes);

		OutBytes.Append(TocBytes);

		TArray<uint8> FooterBytes;
		FooterBytes.Reserve(ModuleCacheStore_Private::PackFooterSize);
		{
			FMemoryWriter FooterWriter(FooterBytes, true);
			uint8 FMagic[4];
			FMemory::Memcpy(FMagic, ModuleCacheStore_Private::FooterMagic, 4);
			FooterWriter.Serialize(FMagic, 4);
			uint32 Version = ModuleCacheStore_Private::CurrentPackVersion;
			uint64 OffsetCopy = TocOffset;
			uint32 SizeCopy = TocSize;
			FooterWriter << Version;
			FooterWriter << OffsetCopy;
			FooterWriter << SizeCopy;
			ModuleCacheStore_Private::SerializeDigest(FooterWriter, TocBlake3);
		}
		OutBytes.Append(FooterBytes);
	}

	bool FModuleCacheStore::ReadRangeFromFile(const FString& FilePath, uint64 Offset, uint32 Size, TArray<uint8>& OutBytes)
	{
		if (Size == 0)
		{
			OutBytes.Reset();
			return true;
		}
		TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*FilePath, FILEREAD_Silent));
		if (!Reader)
		{
			return false;
		}
		const int64 TotalSize = Reader->TotalSize();
		if (TotalSize < 0 || Offset > static_cast<uint64>(TotalSize) || static_cast<uint64>(Size) > static_cast<uint64>(TotalSize) - Offset)
		{
			return false;
		}
		Reader->Seek(static_cast<int64>(Offset));
		OutBytes.SetNumUninitialized(static_cast<int32>(Size));
		Reader->Serialize(OutBytes.GetData(), static_cast<int64>(Size));
		return !Reader->IsError();
	}

	bool FModuleCacheStore::ReadPackToc(
		const FString& PackFilePath,
		const FCompatFingerprint& ExpectedCompat,
		FModulePackToc& OutToc)
	{
		OutToc = FModulePackToc{};
		if (PackFilePath.IsEmpty() || !IFileManager::Get().FileExists(*PackFilePath))
		{
			return false;
		}

		TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*PackFilePath, FILEREAD_Silent));
		if (!Reader)
		{
			return false;
		}

		const int64 TotalSizeSigned = Reader->TotalSize();
		const uint64 MinPackSize = static_cast<uint64>(ModuleCacheStore_Private::PackHeaderSize) + ModuleCacheStore_Private::PackFooterSize;
		if (TotalSizeSigned < static_cast<int64>(MinPackSize))
		{
			return false;
		}
		const uint64 TotalSize = static_cast<uint64>(TotalSizeSigned);

		// 1. Validate fixed 44-byte file header
		uint8 HeaderBuf[ModuleCacheStore_Private::PackHeaderSize];
		Reader->Seek(0);
		Reader->Serialize(HeaderBuf, sizeof(HeaderBuf));
		if (Reader->IsError())
		{
			return false;
		}
		{
			FMemoryReaderView HReader(TConstArrayView<uint8>(HeaderBuf, sizeof(HeaderBuf)), true);
			uint8 Magic[4] = {};
			HReader.Serialize(Magic, 4);
			if (FMemory::Memcmp(Magic, ModuleCacheStore_Private::PackMagic, 4) != 0)
			{
				return false;
			}
			uint32 Version = 0;
			uint32 Reserved = 0;
			HReader << Version;
			HReader << Reserved;
			if (Version != ModuleCacheStore_Private::CurrentPackVersion)
			{
				return false;
			}
			FCompatFingerprint FileCompat;
			ModuleCacheStore_Private::SerializeDigest(HReader, FileCompat.Digest);
			if (HReader.IsError() || (ExpectedCompat.IsValid() && FileCompat != ExpectedCompat))
			{
				return false;
			}
			OutToc.Compat = FileCompat;
		}

		// 2. Validate fixed 52-byte tail footer
		uint8 FooterBuf[ModuleCacheStore_Private::PackFooterSize];
		Reader->Seek(static_cast<int64>(TotalSize - ModuleCacheStore_Private::PackFooterSize));
		Reader->Serialize(FooterBuf, sizeof(FooterBuf));
		if (Reader->IsError())
		{
			return false;
		}

		uint64 TocOffset = 0;
		uint32 TocSize = 0;
		AS_NAMESPACE_QUALIFIER asSFingerprintDigest ExpectedTocBlake3;
		{
			FMemoryReaderView FReader(TConstArrayView<uint8>(FooterBuf, sizeof(FooterBuf)), true);
			uint8 FMagic[4] = {};
			FReader.Serialize(FMagic, 4);
			if (FMemory::Memcmp(FMagic, ModuleCacheStore_Private::FooterMagic, 4) != 0)
			{
				return false;
			}
			uint32 FooterVersion = 0;
			FReader << FooterVersion;
			if (FooterVersion != ModuleCacheStore_Private::CurrentPackVersion)
			{
				return false;
			}
			FReader << TocOffset;
			FReader << TocSize;
			ModuleCacheStore_Private::SerializeDigest(FReader, ExpectedTocBlake3);
			if (FReader.IsError())
			{
				return false;
			}
		}

		if (TocOffset < ModuleCacheStore_Private::PackHeaderSize
			|| TocSize == 0
			|| TocOffset + TocSize > TotalSize - ModuleCacheStore_Private::PackFooterSize)
		{
			return false;
		}

		// 3. Read and Blake3-verify TOC
		TArray<uint8> TocBytes;
		TocBytes.SetNumUninitialized(static_cast<int32>(TocSize));
		Reader->Seek(static_cast<int64>(TocOffset));
		Reader->Serialize(TocBytes.GetData(), static_cast<int64>(TocSize));
		if (Reader->IsError() || ModuleCacheStore_Private::HashBlake3(TocBytes) != ExpectedTocBlake3)
		{
			return false;
		}

		FMemoryReaderView TReader(TocBytes, true);
		uint8 TMagic[4] = {};
		TReader.Serialize(TMagic, 4);
		if (FMemory::Memcmp(TMagic, ModuleCacheStore_Private::TocMagic, 4) != 0)
		{
			return false;
		}

		TReader << OutToc.HostSnapshotOffset;
		TReader << OutToc.HostSnapshotSize;
		ModuleCacheStore_Private::SerializeDigest(TReader, OutToc.HostSnapshotBlake3);
		if (OutToc.HostSnapshotSize > 0
			&& (OutToc.HostSnapshotOffset < ModuleCacheStore_Private::PackHeaderSize
				|| OutToc.HostSnapshotOffset + OutToc.HostSnapshotSize > TocOffset))
		{
			return false;
		}

		uint32 Count = 0;
		TReader << Count;
		if (TReader.IsError() || Count > static_cast<uint32>(ModuleCacheStore_Private::MaxHeaderArrayCount))
		{
			return false;
		}

		OutToc.FileSize = TotalSize;
		OutToc.LivePayloadBytes = OutToc.HostSnapshotSize;
		OutToc.Entries.Reserve(static_cast<int32>(Count));
		for (uint32 i = 0; i < Count; ++i)
		{
			FModulePackTocEntry Entry;
			ModuleCacheStore_Private::SerializeHeaderFields(TReader, Entry.Header);
			TReader << Entry.PayloadOffset;
			TReader << Entry.PayloadSize;
			if (TReader.IsError()
				|| Entry.Header.FormatVersion != CurrentFormatVersion
				|| Entry.Header.Compat != OutToc.Compat
				|| Entry.PayloadSize != Entry.Header.PayloadSize
				|| Entry.PayloadOffset < ModuleCacheStore_Private::PackHeaderSize
				|| Entry.PayloadOffset + Entry.PayloadSize > TocOffset)
			{
				return false;
			}
			OutToc.LivePayloadBytes += Entry.PayloadSize;
			OutToc.Entries.Add(Entry.Header.ModuleName, MoveTemp(Entry));
		}

		return !TReader.IsError() && TReader.Tell() == TocBytes.Num();
	}

	bool FModuleCacheStore::ReadArtifactFromPack(
		const FString& PackFilePath,
		const FModulePackToc& Toc,
		const FString& ModuleName,
		FModuleCacheArtifact& OutArtifact)
	{
		const FModulePackTocEntry* Entry = Toc.Entries.Find(ModuleName);
		if (!Entry)
		{
			return false;
		}
		TArray<uint8> Payload;
		if (!ReadRangeFromFile(PackFilePath, Entry->PayloadOffset, Entry->PayloadSize, Payload))
		{
			return false;
		}
		return DecodePayloadBytes(Payload, Entry->Header, OutArtifact);
	}

	bool FModuleCacheStore::ReadHostSnapshotFromPack(
		const FString& PackFilePath,
		const FModulePackToc& Toc,
		TArray<uint8>& OutHostSnapshotBytes)
	{
		OutHostSnapshotBytes.Reset();
		if (Toc.HostSnapshotSize == 0)
		{
			return false;
		}
		if (!ReadRangeFromFile(PackFilePath, Toc.HostSnapshotOffset, Toc.HostSnapshotSize, OutHostSnapshotBytes))
		{
			OutHostSnapshotBytes.Reset();
			return false;
		}
		if (ModuleCacheStore_Private::HashBlake3(OutHostSnapshotBytes) != Toc.HostSnapshotBlake3)
		{
			OutHostSnapshotBytes.Reset();
			return false;
		}
		return true;
	}

	bool FModuleCacheStore::AtomicWriteFile(const FString& TargetPath, TConstArrayView<uint8> Bytes)
	{
		const FString Dir = FPaths::GetPath(TargetPath);
		if (!IFileManager::Get().MakeDirectory(*Dir, true))
		{
			return false;
		}

		const FString TempPath = FString::Printf(
			TEXT("%s.tmp.%u.%u"),
			*TargetPath,
			FPlatformProcess::GetCurrentProcessId(),
			FPlatformTLS::GetCurrentThreadId());

		if (!FFileHelper::SaveArrayToFile(Bytes, *TempPath))
		{
			IFileManager::Get().Delete(*TempPath, false, true, true);
			return false;
		}

		if (!IFileManager::Get().Move(*TargetPath, *TempPath, true, true, false, true))
		{
			IFileManager::Get().Delete(*TempPath, false, true, true);
			return false;
		}
		return true;
	}

	bool FModuleCacheStore::WriteCompactPackFile(
		const FString& PackFilePath,
		const FCompatFingerprint& Compat,
		TConstArrayView<FModuleCacheArtifact> Artifacts,
		TConstArrayView<uint8> OptionalHostSnapshot)
	{
		if (PackFilePath.IsEmpty() || !Compat.IsValid())
		{
			return false;
		}

		TArray<uint8> PackBytes;
		BuildPackHeaderBytes(Compat, PackBytes);

		FModulePackToc Toc;
		Toc.Compat = Compat;

		if (OptionalHostSnapshot.Num() > 0)
		{
			Toc.HostSnapshotOffset = static_cast<uint64>(PackBytes.Num());
			Toc.HostSnapshotSize = static_cast<uint32>(OptionalHostSnapshot.Num());
			Toc.HostSnapshotBlake3 = ModuleCacheStore_Private::HashBlake3(OptionalHostSnapshot);
			PackBytes.Append(OptionalHostSnapshot.GetData(), OptionalHostSnapshot.Num());
		}

		for (const FModuleCacheArtifact& Art : Artifacts)
		{
			TArray<uint8> Payload;
			AS_NAMESPACE_QUALIFIER asSFingerprintDigest PayloadHash;
			if (!EncodePayloadBytes(Art, Payload, PayloadHash))
			{
				return false;
			}

			FModulePackTocEntry Entry;
			Entry.Header = Art.Header;
			Entry.Header.FormatVersion = CurrentFormatVersion;
			Entry.Header.Compat = Compat;
			Entry.Header.PayloadSize = static_cast<uint32>(Payload.Num());
			Entry.Header.PayloadBlake3 = PayloadHash;
			Entry.PayloadOffset = static_cast<uint64>(PackBytes.Num());
			Entry.PayloadSize = static_cast<uint32>(Payload.Num());

			PackBytes.Append(Payload);
			Toc.Entries.Add(Entry.Header.ModuleName, MoveTemp(Entry));
		}

		const uint64 TocOffset = static_cast<uint64>(PackBytes.Num());
		BuildTocAndFooterBytes(Toc, TocOffset, PackBytes);
		return AtomicWriteFile(PackFilePath, PackBytes);
	}

	FModuleCacheIndex FModuleCacheStore::LoadMergedIndex() const
	{
		FModuleCacheIndex Merged;
		Merged.IndexVersion = CurrentIndexVersion;
		Merged.Compat = Config.Compat;

		FScopeLock Lock(&TocCacheMutex);
		if (EnsureCookedTocLocked())
		{
			for (const TPair<FString, FModulePackTocEntry>& Pair : CachedCookedToc.Entries)
			{
				Merged.Modules.Add(Pair.Key, Pair.Value.Header);
			}
		}
		if (EnsureOverlayTocLocked())
		{
			for (const TPair<FString, FModulePackTocEntry>& Pair : CachedOverlayToc.Entries)
			{
				Merged.Modules.Add(Pair.Key, Pair.Value.Header);
			}
		}
		return Merged;
	}

	bool FModuleCacheStore::ReadHeader(const FString& ModuleName, FModuleCacheHeader& OutHeader, bool* OutFromOverlay) const
	{
		FScopeLock Lock(&TocCacheMutex);
		if (EnsureOverlayTocLocked())
		{
			if (const FModulePackTocEntry* Entry = CachedOverlayToc.Entries.Find(ModuleName))
			{
				OutHeader = Entry->Header;
				if (OutFromOverlay)
				{
					*OutFromOverlay = true;
				}
				return true;
			}
		}
		if (EnsureCookedTocLocked())
		{
			if (const FModulePackTocEntry* Entry = CachedCookedToc.Entries.Find(ModuleName))
			{
				OutHeader = Entry->Header;
				if (OutFromOverlay)
				{
					*OutFromOverlay = false;
				}
				return true;
			}
		}
		return false;
	}

	bool FModuleCacheStore::ReadArtifact(const FString& ModuleName, FModuleCacheArtifact& OutArtifact, bool* OutFromOverlay) const
	{
		FModulePackTocEntry OverlayEntry;
		bool bHasOverlay = false;
		FModulePackTocEntry CookedEntry;
		bool bHasCooked = false;
		{
			FScopeLock Lock(&TocCacheMutex);
			if (EnsureOverlayTocLocked())
			{
				if (const FModulePackTocEntry* Found = CachedOverlayToc.Entries.Find(ModuleName))
				{
					OverlayEntry = *Found;
					bHasOverlay = true;
				}
			}
			if (EnsureCookedTocLocked())
			{
				if (const FModulePackTocEntry* Found = CachedCookedToc.Entries.Find(ModuleName))
				{
					CookedEntry = *Found;
					bHasCooked = true;
				}
			}
		}

		// Try overlay first (lock-free file read outside TocCacheMutex so ParallelFor scales cleanly)
		if (bHasOverlay)
		{
			TArray<uint8> Payload;
			if (ReadRangeFromFile(GetOverlayPackPath(), OverlayEntry.PayloadOffset, OverlayEntry.PayloadSize, Payload)
				&& DecodePayloadBytes(Payload, OverlayEntry.Header, OutArtifact))
			{
				if (OutFromOverlay)
				{
					*OutFromOverlay = true;
				}
				return true;
			}
		}

		// Fall back to read-only cooked base
		if (bHasCooked)
		{
			TArray<uint8> Payload;
			if (ReadRangeFromFile(GetCookedBasePackPath(), CookedEntry.PayloadOffset, CookedEntry.PayloadSize, Payload)
				&& DecodePayloadBytes(Payload, CookedEntry.Header, OutArtifact))
			{
				if (OutFromOverlay)
				{
					*OutFromOverlay = false;
				}
				return true;
			}
		}

		return false;
	}

	bool FModuleCacheStore::ReadHostSnapshot(TArray<uint8>& OutHostSnapshotBytes, bool* OutFromOverlay) const
	{
		FModulePackToc OverlayTocCopy;
		bool bHasOverlay = false;
		FModulePackToc CookedTocCopy;
		bool bHasCooked = false;
		{
			FScopeLock Lock(&TocCacheMutex);
			if (EnsureOverlayTocLocked() && CachedOverlayToc.HostSnapshotSize > 0)
			{
				OverlayTocCopy = CachedOverlayToc;
				bHasOverlay = true;
			}
			if (EnsureCookedTocLocked() && CachedCookedToc.HostSnapshotSize > 0)
			{
				CookedTocCopy = CachedCookedToc;
				bHasCooked = true;
			}
		}

		if (bHasOverlay && ReadHostSnapshotFromPack(GetOverlayPackPath(), OverlayTocCopy, OutHostSnapshotBytes))
		{
			if (OutFromOverlay)
			{
				*OutFromOverlay = true;
			}
			return true;
		}

		if (bHasCooked && ReadHostSnapshotFromPack(GetCookedBasePackPath(), CookedTocCopy, OutHostSnapshotBytes))
		{
			if (OutFromOverlay)
			{
				*OutFromOverlay = false;
			}
			return true;
		}

		return false;
	}

	FCriticalSection& FModuleCacheStore::GetOverlayCommitLock()
	{
		static FCriticalSection GOverlayCommitLock;
		return GOverlayCommitLock;
	}

	bool FModuleCacheStore::CommitOverlayBatch(
		TConstArrayView<FModuleCacheArtifact> UpdatedArtifacts,
		TConstArrayView<FString> DeletedModules,
		TConstArrayView<uint8> OptionalHostSnapshot) const
	{
		if (!Config.bAllowWrites)
		{
			return false;
		}
		const FString PackPath = GetOverlayPackPath();
		if (PackPath.IsEmpty())
		{
			return false;
		}
		if (UpdatedArtifacts.IsEmpty() && DeletedModules.IsEmpty() && OptionalHostSnapshot.IsEmpty())
		{
			return true;
		}

		// Serialize concurrent startup/hot-reload overlay commits and cache clears to prevent pack TOC/payload corruption
		FScopeLock OverlayCommitScope(&GetOverlayCommitLock());

		// Read current overlay TOC (if an existing valid pack exists)
		FModulePackToc ExistingToc;
		const bool bHasExistingPack = ReadPackToc(PackPath, Config.Compat, ExistingToc);

		// Decide between O(1) append vs full atomic compaction
		uint64 ProjectedNewBytes = OptionalHostSnapshot.Num();
		for (const FModuleCacheArtifact& Art : UpdatedArtifacts)
		{
			ProjectedNewBytes += static_cast<uint64>(Art.ModuleDescBytes.Num() + Art.DefinitionsBytes.Num() + Art.ByteCodeImageBytes.Num() + 16);
		}

		bool bShouldCompact = !bHasExistingPack;
		if (bHasExistingPack)
		{
			const uint64 DeadBytes = ExistingToc.FileSize > ExistingToc.LivePayloadBytes
				? (ExistingToc.FileSize - ExistingToc.LivePayloadBytes)
				: 0;
			if (DeadBytes >= ModuleCacheStore_Private::MinCompactDeadBytes && DeadBytes >= ExistingToc.LivePayloadBytes)
			{
				bShouldCompact = true;
			}
		}

		if (!bShouldCompact)
		{
			// Fast O(1) append path: append new blobs + updated TOC + 52-byte Footer to the end of existing pack
			TUniquePtr<FArchive> Writer(IFileManager::Get().CreateFileWriter(*PackPath, FILEWRITE_Append | FILEWRITE_Silent));
			if (Writer)
			{
				FModulePackToc NextToc = ExistingToc;
				uint64 WriteOffset = ExistingToc.FileSize;
				TArray<uint8> AppendBuffer;

				if (OptionalHostSnapshot.Num() > 0 && ExistingToc.HostSnapshotSize == 0)
				{
					NextToc.HostSnapshotOffset = WriteOffset;
					NextToc.HostSnapshotSize = static_cast<uint32>(OptionalHostSnapshot.Num());
					NextToc.HostSnapshotBlake3 = ModuleCacheStore_Private::HashBlake3(OptionalHostSnapshot);
					AppendBuffer.Append(OptionalHostSnapshot.GetData(), OptionalHostSnapshot.Num());
					WriteOffset += OptionalHostSnapshot.Num();
				}

				for (const FString& DelMod : DeletedModules)
				{
					NextToc.Entries.Remove(DelMod);
				}

				bool bEncodeOk = true;
				for (const FModuleCacheArtifact& Art : UpdatedArtifacts)
				{
					TArray<uint8> Payload;
					AS_NAMESPACE_QUALIFIER asSFingerprintDigest PayloadHash;
					if (!EncodePayloadBytes(Art, Payload, PayloadHash))
					{
						bEncodeOk = false;
						break;
					}
					FModulePackTocEntry Entry;
					Entry.Header = Art.Header;
					Entry.Header.FormatVersion = CurrentFormatVersion;
					Entry.Header.Compat = Config.Compat;
					Entry.Header.PayloadSize = static_cast<uint32>(Payload.Num());
					Entry.Header.PayloadBlake3 = PayloadHash;
					Entry.PayloadOffset = WriteOffset;
					Entry.PayloadSize = static_cast<uint32>(Payload.Num());
					AppendBuffer.Append(Payload);
					WriteOffset += Payload.Num();
					NextToc.Entries.Add(Entry.Header.ModuleName, MoveTemp(Entry));
				}

				if (bEncodeOk)
				{
					BuildTocAndFooterBytes(NextToc, WriteOffset, AppendBuffer);
					Writer->Serialize(AppendBuffer.GetData(), AppendBuffer.Num());
					const bool bWroteOk = !Writer->IsError();
					Writer->Close();
					if (bWroteOk)
					{
						InvalidateCachedTocs();
						return true;
					}
				}
			}
			// If append failed (e.g., locked or I/O error), fall through to atomic compaction
		}

		// Compact path: assemble all surviving live blobs + updated artifacts into a clean single file and atomically rename
		TMap<FString, FModuleCacheArtifact> LiveArtifacts;
		TArray<uint8> HostBytes;
		if (OptionalHostSnapshot.Num() > 0)
		{
			HostBytes.Append(OptionalHostSnapshot.GetData(), OptionalHostSnapshot.Num());
		}

		if (bHasExistingPack)
		{
			if (HostBytes.IsEmpty() && ExistingToc.HostSnapshotSize > 0)
			{
				ReadHostSnapshotFromPack(PackPath, ExistingToc, HostBytes);
			}

			TSet<FString> DeletedSet(DeletedModules);
			TSet<FString> UpdatedSet;
			for (const FModuleCacheArtifact& Art : UpdatedArtifacts)
			{
				UpdatedSet.Add(Art.Header.ModuleName);
			}

			for (const TPair<FString, FModulePackTocEntry>& Pair : ExistingToc.Entries)
			{
				if (DeletedSet.Contains(Pair.Key) || UpdatedSet.Contains(Pair.Key))
				{
					continue;
				}
				FModuleCacheArtifact Kept;
				if (ReadArtifactFromPack(PackPath, ExistingToc, Pair.Key, Kept))
				{
					LiveArtifacts.Add(Pair.Key, MoveTemp(Kept));
				}
			}
		}

		for (const FModuleCacheArtifact& Art : UpdatedArtifacts)
		{
			LiveArtifacts.Add(Art.Header.ModuleName, Art);
		}

		TArray<FModuleCacheArtifact> AllLive;
		AllLive.Reserve(LiveArtifacts.Num());
		for (TPair<FString, FModuleCacheArtifact>& Pair : LiveArtifacts)
		{
			AllLive.Add(MoveTemp(Pair.Value));
		}

		const bool bOk = WriteCompactPackFile(PackPath, Config.Compat, AllLive, HostBytes);
		InvalidateCachedTocs();
		return bOk;
	}

	void FModuleCacheStore::PruneStaleCompatDirsAsync(const FString& OverlayRoot, const FString& KeepDirName, int32 MaxAgeDays)
	{
		if (OverlayRoot.IsEmpty() || MaxAgeDays <= 0 || !GThreadPool || IsEngineExitRequested())
		{
			return;
		}
		AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask, [OverlayRoot, KeepDirName, MaxAgeDays]()
		{
			if (IsEngineExitRequested() || !IFileManager::Get().DirectoryExists(*OverlayRoot))
			{
				return;
			}
			TArray<FString> SubDirs;
			IFileManager::Get().FindFiles(SubDirs, *(OverlayRoot / TEXT("*")), false, true);
			const FDateTime Cutoff = FDateTime::UtcNow() - FTimespan::FromDays(MaxAgeDays);
			for (const FString& SubDir : SubDirs)
			{
				if (SubDir == KeepDirName)
				{
					continue;
				}
				const FString FullPath = FPaths::Combine(OverlayRoot, SubDir);
				const FString PackPath = FPaths::Combine(FullPath, PackFilename);
				const FDateTime Stamp = IFileManager::Get().GetTimeStamp(
					IFileManager::Get().FileExists(*PackPath) ? *PackPath : *FullPath);
				if (Stamp != FDateTime::MinValue() && Stamp < Cutoff)
				{
					IFileManager::Get().DeleteDirectory(*FullPath, false, true);
				}
			}
		});
	}

	void FModuleCacheStore::ClearOverlayRoot(const FString& OverlayRoot)
	{
		FScopeLock OverlayCommitScope(&GetOverlayCommitLock());
		if (!OverlayRoot.IsEmpty() && IFileManager::Get().DirectoryExists(*OverlayRoot))
		{
			IFileManager::Get().DeleteDirectory(*OverlayRoot, false, true);
		}
	}
}
