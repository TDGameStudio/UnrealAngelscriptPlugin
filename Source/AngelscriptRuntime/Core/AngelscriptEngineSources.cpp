#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptEngineInternal.h"

#include "AngelscriptSourceProvider.h"
#include "HAL/FileManager.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/Paths.h"

FString FAngelscriptEngine::GetScriptRootDirectory()
{
	FAngelscriptEngine* CurrentEngine = TryGetCurrentEngine();
	if (UNLIKELY(CurrentEngine == nullptr))
	{
		UE_LOG(Angelscript, Error, TEXT("[EngineResolve] GetScriptRootDirectory() failed: no engine available. contextStack=%d. "
			"Likely missing FAngelscriptEngineScope in the calling context."),
			GAngelscriptEngineContextStack.Num());
	}
	checkf(CurrentEngine != nullptr, TEXT("Attempted to access Angelscript script roots before an engine was available."));
	const auto& AllRootPaths = CurrentEngine->AllRootPaths;
	// The first root in the list of roots is the game project root.
	return AllRootPaths.IsEmpty() ? TEXT("") : CurrentEngine->AllRootPaths[0];
}


TArray<FString> FAngelscriptEngine::DiscoverScriptRoots(bool bOnlyProjectRoot) const
{
	TArray<FString> RootPaths;
	for (const FAngelscriptSourceRoot& ScriptRoot : DiscoverScriptRootDescriptors(bOnlyProjectRoot))
	{
		RootPaths.Add(ScriptRoot.AbsolutePath);
	}
	return RootPaths;
}

namespace AngelscriptEngineScriptRoots_Private
{
	FString NormalizeScriptRootPathForCompare(const FString& InPath)
	{
		FString Path = FPaths::ConvertRelativePathToFull(InPath);
		FPaths::NormalizeDirectoryName(Path);
		return Path;
	}

	bool AreScriptRootDescriptorsInSyncWithRootPaths(
		const TArray<FAngelscriptSourceRoot>& ScriptRoots,
		const TArray<FString>& RootPaths)
	{
		if (ScriptRoots.Num() != RootPaths.Num())
		{
			return false;
		}

		for (int32 Index = 0; Index < ScriptRoots.Num(); ++Index)
		{
			if (NormalizeScriptRootPathForCompare(ScriptRoots[Index].AbsolutePath)
				!= NormalizeScriptRootPathForCompare(RootPaths[Index]))
			{
				return false;
			}
		}

		return true;
	}

	TArray<FAngelscriptSourceRoot> MakeGameRootDescriptorsFromRootPaths(const TArray<FString>& RootPaths)
	{
		TArray<FAngelscriptSourceRoot> Roots;
		Roots.Reserve(RootPaths.Num());
		for (const FString& Path : RootPaths)
		{
			Roots.Add(FAngelscriptSourceRoot::FromGameRoot(Path));
		}
		return Roots;
	}
}

TArray<FAngelscriptSourceRoot> FAngelscriptEngine::DiscoverScriptRootDescriptors(bool bOnlyProjectRoot) const
{
	check(Dependencies.GetProjectDir);
	check(Dependencies.ConvertRelativePathToFull);
	check(Dependencies.DirectoryExists);
	check(Dependencies.MakeDirectory);
	check(Dependencies.GetEnabledPluginScriptRoots || Dependencies.GetEnabledPluginScriptRootDescriptors);

	FString RootPath = Dependencies.ConvertRelativePathToFull(Dependencies.GetProjectDir() / TEXT("Script"));

	// Create the script root folder if it doesn't exist
	if (RuntimeConfig.bIsEditor && !Dependencies.DirectoryExists(RootPath))
	{
		Dependencies.MakeDirectory(RootPath, true);
	}

	// Find all plugin script roots
	TArray<FAngelscriptSourceRoot> DiscoveredRootPaths;

	if (!bOnlyProjectRoot)
	{
		if (Dependencies.GetEnabledPluginScriptRootDescriptors)
		{
			for (const FAngelscriptPluginScriptRoot& PluginScriptRoot : Dependencies.GetEnabledPluginScriptRootDescriptors())
			{
				const FString ScriptPath = Dependencies.ConvertRelativePathToFull(PluginScriptRoot.ScriptRoot);
				if (Dependencies.DirectoryExists(ScriptPath) && ScriptPath != RootPath)
				{
					DiscoveredRootPaths.Add(FAngelscriptSourceRoot::FromPluginRoot(PluginScriptRoot.PluginName, ScriptPath));
				}
			}
		}
		else
		{
			for (const FString& PluginScriptRoot : Dependencies.GetEnabledPluginScriptRoots())
			{
				const FString ScriptPath = Dependencies.ConvertRelativePathToFull(PluginScriptRoot);
				if (Dependencies.DirectoryExists(ScriptPath) && ScriptPath != RootPath)
				{
					DiscoveredRootPaths.Add(FAngelscriptSourceRoot::FromGameRoot(ScriptPath));
				}
			}
		}

		// Make the search order somewhat deterministic
		DiscoveredRootPaths.Sort([](const FAngelscriptSourceRoot& A, const FAngelscriptSourceRoot& B)
		{
			return A.AbsolutePath < B.AbsolutePath;
		});
	}

	// Inject the project root first in the list so GetModuleByFilename looks there first.
	DiscoveredRootPaths.Insert(FAngelscriptSourceRoot::FromGameRoot(RootPath), 0);

	return DiscoveredRootPaths;
}

TArray<FAngelscriptSourceRoot> FAngelscriptEngine::GetEffectiveScriptRootDescriptors() const
{
	using namespace AngelscriptEngineScriptRoots_Private;

	if (AllScriptRoots.Num() != 0)
	{
		if (AllRootPaths.Num() == 0 || AreScriptRootDescriptorsInSyncWithRootPaths(AllScriptRoots, AllRootPaths))
		{
			return AllScriptRoots;
		}
	}

	return MakeGameRootDescriptorsFromRootPaths(AllRootPaths);
}

TArray<FString> FAngelscriptEngine::MakeAllScriptRoots(bool bOnlyProjectRoot)
{
	FAngelscriptEngine TemporaryEngine;
	return TemporaryEngine.DiscoverScriptRoots(bOnlyProjectRoot);
}


void FAngelscriptEngine::FindScriptFiles(
	IFileManager& FileManager,
	const FString& RelativeRoot,
	const FString& SearchDirectory,
	const TCHAR* Pattern,
	TArray<FFilenamePair>& OutFilenames,
	bool bSkipDevelopmentScripts,
	bool bSkipEditorScripts)
{
	FString CurrentSearch = SearchDirectory / Pattern;

	TArray<FString> LocalFiles;
	FileManager.FindFiles(LocalFiles, *CurrentSearch, true, false);

	for (const FString& FoundFile : LocalFiles)
	{
		OutFilenames.Add(FFilenamePair{
			SearchDirectory / FoundFile,
			RelativeRoot / FoundFile
			});
	}

	TArray<FString> LocalDirs;
	FString RecursiveDirSearch = SearchDirectory / TEXT("*");
	FileManager.FindFiles(LocalDirs, *RecursiveDirSearch, false, true);

	// FindFiles can return the same dir twice on Linux sometimes so eliminate dupes.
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
			RelativeRoot / FoundDirectory,
			SearchDirectory / FoundDirectory,
			Pattern,
			OutFilenames,
			bSkipDevelopmentScripts,
			bSkipEditorScripts
		);
	}
}

void FAngelscriptEngine::FindAllScriptFilenames(TArray<FFilenamePair>& OutFilenames)
{
	TArray<FAngelscriptSource> Sources;
	FindAllScriptSources(Sources);

	OutFilenames.Reserve(OutFilenames.Num() + Sources.Num());
	for (const FAngelscriptSource& Source : Sources)
	{
		OutFilenames.Add(FFilenamePair{
			Source.AbsoluteFilename,
			Source.RelativeFilename,
			Source.VirtualPath.ToString()
		});
	}
}

void FAngelscriptEngine::FindAllScriptSources(TArray<FAngelscriptSource>& OutSources)
{
	const bool bSkipDevelopmentScripts = !ShouldUseEditorScripts();
	const bool bSkipEditorScripts = bSkipDevelopmentScripts;

	check(Dependencies.SourceProvider.IsValid());
	Dependencies.SourceProvider->FindSources(
		GetEffectiveScriptRootDescriptors(),
		bSkipDevelopmentScripts,
		bSkipEditorScripts,
		OutSources);
}

namespace AngelscriptEngineSourceProvider_Private
{
	FAngelscriptSource MakeSourceFromFilenamePair(const FAngelscriptEngine::FFilenamePair& Filename)
	{
		FAngelscriptVirtualPath VirtualPath;
		if (FAngelscriptVirtualPath::TryParse(Filename.VirtualPath, VirtualPath))
		{
			if (VirtualPath.GetSourceKind() == EAngelscriptSourceKind::Plugin)
			{
				return FAngelscriptSource::FromPluginFile(
					VirtualPath.GetMountName(),
					Filename.RelativePath,
					Filename.AbsolutePath);
			}

			if (VirtualPath.GetSourceKind() == EAngelscriptSourceKind::Game)
			{
				return FAngelscriptSource::FromGameFile(
					Filename.RelativePath,
					Filename.AbsolutePath);
			}

			FAngelscriptSource Source;
			Source.VirtualPath = VirtualPath;
			Source.ModuleName = VirtualPath.ToModuleName();
			Source.RelativeFilename = VirtualPath.GetRelativePath();
			Source.AbsoluteFilename = Filename.AbsolutePath;
			Source.SourceKind = VirtualPath.GetSourceKind();
			return Source;
		}

		return FAngelscriptSource::FromGameFile(Filename.RelativePath, Filename.AbsolutePath);
	}
}

FString FAngelscriptEngine::MakeSourceStateKey(const FFilenamePair& Filename) const
{
	return Filename.VirtualPath.IsEmpty() ? Filename.RelativePath : Filename.VirtualPath;
}


// Copied from FPaths::MakePathRelativeTo, but with a case-insensitive equals
bool MakePathRelativeTo_IgnoreCase( FString& InPath, const TCHAR* InRelativeTo )
{
	FString Target = FPaths::ConvertRelativePathToFull(InPath);
	FString Source = FPaths::ConvertRelativePathToFull(InRelativeTo);
	
	Source = FPaths::GetPath(Source);
	Source.ReplaceInline(TEXT("\\"), TEXT("/"), ESearchCase::CaseSensitive);
	Target.ReplaceInline(TEXT("\\"), TEXT("/"), ESearchCase::CaseSensitive);

	TArray<FString> TargetArray;
	Target.ParseIntoArray(TargetArray, TEXT("/"), true);
	TArray<FString> SourceArray;
	Source.ParseIntoArray(SourceArray, TEXT("/"), true);

	if (TargetArray.Num() && SourceArray.Num())
	{
		// Check for being on different drives
		if ((TargetArray[0][1] == TEXT(':')) && (SourceArray[0][1] == TEXT(':')))
		{
			if (FChar::ToUpper(TargetArray[0][0]) != FChar::ToUpper(SourceArray[0][0]))
			{
				// The Target and Source are on different drives... No relative path available.
				return false;
			}
		}
	}

	while (TargetArray.Num() && SourceArray.Num() && TargetArray[0].Equals(SourceArray[0], ESearchCase::IgnoreCase))
	{
		TargetArray.RemoveAt(0);
		SourceArray.RemoveAt(0);
	}
	FString Result;
	for (int32 Index = 0; Index < SourceArray.Num(); Index++)
	{
		Result += TEXT("../");
	}
	for (int32 Index = 0; Index < TargetArray.Num(); Index++)
	{
		Result += TargetArray[Index];
		if (Index + 1 < TargetArray.Num())
		{
			Result += TEXT("/");
		}
	}
	
	InPath = Result;
	return true;
}

