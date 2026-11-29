#include "TestHarness.h"

#include "Framework/Catalog/AngelscriptTestCode.h"
#include "Framework/Source/AngelscriptTestCodeBuilder.h"

namespace AngelscriptTest
{
struct FAngelscriptTestCodeDatabaseTestAccess
{
	struct FBatch
	{
		FString OwnerModule;
		TArray<FAngelscriptTestCodeBuildResult> Files;
		TArray<FAngelscriptTestError> Errors;
	};

	static TUniquePtr<FAngelscriptTestCode> CreateDetached()
	{
		return TUniquePtr<FAngelscriptTestCode>(new FAngelscriptTestCode());
	}

	static FAngelscriptTestStatus Admit(
		FAngelscriptTestCode& Code,
		TArray<FBatch> Inputs)
	{
		TArray<FAngelscriptTestCode::FAdmissionBatch> Batches;
		Batches.Reserve(Inputs.Num());
		for (FBatch& Input : Inputs)
		{
			FAngelscriptTestCode::FAdmissionBatch& Batch = Batches.AddDefaulted_GetRef();
			Batch.OwnerModule = MoveTemp(Input.OwnerModule);
			Batch.Files = MoveTemp(Input.Files);
			Batch.Errors = MoveTemp(Input.Errors);
		}
		return Code.AdmitDetachedBatches(MoveTemp(Batches));
	}
};
}

namespace
{
using FAccess = AngelscriptTest::FAngelscriptTestCodeDatabaseTestAccess;

AngelscriptTest::FAngelscriptTestCodeBuildResult BuildFile(
	FString FileTag,
	TArray<FString> FileTopics,
	FString Body = TEXT("0"),
	TArray<FString> VersionTopics = {})
{
	AngelscriptTest::FAngelscriptTestCodeBuilder Builder({
		.Version = TEXT("v1"),
		.Tag = MoveTemp(FileTag),
		.Summary = TEXT("A test file."),
		.Topics = MoveTemp(FileTopics),
	});
	FTCHARToUTF8 Utf8(*Body);
	Builder.AddRoot({
		.Tag = TEXT("root"),
		.Summary = TEXT("The root version."),
		.Topics = MoveTemp(VersionTopics),
	}, AngelscriptTest::FAngelscriptTestSource::FromBytes(MakeArrayView(
		reinterpret_cast<const uint8*>(Utf8.Get()), Utf8.Length())));
	return Builder.Build();
}

AngelscriptTest::FAngelscriptTestCodeBuildResult BuildInvalidFile(FString FileTag)
{
	AngelscriptTest::FAngelscriptTestCodeBuilder Builder({
		.Version = TEXT("v1"),
		.Tag = MoveTemp(FileTag),
		.Summary = TEXT("A test file."),
	});
	Builder.AddRoot({
		.Tag = TEXT("root"),
		.Summary = TEXT(""),
	}, AS_TEST_SOURCE_EXACT("bad"));
	return Builder.Build();
}

FAccess::FBatch MakeBatch(FString Owner, AngelscriptTest::FAngelscriptTestCodeBuildResult File)
{
	FAccess::FBatch Batch;
	Batch.OwnerModule = MoveTemp(Owner);
	Batch.Files.Add(MoveTemp(File));
	return Batch;
}

bool HasErrorCode(
	const TArray<AngelscriptTest::FAngelscriptTestError>& Errors,
	FStringView Code)
{
	return Errors.ContainsByPredicate([Code](const AngelscriptTest::FAngelscriptTestError& Error)
	{
		return Error.Code == Code;
	});
}

bool HasByte(
	const AngelscriptTest::FAngelscriptTestSourceResult& Result,
	uint8 Expected)
{
	if (!Result.IsSuccess())
	{
		return false;
	}
	const auto Source = Result.GetCase()->GetSource();
	return Source.GetBytes().Num() == 1 && Source.GetBytes()[0] == Expected;
}

TArray<FAccess::FBatch> MakeConflictBatches(bool bReverse)
{
	FAccess::FBatch A;
	A.OwnerModule = TEXT("A");
	A.Files.Add(BuildFile(TEXT("Language/Counter"), {TEXT("Shared")}, TEXT("A")));
	A.Files.Add(BuildFile(TEXT("Language/AOnly"), {}, TEXT("a")));

	FAccess::FBatch B;
	B.OwnerModule = TEXT("B");
	B.Files.Add(BuildFile(TEXT("Language/Counter"), {TEXT("Shared")}, TEXT("B")));
	B.Files.Add(BuildFile(TEXT("Language/BOnly"), {}, TEXT("b")));

	FAccess::FBatch C = MakeBatch(
		TEXT("C"), BuildFile(TEXT("Language/Other"), {}, TEXT("C")));
	TArray<FAccess::FBatch> Result;
	if (bReverse)
	{
		Result.Add(MoveTemp(B));
		Result.Add(MoveTemp(A));
	}
	else
	{
		Result.Add(MoveTemp(A));
		Result.Add(MoveTemp(B));
	}
	Result.Add(MoveTemp(C));
	return Result;
}
}

TEST_CASE("AngelscriptCore.FrameworkTests.Database.AtomicIsolation", "[FrameworkTests][Database]")
{
	auto Code = FAccess::CreateDetached();
	FAccess::FBatch A;
	A.OwnerModule = TEXT("A");
	A.Files.Add(BuildFile(TEXT("Language/AValid"), {}, TEXT("a")));
	A.Files.Add(BuildInvalidFile(TEXT("Language/AInvalid")));
	FAccess::FBatch B = MakeBatch(
		TEXT("B"), BuildFile(TEXT("Language/B"), {}, TEXT("b")));
	TArray<FAccess::FBatch> Batches;
	Batches.Add(MoveTemp(A));
	Batches.Add(MoveTemp(B));
	auto Status = FAccess::Admit(*Code, MoveTemp(Batches));

	CHECK_FALSE(Status.IsSuccess());
	CHECK_FALSE(Code->Get(TEXT("Language/AValid"), TEXT("root")).IsSuccess());
	CHECK_FALSE(Code->Get(TEXT("Language/AInvalid"), TEXT("root")).IsSuccess());
	CHECK(HasByte(Code->Get(TEXT("Language/B"), TEXT("root")), 'b'));
}

TEST_CASE("AngelscriptCore.FrameworkTests.Database.SymmetricConflict", "[FrameworkTests][Database]")
{
	for (const bool bReverse : {false, true})
	{
		auto Code = FAccess::CreateDetached();
		auto Status = FAccess::Admit(*Code, MakeConflictBatches(bReverse));
		CHECK_FALSE(Status.IsSuccess());
		CHECK(HasErrorCode(Code->GetRegistrationErrors(), TEXT("FileTagConflict")));
		CHECK_FALSE(Code->Get(TEXT("Language/Counter"), TEXT("root")).IsSuccess());
		CHECK_FALSE(Code->Get(TEXT("Language/AOnly"), TEXT("root")).IsSuccess());
		CHECK_FALSE(Code->Get(TEXT("Language/BOnly"), TEXT("root")).IsSuccess());
		CHECK(HasByte(Code->Get(TEXT("Language/Other"), TEXT("root")), 'C'));
	}
}

TEST_CASE("AngelscriptCore.FrameworkTests.Database.QueryCompleteness", "[FrameworkTests][Database]")
{
	auto Code = FAccess::CreateDetached();
	FAccess::FBatch Unreadable;
	Unreadable.OwnerModule = TEXT("Unreadable");
	Unreadable.Errors.Add({
		.Code = TEXT("UnreadableResource"),
		.Message = TEXT("The provider resource could not be read."),
		.OwnerModule = TEXT("Unreadable"),
	});
	FAccess::FBatch Healthy = MakeBatch(TEXT("Healthy"), BuildFile(
		TEXT("Language/Other"), {TEXT("Language")}, TEXT("O"), {TEXT("Negative"), TEXT("Diagnostics")}));
	TArray<FAccess::FBatch> Batches;
	Batches.Add(MoveTemp(Unreadable));
	Batches.Add(MoveTemp(Healthy));
	FAccess::Admit(*Code, MoveTemp(Batches));

	TArray<AngelscriptTest::FAngelscriptTestFileMeta> Files = {{
		.Version = TEXT("sentinel"),
		.Tag = TEXT("Keep/Me"),
		.Summary = TEXT("Existing output."),
	}};
	auto FileStatus = Code->FindFiles({}, Files);
	CHECK_FALSE(FileStatus.IsSuccess());
	REQUIRE(Files.Num() == 1);
	CHECK(Files[0].Tag == FString(TEXT("Keep/Me")));
	CHECK(HasByte(Code->Get(TEXT("Language/Other"), TEXT("root")), 'O'));

	TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
	auto CaseStatus = Code->FindCases(
		TEXT("Language/Other"), {FString(TEXT("Negative")), FString(TEXT("Diagnostics"))}, Cases);
	CHECK(CaseStatus.IsSuccess());
	CHECK(Cases.Num() == 1);
}

TEST_CASE("AngelscriptCore.FrameworkTests.Database.TopicAndUnknown", "[FrameworkTests][Database]")
{
	auto Code = FAccess::CreateDetached();
	TArray<FAccess::FBatch> Batches;
	Batches.Add(MakeBatch(TEXT("X"), BuildFile(
		TEXT("X"), {TEXT("A"), TEXT("B")}, TEXT("X"))));
	Batches.Add(MakeBatch(TEXT("Y"), BuildFile(
		TEXT("Y"), {TEXT("A")}, TEXT("Y"))));
	REQUIRE(FAccess::Admit(*Code, MoveTemp(Batches)).IsSuccess());

	TArray<AngelscriptTest::FAngelscriptTestFileMeta> Files;
	CHECK(Code->FindFiles({FString(TEXT("A")), FString(TEXT("B"))}, Files).IsSuccess());
	REQUIRE(Files.Num() == 1);
	CHECK(Files[0].Tag == FString(TEXT("X")));

	CHECK(Code->FindFiles({}, Files).IsSuccess());
	REQUIRE(Files.Num() == 2);
	CHECK(Files[0].Tag == FString(TEXT("X")));
	CHECK(Files[1].Tag == FString(TEXT("Y")));

	CHECK(Code->FindFiles({FString(TEXT("Z"))}, Files).IsSuccess());
	CHECK(Files.Num() == 0);
	CHECK_FALSE(Code->Get(TEXT("X"), TEXT("missing")).IsSuccess());
}

TEST_CASE("AngelscriptCore.FrameworkTests.Database.DetachedOwners", "[FrameworkTests][Database]")
{
	TOptional<AngelscriptTest::FAngelscriptTestSourceCase> RetainedCase;
	TOptional<AngelscriptTest::FAngelscriptTestSource> RetainedSource;
	{
		auto Code = FAccess::CreateDetached();
		TArray<FAccess::FBatch> Batches;
		Batches.Add(MakeBatch(TEXT("Owner"), BuildFile(
			TEXT("Language/Detached"), {}, TEXT("D"))));
		FAccess::Admit(*Code, MoveTemp(Batches));
		auto Result = Code->Get(TEXT("Language/Detached"), TEXT("root"));
		REQUIRE(Result.IsSuccess());
		RetainedCase.Emplace(*Result.GetCase());
		RetainedSource.Emplace(Result.GetCase()->GetSource());
	}

	CHECK(RetainedCase->GetFileMeta().Tag == FString(TEXT("Language/Detached")));
	CHECK(RetainedCase->GetVersionMeta().Tag == FString(TEXT("root")));
	RetainedCase.Reset();
	REQUIRE(RetainedSource->GetBytes().Num() > 0);
	CHECK(RetainedSource->GetBytes()[0] == static_cast<uint8>('D'));
}
