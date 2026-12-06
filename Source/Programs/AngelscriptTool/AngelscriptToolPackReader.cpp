#include "AngelscriptToolPackReader.h"

#include "HAL/FileManager.h"
#include "Hash/Blake3.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"

namespace UE::Angelscript::Tool
{
	namespace ToolPackReader_Private
	{
		static constexpr uint8 PackMagic[4] = { 'A', 'S', 'P', 'K' };
		static constexpr uint8 TocMagic[4] = { 'A', 'S', 'T', 'C' };
		static constexpr uint8 FooterMagic[4] = { 'A', 'S', 'P', 'F' };
		static constexpr uint32 ExpectedPackVersion = 1;
		static constexpr uint32 ExpectedHeaderVersion = 2;
		static constexpr uint32 PackHeaderSize = 44;
		static constexpr uint32 PackFooterSize = 52;
		static constexpr int32 MaxArrayCount = 1 << 18;

		static AS_NAMESPACE_QUALIFIER asSFingerprintDigest HashBlake3(TConstArrayView<uint8> Bytes)
		{
			const FBlake3Hash Hash = FBlake3::HashBuffer(Bytes.GetData(), static_cast<uint64>(Bytes.Num()));
			AS_NAMESPACE_QUALIFIER asSFingerprintDigest Digest;
			AS_NAMESPACE_QUALIFIER asSFingerprintDigest::TryCreate(TConstArrayView<uint8>(Hash.GetBytes(), 32), Digest);
			return Digest;
		}

		static void ReadDigest(FArchive& Ar, AS_NAMESPACE_QUALIFIER asSFingerprintDigest& OutDigest)
		{
			uint8 Raw[AS_NAMESPACE_QUALIFIER asSFingerprintDigest::ByteCount] = {};
			Ar.Serialize(Raw, sizeof(Raw));
			AS_NAMESPACE_QUALIFIER asSFingerprintDigest::TryCreate(TConstArrayView<uint8>(Raw, sizeof(Raw)), OutDigest);
		}

		static void SkipStableKey(FArchive& Ar)
		{
			uint8 Raw[AS_NAMESPACE_QUALIFIER asSStableKey::ByteCount] = {};
			Ar.Serialize(Raw, sizeof(Raw));
		}

		static bool ReadRange(const FString& FilePath, uint64 Offset, uint32 Size, TArray<uint8>& OutBytes)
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
			if (TotalSize < 0
				|| static_cast<uint64>(Size) > static_cast<uint64>(MAX_int32)
				|| Offset > static_cast<uint64>(TotalSize)
				|| static_cast<uint64>(Size) > static_cast<uint64>(TotalSize) - Offset)
			{
				return false;
			}
			Reader->Seek(static_cast<int64>(Offset));
			OutBytes.SetNumUninitialized(static_cast<int32>(Size));
			Reader->Serialize(OutBytes.GetData(), static_cast<int64>(Size));
			return !Reader->IsError();
		}

		static bool ReadBoundedStringArray(FArchive& Ar, TArray<FString>& OutArray)
		{
			int32 Count = 0;
			Ar << Count;
			if (Ar.IsError() || Count < 0 || Count > MaxArrayCount)
			{
				return false;
			}
			OutArray.SetNum(Count);
			for (int32 i = 0; i < Count; ++i)
			{
				Ar << OutArray[i];
				if (Ar.IsError())
				{
					return false;
				}
			}
			return true;
		}

		static bool ReadHeaderFields(FArchive& Ar, const AS_NAMESPACE_QUALIFIER asSFingerprintDigest& PackCompat, FPackModuleEntry& OutEntry)
		{
			uint32 FormatVersion = 0;
			uint8 Comp = 0;
			AS_NAMESPACE_QUALIFIER asSFingerprintDigest HeaderCompat;
			Ar << FormatVersion;
			Ar << Comp;
			ReadDigest(Ar, HeaderCompat);
			Ar << OutEntry.ModuleName;
			if (Ar.IsError() || FormatVersion != ExpectedHeaderVersion || HeaderCompat != PackCompat)
			{
				return false;
			}

			int32 SrcCount = 0;
			Ar << SrcCount;
			if (Ar.IsError() || SrcCount < 0 || SrcCount > MaxArrayCount)
			{
				return false;
			}
			OutEntry.SourceFileHashes.SetNum(SrcCount);
			for (int32 i = 0; i < SrcCount; ++i)
			{
				Ar << OutEntry.SourceFileHashes[i].RelativePath;
				Ar << OutEntry.SourceFileHashes[i].ContentHash.Value;
			}

			ReadDigest(Ar, OutEntry.ExportedInterfaceHash);
			if (!ReadBoundedStringArray(Ar, OutEntry.TopLevelSymbolNames))
			{
				return false;
			}

			TArray<FString> ReferencedNames;
			if (!ReadBoundedStringArray(Ar, ReferencedNames))
			{
				return false;
			}

			int32 ContractCount = 0;
			Ar << ContractCount;
			if (Ar.IsError() || ContractCount < 0 || ContractCount > MaxArrayCount)
			{
				return false;
			}
			for (int32 i = 0; i < ContractCount; ++i)
			{
				SkipStableKey(Ar);
				AS_NAMESPACE_QUALIFIER asSFingerprintDigest UnusedDigest;
				ReadDigest(Ar, UnusedDigest);
			}

			if (!ReadBoundedStringArray(Ar, OutEntry.ExplicitImportedModules))
			{
				return false;
			}

			int32 DepCount = 0;
			Ar << DepCount;
			if (Ar.IsError() || DepCount < 0 || DepCount > MaxArrayCount)
			{
				return false;
			}
			OutEntry.ResolvedDependencyModules.Reserve(DepCount);
			for (int32 i = 0; i < DepCount; ++i)
			{
				FString DepName;
				AS_NAMESPACE_QUALIFIER asSFingerprintDigest UnusedHash;
				Ar << DepName;
				ReadDigest(Ar, UnusedHash);
				OutEntry.ResolvedDependencyModules.Add(MoveTemp(DepName));
			}

			int32 SymReqCount = 0;
			Ar << SymReqCount;
			if (Ar.IsError() || SymReqCount < 0 || SymReqCount > MaxArrayCount)
			{
				return false;
			}
			for (int32 i = 0; i < SymReqCount; ++i)
			{
				FString Provider;
				AS_NAMESPACE_QUALIFIER asSFingerprintDigest UnusedContract;
				Ar << Provider;
				SkipStableKey(Ar);
				ReadDigest(Ar, UnusedContract);
			}

			uint32 HeaderPayloadSize = 0;
			Ar << HeaderPayloadSize;
			ReadDigest(Ar, OutEntry.PayloadBlake3);
			Ar << OutEntry.PayloadOffset;
			Ar << OutEntry.PayloadSize;
			return !Ar.IsError() && HeaderPayloadSize == OutEntry.PayloadSize;
		}
	}

	FString FToolPackReader::AutoDiscoverPackPath(const FString& ProjectOrScriptRoot)
	{
		if (ProjectOrScriptRoot.IsEmpty())
		{
			return FString();
		}

		// Search upward up to 3 levels for Saved/AngelscriptCache or Content/ScriptCache
		FString Probe = FPaths::ConvertRelativePathToFull(ProjectOrScriptRoot);
		FPaths::NormalizeDirectoryName(Probe);

		TArray<FString> CandidateRoots;
		for (int32 Depth = 0; Depth < 4 && !Probe.IsEmpty(); ++Depth)
		{
			CandidateRoots.Add(FPaths::Combine(Probe, TEXT("Saved/AngelscriptCache")));
			CandidateRoots.Add(FPaths::Combine(Probe, TEXT("Content/ScriptCache")));
			const FString Parent = FPaths::GetPath(Probe);
			if (Parent == Probe)
			{
				break;
			}
			Probe = Parent;
		}

		FString BestPack;
		FDateTime BestStamp = FDateTime::MinValue();
		for (const FString& Root : CandidateRoots)
		{
			if (!IFileManager::Get().DirectoryExists(*Root))
			{
				continue;
			}
			TArray<FString> FoundPacks;
			IFileManager::Get().FindFilesRecursive(FoundPacks, *Root, TEXT("ModuleCache.aspack"), true, false);
			for (const FString& Pack : FoundPacks)
			{
				const FDateTime Stamp = IFileManager::Get().GetTimeStamp(*Pack);
				if (Stamp > BestStamp && IsPackFile(Pack))
				{
					BestStamp = Stamp;
					BestPack = Pack;
				}
			}
			if (!BestPack.IsEmpty())
			{
				return BestPack;
			}
		}
		return FString();
	}

	bool FToolPackReader::IsPackFile(const FString& FilePath)
	{
		TArray<uint8> Prefix;
		if (!ToolPackReader_Private::ReadRange(FilePath, 0, 4, Prefix) || Prefix.Num() != 4)
		{
			return false;
		}
		return FMemory::Memcmp(Prefix.GetData(), ToolPackReader_Private::PackMagic, 4) == 0;
	}

	bool FToolPackReader::ReadToc(const FString& PackPath, FPackToc& OutToc, FString& OutError)
	{
		OutToc = FPackToc{};
		if (PackPath.IsEmpty() || !IFileManager::Get().FileExists(*PackPath))
		{
			OutError = FString::Printf(TEXT("Pack file not found: %s"), *PackPath);
			return false;
		}

		TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*PackPath, FILEREAD_Silent));
		if (!Reader)
		{
			OutError = FString::Printf(TEXT("Failed to open pack file: %s"), *PackPath);
			return false;
		}

		const int64 TotalSizeSigned = Reader->TotalSize();
		const uint64 MinSize = static_cast<uint64>(ToolPackReader_Private::PackHeaderSize) + ToolPackReader_Private::PackFooterSize;
		if (TotalSizeSigned < static_cast<int64>(MinSize))
		{
			OutError = TEXT("Pack file is truncated (smaller than header + footer).");
			return false;
		}
		const uint64 TotalSize = static_cast<uint64>(TotalSizeSigned);

		// 1. Validate header
		uint8 HeaderBuf[ToolPackReader_Private::PackHeaderSize];
		Reader->Seek(0);
		Reader->Serialize(HeaderBuf, sizeof(HeaderBuf));
		if (Reader->IsError())
		{
			OutError = TEXT("Failed reading pack header.");
			return false;
		}
		{
			FMemoryReaderView HReader(TConstArrayView<uint8>(HeaderBuf, sizeof(HeaderBuf)), true);
			uint8 Magic[4] = {};
			HReader.Serialize(Magic, 4);
			if (FMemory::Memcmp(Magic, ToolPackReader_Private::PackMagic, 4) != 0)
			{
				OutError = TEXT("Invalid pack magic (expected ASPK).");
				return false;
			}
			uint32 Version = 0;
			uint32 Reserved = 0;
			HReader << Version;
			HReader << Reserved;
			if (Version != ToolPackReader_Private::ExpectedPackVersion)
			{
				OutError = FString::Printf(TEXT("Unsupported pack version: %u"), Version);
				return false;
			}
			ToolPackReader_Private::ReadDigest(HReader, OutToc.CompatDigest);
			if (HReader.IsError())
			{
				OutError = TEXT("Corrupt pack header.");
				return false;
			}
		}

		// 2. Validate 52-byte tail footer
		uint8 FooterBuf[ToolPackReader_Private::PackFooterSize];
		Reader->Seek(static_cast<int64>(TotalSize - ToolPackReader_Private::PackFooterSize));
		Reader->Serialize(FooterBuf, sizeof(FooterBuf));
		if (Reader->IsError())
		{
			OutError = TEXT("Failed reading pack footer.");
			return false;
		}

		uint64 TocOffset = 0;
		uint32 TocSize = 0;
		AS_NAMESPACE_QUALIFIER asSFingerprintDigest ExpectedTocBlake3;
		{
			FMemoryReaderView FReader(TConstArrayView<uint8>(FooterBuf, sizeof(FooterBuf)), true);
			uint8 FMagic[4] = {};
			FReader.Serialize(FMagic, 4);
			if (FMemory::Memcmp(FMagic, ToolPackReader_Private::FooterMagic, 4) != 0)
			{
				OutError = TEXT("Invalid pack footer magic (expected ASPF).");
				return false;
			}
			uint32 FooterVersion = 0;
			FReader << FooterVersion;
			if (FooterVersion != ToolPackReader_Private::ExpectedPackVersion)
			{
				OutError = FString::Printf(TEXT("Unsupported pack footer version: %u"), FooterVersion);
				return false;
			}
			FReader << TocOffset;
			FReader << TocSize;
			ToolPackReader_Private::ReadDigest(FReader, ExpectedTocBlake3);
			if (FReader.IsError())
			{
				OutError = TEXT("Corrupt pack footer.");
				return false;
			}
		}

		if (TocOffset < ToolPackReader_Private::PackHeaderSize
			|| TocSize == 0
			|| TocOffset + TocSize > TotalSize - ToolPackReader_Private::PackFooterSize)
		{
			OutError = TEXT("Pack TOC range out of bounds.");
			return false;
		}

		// 3. Read and Blake3-verify TOC
		TArray<uint8> TocBytes;
		TocBytes.SetNumUninitialized(static_cast<int32>(TocSize));
		Reader->Seek(static_cast<int64>(TocOffset));
		Reader->Serialize(TocBytes.GetData(), static_cast<int64>(TocSize));
		if (Reader->IsError() || ToolPackReader_Private::HashBlake3(TocBytes) != ExpectedTocBlake3)
		{
			OutError = TEXT("Pack TOC Blake3 integrity check failed.");
			return false;
		}

		FMemoryReaderView TReader(TocBytes, true);
		uint8 TMagic[4] = {};
		TReader.Serialize(TMagic, 4);
		if (FMemory::Memcmp(TMagic, ToolPackReader_Private::TocMagic, 4) != 0)
		{
			OutError = TEXT("Invalid TOC magic (expected ASTC).");
			return false;
		}

		TReader << OutToc.HostSnapshotOffset;
		TReader << OutToc.HostSnapshotSize;
		ToolPackReader_Private::ReadDigest(TReader, OutToc.HostSnapshotBlake3);
		if (OutToc.HostSnapshotSize > 0
			&& (OutToc.HostSnapshotOffset < ToolPackReader_Private::PackHeaderSize
				|| OutToc.HostSnapshotOffset + OutToc.HostSnapshotSize > TocOffset))
		{
			OutError = TEXT("Pack HostSnapshot range out of bounds.");
			return false;
		}

		uint32 Count = 0;
		TReader << Count;
		if (TReader.IsError() || Count > static_cast<uint32>(ToolPackReader_Private::MaxArrayCount))
		{
			OutError = TEXT("Invalid module count in pack TOC.");
			return false;
		}

		OutToc.Modules.Reserve(static_cast<int32>(Count));
		for (uint32 i = 0; i < Count; ++i)
		{
			FPackModuleEntry Entry;
			if (!ToolPackReader_Private::ReadHeaderFields(TReader, OutToc.CompatDigest, Entry)
				|| Entry.PayloadOffset < ToolPackReader_Private::PackHeaderSize
				|| Entry.PayloadOffset + Entry.PayloadSize > TocOffset)
			{
				OutError = TEXT("Corrupt module entry in pack TOC.");
				return false;
			}
			OutToc.Modules.Add(Entry.ModuleName, MoveTemp(Entry));
		}

		if (TReader.IsError() || TReader.Tell() != TocBytes.Num())
		{
			OutError = TEXT("Trailing or corrupt data in pack TOC.");
			return false;
		}
		return true;
	}

	bool FToolPackReader::ReadHostSnapshot(const FString& PackPath, const FPackToc& Toc, TArray<uint8>& OutHostBytes, FString& OutError)
	{
		OutHostBytes.Reset();
		if (Toc.HostSnapshotSize == 0)
		{
			OutError = TEXT("Pack file does not contain an embedded HostSnapshot.");
			return false;
		}
		if (!ToolPackReader_Private::ReadRange(PackPath, Toc.HostSnapshotOffset, Toc.HostSnapshotSize, OutHostBytes))
		{
			OutHostBytes.Reset();
			OutError = TEXT("Failed reading embedded HostSnapshot bytes.");
			return false;
		}
		if (ToolPackReader_Private::HashBlake3(OutHostBytes) != Toc.HostSnapshotBlake3)
		{
			OutHostBytes.Reset();
			OutError = TEXT("Embedded HostSnapshot Blake3 checksum mismatch.");
			return false;
		}
		return true;
	}

	bool FToolPackReader::ReadModuleDefinitionsBytes(
		const FString& PackPath,
		const FPackToc& Toc,
		const FString& ModuleName,
		TArray<uint8>& OutDefsBytes,
		FString& OutError)
	{
		OutDefsBytes.Reset();
		const FPackModuleEntry* Entry = Toc.Modules.Find(ModuleName);
		if (!Entry)
		{
			OutError = FString::Printf(TEXT("Module '%s' not found in pack TOC."), *ModuleName);
			return false;
		}

		TArray<uint8> Payload;
		if (!ToolPackReader_Private::ReadRange(PackPath, Entry->PayloadOffset, Entry->PayloadSize, Payload))
		{
			OutError = FString::Printf(TEXT("Failed reading payload for module '%s'."), *ModuleName);
			return false;
		}
		if (ToolPackReader_Private::HashBlake3(Payload) != Entry->PayloadBlake3)
		{
			OutError = FString::Printf(TEXT("Payload Blake3 mismatch for module '%s'."), *ModuleName);
			return false;
		}

		FMemoryReaderView Reader(Payload, true);
		int32 DescLen = 0;
		Reader << DescLen;
		if (Reader.IsError() || DescLen < 0 || Reader.Tell() + DescLen > Payload.Num())
		{
			OutError = FString::Printf(TEXT("Corrupt ModuleDescBytes length in module '%s'."), *ModuleName);
			return false;
		}
		// Skip ModuleDescBytes (not needed by offline AngelscriptTool)
		Reader.Seek(Reader.Tell() + DescLen);

		int32 DefsLen = 0;
		Reader << DefsLen;
		if (Reader.IsError() || DefsLen < 0 || Reader.Tell() + DefsLen > Payload.Num())
		{
			OutError = FString::Printf(TEXT("Corrupt DefinitionsBytes length in module '%s'."), *ModuleName);
			return false;
		}
		OutDefsBytes.SetNumUninitialized(DefsLen);
		if (DefsLen > 0)
		{
			Reader.Serialize(OutDefsBytes.GetData(), DefsLen);
		}
		return !Reader.IsError();
	}
}
