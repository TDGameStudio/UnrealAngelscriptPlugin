#include "Framework/Catalog/AngelscriptTestCode.h"
#include "Framework/Catalog/AngelscriptTestCodeRegistration.h"
#include "Framework/Source/AngelscriptTestSourceParser.h"

#include "Algo/Reverse.h"
#include "Async/ParallelFor.h"
#include "Containers/Map.h"
#include "Containers/Set.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Templates/UnrealTemplate.h"

namespace AngelscriptTest
{
namespace
{
FAngelscriptTestError MakeCodeError(
	FStringView Code,
	FStringView Message,
	FStringView FileTag = FStringView(),
	FStringView VersionTag = FStringView(),
	FStringView OwnerModule = FStringView())
{
	return {
		.Code = FString(Code),
		.Message = FString(Message),
		.OwnerModule = FString(OwnerModule),
		.FileTag = FString(FileTag),
		.VersionTag = FString(VersionTag),
	};
}

bool HasAllTopics(TConstArrayView<FString> Topics, TConstArrayView<FString> RequiredTopics)
{
	for (const FString& RequiredTopic : RequiredTopics)
	{
		if (!Topics.ContainsByPredicate([&RequiredTopic](const FString& Topic)
		{
			return Topic.Equals(RequiredTopic, ESearchCase::CaseSensitive);
		}))
		{
			return false;
		}
	}
	return true;
}

bool HasEffectiveTopic(
	TConstArrayView<FString> FileTopics,
	TConstArrayView<FString> VersionTopics,
	const FString& TargetTopic)
{
	const auto MatchesTarget = [&TargetTopic](const FString& Topic)
	{
		return Topic.Equals(TargetTopic, ESearchCase::IgnoreCase);
	};
	return FileTopics.ContainsByPredicate(MatchesTarget)
		|| VersionTopics.ContainsByPredicate(MatchesTarget);
}

bool MatchesCaseQuery(
	const FAngelscriptTestSourceCase& SourceCase,
	const FAngelscriptTestCaseQuery& Query)
{
	const FAngelscriptTestFileMeta& FileMeta = SourceCase.GetFileMeta();
	if (!Query.FileTagPrefix.IsEmpty()
		&& !FileMeta.Tag.StartsWith(Query.FileTagPrefix, ESearchCase::IgnoreCase))
	{
		return false;
	}

	const TConstArrayView<FString> FileTopics = FileMeta.Topics;
	const TConstArrayView<FString> VersionTopics = SourceCase.GetVersionMeta().Topics;

	for (const FString& RequiredTopic : Query.RequiredTopics)
	{
		if (!HasEffectiveTopic(FileTopics, VersionTopics, RequiredTopic))
		{
			return false;
		}
	}

	if (!Query.AnyTopics.IsEmpty())
	{
		bool bMatchedAny = false;
		for (const FString& AnyTopic : Query.AnyTopics)
		{
			if (HasEffectiveTopic(FileTopics, VersionTopics, AnyTopic))
			{
				bMatchedAny = true;
				break;
			}
		}
		if (!bMatchedAny)
		{
			return false;
		}
	}

	for (const FString& ExcludedTopic : Query.ExcludedTopics)
	{
		if (HasEffectiveTopic(FileTopics, VersionTopics, ExcludedTopic))
		{
			return false;
		}
	}

	return true;
}
}

struct FAngelscriptTestCode::FData
{
	struct FFileEntry
	{
		TMap<FString, FAngelscriptTestSourceCase> CasesByVersion;
	};

	bool bActivated = false;
	bool bActivationInProgress = false;
	TArray<FAngelscriptTestError> RegistrationErrors;
	TMap<FString, FFileEntry> FilesByTag;
	FAngelscriptTestCodeRegistry* ActiveRegistry = nullptr;
};

FAngelscriptTestCode::FAngelscriptTestCode()
	: Data(MakeUnique<FData>())
{
}

FAngelscriptTestCode::~FAngelscriptTestCode()
{
	if (Data->ActiveRegistry != nullptr)
	{
		Data->ActiveRegistry->Unbind(*this);
	}
}

FAngelscriptTestCode& FAngelscriptTestCode::GetInstance()
{
	static FAngelscriptTestCode Instance;
	return Instance;
}

FString FAngelscriptTestCode::ResolveTestCodeRootDir()
{
	const FString EnvRoot = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_TESTCODE_ROOT"));
	if (!EnvRoot.IsEmpty() && IFileManager::Get().DirectoryExists(*EnvRoot))
	{
		return FPaths::ConvertRelativePathToFull(EnvRoot);
	}

	const FString FromSourceFile = FPaths::ConvertRelativePathToFull(FPaths::Combine(
		FPaths::GetPath(FString(ANSI_TO_TCHAR(__FILE__))),
		TEXT("../../../../Tests/TestCode")));
	if (IFileManager::Get().DirectoryExists(*FromSourceFile))
	{
		return FromSourceFile;
	}

	const FString FromProjectPlugins = FPaths::ConvertRelativePathToFull(
		FPaths::ProjectPluginsDir() / TEXT("Angelscript/Tests/TestCode"));
	if (IFileManager::Get().DirectoryExists(*FromProjectPlugins))
	{
		return FromProjectPlugins;
	}

	const FString FromProjectDir = FPaths::ConvertRelativePathToFull(
		FPaths::ProjectDir() / TEXT("Plugins/Angelscript/Tests/TestCode"));
	if (IFileManager::Get().DirectoryExists(*FromProjectDir))
	{
		return FromProjectDir;
	}

	return FromSourceFile;
}

FAngelscriptTestStatus FAngelscriptTestCode::ActivateRegistrations()
{
	return ActivateRegistrations(FAngelscriptTestCodeRegistration::GetGlobalRegistry(), /*bLoadDiskSources=*/true);
}

FAngelscriptTestStatus FAngelscriptTestCode::ActivateRegistrations(
	FAngelscriptTestCodeRegistry& Registry,
	bool bLoadDiskSources)
{
	if (Data->bActivated)
	{
		return Data->RegistrationErrors.IsEmpty()
			? FAngelscriptTestStatus::Success()
			: FAngelscriptTestStatus::Failure(Data->RegistrationErrors);
	}
	if (Data->bActivationInProgress)
	{
		return FAngelscriptTestStatus::Failure(MakeCodeError(
			TEXT("ReentrantActivation"),
			TEXT("Test code activation cannot be entered from a registration factory.")));
	}

	TGuardValue<bool> ActivationGuard(Data->bActivationInProgress, true);
	Data->ActiveRegistry = &Registry;
	FAngelscriptTestCodeRegistry::FSnapshot Snapshot = Registry.Snapshot(*this);
	TArray<FAdmissionBatch> Batches;
	Batches.Reserve(Snapshot.Records.Num() + Snapshot.BatchRecords.Num());
	for (FAngelscriptTestCodeRegistry::FRecord& Record : Snapshot.Records)
	{
		FAdmissionBatch& Batch = Batches.AddDefaulted_GetRef();
		Batch.OwnerModule = Record.OwnerModule;
		Batch.SourceFile = Record.SourceFile;
		Batch.SourceLine = Record.SourceLine;
		if (Record.Factory == nullptr)
		{
			Batch.Errors.Add(MakeCodeError(
				TEXT("NullRegistrationFactory"),
				TEXT("A test code registration requires a factory."),
				Record.FileMeta.Tag,
				FStringView(),
				Record.OwnerModule));
			Batch.Errors.Last().SourcePath = Record.SourceFile;
			Batch.Errors.Last().SourceLine = Record.SourceLine;
			continue;
		}
		Batch.Files.Add(Record.Factory(Record.FileMeta));
	}
	for (FAngelscriptTestCodeRegistry::FBatchRecord& Record : Snapshot.BatchRecords)
	{
		FAdmissionBatch& Batch = Batches.AddDefaulted_GetRef();
		Batch.OwnerModule = Record.OwnerModule;
		Batch.SourceFile = Record.SourceFile;
		Batch.SourceLine = Record.SourceLine;
		if (Record.Factory == nullptr)
		{
			Batch.Errors.Add(MakeCodeError(
				TEXT("NullRegistrationFactory"),
				TEXT("A test code registration requires a factory."),
				FStringView(),
				FStringView(),
				Record.OwnerModule));
			Batch.Errors.Last().SourcePath = Record.SourceFile;
			Batch.Errors.Last().SourceLine = Record.SourceLine;
			continue;
		}
		Record.Factory(Batch.Files, Batch.Errors);
	}

	if (bLoadDiskSources)
	{
		const FString TestCodeRoot = ResolveTestCodeRootDir();
		if (IFileManager::Get().DirectoryExists(*TestCodeRoot))
		{
			FString NormalizedRoot = TestCodeRoot;
			FPaths::NormalizeDirectoryName(NormalizedRoot);
			if (!NormalizedRoot.EndsWith(TEXT("/")))
			{
				NormalizedRoot += TEXT("/");
			}

			TArray<FString> FoundFiles;
			IFileManager::Get().FindFilesRecursive(FoundFiles, *TestCodeRoot, TEXT("*.as"), true, false);
			FoundFiles.Sort([](const FString& Left, const FString& Right)
			{
				return Left.Compare(Right, ESearchCase::IgnoreCase) < 0;
			});

			struct FDiskEntry
			{
				FString AbsolutePath;
				FString RelativePath;
				FString FileTag;
			};
			TArray<FDiskEntry> DiskEntries;
			DiskEntries.Reserve(FoundFiles.Num());
			for (const FString& AbsPath : FoundFiles)
			{
				FString NormPath = FPaths::ConvertRelativePathToFull(AbsPath);
				FPaths::NormalizeFilename(NormPath);
				if (!NormPath.StartsWith(NormalizedRoot, ESearchCase::IgnoreCase))
				{
					continue;
				}
				const FString RelPath = NormPath.Mid(NormalizedRoot.Len());
				if (RelPath.StartsWith(TEXT("TestSuite/"), ESearchCase::IgnoreCase))
				{
					continue;
				}
				if (!RelPath.EndsWith(TEXT(".as"), ESearchCase::IgnoreCase) || RelPath.Len() <= 3)
				{
					continue;
				}
				FString LogicalPath = RelPath;
				if (LogicalPath.StartsWith(TEXT("Authored/"), ESearchCase::CaseSensitive))
				{
					LogicalPath.RightChopInline(9, EAllowShrinking::No);
				}
				const FString FileTag = LogicalPath.LeftChop(3);
				DiskEntries.Add({ AbsPath, RelPath, FileTag });
			}

			TArray<FAdmissionBatch> DiskBatches;
			DiskBatches.SetNum(DiskEntries.Num());

			// Lock-free parallel disk read + parse per .as file; deterministic merge follows on calling thread.
			ParallelFor(DiskEntries.Num(), [&DiskEntries, &DiskBatches](int32 Index)
			{
				const FDiskEntry& Entry = DiskEntries[Index];
				FAdmissionBatch& Batch = DiskBatches[Index];
				Batch.OwnerModule = TEXT("AngelscriptTestCode");
				Batch.SourceFile = Entry.RelativePath;
				Batch.SourceLine = 1;

				TArray<uint8> Bytes;
				if (!FFileHelper::LoadFileToArray(Bytes, *Entry.AbsolutePath))
				{
					FAngelscriptTestError LoadError = MakeCodeError(
						TEXT("DiskLoadFailed"),
						FString::Printf(TEXT("Failed to read TestCode source file: %s"), *Entry.AbsolutePath),
						Entry.FileTag,
						FStringView(),
						Batch.OwnerModule);
					LoadError.SourcePath = Entry.RelativePath;
					LoadError.SourceLine = 1;
					Batch.Errors.Add(MoveTemp(LoadError));
					return;
				}

				Batch.Files.Add(FAngelscriptTestSourceParser::Parse(Entry.FileTag, Bytes, Entry.RelativePath));
			});

			Batches.Reserve(Batches.Num() + DiskBatches.Num());
			for (FAdmissionBatch& DiskBatch : DiskBatches)
			{
				Batches.Add(MoveTemp(DiskBatch));
			}
		}
		else
		{
			FAdmissionBatch& Batch = Batches.AddDefaulted_GetRef();
			Batch.OwnerModule = TEXT("AngelscriptTestCode");
			Batch.SourceFile = TestCodeRoot;
			Batch.SourceLine = 1;
			Batch.Errors.Add(MakeCodeError(
				TEXT("MissingTestCodeRoot"),
				FString::Printf(TEXT("TestCode root directory not found: %s"), *TestCodeRoot),
				FStringView(),
				FStringView(),
				Batch.OwnerModule));
		}
	}

	return AdmitDetachedBatches(MoveTemp(Batches));
}

void FAngelscriptTestCode::RetainRegistrationError(FAngelscriptTestError Error)
{
	Data->RegistrationErrors.Add(MoveTemp(Error));
}

FAngelscriptTestStatus FAngelscriptTestCode::AdmitDetachedBatches(TArray<FAdmissionBatch> Batches)
{
	if (Data->bActivated)
	{
		return FAngelscriptTestStatus::Failure(MakeCodeError(
			TEXT("AlreadyActivated"),
			TEXT("This code database has already completed admission.")));
	}

	Data->bActivated = true;
	TArray<bool> bRejected;
	bRejected.Init(false, Batches.Num());
	TArray<TSet<FString>> Claims;
	Claims.SetNum(Batches.Num());
	auto MakeAdmissionError = [](const FAdmissionBatch& Batch, FStringView Code, FStringView Message, FStringView FileTag)
	{
		FAngelscriptTestError Error = MakeCodeError(
			Code, Message, FileTag, FStringView(), Batch.OwnerModule);
		Error.SourcePath = Batch.SourceFile;
		Error.SourceLine = Batch.SourceLine;
		return Error;
	};

	for (int32 BatchIndex = 0; BatchIndex < Batches.Num(); ++BatchIndex)
	{
		FAdmissionBatch& Batch = Batches[BatchIndex];
		for (FAngelscriptTestError& Error : Batch.Errors)
		{
			if (Error.OwnerModule.IsEmpty())
			{
				Error.OwnerModule = Batch.OwnerModule;
			}
			if (Error.SourcePath.IsEmpty())
			{
				Error.SourcePath = Batch.SourceFile;
				Error.SourceLine = Batch.SourceLine;
			}
		}
		bRejected[BatchIndex] = !Batch.Errors.IsEmpty();

		for (FAngelscriptTestCodeBuildResult& File : Batch.Files)
		{
			if (!File.IsSuccess())
			{
				bRejected[BatchIndex] = true;
				for (FAngelscriptTestError Error : File.GetErrors())
				{
					if (Error.OwnerModule.IsEmpty())
					{
						Error.OwnerModule = Batch.OwnerModule;
					}
					if (Error.SourcePath.IsEmpty())
					{
						Error.SourcePath = Batch.SourceFile;
						Error.SourceLine = Batch.SourceLine;
					}
					Batch.Errors.Add(MoveTemp(Error));
				}
				continue;
			}

			const TArray<FAngelscriptTestSourceCase>& Cases = File.GetCasesForAdmission();
			if (Cases.IsEmpty())
			{
				bRejected[BatchIndex] = true;
				Batch.Errors.Add(MakeAdmissionError(
					Batch,
					TEXT("EmptyAdmissionFile"),
					TEXT("A successful built file must contain at least one version."),
					FStringView()));
				continue;
			}

			const FString FileTag = Cases[0].GetFileMeta().Tag;
			if (Claims[BatchIndex].Contains(FileTag))
			{
				bRejected[BatchIndex] = true;
				Batch.Errors.Add(MakeAdmissionError(
					Batch,
					TEXT("DuplicateFileTagInBatch"),
					TEXT("A batch may provide each file Tag only once."),
					FileTag));
			}
			Claims[BatchIndex].Add(FileTag);

			if (Cases.ContainsByPredicate([&FileTag](const FAngelscriptTestSourceCase& SourceCase)
			{
				return SourceCase.GetFileMeta().Tag != FileTag;
			}))
			{
				bRejected[BatchIndex] = true;
				Batch.Errors.Add(MakeAdmissionError(
					Batch,
					TEXT("MixedFileBuildResult"),
					TEXT("One built file payload may contain only one file Tag."),
					FileTag));
			}
		}
	}

	TMap<FString, TArray<int32>> ClaimersByFile;
	for (int32 BatchIndex = 0; BatchIndex < Batches.Num(); ++BatchIndex)
	{
		if (bRejected[BatchIndex])
		{
			continue;
		}
		for (const FString& FileTag : Claims[BatchIndex])
		{
			ClaimersByFile.FindOrAdd(FileTag).Add(BatchIndex);
		}
	}

	for (const TPair<FString, TArray<int32>>& Claim : ClaimersByFile)
	{
		if (Claim.Value.Num() > 1)
		{
			for (const int32 BatchIndex : Claim.Value)
			{
				bRejected[BatchIndex] = true;
				Batches[BatchIndex].Errors.Add(MakeAdmissionError(
					Batches[BatchIndex],
					TEXT("FileTagConflict"),
					TEXT("Multiple admission batches claim the same file Tag."),
					Claim.Key));
			}
		}
		else if (Data->FilesByTag.Contains(Claim.Key))
		{
			const int32 BatchIndex = Claim.Value[0];
			bRejected[BatchIndex] = true;
			Batches[BatchIndex].Errors.Add(MakeAdmissionError(
				Batches[BatchIndex],
				TEXT("FileTagConflict"),
				TEXT("The file Tag is already present in this database."),
				Claim.Key));
		}
	}

	for (int32 BatchIndex = 0; BatchIndex < Batches.Num(); ++BatchIndex)
	{
		FAdmissionBatch& Batch = Batches[BatchIndex];
		if (bRejected[BatchIndex])
		{
			Data->RegistrationErrors.Append(MoveTemp(Batch.Errors));
			continue;
		}

		for (FAngelscriptTestCodeBuildResult& File : Batch.Files)
		{
			TArray<FAngelscriptTestSourceCase> Cases = File.TakeCasesForAdmission();
			const FString FileTag = Cases[0].GetFileMeta().Tag;
			FData::FFileEntry Entry;
			for (FAngelscriptTestSourceCase& SourceCase : Cases)
			{
				const FString VersionTag = SourceCase.GetVersionMeta().Tag;
				Entry.CasesByVersion.Add(VersionTag, MoveTemp(SourceCase));
			}
			Data->FilesByTag.Add(FileTag, MoveTemp(Entry));
		}
	}

	return Data->RegistrationErrors.IsEmpty()
		? FAngelscriptTestStatus::Success()
		: FAngelscriptTestStatus::Failure(Data->RegistrationErrors);
}

FAngelscriptTestSourceResult FAngelscriptTestCode::Get(
	FStringView FileTag,
	FStringView VersionTag) const
{
	if (!Data->bActivated)
	{
		return FAngelscriptTestSourceResult(MakeCodeError(
			TEXT("NotActivated"),
			TEXT("The code database has not completed activation."),
			FileTag,
			VersionTag));
	}

	const FData::FFileEntry* File = Data->FilesByTag.Find(FString(FileTag));
	if (File == nullptr)
	{
		return FAngelscriptTestSourceResult(MakeCodeError(
			TEXT("UnknownFileTag"),
			TEXT("The requested file Tag is not present in the code database."),
			FileTag,
			VersionTag));
	}
	const FAngelscriptTestSourceCase* SourceCase = File->CasesByVersion.Find(FString(VersionTag));
	if (SourceCase == nullptr)
	{
		return FAngelscriptTestSourceResult(MakeCodeError(
			TEXT("UnknownVersionTag"),
			TEXT("The requested version Tag is not present in the file."),
			FileTag,
			VersionTag));
	}
	return FAngelscriptTestSourceResult(*SourceCase);
}

FAngelscriptTestStatus FAngelscriptTestCode::FindCases(
	FStringView FileTag,
	TConstArrayView<FString> RequiredVersionTopics,
	TArray<FAngelscriptTestSourceCase>& OutCases) const
{
	if (!Data->bActivated)
	{
		return FAngelscriptTestStatus::Failure(MakeCodeError(
			TEXT("NotActivated"),
			TEXT("The code database has not completed activation."),
			FileTag));
	}
	const FData::FFileEntry* File = Data->FilesByTag.Find(FString(FileTag));
	if (File == nullptr)
	{
		return FAngelscriptTestStatus::Failure(MakeCodeError(
			TEXT("UnknownFileTag"),
			TEXT("The requested file Tag is not present in the code database."),
			FileTag));
	}

	TArray<FAngelscriptTestSourceCase> Matches;
	for (const TPair<FString, FAngelscriptTestSourceCase>& Entry : File->CasesByVersion)
	{
		if (HasAllTopics(Entry.Value.GetVersionMeta().Topics, RequiredVersionTopics))
		{
			Matches.Add(Entry.Value);
		}
	}
	Matches.Sort([](const FAngelscriptTestSourceCase& Left, const FAngelscriptTestSourceCase& Right)
	{
		return Left.GetVersionMeta().Tag.Compare(
			Right.GetVersionMeta().Tag,
			ESearchCase::CaseSensitive) < 0;
	});
	OutCases = MoveTemp(Matches);
	return FAngelscriptTestStatus::Success();
}

FAngelscriptTestStatus FAngelscriptTestCode::FindFiles(
	TConstArrayView<FString> RequiredFileTopics,
	TArray<FAngelscriptTestFileMeta>& OutFiles) const
{
	if (!Data->bActivated)
	{
		return FAngelscriptTestStatus::Failure(MakeCodeError(
			TEXT("NotActivated"),
			TEXT("The code database has not completed activation.")));
	}
	if (!Data->RegistrationErrors.IsEmpty())
	{
		return FAngelscriptTestStatus::Failure(Data->RegistrationErrors);
	}

	TArray<FAngelscriptTestFileMeta> Matches;
	for (const TPair<FString, FData::FFileEntry>& Entry : Data->FilesByTag)
	{
		if (Entry.Value.CasesByVersion.IsEmpty())
		{
			continue;
		}
		const FAngelscriptTestFileMeta& FileMeta =
			Entry.Value.CasesByVersion.CreateConstIterator().Value().GetFileMeta();
		if (HasAllTopics(FileMeta.Topics, RequiredFileTopics))
		{
			Matches.Add(FileMeta);
		}
	}
	Matches.Sort([](const FAngelscriptTestFileMeta& Left, const FAngelscriptTestFileMeta& Right)
	{
		return Left.Tag.Compare(Right.Tag, ESearchCase::CaseSensitive) < 0;
	});
	OutFiles = MoveTemp(Matches);
	return FAngelscriptTestStatus::Success();
}

FAngelscriptTestStatus FAngelscriptTestCode::QueryCases(
	const FAngelscriptTestCaseQuery& Query,
	TArray<FAngelscriptTestSourceCase>& OutCases) const
{
	if (!Data->bActivated)
	{
		return FAngelscriptTestStatus::Failure(MakeCodeError(
			TEXT("NotActivated"),
			TEXT("The code database has not completed activation.")));
	}
	if (!Data->RegistrationErrors.IsEmpty())
	{
		return FAngelscriptTestStatus::Failure(Data->RegistrationErrors);
	}

	TArray<FAngelscriptTestSourceCase> Matches;
	for (const TPair<FString, FData::FFileEntry>& FileEntry : Data->FilesByTag)
	{
		if (!Query.FileTagPrefix.IsEmpty()
			&& !FileEntry.Key.StartsWith(Query.FileTagPrefix, ESearchCase::IgnoreCase))
		{
			continue;
		}
		for (const TPair<FString, FAngelscriptTestSourceCase>& CaseEntry : FileEntry.Value.CasesByVersion)
		{
			if (MatchesCaseQuery(CaseEntry.Value, Query))
			{
				Matches.Add(CaseEntry.Value);
			}
		}
	}

	Matches.Sort([](const FAngelscriptTestSourceCase& Left, const FAngelscriptTestSourceCase& Right)
	{
		const int32 FileCmp = Left.GetFileMeta().Tag.Compare(
			Right.GetFileMeta().Tag,
			ESearchCase::CaseSensitive);
		if (FileCmp != 0)
		{
			return FileCmp < 0;
		}
		return Left.GetVersionMeta().Tag.Compare(
			Right.GetVersionMeta().Tag,
			ESearchCase::CaseSensitive) < 0;
	});
	OutCases = MoveTemp(Matches);
	return FAngelscriptTestStatus::Success();
}

namespace
{
	enum class ETopicExprOp : uint8
	{
		Topic,
		Not,
		And,
		Or,
	};

	struct FTopicExprNode
	{
		ETopicExprOp Op = ETopicExprOp::Topic;
		FString TopicName;
		int32 Left = INDEX_NONE;
		int32 Right = INDEX_NONE;
	};

	struct FTopicExprParser
	{
		FStringView Source;
		int32 Pos = 0;
		TArray<FTopicExprNode> Nodes;
		FString Error;

		void SkipWhitespace()
		{
			while (Pos < Source.Len() && FChar::IsWhitespace(Source[Pos]))
			{
				++Pos;
			}
		}

		bool Consume(FStringView Token)
		{
			SkipWhitespace();
			if (Pos + Token.Len() <= Source.Len()
				&& Source.Mid(Pos, Token.Len()).Equals(Token, ESearchCase::CaseSensitive))
			{
				Pos += Token.Len();
				return true;
			}
			return false;
		}

		int32 ParseOr()
		{
			int32 Left = ParseAnd();
			if (Left == INDEX_NONE)
			{
				return INDEX_NONE;
			}
			while (Consume(TEXT("||")))
			{
				const int32 Right = ParseAnd();
				if (Right == INDEX_NONE)
				{
					return INDEX_NONE;
				}
				const int32 Idx = Nodes.Add({ ETopicExprOp::Or, FString(), Left, Right });
				Left = Idx;
			}
			return Left;
		}

		int32 ParseAnd()
		{
			int32 Left = ParseUnary();
			if (Left == INDEX_NONE)
			{
				return INDEX_NONE;
			}
			while (Consume(TEXT("&&")))
			{
				const int32 Right = ParseUnary();
				if (Right == INDEX_NONE)
				{
					return INDEX_NONE;
				}
				const int32 Idx = Nodes.Add({ ETopicExprOp::And, FString(), Left, Right });
				Left = Idx;
			}
			return Left;
		}

		int32 ParseUnary()
		{
			if (Consume(TEXT("!")))
			{
				const int32 Operand = ParseUnary();
				if (Operand == INDEX_NONE)
				{
					return INDEX_NONE;
				}
				return Nodes.Add({ ETopicExprOp::Not, FString(), Operand, INDEX_NONE });
			}
			if (Consume(TEXT("(")))
			{
				const int32 Inner = ParseOr();
				if (Inner == INDEX_NONE)
				{
					return INDEX_NONE;
				}
				if (!Consume(TEXT(")")))
				{
					Error = FString::Printf(TEXT("Expected ')' at position %d in topic expression."), Pos);
					return INDEX_NONE;
				}
				return Inner;
			}

			SkipWhitespace();
			const int32 Start = Pos;
			while (Pos < Source.Len())
			{
				const TCHAR Ch = Source[Pos];
				if (FChar::IsAlnum(Ch) || Ch == TEXT('_') || Ch == TEXT('-') || Ch == TEXT('.') || Ch == TEXT('/'))
				{
					++Pos;
				}
				else
				{
					break;
				}
			}
			if (Pos == Start)
			{
				Error = FString::Printf(TEXT("Expected topic identifier at position %d in topic expression."), Pos);
				return INDEX_NONE;
			}
			return Nodes.Add({ ETopicExprOp::Topic, FString(Source.Mid(Start, Pos - Start)), INDEX_NONE, INDEX_NONE });
		}

		bool Evaluate(int32 NodeIdx, const FAngelscriptTestSourceCase& Case) const
		{
			const FTopicExprNode& Node = Nodes[NodeIdx];
			switch (Node.Op)
			{
			case ETopicExprOp::Topic:
			{
				for (const FString& T : Case.GetFileMeta().Topics)
				{
					if (T.Equals(Node.TopicName, ESearchCase::IgnoreCase))
					{
						return true;
					}
				}
				for (const FString& T : Case.GetVersionMeta().Topics)
				{
					if (T.Equals(Node.TopicName, ESearchCase::IgnoreCase))
					{
						return true;
					}
				}
				return false;
			}
			case ETopicExprOp::Not:
				return !Evaluate(Node.Left, Case);
			case ETopicExprOp::And:
				return Evaluate(Node.Left, Case) && Evaluate(Node.Right, Case);
			case ETopicExprOp::Or:
				return Evaluate(Node.Left, Case) || Evaluate(Node.Right, Case);
			}
			return false;
		}
	};
}

FAngelscriptTestStatus FAngelscriptTestCode::QueryCasesByExpression(
	FStringView Expression,
	TArray<FAngelscriptTestSourceCase>& OutCases,
	FStringView FileTagPrefix) const
{
	if (!Data->bActivated)
	{
		return FAngelscriptTestStatus::Failure(MakeCodeError(
			TEXT("NotActivated"),
			TEXT("The code database has not completed activation.")));
	}
	if (!Data->RegistrationErrors.IsEmpty())
	{
		return FAngelscriptTestStatus::Failure(Data->RegistrationErrors);
	}

	FTopicExprParser Parser{ Expression };
	const int32 RootIdx = Parser.ParseOr();
	if (RootIdx == INDEX_NONE)
	{
		return FAngelscriptTestStatus::Failure(MakeCodeError(
			TEXT("InvalidTopicExpression"),
			Parser.Error.IsEmpty() ? TEXT("Malformed topic expression.") : Parser.Error));
	}
	Parser.SkipWhitespace();
	if (Parser.Pos < Parser.Source.Len())
	{
		return FAngelscriptTestStatus::Failure(MakeCodeError(
			TEXT("InvalidTopicExpression"),
			FString::Printf(TEXT("Unexpected trailing token at position %d in topic expression."), Parser.Pos)));
	}

	TArray<FAngelscriptTestSourceCase> Matches;
	for (const TPair<FString, FData::FFileEntry>& FileEntry : Data->FilesByTag)
	{
		if (!FileTagPrefix.IsEmpty()
			&& !FileEntry.Key.StartsWith(FileTagPrefix, ESearchCase::IgnoreCase))
		{
			continue;
		}
		for (const TPair<FString, FAngelscriptTestSourceCase>& CaseEntry : FileEntry.Value.CasesByVersion)
		{
			if (Parser.Evaluate(RootIdx, CaseEntry.Value))
			{
				Matches.Add(CaseEntry.Value);
			}
		}
	}

	Matches.Sort([](const FAngelscriptTestSourceCase& Left, const FAngelscriptTestSourceCase& Right)
	{
		const int32 FileCmp = Left.GetFileMeta().Tag.Compare(
			Right.GetFileMeta().Tag,
			ESearchCase::CaseSensitive);
		if (FileCmp != 0)
		{
			return FileCmp < 0;
		}
		return Left.GetVersionMeta().Tag.Compare(
			Right.GetVersionMeta().Tag,
			ESearchCase::CaseSensitive) < 0;
	});
	OutCases = MoveTemp(Matches);
	return FAngelscriptTestStatus::Success();
}

FAngelscriptTestStatus FAngelscriptTestCode::GetReloadChain(
	FStringView FileTag,
	FStringView LeafVersionTag,
	TArray<FAngelscriptTestSourceCase>& OutChain) const
{
	if (!Data->bActivated)
	{
		return FAngelscriptTestStatus::Failure(MakeCodeError(
			TEXT("NotActivated"),
			TEXT("The code database has not completed activation."),
			FileTag,
			LeafVersionTag));
	}
	const FData::FFileEntry* File = Data->FilesByTag.Find(FString(FileTag));
	if (File == nullptr)
	{
		return FAngelscriptTestStatus::Failure(MakeCodeError(
			TEXT("UnknownFileTag"),
			TEXT("The requested file Tag is not present in the code database."),
			FileTag,
			LeafVersionTag));
	}

	TArray<FAngelscriptTestSourceCase> Reversed;
	TSet<FString> Visited;
	FString CurrentTag(LeafVersionTag);
	while (!CurrentTag.IsEmpty())
	{
		if (Visited.Contains(CurrentTag))
		{
			return FAngelscriptTestStatus::Failure(MakeCodeError(
				TEXT("ReloadChainCycle"),
				TEXT("Detected a cycle while resolving @parent reload chain."),
				FileTag,
				CurrentTag));
		}
		Visited.Add(CurrentTag);

		const FAngelscriptTestSourceCase* CurrentCase = File->CasesByVersion.Find(CurrentTag);
		if (CurrentCase == nullptr)
		{
			return FAngelscriptTestStatus::Failure(MakeCodeError(
				TEXT("UnknownVersionTag"),
				TEXT("The requested version Tag is not present in the file."),
				FileTag,
				CurrentTag));
		}
		Reversed.Add(*CurrentCase);
		if (CurrentCase->GetVersionMeta().Parent.IsSet())
		{
			CurrentTag = CurrentCase->GetVersionMeta().Parent.GetValue();
		}
		else
		{
			CurrentTag.Reset();
		}
	}

	Algo::Reverse(Reversed);
	OutChain = MoveTemp(Reversed);
	return FAngelscriptTestStatus::Success();
}

bool FAngelscriptTestCode::IsActivated() const
{
	return Data->bActivated;
}

TArray<FAngelscriptTestError> FAngelscriptTestCode::GetRegistrationErrors() const
{
	return Data->RegistrationErrors;
}
}
