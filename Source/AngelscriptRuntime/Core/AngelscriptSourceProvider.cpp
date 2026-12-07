#include "AngelscriptSourceProvider.h"

#include "Containers/Utf8String.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"

#define XXH_PRIVATE_API
#include "Hash/xxhash.h"

namespace AngelscriptSourceProvider_Private
{
	void AddSourceForRoot(
		const FAngelscriptSourceRoot& Root,
		const FString& RelativeRoot,
		const FString& SearchDirectory,
		const FString& FoundFile,
		TArray<FAngelscriptSource>& OutSources)
	{
		const FString RelativePath = RelativeRoot / FoundFile;
		const FString AbsolutePath = SearchDirectory / FoundFile;

		if (Root.SourceKind == EAngelscriptSourceKind::Plugin && !Root.MountName.IsEmpty())
		{
			OutSources.Add(FAngelscriptSource::FromPluginFile(Root.MountName, RelativePath, AbsolutePath));
		}
		else
		{
			OutSources.Add(FAngelscriptSource::FromGameFile(RelativePath, AbsolutePath));
		}
	}
}

FAngelscriptHash256 BuildAngelscriptSourceTextHash(const FStringView SourceText)
{
	FAngelscriptArtifactCanonicalWriter Writer(
		TEXT("angelscript-compiled-source-text-v1"));
	Writer.WriteString(SourceText);
	return Writer.FinalizeHash();
}

FAngelscriptHash256 BuildAngelscriptSourceTextHashUtf8(const FUtf8StringView SourceTextUtf8)
{
	FAngelscriptArtifactCanonicalWriter Writer(
		TEXT("angelscript-compiled-source-text-v1"));
	Writer.WriteBytes(TConstArrayView<uint8>(
		reinterpret_cast<const uint8*>(SourceTextUtf8.GetData()),
		SourceTextUtf8.Len()));
	return Writer.FinalizeHash();
}

bool IAngelscriptSourceProvider::LoadSourceBytes(
	const FAngelscriptSource& Source,
	TArray<uint8>& OutSourceBytes)
{
	OutSourceBytes.Reset();
	FString SourceText;
	if (Source.bHasSourceText)
	{
		const FUtf8String& Text = Source.GetSourceText();
		OutSourceBytes.Append(
			reinterpret_cast<const uint8*>(*Text),
			Text.Len());
		return true;
	}

	if (!LoadSourceText(Source, SourceText))
	{
		return false;
	}

	const FTCHARToUTF8 Utf8(*SourceText, SourceText.Len());
	OutSourceBytes.Append(
		reinterpret_cast<const uint8*>(Utf8.Get()),
		Utf8.Length());
	return true;
}

bool IAngelscriptSourceProvider::QuerySourceDescriptor(
	const FAngelscriptSource& Source,
	FAngelscriptSourceProviderDescriptor& OutDescriptor)
{
	OutDescriptor = {};
	return false;
}

bool IAngelscriptSourceProvider::QuerySourceFileStat(
	const FAngelscriptSource& Source,
	int64& OutFileSizeBytes,
	int64& OutMTimeTicks)
{
	OutFileSizeBytes = -1;
	OutMTimeTicks = 0;
	return false;
}

void FAngelscriptDiskSourceProvider::FindScriptFiles(
	IFileManager& FileManager,
	const FAngelscriptSourceRoot& Root,
	const FString& RelativeRoot,
	const FString& SearchDirectory,
	const TCHAR* Pattern,
	TArray<FAngelscriptSource>& OutSources,
	bool bSkipDevelopmentScripts,
	bool bSkipEditorScripts)
{
	const FString CurrentSearch = SearchDirectory / Pattern;

	TArray<FString> LocalFiles;
	FileManager.FindFiles(LocalFiles, *CurrentSearch, true, false);

	for (const FString& FoundFile : LocalFiles)
	{
		AngelscriptSourceProvider_Private::AddSourceForRoot(Root, RelativeRoot, SearchDirectory, FoundFile, OutSources);
	}

	TArray<FString> LocalDirs;
	const FString RecursiveDirSearch = SearchDirectory / TEXT("*");
	FileManager.FindFiles(LocalDirs, *RecursiveDirSearch, false, true);

	for (const FString& FoundDirectory : TSet<FString>(LocalDirs))
	{
		if (bSkipDevelopmentScripts)
		{
			if (FoundDirectory == TEXT("Examples"))
				continue;
			if (FoundDirectory == TEXT("Dev"))
				continue;
		}

		if (bSkipEditorScripts)
		{
			if (FoundDirectory == TEXT("Editor"))
				continue;
		}

		FindScriptFiles(
			FileManager,
			Root,
			RelativeRoot / FoundDirectory,
			SearchDirectory / FoundDirectory,
			Pattern,
			OutSources,
			bSkipDevelopmentScripts,
			bSkipEditorScripts);
	}
}

void FAngelscriptDiskSourceProvider::FindSources(
	const TArray<FAngelscriptSourceRoot>& ScriptRoots,
	bool bSkipDevelopmentScripts,
	bool bSkipEditorScripts,
	TArray<FAngelscriptSource>& OutSources)
{
	IFileManager& FileManager = IFileManager::Get();

	for (const FAngelscriptSourceRoot& Root : ScriptRoots)
	{
		if (Root.AbsolutePath.IsEmpty())
		{
			continue;
		}

		FindScriptFiles(
			FileManager,
			Root,
			TEXT(""),
			Root.AbsolutePath,
			TEXT("*.as"),
			OutSources,
			bSkipDevelopmentScripts,
			bSkipEditorScripts);
	}
}

bool IAngelscriptSourceProvider::LoadSourceUtf8(
	const FAngelscriptSource& Source,
	FUtf8String& OutSourceUtf8)
{
	if (Source.bHasSourceText)
	{
		OutSourceUtf8 = Source.GetSourceText();
		return true;
	}
	TArray<uint8> Bytes;
	if (!LoadSourceBytes(Source, Bytes))
	{
		return false;
	}
	OutSourceUtf8 = FAngelscriptSource::DecodeBytesToUtf8(Bytes);
	return true;
}

bool FAngelscriptDiskSourceProvider::LoadSourceText(const FAngelscriptSource& Source, FString& OutSourceText)
{
	if (Source.bHasSourceText)
	{
		OutSourceText = FString(Source.GetSourceText());
		return true;
	}

	if (Source.AbsoluteFilename.IsEmpty())
	{
		return false;
	}

	return FFileHelper::LoadFileToString(OutSourceText, *Source.AbsoluteFilename);
}

bool FAngelscriptDiskSourceProvider::LoadSourceBytes(
	const FAngelscriptSource& Source,
	TArray<uint8>& OutSourceBytes)
{
	if (Source.bHasSourceText)
	{
		return IAngelscriptSourceProvider::LoadSourceBytes(Source, OutSourceBytes);
	}

	OutSourceBytes.Reset();
	if (Source.AbsoluteFilename.IsEmpty())
	{
		return false;
	}
	return FFileHelper::LoadFileToArray(
		OutSourceBytes, *Source.AbsoluteFilename);
}

bool FAngelscriptDiskSourceProvider::LoadSourceUtf8(
	const FAngelscriptSource& Source,
	FUtf8String& OutSourceUtf8)
{
	if (Source.bHasSourceText)
	{
		OutSourceUtf8 = Source.GetSourceText();
		return true;
	}
	TArray<uint8> RawBytes;
	if (!LoadSourceBytes(Source, RawBytes))
	{
		return false;
	}
	OutSourceUtf8 = FAngelscriptSource::DecodeBytesToUtf8(RawBytes);
	return true;
}

bool FAngelscriptDiskSourceProvider::QuerySourceDescriptor(
	const FAngelscriptSource& Source,
	FAngelscriptSourceProviderDescriptor& OutDescriptor)
{
	OutDescriptor = {};
	if (Source.SourceKind != EAngelscriptSourceKind::Game
		&& Source.SourceKind != EAngelscriptSourceKind::Plugin)
	{
		return false;
	}

	OutDescriptor.Kind =
		EAngelscriptSourceProviderDescriptorKind::BuiltInDisk;
	OutDescriptor.CanonicalImplementationIdentity =
		TEXT("Angelscript.BuiltInDiskSourceProvider.V2");
	OutDescriptor.StableInstanceIdentity = FString(TEXT("built-in-disk"));
	OutDescriptor.Version = FString(TEXT("2"));
	OutDescriptor.Configuration = FString(
		TEXT("recursive-as;typed-roots;development-editor-filters;exact-bytes-v1"));
	return true;
}

bool FAngelscriptDiskSourceProvider::QuerySourceFileStat(
	const FAngelscriptSource& Source,
	int64& OutFileSizeBytes,
	int64& OutMTimeTicks)
{
	OutFileSizeBytes = -1;
	OutMTimeTicks = 0;
	if (Source.bHasSourceText || Source.AbsoluteFilename.IsEmpty())
	{
		return false;
	}
	const FFileStatData Stat = IFileManager::Get().GetStatData(*Source.AbsoluteFilename);
	if (!Stat.bIsValid || Stat.bIsDirectory || Stat.FileSize < 0)
	{
		return false;
	}
	OutFileSizeBytes = Stat.FileSize;
	OutMTimeTicks = Stat.ModificationTime.GetTicks();
	return true;
}

bool FAngelscriptDiskSourceProvider::QuerySourceState(const FAngelscriptSource& Source, FAngelscriptSourceState& OutState)
{
	if (Source.AbsoluteFilename.IsEmpty() || !IFileManager::Get().FileExists(*Source.AbsoluteFilename))
	{
		return false;
	}

	OutState.Timestamp = IFileManager::Get().GetTimeStamp(*Source.AbsoluteFilename);
	OutState.ContentHash = 0;
	OutState.bHasContentHash = false;

	FUtf8String SourceUtf8;
	if (!LoadSourceUtf8(Source, SourceUtf8))
	{
		return false;
	}

	OutState.ContentHash = SourceUtf8.Len() > 0
		? static_cast<uint64>(XXH64(SourceUtf8.GetCharArray().GetData(), SourceUtf8.Len() * sizeof(UTF8CHAR), 0))
		: 0;
	OutState.bHasContentHash = true;
	return true;
}

FAngelscriptInMemorySourceProvider::FAngelscriptInMemorySourceProvider(
	TArray<FAngelscriptInMemorySource> InSources,
	TSharedPtr<IAngelscriptSourceProvider> InBaseProvider)
	: MemorySources(MoveTemp(InSources))
	, BaseProvider(MoveTemp(InBaseProvider))
{
}

void FAngelscriptInMemorySourceProvider::FindSources(
	const TArray<FAngelscriptSourceRoot>& ScriptRoots,
	bool bSkipDevelopmentScripts,
	bool bSkipEditorScripts,
	TArray<FAngelscriptSource>& OutSources)
{
	if (BaseProvider.IsValid() && !ScriptRoots.IsEmpty())
	{
		BaseProvider->FindSources(
			ScriptRoots,
			bSkipDevelopmentScripts,
			bSkipEditorScripts,
			OutSources);
	}

	for (const FAngelscriptInMemorySource& Mem : MemorySources)
	{
		const FString TrimmedPath = Mem.VirtualPath.TrimStartAndEnd();
		if (TrimmedPath.IsEmpty())
		{
			continue;
		}
		FUtf8String SourceUtf8 = FAngelscriptSource::DecodeBytesToUtf8(Mem.SourceBytes);

		if (TrimmedPath.StartsWith(TEXT("/Angelscript/Memory/"), ESearchCase::CaseSensitive))
		{
			FAngelscriptSource MemSource;
			if (FAngelscriptSource::TryFromMemorySourceUtf8(TrimmedPath, MoveTemp(SourceUtf8), MemSource))
			{
				OutSources.Add(MoveTemp(MemSource));
			}
		}
		else
		{
			FString RelativePath = TrimmedPath;
			const FString GamePrefix = TEXT("/Angelscript/Game/");
			if (RelativePath.StartsWith(GamePrefix, ESearchCase::CaseSensitive))
			{
				RelativePath.RightChopInline(GamePrefix.Len());
			}
			FAngelscriptSource GameMemSource = FAngelscriptSource::FromGameFile(RelativePath, RelativePath);
			GameMemSource.SourceText = MoveTemp(SourceUtf8);
			GameMemSource.bHasSourceText = true;
			OutSources.Add(MoveTemp(GameMemSource));
		}
	}
}

bool FAngelscriptInMemorySourceProvider::LoadSourceText(
	const FAngelscriptSource& Source,
	FString& OutSourceText)
{
	if (Source.bHasSourceText)
	{
		OutSourceText = FString(Source.GetSourceText());
		return true;
	}
	return BaseProvider.IsValid() ? BaseProvider->LoadSourceText(Source, OutSourceText) : false;
}

bool FAngelscriptInMemorySourceProvider::LoadSourceUtf8(
	const FAngelscriptSource& Source,
	FUtf8String& OutSourceUtf8)
{
	if (Source.bHasSourceText)
	{
		OutSourceUtf8 = Source.GetSourceText();
		return true;
	}
	return BaseProvider.IsValid() ? BaseProvider->LoadSourceUtf8(Source, OutSourceUtf8) : false;
}

bool FAngelscriptInMemorySourceProvider::LoadSourceBytes(
	const FAngelscriptSource& Source,
	TArray<uint8>& OutSourceBytes)
{
	if (Source.bHasSourceText)
	{
		return IAngelscriptSourceProvider::LoadSourceBytes(Source, OutSourceBytes);
	}
	return BaseProvider.IsValid() ? BaseProvider->LoadSourceBytes(Source, OutSourceBytes) : false;
}

bool FAngelscriptInMemorySourceProvider::QuerySourceState(
	const FAngelscriptSource& Source,
	FAngelscriptSourceState& OutState)
{
	if (Source.bHasSourceText && Source.AbsoluteFilename.IsEmpty())
	{
		const FString SourceText(Source.GetSourceText());
		OutState.Timestamp = FDateTime::MinValue();
		OutState.ContentHash = SourceText.Len() > 0
			? static_cast<uint64>(XXH64(*SourceText, SourceText.Len() * sizeof(TCHAR), 0))
			: 0;
		OutState.bHasContentHash = true;
		return true;
	}
	return BaseProvider.IsValid() ? BaseProvider->QuerySourceState(Source, OutState) : false;
}

bool FAngelscriptInMemorySourceProvider::QuerySourceDescriptor(
	const FAngelscriptSource& Source,
	FAngelscriptSourceProviderDescriptor& OutDescriptor)
{
	if (Source.AbsoluteFilename.IsEmpty() || Source.SourceKind == EAngelscriptSourceKind::Memory)
	{
		OutDescriptor = {};
		OutDescriptor.Kind = EAngelscriptSourceProviderDescriptorKind::Memory;
		OutDescriptor.CanonicalImplementationIdentity =
			TEXT("Angelscript.BuiltInInMemorySourceProvider.V1");
		OutDescriptor.StableInstanceIdentity = FString(TEXT("built-in-in-memory"));
		OutDescriptor.Version = FString(TEXT("1"));
		OutDescriptor.Configuration = FString(TEXT("in-memory-sources-v1"));
		return true;
	}
	return BaseProvider.IsValid() ? BaseProvider->QuerySourceDescriptor(Source, OutDescriptor) : false;
}

bool FAngelscriptInMemorySourceProvider::QuerySourceFileStat(
	const FAngelscriptSource& Source,
	int64& OutFileSizeBytes,
	int64& OutMTimeTicks)
{
	OutFileSizeBytes = -1;
	OutMTimeTicks = 0;
	if (Source.bHasSourceText || Source.SourceKind == EAngelscriptSourceKind::Memory)
	{
		return false;
	}
	return BaseProvider.IsValid()
		? BaseProvider->QuerySourceFileStat(Source, OutFileSizeBytes, OutMTimeTicks)
		: false;
}
