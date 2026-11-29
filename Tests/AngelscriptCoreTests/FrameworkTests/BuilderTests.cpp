#include "TestHarness.h"

#include "Framework/Source/AngelscriptTestCodeBuilder.h"
#include "Framework/Source/AngelscriptTestSourceResult.h"

#include <type_traits>

namespace AngelscriptTest
{
struct FAngelscriptTestCodeBuildResultTestAccess
{
	static const TArray<FAngelscriptTestSourceCase>& GetCases(
		const FAngelscriptTestCodeBuildResult& Result)
	{
		return Result.GetCasesForAdmission();
	}

	static FAngelscriptTestSourceResult MakeSourceResult(FAngelscriptTestSourceCase SourceCase)
	{
		return FAngelscriptTestSourceResult(MoveTemp(SourceCase));
	}
};
}

namespace
{
template <typename T>
concept CCanBorrowFileMeta = requires(T&& Value)
{
	Forward<T>(Value).GetFileMeta();
};

template <typename T>
concept CCanBorrowVersionMeta = requires(T&& Value)
{
	Forward<T>(Value).GetVersionMeta();
};

template <typename T>
concept CCanBorrowResultCase = requires(T&& Value)
{
	Forward<T>(Value).GetCase();
};

template <typename T>
concept CCanBorrowResultError = requires(T&& Value)
{
	Forward<T>(Value).GetError();
};

static_assert(CCanBorrowFileMeta<const AngelscriptTest::FAngelscriptTestSourceCase&>);
static_assert(!CCanBorrowFileMeta<AngelscriptTest::FAngelscriptTestSourceCase>);
static_assert(CCanBorrowVersionMeta<const AngelscriptTest::FAngelscriptTestSourceCase&>);
static_assert(!CCanBorrowVersionMeta<AngelscriptTest::FAngelscriptTestSourceCase>);
static_assert(CCanBorrowResultCase<const AngelscriptTest::FAngelscriptTestSourceResult&>);
static_assert(!CCanBorrowResultCase<AngelscriptTest::FAngelscriptTestSourceResult>);
static_assert(CCanBorrowResultError<const AngelscriptTest::FAngelscriptTestSourceResult&>);
static_assert(!CCanBorrowResultError<AngelscriptTest::FAngelscriptTestSourceResult>);

AngelscriptTest::FAngelscriptTestFileMeta MakeFileMeta()
{
	return {
		.Version = TEXT("v1"),
		.Tag = TEXT("Language/Counter"),
		.Summary = TEXT("Counter source variants."),
		.Topics = {TEXT("Language")},
	};
}

AngelscriptTest::FAngelscriptTestVersionMeta MakeVersionMeta(
	FString Tag,
	TOptional<FString> Parent,
	FString Summary = TEXT("A complete source version."))
{
	return {
		.Tag = MoveTemp(Tag),
		.Parent = MoveTemp(Parent),
		.Summary = MoveTemp(Summary),
	};
}

AngelscriptTest::FAngelscriptTestSource MakeBody(uint8 Byte)
{
	return AngelscriptTest::FAngelscriptTestSource::FromBytes(MakeArrayView(&Byte, 1));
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

const AngelscriptTest::FAngelscriptTestSourceCase* FindCase(
	const AngelscriptTest::FAngelscriptTestCodeBuildResult& Result,
	FStringView VersionTag)
{
	return AngelscriptTest::FAngelscriptTestCodeBuildResultTestAccess::GetCases(Result)
		.FindByPredicate([VersionTag](const AngelscriptTest::FAngelscriptTestSourceCase& SourceCase)
		{
			return SourceCase.GetVersionMeta().Tag == VersionTag;
		});
}
}

TEST_CASE("AngelscriptCore.FrameworkTests.Builder.IndependentErrors", "[FrameworkTests][Builder]")
{
	AngelscriptTest::FAngelscriptTestCodeBuilder CodeBuilder(MakeFileMeta());
	CodeBuilder.AddRoot(MakeVersionMeta(TEXT("root"), {}), MakeBody('0'));
	CodeBuilder.AddVersion(MakeVersionMeta(TEXT("x"), FString(TEXT("root"))), MakeBody('1'));
	CodeBuilder.AddVersion(MakeVersionMeta(TEXT("x"), FString(TEXT("root")), TEXT("")), MakeBody('2'));

	auto Result = CodeBuilder.Build();
	CHECK_FALSE(Result.IsSuccess());
	CHECK(HasErrorCode(Result.GetErrors(), TEXT("DuplicateVersionTag")));
	CHECK(HasErrorCode(Result.GetErrors(), TEXT("EmptyVersionSummary")));
	CHECK(Result.GetErrors().Num() == 2);
}

TEST_CASE("AngelscriptCore.FrameworkTests.Builder.GraphAndForwardParent", "[FrameworkTests][Builder]")
{
	AngelscriptTest::FAngelscriptTestCodeBuilder CodeBuilder(MakeFileMeta());
	CodeBuilder.AddVersion(MakeVersionMeta(TEXT("right"), FString(TEXT("left"))), MakeBody('2'));
	CodeBuilder.AddRoot(MakeVersionMeta(TEXT("root"), {}), MakeBody('0'));
	CodeBuilder.AddVersion(MakeVersionMeta(TEXT("left"), FString(TEXT("root"))), MakeBody('1'));

	auto Result = CodeBuilder.Build();
	REQUIRE(Result.IsSuccess());

	for (const TPair<FStringView, uint8>& Expected : {
		TPair<FStringView, uint8>(TEXT("root"), '0'),
		TPair<FStringView, uint8>(TEXT("left"), '1'),
		TPair<FStringView, uint8>(TEXT("right"), '2')})
	{
		const auto* SourceCase = FindCase(Result, Expected.Key);
		REQUIRE(SourceCase != nullptr);
		const auto Source = SourceCase->GetSource();
		REQUIRE(Source.GetBytes().Num() == 1);
		CHECK(Source.GetBytes()[0] == Expected.Value);
	}

	AngelscriptTest::FAngelscriptTestCodeBuilder CycleBuilder(MakeFileMeta());
	CycleBuilder.AddRoot(MakeVersionMeta(TEXT("root"), {}), MakeBody('0'));
	CycleBuilder.AddVersion(MakeVersionMeta(TEXT("x"), FString(TEXT("y"))), MakeBody('1'));
	CycleBuilder.AddVersion(MakeVersionMeta(TEXT("y"), FString(TEXT("x"))), MakeBody('2'));
	auto CycleResult = CycleBuilder.Build();
	CHECK_FALSE(CycleResult.IsSuccess());
	CHECK(HasErrorCode(CycleResult.GetErrors(), TEXT("VersionCycle")));
}

TEST_CASE("AngelscriptCore.FrameworkTests.Builder.CaseLifetime", "[FrameworkTests][Builder]")
{
	TOptional<AngelscriptTest::FAngelscriptTestSourceCase> RetainedCase;
	TOptional<AngelscriptTest::FAngelscriptTestSource> RetainedSource;
	{
		AngelscriptTest::FAngelscriptTestCodeBuilder CodeBuilder(MakeFileMeta());
		CodeBuilder.AddRoot(MakeVersionMeta(TEXT("root"), {}), MakeBody('0'));
		CodeBuilder.AddVersion(MakeVersionMeta(TEXT("sibling"), FString(TEXT("root"))), MakeBody('1'));
		auto BuildResult = CodeBuilder.Build();
		REQUIRE(BuildResult.IsSuccess());

		const auto* RootCase = FindCase(BuildResult, TEXT("root"));
		REQUIRE(RootCase != nullptr);

		auto LookupResult = AngelscriptTest::FAngelscriptTestCodeBuildResultTestAccess::
			MakeSourceResult(*RootCase);
		REQUIRE(LookupResult.IsSuccess());
		RetainedCase.Emplace(*LookupResult.GetCase());
		RetainedSource.Emplace(RetainedCase->GetSource());
	}

	CHECK(RetainedCase->GetFileMeta().Tag == FString(TEXT("Language/Counter")));
	CHECK(RetainedCase->GetVersionMeta().Tag == FString(TEXT("root")));
	RetainedCase.Reset();
	REQUIRE(RetainedSource->GetBytes().Num() == 1);
	CHECK(RetainedSource->GetBytes()[0] == static_cast<uint8>('0'));
}

TEST_CASE("AngelscriptCore.FrameworkTests.Builder.BrokenASAndConsumedBuilder", "[FrameworkTests][Builder]")
{
	AngelscriptTest::FAngelscriptTestCodeBuilder CodeBuilder(MakeFileMeta());
	CodeBuilder.AddRoot(
		MakeVersionMeta(TEXT("root"), {}),
		AS_TEST_SOURCE_EXACT("int X=Missing;"));

	auto First = CodeBuilder.Build();
	CHECK(First.IsSuccess());
	auto Second = CodeBuilder.Build();
	CHECK_FALSE(Second.IsSuccess());
	CHECK(HasErrorCode(Second.GetErrors(), TEXT("BuilderConsumed")));
}

TEST_CASE("AngelscriptCore.FrameworkTests.Builder.BorrowedAccessorBoundary", "[FrameworkTests][Builder]")
{
	CHECK(std::is_copy_constructible_v<AngelscriptTest::FAngelscriptTestSourceCase>);
	CHECK(CCanBorrowFileMeta<const AngelscriptTest::FAngelscriptTestSourceCase&>);
	CHECK_FALSE(CCanBorrowFileMeta<AngelscriptTest::FAngelscriptTestSourceCase>);
	CHECK_FALSE(CCanBorrowResultCase<AngelscriptTest::FAngelscriptTestSourceResult>);
}

TEST_CASE("AngelscriptCore.FrameworkTests.Builder.ValidDescriptorBecomesImmutableSource", "[FrameworkTests][Builder]")
{
	const uint8 CleanBytes[] = {0x61, 0xce, 0xb2, 0x62};
	AngelscriptTest::FAngelscriptTestSourceDescriptor Descriptor;
	Descriptor.AuthoredPath = TEXT("Language/Counter.as");
	Descriptor.AuthoredLine = 12;
	Descriptor.AuthoredEnd = 50;
	Descriptor.Annotations.Points.Add({TEXT("beta"), 1});
	Descriptor.Annotations.Breakpoints.Add({TEXT("tail"), 3});
	Descriptor.Annotations.Ranges.Add({TEXT("beta"), 1, 3});
	Descriptor.OriginSpans.Add({0, 10, 1});
	Descriptor.OriginSpans.Add({1, 20, 2});
	Descriptor.OriginSpans.Add({3, 40, 1});

	AngelscriptTest::FAngelscriptTestCodeBuilder CodeBuilder(MakeFileMeta());
	CodeBuilder.AddRoot(
		MakeVersionMeta(TEXT("root"), {}),
		AngelscriptTest::FAngelscriptTestSource::FromBytes(MakeArrayView(CleanBytes)),
		Descriptor);

	auto Result = CodeBuilder.Build();
	REQUIRE(Result.IsSuccess());

	const auto* Root = FindCase(Result, TEXT("root"));
	REQUIRE(Root != nullptr);

	const auto Source = Root->GetSource();
	CHECK(Source.GetBytes().Num() == 4);
	REQUIRE(Source.GetAnnotations().GetPoint(TEXT("beta")) != nullptr);
	CHECK(*Source.GetAnnotations().GetPoint(TEXT("beta")) == 1);
	REQUIRE(Source.GetAnnotations().GetBreakpoint(TEXT("tail")) != nullptr);
	CHECK(*Source.GetAnnotations().GetBreakpoint(TEXT("tail")) == 3);
	REQUIRE(Source.GetAnnotations().GetRange(TEXT("beta")) != nullptr);
	CHECK(Source.GetAnnotations().GetRange(TEXT("beta"))->Begin == 1);
	CHECK(Source.GetAnnotations().GetRange(TEXT("beta"))->End == 3);
	CHECK(FString(Source.GetOriginMap().GetHostFile()) == FString(TEXT("Language/Counter.as")));
	CHECK(Source.GetOriginMap().GetHostLine() == 12);
	CHECK(Source.GetOriginMap().MapToOriginalByteOffset(0) == 10);
	CHECK(Source.GetOriginMap().MapToOriginalByteOffset(1) == 20);
	CHECK(Source.GetOriginMap().MapToOriginalByteOffset(2) == 21);
	CHECK(Source.GetOriginMap().MapToOriginalByteOffset(3) == 40);
	CHECK(Source.GetOriginMap().MapToOriginalByteOffset(4) == 50);
}

TEST_CASE("AngelscriptCore.FrameworkTests.Builder.TemporaryDescriptorLifetimeEndsSafely", "[FrameworkTests][Builder]")
{
	TOptional<AngelscriptTest::FAngelscriptTestSourceCase> RetainedCase;
	{
		AngelscriptTest::FAngelscriptTestSourceDescriptor Descriptor;
		Descriptor.AuthoredPath = TEXT("Language/Temp.as");
		Descriptor.AuthoredLine = 3;
		Descriptor.AuthoredEnd = 2;
		Descriptor.Annotations.Points.Add({TEXT("end"), 1});
		Descriptor.OriginSpans.Add({0, 0, 1});

		const uint8 CleanByte = static_cast<uint8>('x');
		AngelscriptTest::FAngelscriptTestCodeBuilder CodeBuilder(MakeFileMeta());
		CodeBuilder.AddRoot(
			MakeVersionMeta(TEXT("root"), {}),
			AngelscriptTest::FAngelscriptTestSource::FromBytes(MakeArrayView(&CleanByte, 1)),
			Descriptor);
		auto Result = CodeBuilder.Build();
		REQUIRE(Result.IsSuccess());
		const auto* RootCase = FindCase(Result, TEXT("root"));
		REQUIRE(RootCase != nullptr);
		RetainedCase.Emplace(*RootCase);
	}

	const auto Source = RetainedCase->GetSource();
	CHECK(FString(Source.GetOriginMap().GetHostFile()) == FString(TEXT("Language/Temp.as")));
	CHECK(Source.GetOriginMap().GetHostLine() == 3);
	REQUIRE(Source.GetAnnotations().GetPoint(TEXT("end")) != nullptr);
	CHECK(*Source.GetAnnotations().GetPoint(TEXT("end")) == 1);
	CHECK(Source.GetOriginMap().MapToOriginalByteOffset(0) == 0);
	CHECK(Source.GetOriginMap().MapToOriginalByteOffset(1) == 2);
}

TEST_CASE("AngelscriptCore.FrameworkTests.Builder.IndependentDescriptorErrorsAccumulate", "[FrameworkTests][Builder]")
{
	const uint8 CleanBytes[] = {0x61, 0x62};
	AngelscriptTest::FAngelscriptTestSourceDescriptor Descriptor;
	Descriptor.AuthoredEnd = 2;
	Descriptor.Annotations.Points.Add({TEXT("beyond"), 3});
	Descriptor.OriginSpans.Add({0, 0, 1});

	AngelscriptTest::FAngelscriptTestCodeBuilder CodeBuilder(MakeFileMeta());
	CodeBuilder.AddRoot(
		MakeVersionMeta(TEXT("root"), {}),
		AngelscriptTest::FAngelscriptTestSource::FromBytes(MakeArrayView(CleanBytes)),
		Descriptor);

	auto Result = CodeBuilder.Build();
	CHECK_FALSE(Result.IsSuccess());
	CHECK(HasErrorCode(Result.GetErrors(), TEXT("InvalidAnnotationOffset")));
	CHECK(HasErrorCode(Result.GetErrors(), TEXT("IncompleteOriginCoverage")));
}

TEST_CASE("AngelscriptCore.FrameworkTests.Builder.RangeAndSpanBoundariesRejectAmbiguity", "[FrameworkTests][Builder]")
{
	const uint8 CleanBytes[] = {0x61, 0x62};
	const auto Clean = AngelscriptTest::FAngelscriptTestSource::FromBytes(MakeArrayView(CleanBytes));

	{
		AngelscriptTest::FAngelscriptTestSourceDescriptor Descriptor;
		Descriptor.AuthoredEnd = 2;
		Descriptor.Annotations.Ranges.Add({TEXT("bad"), 2, 1});
		Descriptor.OriginSpans.Add({0, 0, 2});
		AngelscriptTest::FAngelscriptTestCodeBuilder CodeBuilder(MakeFileMeta());
		CodeBuilder.AddRoot(MakeVersionMeta(TEXT("root"), {}), Clean, Descriptor);
		auto Result = CodeBuilder.Build();
		CHECK_FALSE(Result.IsSuccess());
		CHECK(HasErrorCode(Result.GetErrors(), TEXT("InvalidSourceRange")));
	}
	{
		AngelscriptTest::FAngelscriptTestSourceDescriptor Descriptor;
		Descriptor.AuthoredEnd = 2;
		Descriptor.Annotations.Ranges.Add({TEXT("bad"), 0, 3});
		Descriptor.OriginSpans.Add({0, 0, 2});
		AngelscriptTest::FAngelscriptTestCodeBuilder CodeBuilder(MakeFileMeta());
		CodeBuilder.AddRoot(MakeVersionMeta(TEXT("root"), {}), Clean, Descriptor);
		auto Result = CodeBuilder.Build();
		CHECK_FALSE(Result.IsSuccess());
		CHECK(HasErrorCode(Result.GetErrors(), TEXT("InvalidSourceRange")));
	}
	{
		AngelscriptTest::FAngelscriptTestSourceDescriptor Descriptor;
		Descriptor.AuthoredEnd = 2;
		Descriptor.OriginSpans.Add({0, 0, 0});
		AngelscriptTest::FAngelscriptTestCodeBuilder CodeBuilder(MakeFileMeta());
		CodeBuilder.AddRoot(MakeVersionMeta(TEXT("root"), {}), Clean, Descriptor);
		auto Result = CodeBuilder.Build();
		CHECK_FALSE(Result.IsSuccess());
		CHECK(HasErrorCode(Result.GetErrors(), TEXT("InvalidOriginSpan")));
	}
	{
		AngelscriptTest::FAngelscriptTestSourceDescriptor Descriptor;
		Descriptor.AuthoredEnd = 1;
		Descriptor.OriginSpans.Add({0, 0, 2});
		AngelscriptTest::FAngelscriptTestCodeBuilder CodeBuilder(MakeFileMeta());
		CodeBuilder.AddRoot(MakeVersionMeta(TEXT("root"), {}), Clean, Descriptor);
		auto Result = CodeBuilder.Build();
		CHECK_FALSE(Result.IsSuccess());
		CHECK(HasErrorCode(Result.GetErrors(), TEXT("InvalidAuthoredEnd")));
	}
}

TEST_CASE("AngelscriptCore.FrameworkTests.Builder.ExistingTwoArgumentAddRootRemainsValid", "[FrameworkTests][Builder]")
{
	AngelscriptTest::FAngelscriptTestCodeBuilder CodeBuilder(MakeFileMeta());
	CodeBuilder.AddRoot(MakeVersionMeta(TEXT("root"), {}), AS_TEST_SOURCE_EXACT("ok"));
	auto Result = CodeBuilder.Build();
	REQUIRE(Result.IsSuccess());
	const auto* Root = FindCase(Result, TEXT("root"));
	REQUIRE(Root != nullptr);
	const auto Source = Root->GetSource();
	CHECK(Source.GetAnnotations().Num() == 0);
	CHECK(Source.GetBytes().Num() == 2);
}

TEST_CASE("AngelscriptCore.FrameworkTests.Builder.InvalidAngelScriptRemainsValidSource", "[FrameworkTests][Builder]")
{
	AngelscriptTest::FAngelscriptTestSourceDescriptor Descriptor;
	Descriptor.AuthoredEnd = 14;
	Descriptor.OriginSpans.Add({0, 0, 14});
	AngelscriptTest::FAngelscriptTestCodeBuilder CodeBuilder(MakeFileMeta());
	CodeBuilder.AddRoot(
		MakeVersionMeta(TEXT("root"), {}),
		AS_TEST_SOURCE_EXACT("int X=Missing;"),
		Descriptor);
	auto Result = CodeBuilder.Build();
	CHECK(Result.IsSuccess());
}

TEST_CASE("AngelscriptCore.FrameworkTests.Builder.AddVersionWithoutParentSucceeds", "[FrameworkTests][Builder]")
{
	AngelscriptTest::FAngelscriptTestCodeBuilder CodeBuilder(MakeFileMeta());
	CodeBuilder.AddVersion(MakeVersionMeta(TEXT("alpha"), {}), MakeBody('A'));
	CodeBuilder.AddVersion(MakeVersionMeta(TEXT("beta"), {}), MakeBody('B'));

	auto Result = CodeBuilder.Build();
	CHECK(Result.IsSuccess());
	CHECK_FALSE(HasErrorCode(Result.GetErrors(), TEXT("VersionParentRequired")));
	CHECK_FALSE(HasErrorCode(Result.GetErrors(), TEXT("MissingRoot")));
	REQUIRE(Result.IsSuccess());

	const auto* Alpha = FindCase(Result, TEXT("alpha"));
	const auto* Beta = FindCase(Result, TEXT("beta"));
	REQUIRE(Alpha != nullptr);
	REQUIRE(Beta != nullptr);
	CHECK_FALSE(Alpha->GetVersionMeta().Parent.IsSet());
	CHECK_FALSE(Beta->GetVersionMeta().Parent.IsSet());
}

TEST_CASE("AngelscriptCore.FrameworkTests.Builder.RootTagHasNoPrivilege", "[FrameworkTests][Builder]")
{
	AngelscriptTest::FAngelscriptTestCodeBuilder CodeBuilder(MakeFileMeta());
	CodeBuilder.AddVersion(MakeVersionMeta(TEXT("root"), {}), MakeBody('R'));
	CodeBuilder.AddVersion(MakeVersionMeta(TEXT("other"), {}), MakeBody('O'));

	auto Result = CodeBuilder.Build();
	CHECK(Result.IsSuccess());
	CHECK_FALSE(HasErrorCode(Result.GetErrors(), TEXT("RootMustUseAddRoot")));
	CHECK_FALSE(HasErrorCode(Result.GetErrors(), TEXT("VersionParentRequired")));
	REQUIRE(Result.IsSuccess());

	const auto* Root = FindCase(Result, TEXT("root"));
	const auto* Other = FindCase(Result, TEXT("other"));
	REQUIRE(Root != nullptr);
	REQUIRE(Other != nullptr);
	CHECK_FALSE(Root->GetVersionMeta().Parent.IsSet());
	CHECK_FALSE(Other->GetVersionMeta().Parent.IsSet());
}
