#include "TestHarness.h"

#include "Framework/Source/AngelscriptTestSource.h"
#include "Framework/Source/AngelscriptTestSourceParseResult.h"
#include "Framework/Source/AngelscriptTestSourceParser.h"

#include "HAL/PlatformProcess.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace AngelscriptTest
{
struct FAngelscriptTestCodeBuildResultParserTestAccess
{
	static const TArray<FAngelscriptTestSourceCase>& GetCases(
		const FAngelscriptTestCodeBuildResult& Result)
	{
		return Result.GetCasesForAdmission();
	}
};
}

namespace
{
TConstArrayView<uint8> AsBytes(const ANSICHAR* Text)
{
	return MakeArrayView(
		reinterpret_cast<const uint8*>(Text),
		FCStringAnsi::Strlen(Text));
}

bool BytesEqual(TConstArrayView<uint8> Actual, TConstArrayView<uint8> Expected)
{
	return Actual.Num() == Expected.Num()
		&& (Actual.IsEmpty() || FMemory::Memcmp(Actual.GetData(), Expected.GetData(), Actual.Num()) == 0);
}

bool BytesEqual(TConstArrayView<uint8> Actual, const ANSICHAR* Expected)
{
	return BytesEqual(Actual, AsBytes(Expected));
}

const AngelscriptTest::FAngelscriptTestSourceCase* FindCase(
	const AngelscriptTest::FAngelscriptTestCodeBuildResult& Result,
	FStringView VersionTag)
{
	return AngelscriptTest::FAngelscriptTestCodeBuildResultParserTestAccess::GetCases(Result)
		.FindByPredicate([VersionTag](const AngelscriptTest::FAngelscriptTestSourceCase& SourceCase)
		{
			return SourceCase.GetVersionMeta().Tag == VersionTag;
		});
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

const AngelscriptTest::FAngelscriptTestError* FindError(
	const TArray<AngelscriptTest::FAngelscriptTestError>& Errors,
	FStringView Code)
{
	return Errors.FindByPredicate([Code](const AngelscriptTest::FAngelscriptTestError& Error)
	{
		return Error.Code == Code;
	});
}

FString ConformancePath(const TCHAR* FileName)
{
	const FString FromSourceFile = FPaths::ConvertRelativePathToFull(FPaths::Combine(
		FPaths::GetPath(FString(ANSI_TO_TCHAR(__FILE__))),
		TEXT("../../Tools/TestCodeGen/tests/fixtures/conformance"),
		FileName));
	if (FPaths::FileExists(FromSourceFile))
	{
		return FromSourceFile;
	}
	const FString FromBaseThreeUp = FPaths::ConvertRelativePathToFull(FPaths::Combine(
		FPlatformProcess::BaseDir(),
		TEXT("../../../Plugins/Angelscript/Tests/Tools/TestCodeGen/tests/fixtures/conformance"),
		FileName));
	if (FPaths::FileExists(FromBaseThreeUp))
	{
		return FromBaseThreeUp;
	}
	const FString FromBaseTwoUp = FPaths::ConvertRelativePathToFull(FPaths::Combine(
		FPlatformProcess::BaseDir(),
		TEXT("../../Plugins/Angelscript/Tests/Tools/TestCodeGen/tests/fixtures/conformance"),
		FileName));
	if (FPaths::FileExists(FromBaseTwoUp))
	{
		return FromBaseTwoUp;
	}
	return FPaths::ConvertRelativePathToFull(
		FPaths::ProjectDir()
		/ TEXT("Plugins/Angelscript/Tests/Tools/TestCodeGen/tests/fixtures/conformance")
		/ FileName);
}

bool LoadConformanceBytes(const TCHAR* FileName, TArray<uint8>& OutBytes)
{
	if (!FFileHelper::LoadFileToArray(OutBytes, *ConformancePath(FileName)))
	{
		return false;
	}
	if (OutBytes.Num() > 0 && OutBytes.Last() == 0)
	{
		OutBytes.Pop(EAllowShrinking::No);
	}
	return true;
}

bool OriginMapEquals(
	const AngelscriptTest::FAngelscriptTestSource& Source,
	TConstArrayView<int32> Expected)
{
	if (Source.GetBytes().Num() + 1 != Expected.Num())
	{
		return false;
	}
	for (int32 Offset = 0; Offset < Expected.Num(); ++Offset)
	{
		if (Source.GetOriginMap().MapToOriginalByteOffset(Offset) != Expected[Offset])
		{
			return false;
		}
	}
	return true;
}
}

TEST_CASE("AngelscriptCore.FrameworkTests.Parser.FullContainer", "[FrameworkTests][Parser]")
{
	const ANSICHAR* Container =
		"/**\n"
		" * @version v1\n"
		" * @summary Counter source variants.\n"
		" * @topic Language\n"
		" */\n"
		"/**\n"
		" * @version add-step\n"
		" * @parent root\n"
		" * @summary Add a step.\n"
		" * @topic Fields\n"
		" */\n"
		"class Counter { int Step = 1; }\n"
		"/** @end */\n"
		"/**\n"
		" * @version root\n"
		" * @summary Define the initial counter.\n"
		" */\n"
		"class Counter { int Value = 0; }\n"
		"/** @end */\n";

	auto Result = AngelscriptTest::FAngelscriptTestSourceParser::Parse(
		TEXT("Language/Counter"), AsBytes(Container));
	REQUIRE(Result.IsSuccess());

	const auto& Cases = AngelscriptTest::FAngelscriptTestCodeBuildResultParserTestAccess::GetCases(Result);
	CHECK(Cases.Num() == 2);
	CHECK(FindCase(Result, TEXT("v1")) == nullptr);
	const auto* Root = FindCase(Result, TEXT("root"));
	const auto* Child = FindCase(Result, TEXT("add-step"));
	REQUIRE(Root != nullptr);
	REQUIRE(Child != nullptr);
	CHECK(Root->GetFileMeta().Version == FString(TEXT("v1")));
	CHECK(Root->GetFileMeta().Tag == FString(TEXT("Language/Counter")));
	CHECK(Root->GetFileMeta().Summary == FString(TEXT("Counter source variants.")));
	CHECK(Root->GetVersionMeta().Summary == FString(TEXT("Define the initial counter.")));
	CHECK(Child->GetVersionMeta().Parent.GetValue() == FString(TEXT("root")));
	const auto RootSource = Root->GetSource();
	const auto ChildSource = Child->GetSource();
	CHECK(BytesEqual(RootSource.GetBytes(), "class Counter { int Value = 0; }\n"));
	CHECK(BytesEqual(ChildSource.GetBytes(), "class Counter { int Step = 1; }\n"));
}

TEST_CASE("AngelscriptCore.FrameworkTests.Parser.BytePositions", "[FrameworkTests][Parser]")
{
	const auto PointInput = AngelscriptTest::FAngelscriptTestSource::FromBytes(
		AsBytes("\xC3\xA9" "/** @point p */x"));
	auto PointResult = AngelscriptTest::FAngelscriptTestAnnotations::Parse(PointInput);
	CHECK(PointResult.IsSuccess());
	if (PointResult.IsSuccess())
	{
		const auto* Point = PointResult.GetSource()->GetAnnotations().GetPoint(TEXT("p"));
		CHECK(Point != nullptr);
		CHECK((Point != nullptr ? *Point : INDEX_NONE) == 2);
		CHECK(BytesEqual(PointResult.GetSource()->GetBytes(), "\xC3\xA9" "x"));
		CHECK(PointResult.GetSource()->GetOriginMap().MapToOriginalByteOffset(2) > 2);
	}

	const auto RangeInput = AngelscriptTest::FAngelscriptTestSource::FromBytes(
		AsBytes("a/** @range-begin r */bc/** @range-end r */d"));
	auto RangeResult = AngelscriptTest::FAngelscriptTestAnnotations::Parse(RangeInput);
	CHECK(RangeResult.IsSuccess());
	if (RangeResult.IsSuccess())
	{
		const auto* Range = RangeResult.GetSource()->GetAnnotations().GetRange(TEXT("r"));
		CHECK(Range != nullptr);
		CHECK((Range != nullptr ? Range->Begin : INDEX_NONE) == 1);
		CHECK((Range != nullptr ? Range->End : INDEX_NONE) == 3);
		CHECK(BytesEqual(RangeResult.GetSource()->GetBytes(), "abcd"));
	}

	auto BreakpointResult = AngelscriptTest::FAngelscriptTestAnnotations::Parse(
		AngelscriptTest::FAngelscriptTestSource::FromBytes(AsBytes("/** @breakpoint stop */x")));
	CHECK(BreakpointResult.IsSuccess());
	if (BreakpointResult.IsSuccess())
	{
		const auto* Breakpoint = BreakpointResult.GetSource()->GetAnnotations().GetBreakpoint(TEXT("stop"));
		CHECK(Breakpoint != nullptr);
		CHECK((Breakpoint != nullptr ? *Breakpoint : INDEX_NONE) == 0);
	}
}

TEST_CASE("AngelscriptCore.FrameworkTests.Parser.EscapeAndMalformedMarkers", "[FrameworkTests][Parser]")
{
	auto Escaped = AngelscriptTest::FAngelscriptTestAnnotations::Parse(
		AngelscriptTest::FAngelscriptTestSource::FromBytes(AsBytes("/** @@point p */")));
	CHECK(Escaped.IsSuccess());
	if (Escaped.IsSuccess())
	{
		CHECK(BytesEqual(Escaped.GetSource()->GetBytes(), "/** @point p */"));
		CHECK(Escaped.GetSource()->GetAnnotations().Num() == 0);
	}

	struct FBadMarker
	{
		const ANSICHAR* Text;
		const TCHAR* ErrorCode;
	};
	for (const FBadMarker& Bad : {
		FBadMarker{"/** @point p *//** @point p */", TEXT("DuplicatePoint")},
		FBadMarker{"/** @range-begin r */", TEXT("MissingRangeEnd")},
		FBadMarker{"/** @range-begin a *//** @range-begin b *//** @range-end a *//** @range-end b */", TEXT("CrossingRange")},
		FBadMarker{"/** @cursor p */", TEXT("UnknownAnnotationDirective")}})
	{
		auto Result = AngelscriptTest::FAngelscriptTestAnnotations::Parse(
			AngelscriptTest::FAngelscriptTestSource::FromBytes(AsBytes(Bad.Text)));
		CHECK_FALSE(Result.IsSuccess());
		CHECK(Result.GetSource() == nullptr);
		CHECK(HasErrorCode(Result.GetErrors(), Bad.ErrorCode));
	}
}

TEST_CASE("AngelscriptCore.FrameworkTests.Parser.EmptyAndLineEndings", "[FrameworkTests][Parser]")
{
	const ANSICHAR* EmptyContainer =
		"/**\n * @version v1\n * @summary Empty source.\n */\n"
		"/**\n * @version root\n * @summary Empty root.\n */\n"
		"/** @end */\n";
	auto Empty = AngelscriptTest::FAngelscriptTestSourceParser::Parse(
		TEXT("Language/Empty"), AsBytes(EmptyContainer));
	CHECK(Empty.IsSuccess());
	if (Empty.IsSuccess())
	{
		const auto* Root = FindCase(Empty, TEXT("root"));
		REQUIRE(Root != nullptr);
		const auto Source = Root->GetSource();
		CHECK(Source.GetBytes().Num() == 0);
	}

	TArray<uint8> CrLf = {0xef, 0xbb, 0xbf};
	const ANSICHAR* CrLfText =
		"/**\r\n * @version v1\r\n * @summary CRLF source.\r\n */\r\n"
		"/**\r\n * @version root\r\n * @summary Root.\r\n */\r\n"
		"a\r\nb\r\n/** @end */\r\n";
	CrLf.Append(AsBytes(CrLfText).GetData(), AsBytes(CrLfText).Num());
	auto Normalized = AngelscriptTest::FAngelscriptTestSourceParser::Parse(
		TEXT("Language/CrLf"), CrLf);
	CHECK(Normalized.IsSuccess());
	if (Normalized.IsSuccess())
	{
		const auto* Root = FindCase(Normalized, TEXT("root"));
		REQUIRE(Root != nullptr);
		const auto Source = Root->GetSource();
		CHECK(BytesEqual(Source.GetBytes(), "a\nb\n"));
		CHECK(FString(Source.GetOriginMap().GetHostFile()) == FString(TEXT("Language/CrLf.as")));
		CHECK(Source.GetOriginMap().GetHostLine() == 9);
		CHECK((Source.GetOriginMap().MapToOriginalByteOffset(2)
			- Source.GetOriginMap().MapToOriginalByteOffset(1)) == 2);
	}

	TArray<uint8> Invalid = { '/', '*', '*', '\n', ' ', '*', ' ', '@', 'v', 'e', 'r', 's', 'i', 'o', 'n', ' ', 'v', '1', '\n',
		' ', '*', ' ', '@', 's', 'u', 'm', 'm', 'a', 'r', 'y', ' ', 0xff, '\n', ' ', '*', '/', '\n' };
	auto InvalidResult = AngelscriptTest::FAngelscriptTestSourceParser::Parse(
		TEXT("Language/Invalid"), Invalid);
	CHECK_FALSE(InvalidResult.IsSuccess());
	CHECK(HasErrorCode(InvalidResult.GetErrors(), TEXT("InvalidUtf8")));
}

TEST_CASE("AngelscriptCore.FrameworkTests.Parser.InlineParity", "[FrameworkTests][Parser]")
{
	const int32 InlineLine = __builtin_LINE() + 1;
	auto Inline = AngelscriptTest::FAngelscriptTestAnnotations::Parse(AS_TEST_SOURCE_EXACT(
		"\xC3\xA9" "/** @point p */x\n"));
	const ANSICHAR* Container =
		"/**\n * @version v1\n * @summary Parity.\n */\n"
		"/**\n * @version root\n * @summary Root.\n */\n"
		"\xC3\xA9" "/** @point p */x\n"
		"/** @end */\n";
	auto Parsed = AngelscriptTest::FAngelscriptTestSourceParser::Parse(
		TEXT("Language/Parity"), AsBytes(Container));

	REQUIRE(Inline.IsSuccess());
	REQUIRE(Parsed.IsSuccess());
	const auto* ParsedRoot = FindCase(Parsed, TEXT("root"));
	REQUIRE(ParsedRoot != nullptr);
	const auto ParsedSource = ParsedRoot->GetSource();
	CHECK(BytesEqual(Inline.GetSource()->GetBytes(), ParsedSource.GetBytes()));
	REQUIRE(Inline.GetSource()->GetAnnotations().GetPoint(TEXT("p")) != nullptr);
	REQUIRE(ParsedSource.GetAnnotations().GetPoint(TEXT("p")) != nullptr);
	CHECK(*ParsedSource.GetAnnotations().GetPoint(TEXT("p"))
		== *Inline.GetSource()->GetAnnotations().GetPoint(TEXT("p")));
	CHECK(Inline.GetSource()->GetOriginMap().GetHostLine() == InlineLine);
	CHECK(Inline.GetSource()->GetOriginMap().GetHostFile()
		!= ParsedSource.GetOriginMap().GetHostFile());
}

TEST_CASE("AngelscriptCore.FrameworkTests.Parser.ConformancePositive", "[FrameworkTests][Parser]")
{
	TArray<uint8> BomCrLf;
	REQUIRE(LoadConformanceBytes(TEXT("bom-crlf.as"), BomCrLf));
	auto BomResult = AngelscriptTest::FAngelscriptTestSourceParser::Parse(
		TEXT("conformance/bom-crlf"), BomCrLf);
	CHECK(BomResult.IsSuccess());
	const auto* BomRoot = FindCase(BomResult, TEXT("root"));
	REQUIRE(BomRoot != nullptr);
	{
		CHECK(BomRoot->GetFileMeta().Version == FString(TEXT("v1")));
		CHECK(BomRoot->GetFileMeta().Tag == FString(TEXT("conformance/bom-crlf")));
		CHECK(BomRoot->GetFileMeta().Summary == FString(TEXT("BOM and CRLF container.")));
		CHECK(BomRoot->GetVersionMeta().Summary == FString(TEXT("Root body.")));
		const auto Source = BomRoot->GetSource();
		CHECK(BytesEqual(Source.GetBytes(), "int X = 1;\n"));
		CHECK(Source.GetOriginMap().GetHostLine() == 9);
		constexpr int32 BomMap[] = {118, 119, 120, 121, 122, 123, 124, 125, 126, 127, 128, 130};
		CHECK(OriginMapEquals(Source, BomMap));
	}

	TArray<uint8> Unicode;
	REQUIRE(LoadConformanceBytes(TEXT("unicode.as"), Unicode));
	auto UnicodeResult = AngelscriptTest::FAngelscriptTestSourceParser::Parse(
		TEXT("conformance/unicode"), Unicode);
	CHECK(UnicodeResult.IsSuccess());
	const auto* UnicodeRoot = FindCase(UnicodeResult, TEXT("root"));
	REQUIRE(UnicodeRoot != nullptr);
	{
		const auto Source = UnicodeRoot->GetSource();
		const TConstArrayView<uint8> Bytes = Source.GetBytes();
		REQUIRE(Bytes.Num() == 19);
		CHECK(static_cast<int32>(Bytes[12]) == 0xce);
		CHECK(static_cast<int32>(Bytes[13]) == 0xb1);
		CHECK(static_cast<int32>(Bytes[14]) == 0xce);
		CHECK(static_cast<int32>(Bytes[15]) == 0xb2);
		const int32* AfterAlpha = Source.GetAnnotations().GetPoint(TEXT("after-alpha"));
		CHECK(AfterAlpha != nullptr);
		CHECK((AfterAlpha != nullptr ? *AfterAlpha : INDEX_NONE) == 14);
		CHECK(Source.GetOriginMap().MapToOriginalByteOffset(12) == 109);
		CHECK(Source.GetOriginMap().MapToOriginalByteOffset(13) == 110);
		CHECK(Source.GetOriginMap().MapToOriginalByteOffset(14) == 136);
		CHECK(Source.GetOriginMap().MapToOriginalByteOffset(Bytes.Num()) == 141);
	}

	TArray<uint8> Annotations;
	REQUIRE(LoadConformanceBytes(TEXT("annotations.as"), Annotations));
	auto AnnotationResult = AngelscriptTest::FAngelscriptTestSourceParser::Parse(
		TEXT("conformance/annotations"), Annotations);
	CHECK(AnnotationResult.IsSuccess());
	const auto* AnnotationRoot = FindCase(AnnotationResult, TEXT("root"));
	REQUIRE(AnnotationRoot != nullptr);
	{
		const auto Source = AnnotationRoot->GetSource();
		CHECK(BytesEqual(Source.GetBytes(), "abxy/** @point literal */\n"));
		const int32* SitePoint = Source.GetAnnotations().GetPoint(TEXT("site"));
		const int32* SiteBreakpoint = Source.GetAnnotations().GetBreakpoint(TEXT("site"));
		CHECK(SitePoint != nullptr);
		CHECK(SiteBreakpoint != nullptr);
		CHECK((SitePoint != nullptr ? *SitePoint : INDEX_NONE) == 1);
		CHECK((SiteBreakpoint != nullptr ? *SiteBreakpoint : INDEX_NONE) == 2);
		const auto* Inner = Source.GetAnnotations().GetRange(TEXT("inner"));
		const auto* Outer = Source.GetAnnotations().GetRange(TEXT("outer"));
		REQUIRE(Inner != nullptr);
		REQUIRE(Outer != nullptr);
		CHECK(Inner->Begin == 2);
		CHECK(Inner->End == 3);
		CHECK(Outer->Begin == 2);
		CHECK(Outer->End == 4);
		CHECK(Source.GetOriginMap().MapToOriginalByteOffset(0) == 97);
		CHECK(Source.GetOriginMap().MapToOriginalByteOffset(Source.GetBytes().Num()) == 261);
	}

	TArray<uint8> Branch;
	REQUIRE(LoadConformanceBytes(TEXT("branch-trailing-lf.as"), Branch));
	auto BranchResult = AngelscriptTest::FAngelscriptTestSourceParser::Parse(
		TEXT("conformance/branch-trailing-lf"), Branch);
	CHECK(BranchResult.IsSuccess());
	const auto* Child = FindCase(BranchResult, TEXT("child"));
	const auto* Root = FindCase(BranchResult, TEXT("root"));
	REQUIRE(Child != nullptr);
	REQUIRE(Root != nullptr);
	{
		CHECK(Child->GetVersionMeta().Parent.GetValue() == FString(TEXT("root")));
		const auto ChildSource = Child->GetSource();
		const auto RootSource = Root->GetSource();
		CHECK(BytesEqual(ChildSource.GetBytes(), "class Child {}\n"));
		CHECK(BytesEqual(RootSource.GetBytes(), "class Root {}\n"));
		CHECK(ChildSource.GetOriginMap().MapToOriginalByteOffset(ChildSource.GetBytes().Num()) == 149);
		CHECK(RootSource.GetOriginMap().MapToOriginalByteOffset(RootSource.GetBytes().Num()) == 225);
		const auto& Cases = AngelscriptTest::FAngelscriptTestCodeBuildResultParserTestAccess::GetCases(BranchResult);
		REQUIRE(Cases.Num() == 2);
		CHECK(Cases[0].GetVersionMeta().Tag == FString(TEXT("child")));
		CHECK(Cases[1].GetVersionMeta().Tag == FString(TEXT("root")));
	}
}

TEST_CASE("AngelscriptCore.FrameworkTests.Parser.ConformanceNegative", "[FrameworkTests][Parser]")
{
	struct FNegativeRow
	{
		const TCHAR* FileName;
		const TCHAR* FileTag;
		const TCHAR* Code;
		int32 SourceLine = 0;
		int32 ByteOffset = 0;
	};
	for (const FNegativeRow& Row : {
		FNegativeRow{TEXT("unknown-directive.as"), TEXT("conformance/unknown-directive"), TEXT("UnknownMetadataDirective"), 4, 53},
		FNegativeRow{TEXT("missing-summary.as"), TEXT("conformance/missing-summary"), TEXT("MissingFileSummary"), 1, 0},
		FNegativeRow{TEXT("duplicate-version.as"), TEXT("conformance/duplicate-version"), TEXT("DuplicateVersionTag"), 17, 216},
		FNegativeRow{TEXT("missing-parent.as"), TEXT("conformance/missing-parent"), TEXT("MissingParent"), 10, 122},
		FNegativeRow{TEXT("cycle.as"), TEXT("conformance/cycle"), TEXT("VersionCycle"), 1, 0},
		FNegativeRow{TEXT("duplicate-point.as"), TEXT("conformance/duplicate-point"), TEXT("DuplicatePoint"), 9, 110},
		FNegativeRow{TEXT("missing-range-end.as"), TEXT("conformance/missing-range-end"), TEXT("MissingRangeEnd"), 9, 120},
		FNegativeRow{TEXT("crossing-range.as"), TEXT("conformance/crossing-range"), TEXT("CrossingRange"), 9, 137}})
	{
		TArray<uint8> Bytes;
		REQUIRE(LoadConformanceBytes(Row.FileName, Bytes));
		auto Result = AngelscriptTest::FAngelscriptTestSourceParser::Parse(Row.FileTag, Bytes);
		CHECK_FALSE(Result.IsSuccess());
		const auto* Error = FindError(Result.GetErrors(), Row.Code);
		REQUIRE(Error != nullptr);
		CHECK(Error->SourceLine == Row.SourceLine);
		CHECK(Error->ByteOffset == Row.ByteOffset);
	}
}

TEST_CASE("AngelscriptCore.FrameworkTests.Parser.ConformanceMessageProseIsNotOracle", "[FrameworkTests][Parser]")
{
	TArray<uint8> Bytes;
	REQUIRE(LoadConformanceBytes(TEXT("unknown-directive.as"), Bytes));
	auto Result = AngelscriptTest::FAngelscriptTestSourceParser::Parse(
		TEXT("conformance/unknown-directive"), Bytes);
	const auto* Error = FindError(Result.GetErrors(), TEXT("UnknownMetadataDirective"));
	REQUIRE(Error != nullptr);
	CHECK(Error->SourceLine == 4);
	CHECK(Error->ByteOffset == 53);
	CHECK_FALSE(Error->Message.IsEmpty());
	CHECK(Error->Message != TEXT("UnknownMetadataDirective"));
}

TEST_CASE("AngelscriptCore.FrameworkTests.Parser.TwoParentlessBeginCasesAdmit", "[FrameworkTests][Parser]")
{
	const ANSICHAR* Container =
		"/**\n"
		" * @version v1\n"
		" * @summary Two parentless theme cases.\n"
		" */\n"
		"/**\n"
		" * @begin alpha\n"
		" * @summary First parentless case.\n"
		" */\n"
		"int Alpha = 1;\n"
		"/** @end */\n"
		"/**\n"
		" * @begin beta\n"
		" * @summary Second parentless case.\n"
		" */\n"
		"int Beta = 2;\n"
		"/** @end */\n";

	auto Result = AngelscriptTest::FAngelscriptTestSourceParser::Parse(
		TEXT("Language/Theme"), AsBytes(Container));
	REQUIRE(Result.IsSuccess());

	const auto* Alpha = FindCase(Result, TEXT("alpha"));
	const auto* Beta = FindCase(Result, TEXT("beta"));
	REQUIRE(Alpha != nullptr);
	REQUIRE(Beta != nullptr);
	CHECK_FALSE(Alpha->GetVersionMeta().Parent.IsSet());
	CHECK_FALSE(Beta->GetVersionMeta().Parent.IsSet());
	const auto AlphaSource = Alpha->GetSource();
	const auto BetaSource = Beta->GetSource();
	CHECK(BytesEqual(AlphaSource.GetBytes(), "int Alpha = 1;\n"));
	CHECK(BytesEqual(BetaSource.GetBytes(), "int Beta = 2;\n"));
}

TEST_CASE("AngelscriptCore.FrameworkTests.Parser.MissingParentStillFails", "[FrameworkTests][Parser]")
{
	const ANSICHAR* Container =
		"/**\n"
		" * @version v1\n"
		" * @summary Missing parent still fails.\n"
		" */\n"
		"/**\n"
		" * @begin child\n"
		" * @parent missing\n"
		" * @summary Names a parent that is not in this file.\n"
		" */\n"
		"int Child = 1;\n"
		"/** @end */\n";

	auto Result = AngelscriptTest::FAngelscriptTestSourceParser::Parse(
		TEXT("Language/MissingParent"), AsBytes(Container));
	CHECK_FALSE(Result.IsSuccess());
	CHECK(HasErrorCode(Result.GetErrors(), TEXT("MissingParent")));
}

TEST_CASE("AngelscriptCore.FrameworkTests.Parser.StarRootStillParsesUntilAuthorsMove", "[FrameworkTests][Parser]")
{
	const ANSICHAR* Container =
		"/**\n"
		" * @version v1\n"
		" * @summary Legacy star container still admits.\n"
		" */\n"
		"/**\n"
		" * @version root\n"
		" * @summary Privileged-looking root remains ordinary source.\n"
		" */\n"
		"int Root = 0;\n"
		"/** @end */\n"
		"/**\n"
		" * @version child\n"
		" * @parent root\n"
		" * @summary Child still names the legacy root.\n"
		" */\n"
		"int Child = 1;\n"
		"/** @end */\n";

	auto Result = AngelscriptTest::FAngelscriptTestSourceParser::Parse(
		TEXT("Language/StarRoot"), AsBytes(Container));
	REQUIRE(Result.IsSuccess());

	const auto* Root = FindCase(Result, TEXT("root"));
	const auto* Child = FindCase(Result, TEXT("child"));
	REQUIRE(Root != nullptr);
	REQUIRE(Child != nullptr);
	CHECK_FALSE(Root->GetVersionMeta().Parent.IsSet());
	CHECK(Child->GetVersionMeta().Parent.GetValue() == FString(TEXT("root")));
	const auto RootSource = Root->GetSource();
	const auto ChildSource = Child->GetSource();
	CHECK(BytesEqual(RootSource.GetBytes(), "int Root = 0;\n"));
	CHECK(BytesEqual(ChildSource.GetBytes(), "int Child = 1;\n"));
}

TEST_CASE("AngelscriptCore.FrameworkTests.Parser.OptionalVersionAndCommaTopics", "[FrameworkTests][Parser]")
{
	const ANSICHAR* Container =
		"/**\n"
		" * @summary Clean file omitting @version with comma topics.\n"
		" * @topic Containers, TArray, GameTest\n"
		" */\n"
		"\n"
		"/**\n"
		" * @begin AddPure\n"
		" * @summary Pure value add.\n"
		" * @topic JIT, Add\n"
		" */\n"
		"bool Verify_AddPure() { return true; }\n"
		"/** @end */\n";

	auto Result = AngelscriptTest::FAngelscriptTestSourceParser::Parse(
		TEXT("Containers/TArray/Add"), AsBytes(Container));
	REQUIRE(Result.IsSuccess());

	const auto* Case = FindCase(Result, TEXT("AddPure"));
	REQUIRE(Case != nullptr);
	CHECK(Case->GetFileMeta().Version == FString(TEXT("v1")));
	REQUIRE(Case->GetFileMeta().Topics.Num() == 3);
	CHECK(Case->GetFileMeta().Topics[0] == FString(TEXT("Containers")));
	CHECK(Case->GetFileMeta().Topics[1] == FString(TEXT("TArray")));
	CHECK(Case->GetFileMeta().Topics[2] == FString(TEXT("GameTest")));
	REQUIRE(Case->GetVersionMeta().Topics.Num() == 2);
	CHECK(Case->GetVersionMeta().Topics[0] == FString(TEXT("JIT")));
	CHECK(Case->GetVersionMeta().Topics[1] == FString(TEXT("Add")));
}

TEST_CASE("AngelscriptCore.FrameworkTests.Parser.ExpectMetadataDirectives", "[FrameworkTests][Parser]")
{
	const ANSICHAR* Source =
		"/**\n"
		" * @summary Expect metadata test.\n"
		" * @topic Language, CoreTest\n"
		" */\n"
		"\n"
		"/**\n"
		" * @begin ExpectCase\n"
		" * @summary Case with @expect directives.\n"
		" * @expect Compute = 42\n"
		" * @expect AMyActor.Health = 100\n"
		" * @expect RunSmoke = ok\n"
		" * @expect DivZero = throw\n"
		" */\n"
		"int Compute() { return 42; }\n"
		"/** @end */\n";

	auto Result = AngelscriptTest::FAngelscriptTestSourceParser::Parse(
		TEXT("Language/ExpectTest"), AsBytes(Source));
	REQUIRE(Result.IsSuccess());

	const auto* Case = FindCase(Result, TEXT("ExpectCase"));
	REQUIRE(Case != nullptr);
	const auto& Exps = Case->GetVersionMeta().Expectations;
	REQUIRE(Exps.Num() == 4);
	CHECK(Exps[0].Target == TEXT("Compute"));
	CHECK(Exps[0].ExpectedValue == TEXT("42"));
	CHECK_FALSE(Exps[0].bIsProperty);
	CHECK_FALSE(Exps[0].bExpectOk);
	CHECK_FALSE(Exps[0].bExpectThrow);

	CHECK(Exps[1].Target == TEXT("AMyActor.Health"));
	CHECK(Exps[1].ExpectedValue == TEXT("100"));
	CHECK(Exps[1].bIsProperty);

	CHECK(Exps[2].Target == TEXT("RunSmoke"));
	CHECK(Exps[2].bExpectOk);

	CHECK(Exps[3].Target == TEXT("DivZero"));
	CHECK(Exps[3].bExpectThrow);
}
