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
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

DEFINE_LOG_CATEGORY_STATIC(LogAngelscriptModuleCache, Log, All);

static TAutoConsoleVariable<int32> CVarAngelscriptCacheEnabled(
	TEXT("as.Cache.Enabled"),
	1,
	TEXT("Enable AngelScript module-level compilation cache (1 = enabled, 0 = disabled). Overridden by -NoAngelscriptCache."),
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
		static constexpr uint8 ArtifactMagic[4] = { 'A', 'S', 'M', 'C' };
		static constexpr uint8 IndexMagic[4] = { 'A', 'S', 'M', 'I' };
		static constexpr int32 MaxHeaderArrayCount = 1 << 18;

		void SerializeDigest(FArchive& Ar, AS_NAMESPACE_QUALIFIER asSFingerprintDigest& Digest)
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

		void SerializeStableKey(FArchive& Ar, AS_NAMESPACE_QUALIFIER asSStableKey& Key)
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

		void SerializeHeaderFields(FArchive& Ar, FModuleCacheHeader& H)
		{
			Ar << H.FormatVersion;
			uint8 Comp = static_cast<uint8>(H.Compression);
			Ar << Comp;
			if (Ar.IsLoading()) H.Compression = static_cast<ECompressionKind>(Comp);
			SerializeDigest(Ar, H.Compat.Digest);
			Ar << H.ModuleName;

			int32 SrcCount = H.SourceFileHashes.Num();
			Ar << SrcCount;
			if (SrcCount < 0 || SrcCount > MaxHeaderArrayCount) { Ar.SetError(); return; }
			if (Ar.IsLoading()) H.SourceFileHashes.SetNum(SrcCount);
			for (int32 i = 0; i < SrcCount; ++i)
			{
				Ar << H.SourceFileHashes[i].RelativePath;
				Ar << H.SourceFileHashes[i].ContentHash.Value;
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
				if (ContractCount < 0 || ContractCount > MaxHeaderArrayCount) { Ar.SetError(); return; }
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
			if (DepCount < 0 || DepCount > MaxHeaderArrayCount) { Ar.SetError(); return; }
			if (Ar.IsLoading()) H.ResolvedDependencies.SetNum(DepCount);
			for (int32 i = 0; i < DepCount; ++i)
			{
				Ar << H.ResolvedDependencies[i].ModuleName;
				SerializeDigest(Ar, H.ResolvedDependencies[i].ExportedInterfaceHash);
			}

			int32 ReqCount = H.SymbolRequirements.Num();
			Ar << ReqCount;
			if (ReqCount < 0 || ReqCount > MaxHeaderArrayCount) { Ar.SetError(); return; }
			if (Ar.IsLoading()) H.SymbolRequirements.SetNum(ReqCount);
			for (int32 i = 0; i < ReqCount; ++i)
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

	FCompatFingerprint FModuleCacheStore::ComputeCompatFingerprint(const FCompatFingerprintInput& Input)
	{
		FBlake3 Hasher;
		const char Tag[] = "AS_MODULE_CACHE_COMPAT_V1";
		Hasher.Update(Tag, sizeof(Tag));

		const uint32 FormatVer = CurrentFormatVersion;
		const uint16 DefsCodecVer = AS_NAMESPACE_QUALIFIER asCDefinitionsCodec::CurrentVersion;
		const uint16 BcCodecVer = AS_NAMESPACE_QUALIFIER asCByteCodeImageCodec::CurrentVersion;
		const uint16 DescCodecVer = FModuleDescCodec::CurrentVersion;
		const uint32 PtrSize = sizeof(void*);
		const uint32 OpcodeAbi = static_cast<uint32>(AS_NAMESPACE_QUALIFIER asBC_MAXBYTECODE);

		Hasher.Update(&FormatVer, sizeof(FormatVer));
		Hasher.Update(&DefsCodecVer, sizeof(DefsCodecVer));
		Hasher.Update(&BcCodecVer, sizeof(BcCodecVer));
		Hasher.Update(&DescCodecVer, sizeof(DescCodecVer));
		Hasher.Update(&PtrSize, sizeof(PtrSize));
		Hasher.Update(&OpcodeAbi, sizeof(OpcodeAbi));

		const uint8 BuildFlags =
			(WITH_EDITOR ? (1u << 0) : 0u)
			| (UE_BUILD_SHIPPING ? (1u << 1) : 0u)
			| (Input.bAutomaticImports ? (1u << 2) : 0u)
			| (Input.bOptimizeByteCode ? (1u << 3) : 0u)
			| (Input.bFloatIsFloat64 ? (1u << 4) : 0u)
			| (Input.bExpandDefaultArrayToTemplate ? (1u << 5) : 0u);
		Hasher.Update(&BuildFlags, 1);

		TArray<FString> SortedDefines = Input.ActivePreprocessorDefines;
		SortedDefines.Sort();
		const uint32 DefCount = static_cast<uint32>(SortedDefines.Num());
		Hasher.Update(&DefCount, sizeof(DefCount));
		for (const FString& Def : SortedDefines)
		{
			FTCHARToUTF8 Utf8(*Def);
			const uint32 Len = static_cast<uint32>(Utf8.Length());
			Hasher.Update(&Len, sizeof(Len));
			if (Len > 0) Hasher.Update(Utf8.Get(), Len);
		}

		if (Input.HostDefinitions)
		{
			AS_NAMESPACE_QUALIFIER asSFingerprintDigest HostDigest;
			if (AS_NAMESPACE_QUALIFIER asCDefinitionsCodec::ComputeHostDefinitionsDigest(*Input.HostDefinitions, HostDigest)
				== AS_NAMESPACE_QUALIFIER asEDefinitionsCodecStatus::Succeeded)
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

	FString FModuleCacheStore::MakeModuleFilename(const FString& ModuleName)
	{
		FTCHARToUTF8 Utf8(*ModuleName);
		const FBlake3Hash Hash = FBlake3::HashBuffer(Utf8.Get(), Utf8.Length());
		const FString Hex = BytesToHex(Hash.GetBytes(), 16).ToLower();
		return Hex + TEXT(".asmod");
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

	bool FModuleCacheStore::EncodeArtifactBytes(const FModuleCacheArtifact& Artifact, TArray<uint8>& OutBytes)
	{
		OutBytes.Reset();
		if (Artifact.Header.Compression != ECompressionKind::None)
		{
			return false;
		}

		// Build Payload: [ModuleDescLen + Bytes] [DefsLen + Bytes] [ByteCodeLen + Bytes]
		TArray<uint8> Payload;
		Payload.Reserve(12 + Artifact.ModuleDescBytes.Num() + Artifact.DefinitionsBytes.Num() + Artifact.ByteCodeImageBytes.Num());
		auto AppendChunk = [&Payload](TConstArrayView<uint8> Chunk)
		{
			const uint32 Len = static_cast<uint32>(Chunk.Num());
			Payload.Append(reinterpret_cast<const uint8*>(&Len), sizeof(Len));
			if (Len > 0) Payload.Append(Chunk.GetData(), Len);
		};
		AppendChunk(Artifact.ModuleDescBytes);
		AppendChunk(Artifact.DefinitionsBytes);
		AppendChunk(Artifact.ByteCodeImageBytes);

		FModuleCacheHeader HeaderCopy = Artifact.Header;
		HeaderCopy.FormatVersion = CurrentFormatVersion;
		HeaderCopy.PayloadSize = static_cast<uint32>(Payload.Num());
		const FBlake3Hash PayloadHash = FBlake3::HashBuffer(Payload.GetData(), Payload.Num());
		AS_NAMESPACE_QUALIFIER asSFingerprintDigest::TryCreate(TConstArrayView<uint8>(PayloadHash.GetBytes(), 32), HeaderCopy.PayloadBlake3);

		TArray<uint8> HeaderBytes;
		FMemoryWriter HeaderWriter(HeaderBytes, true);
		ModuleCacheStore_Private::SerializeHeaderFields(HeaderWriter, HeaderCopy);
		if (HeaderWriter.IsError())
		{
			return false;
		}

		const FBlake3Hash HeaderHash = FBlake3::HashBuffer(HeaderBytes.GetData(), HeaderBytes.Num());
		const uint32 HeaderSize = static_cast<uint32>(HeaderBytes.Num());

		// Framing: Magic(4) + HeaderSize(4) + HeaderBlake3(32) + HeaderBytes + Payload
		OutBytes.Reserve(40 + HeaderBytes.Num() + Payload.Num());
		OutBytes.Append(ModuleCacheStore_Private::ArtifactMagic, 4);
		OutBytes.Append(reinterpret_cast<const uint8*>(&HeaderSize), 4);
		OutBytes.Append(HeaderHash.GetBytes(), 32);
		OutBytes.Append(HeaderBytes);
		OutBytes.Append(Payload);
		return true;
	}

	bool FModuleCacheStore::DecodeHeaderOnly(TConstArrayView<uint8> Bytes, FModuleCacheHeader& OutHeader)
	{
		OutHeader = FModuleCacheHeader{};
		if (Bytes.Num() < 40 || FMemory::Memcmp(Bytes.GetData(), ModuleCacheStore_Private::ArtifactMagic, 4) != 0)
		{
			return false;
		}
		uint32 HeaderSize = 0;
		FMemory::Memcpy(&HeaderSize, Bytes.GetData() + 4, 4);
		if (HeaderSize == 0 || static_cast<int64>(40) + static_cast<int64>(HeaderSize) > Bytes.Num())
		{
			return false;
		}

		const TConstArrayView<uint8> HeaderView(Bytes.GetData() + 40, static_cast<int32>(HeaderSize));
		const FBlake3Hash ActualHeaderHash = FBlake3::HashBuffer(HeaderView.GetData(), HeaderView.Num());
		if (FMemory::Memcmp(Bytes.GetData() + 8, ActualHeaderHash.GetBytes(), 32) != 0)
		{
			return false;
		}

		FMemoryReaderView Reader(HeaderView, true);
		ModuleCacheStore_Private::SerializeHeaderFields(Reader, OutHeader);
		if (Reader.IsError() || Reader.Tell() != HeaderView.Num())
		{
			return false;
		}
		if (OutHeader.FormatVersion != CurrentFormatVersion || OutHeader.Compression != ECompressionKind::None)
		{
			return false;
		}
		return true;
	}

	bool FModuleCacheStore::DecodeArtifactBytes(TConstArrayView<uint8> Bytes, FModuleCacheArtifact& OutArtifact)
	{
		OutArtifact = FModuleCacheArtifact{};
		if (!DecodeHeaderOnly(Bytes, OutArtifact.Header))
		{
			return false;
		}

		uint32 HeaderSize = 0;
		FMemory::Memcpy(&HeaderSize, Bytes.GetData() + 4, 4);
		const int64 PayloadOffset = static_cast<int64>(40) + static_cast<int64>(HeaderSize);
		if (PayloadOffset + static_cast<int64>(OutArtifact.Header.PayloadSize) != Bytes.Num())
		{
			return false;
		}

		const TConstArrayView<uint8> PayloadView(Bytes.GetData() + PayloadOffset, static_cast<int32>(OutArtifact.Header.PayloadSize));
		const FBlake3Hash ActualPayloadHash = FBlake3::HashBuffer(PayloadView.GetData(), PayloadView.Num());
		AS_NAMESPACE_QUALIFIER asSFingerprintDigest ActualDigest;
		AS_NAMESPACE_QUALIFIER asSFingerprintDigest::TryCreate(TConstArrayView<uint8>(ActualPayloadHash.GetBytes(), 32), ActualDigest);
		if (ActualDigest != OutArtifact.Header.PayloadBlake3)
		{
			return false;
		}

		int32 Cursor = 0;
		auto ReadChunk = [&](TArray<uint8>& Dest) -> bool
		{
			if (Cursor + 4 > PayloadView.Num()) return false;
			uint32 Len = 0;
			FMemory::Memcpy(&Len, PayloadView.GetData() + Cursor, 4);
			Cursor += 4;
			if (static_cast<int64>(Cursor) + static_cast<int64>(Len) > PayloadView.Num()) return false;
			Dest.SetNumUninitialized(static_cast<int32>(Len));
			if (Len > 0)
			{
				FMemory::Memcpy(Dest.GetData(), PayloadView.GetData() + Cursor, Len);
				Cursor += static_cast<int32>(Len);
			}
			return true;
		};

		if (!ReadChunk(OutArtifact.ModuleDescBytes)
			|| !ReadChunk(OutArtifact.DefinitionsBytes)
			|| !ReadChunk(OutArtifact.ByteCodeImageBytes)
			|| Cursor != PayloadView.Num())
		{
			return false;
		}
		return true;
	}

	bool FModuleCacheStore::AtomicWriteFile(const FString& TargetPath, TConstArrayView<uint8> Bytes)
	{
		const FString Dir = FPaths::GetPath(TargetPath);
		IFileManager& FM = IFileManager::Get();
		if (!FM.DirectoryExists(*Dir) && !FM.MakeDirectory(*Dir, true))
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
			FM.Delete(*TempPath, false, true, true);
			return false;
		}

		if (!FM.Move(*TargetPath, *TempPath, true, true, false, true))
		{
			// Graceful Windows sharing-violation fallback: delete temp and never fail caller.
			FM.Delete(*TempPath, false, true, true);
			UE_LOG(LogAngelscriptModuleCache, Verbose, TEXT("Skipped atomic cache rename to '%s' due to concurrent access."), *TargetPath);
			return false;
		}
		return true;
	}

	bool FModuleCacheStore::WriteArtifactToDirectory(const FString& TargetDir, const FModuleCacheArtifact& Artifact)
	{
		if (TargetDir.IsEmpty() || Artifact.Header.ModuleName.IsEmpty())
		{
			return false;
		}
		TArray<uint8> Bytes;
		if (!EncodeArtifactBytes(Artifact, Bytes))
		{
			return false;
		}
		const FString FilePath = FPaths::Combine(TargetDir, MakeModuleFilename(Artifact.Header.ModuleName));
		return AtomicWriteFile(FilePath, Bytes);
	}

	bool FModuleCacheStore::WriteArtifact(const FModuleCacheArtifact& Artifact) const
	{
		if (!Config.bAllowWrites)
		{
			return false;
		}
		const FString Dir = GetOverlayCompatDir();
		return WriteArtifactToDirectory(Dir, Artifact);
	}

	void FModuleCacheStore::DeleteOverlayModule(const FString& ModuleName) const
	{
		if (!Config.bAllowWrites || ModuleName.IsEmpty())
		{
			return;
		}
		const FString Dir = GetOverlayCompatDir();
		if (Dir.IsEmpty()) return;
		const FString FilePath = FPaths::Combine(Dir, MakeModuleFilename(ModuleName));
		IFileManager::Get().Delete(*FilePath, false, true, true);
	}

	bool FModuleCacheStore::ReadHeader(const FString& ModuleName, FModuleCacheHeader& OutHeader, bool* OutFromOverlay) const
	{
		const FString Filename = MakeModuleFilename(ModuleName);
		auto TryReadDir = [&](const FString& Dir) -> bool
		{
			if (Dir.IsEmpty()) return false;
			const FString FullPath = FPaths::Combine(Dir, Filename);
			if (!IFileManager::Get().FileExists(*FullPath)) return false;
			TArray<uint8> Bytes;
			if (!FFileHelper::LoadFileToArray(Bytes, *FullPath)) return false;
			if (!DecodeHeaderOnly(Bytes, OutHeader)) return false;
			return OutHeader.Compat == Config.Compat && OutHeader.ModuleName == ModuleName;
		};

		if (TryReadDir(GetOverlayCompatDir()))
		{
			if (OutFromOverlay) *OutFromOverlay = true;
			return true;
		}
		if (TryReadDir(GetCookedBaseCompatDir()))
		{
			if (OutFromOverlay) *OutFromOverlay = false;
			return true;
		}
		return false;
	}

	bool FModuleCacheStore::ReadArtifact(const FString& ModuleName, FModuleCacheArtifact& OutArtifact, bool* OutFromOverlay) const
	{
		const FString Filename = MakeModuleFilename(ModuleName);
		auto TryReadDir = [&](const FString& Dir) -> bool
		{
			if (Dir.IsEmpty()) return false;
			const FString FullPath = FPaths::Combine(Dir, Filename);
			if (!IFileManager::Get().FileExists(*FullPath)) return false;
			TArray<uint8> Bytes;
			if (!FFileHelper::LoadFileToArray(Bytes, *FullPath)) return false;
			if (!DecodeArtifactBytes(Bytes, OutArtifact)) return false;
			return OutArtifact.Header.Compat == Config.Compat && OutArtifact.Header.ModuleName == ModuleName;
		};

		if (TryReadDir(GetOverlayCompatDir()))
		{
			if (OutFromOverlay) *OutFromOverlay = true;
			return true;
		}
		if (TryReadDir(GetCookedBaseCompatDir()))
		{
			if (OutFromOverlay) *OutFromOverlay = false;
			return true;
		}
		return false;
	}

	bool FModuleCacheStore::SaveIndex(const FModuleCacheIndex& Index, const FString& ExplicitDir) const
	{
		const FString TargetDir = ExplicitDir.IsEmpty() ? GetOverlayCompatDir() : ExplicitDir;
		if (TargetDir.IsEmpty() || (ExplicitDir.IsEmpty() && !Config.bAllowWrites))
		{
			return false;
		}

		TArray<uint8> Payload;
		FMemoryWriter Writer(Payload, true);
		uint32 Ver = CurrentIndexVersion;
		Writer << Ver;
		FCompatFingerprint CompatCopy = Index.Compat;
		ModuleCacheStore_Private::SerializeDigest(Writer, CompatCopy.Digest);
		int32 Count = Index.Modules.Num();
		Writer << Count;
		for (const TPair<FString, FModuleCacheHeader>& Pair : Index.Modules)
		{
			FModuleCacheHeader HeaderCopy = Pair.Value;
			ModuleCacheStore_Private::SerializeHeaderFields(Writer, HeaderCopy);
		}
		if (Writer.IsError())
		{
			return false;
		}

		const FBlake3Hash Hash = FBlake3::HashBuffer(Payload.GetData(), Payload.Num());
		TArray<uint8> FinalBytes;
		FinalBytes.Reserve(36 + Payload.Num());
		FinalBytes.Append(ModuleCacheStore_Private::IndexMagic, 4);
		FinalBytes.Append(Hash.GetBytes(), 32);
		FinalBytes.Append(Payload);

		return AtomicWriteFile(FPaths::Combine(TargetDir, TEXT("ModuleIndex.bin")), FinalBytes);
	}

	bool FModuleCacheStore::LoadIndexFromDir(const FString& Dir, const FCompatFingerprint& ExpectedCompat, FModuleCacheIndex& OutIndex)
	{
		OutIndex = FModuleCacheIndex{};
		if (Dir.IsEmpty()) return false;
		const FString IndexPath = FPaths::Combine(Dir, TEXT("ModuleIndex.bin"));
		if (!IFileManager::Get().FileExists(*IndexPath)) return false;
		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToArray(Bytes, *IndexPath)) return false;
		if (Bytes.Num() < 36 || FMemory::Memcmp(Bytes.GetData(), ModuleCacheStore_Private::IndexMagic, 4) != 0) return false;

		const TConstArrayView<uint8> Payload(Bytes.GetData() + 36, Bytes.Num() - 36);
		const FBlake3Hash ActualHash = FBlake3::HashBuffer(Payload.GetData(), Payload.Num());
		if (FMemory::Memcmp(Bytes.GetData() + 4, ActualHash.GetBytes(), 32) != 0) return false;

		FMemoryReaderView Reader(Payload, true);
		Reader << OutIndex.IndexVersion;
		if (OutIndex.IndexVersion != CurrentIndexVersion) return false;
		ModuleCacheStore_Private::SerializeDigest(Reader, OutIndex.Compat.Digest);
		if (OutIndex.Compat != ExpectedCompat) return false;

		int32 Count = 0;
		Reader << Count;
		if (Count < 0 || Count > ModuleCacheStore_Private::MaxHeaderArrayCount) return false;
		OutIndex.Modules.Empty(Count);
		for (int32 i = 0; i < Count; ++i)
		{
			FModuleCacheHeader H;
			ModuleCacheStore_Private::SerializeHeaderFields(Reader, H);
			if (Reader.IsError() || H.Compat != ExpectedCompat || H.ModuleName.IsEmpty()) return false;
			OutIndex.Modules.Add(H.ModuleName, MoveTemp(H));
		}
		return !Reader.IsError() && Reader.Tell() == Payload.Num();
	}

	void FModuleCacheStore::ScanHeadersInDir(const FString& Dir, const FCompatFingerprint& ExpectedCompat, TMap<FString, FModuleCacheHeader>& OutModules)
	{
		if (Dir.IsEmpty() || !IFileManager::Get().DirectoryExists(*Dir)) return;
		TArray<FString> FoundFiles;
		IFileManager::Get().FindFiles(FoundFiles, *FPaths::Combine(Dir, TEXT("*.asmod")), true, false);
		for (const FString& Filename : FoundFiles)
		{
			TArray<uint8> Bytes;
			if (!FFileHelper::LoadFileToArray(Bytes, *FPaths::Combine(Dir, Filename))) continue;
			FModuleCacheHeader H;
			if (DecodeHeaderOnly(Bytes, H) && H.Compat == ExpectedCompat && !H.ModuleName.IsEmpty())
			{
				OutModules.Add(H.ModuleName, MoveTemp(H));
			}
		}
	}

	FModuleCacheIndex FModuleCacheStore::LoadMergedIndex() const
	{
		FModuleCacheIndex Result;
		Result.IndexVersion = CurrentIndexVersion;
		Result.Compat = Config.Compat;

		// 1. Load ReadOnly Cooked Base first
		const FString CookedDir = GetCookedBaseCompatDir();
		if (!CookedDir.IsEmpty())
		{
			FModuleCacheIndex BaseIdx;
			if (LoadIndexFromDir(CookedDir, Config.Compat, BaseIdx))
			{
				Result.Modules = MoveTemp(BaseIdx.Modules);
			}
			else
			{
				ScanHeadersInDir(CookedDir, Config.Compat, Result.Modules);
			}
		}

		// 2. Merge Writable Overlay on top (overlay takes precedence over cooked base)
		const FString OverlayDir = GetOverlayCompatDir();
		if (!OverlayDir.IsEmpty())
		{
			FModuleCacheIndex OverlayIdx;
			if (LoadIndexFromDir(OverlayDir, Config.Compat, OverlayIdx))
			{
				for (TPair<FString, FModuleCacheHeader>& Pair : OverlayIdx.Modules)
				{
					Result.Modules.Add(Pair.Key, MoveTemp(Pair.Value));
				}
			}
			else
			{
				ScanHeadersInDir(OverlayDir, Config.Compat, Result.Modules);
			}
		}

		return Result;
	}

	void FModuleCacheStore::PruneStaleCompatDirsAsync(const FString& OverlayRoot, const FString& KeepDirName, int32 MaxAgeDays)
	{
		if (OverlayRoot.IsEmpty() || MaxAgeDays <= 0 || !GThreadPool || IsEngineExitRequested())
		{
			return;
		}
#if WITH_LOW_LEVEL_TESTS
		return;
#else
		Async(EAsyncExecution::ThreadPool, [OverlayRoot, KeepDirName, MaxAgeDays]()
		{
			if (IsEngineExitRequested()) return;
			IFileManager& FM = IFileManager::Get();
			if (!FM.DirectoryExists(*OverlayRoot)) return;
			TArray<FString> SubDirs;
			FM.FindFiles(SubDirs, *FPaths::Combine(OverlayRoot, TEXT("*")), false, true);
			const FDateTime Cutoff = FDateTime::UtcNow() - FTimespan::FromDays(MaxAgeDays);
			for (const FString& SubDir : SubDirs)
			{
				if (IsEngineExitRequested()) return;
				if (SubDir.Equals(KeepDirName, ESearchCase::IgnoreCase)) continue;
				const FString FullDir = FPaths::Combine(OverlayRoot, SubDir);
				const FDateTime ModTime = FM.GetTimeStamp(*FullDir);
				if (ModTime != FDateTime::MinValue() && ModTime < Cutoff)
				{
					FM.DeleteDirectory(*FullDir, false, true);
				}
			}
		});
#endif
	}

	void FModuleCacheStore::ClearOverlayRoot(const FString& OverlayRoot)
	{
		if (OverlayRoot.IsEmpty()) return;
		IFileManager& FM = IFileManager::Get();
		if (FM.DirectoryExists(*OverlayRoot))
		{
			FM.DeleteDirectory(*OverlayRoot, false, true);
		}
	}
}
