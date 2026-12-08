#include "TestHarness.h"

#include "NativeEngineTestSupport.h"
#include "frontend/AST/as_attr.h"
#include "frontend/Basic/as_diagnostic_renderer.h"
#include "frontend/Parser/as_parser.h"

namespace
{
using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;

bool HasErrorAtOffset(const FSessionRun& Run, asUINT ByteOffset)
{
	asCCollectingDiagnosticConsumer Consumer;
	Run.Diagnostics.EmitTo(Consumer);
	for (const asSDiagnosticRecord& Record : Consumer.GetRecords())
	{
		if (Record.Severity == AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Error
			&& (Record.PrimaryRange.End.ByteOffset == ByteOffset
				|| (Record.PrimaryRange.Begin.ByteOffset <= ByteOffset
					&& ByteOffset < Record.PrimaryRange.End.ByteOffset)))
		{
			return true;
		}
	}
	return false;
}
}

TEST_CASE("AngelscriptCore.Parser.ParserRecovery.MalformedFKeepsFollowingG", "[Parser][ParserRecovery]")
{
	const FString Source = TEXT("int F(){ return 1 } int G(){ return 7; }");
	FSessionRun Run({{TEXT("RecoverFollow.as"), Source}});
	asCParser Parser(Run.Session->GetSema());
	(void)Parser;
	REQUIRE(Run.ResolveDeclarations());
	CHECK(Run.Function(TEXT("G")) != nullptr);
	CHECK_FALSE(Run.Session->AnalyzeBodies(1));
	const int32 One = Source.Find(TEXT("1"));
	REQUIRE(One != INDEX_NONE);
	CHECK(HasErrorAtOffset(Run, static_cast<asUINT>(One + 1)));
}

TEST_CASE("AngelscriptCore.Parser.ParserRecovery.IncompleteEofIsDistinctFromMidSourceBadToken", "[Parser][ParserRecovery]")
{
	FSessionRun Eof({{TEXT("RecoverEof.as"), TEXT("int G(){ return 7")}});
	asCParser EofParser(Eof.Session->GetSema());
	(void)EofParser;
	const bool bEofClosed = Eof.Session->CloseDeclarationBarrier();
	asCCollectingDiagnosticConsumer EofConsumer;
	Eof.Diagnostics.EmitTo(EofConsumer);

	const FString Mid = TEXT("int F(){ return 1 } int G(){ return 7; }");
	FSessionRun MidRun({{TEXT("RecoverMid.as"), Mid}});
	asCParser MidParser(MidRun.Session->GetSema());
	(void)MidParser;
	REQUIRE(MidRun.ResolveDeclarations());
	CHECK(MidRun.Function(TEXT("G")) != nullptr);
	CHECK_FALSE(MidRun.Session->AnalyzeBodies(1));
	asCCollectingDiagnosticConsumer MidConsumer;
	MidRun.Diagnostics.EmitTo(MidConsumer);
	CHECK(MidConsumer.GetRecords().Num() > 0);
	const bool bEofHasError = EofConsumer.GetRecords().Num() > 0 || !bEofClosed;
	CHECK(bEofHasError);
	if (bEofClosed && EofConsumer.GetRecords().Num() > 0 && MidConsumer.GetRecords().Num() > 0)
	{
		CHECK(EofConsumer.GetRecords()[0].DiagnosticID != MidConsumer.GetRecords()[0].DiagnosticID);
	}
	else
	{
		CHECK_FALSE(bEofClosed);
	}
}

TEST_CASE("AngelscriptCore.Parser.ParserRecovery.UnexpectedParameterTokenKeepsSpellingLocationAndFollowingDeclaration", "[Parser][ParserRecovery]")
{
	const FString Source = TEXT("void Bad(UNKNOWN_MACRO(DisplayName=\"Input Value\") int Value) {} int Good(){return 7;}");
	FSessionRun Run({{TEXT("UnexpectedParameterToken.as"), Source}});
	REQUIRE(Run.Session->CloseDeclarationBarrier());
	CHECK_FALSE(Run.Session->ResolveDeclarations(1));
	asCCollectingDiagnosticConsumer Consumer;
	Run.Diagnostics.EmitTo(Consumer);
	const int32 Unexpected = Source.Find(TEXT("(DisplayName="));
	REQUIRE(Unexpected != INDEX_NONE);
	int32 MatchingErrors = 0;
	for (const asSDiagnosticRecord& Record : Consumer.GetRecords())
	{
		if (Record.DiagnosticID != asDiagnosticIdFromSyntaxReason(TEXT("unexpected-parameter-token")))
		{
			continue;
		}
		++MatchingErrors;
		REQUIRE(Record.Arguments.Num() == 1);
		CHECK(Record.Arguments[0].TextValue == FString(TEXT("(")));
		const auto* Descriptor = asFindDiagnosticCatalog(Record.DiagnosticID);
		REQUIRE(Descriptor != nullptr);
		const FString Display = asCDiagnosticRenderer::Render(Descriptor->Format, Record);
		CHECK(Display.Contains(TEXT("Instead found '('")));
		CHECK(Record.Severity == AS_NAMESPACE_QUALIFIER asEDiagnosticSeverity::Error);
		CHECK(Record.DiagnosticID == asDiagnosticIdFromSyntaxReason(TEXT("unexpected-parameter-token")));
		CHECK(Record.PrimaryRange.Begin.ByteOffset == static_cast<asUINT>(Unexpected));
		CHECK(Record.PrimaryRange.End.ByteOffset == static_cast<asUINT>(Unexpected + 1));
	}
	CHECK(MatchingErrors == 1);
	auto* Unit = Run.Session->GetTranslationUnit();
	REQUIRE(Unit != nullptr);
	CHECK(Unit->Lookup(TEXT("Good")).Num() == 1);
	CHECK(Unit->Lookup(TEXT("Bad")).Num() == 0);
}

TEST_CASE("AngelscriptCore.Parser.ParserRecovery.UParamAnnotationParsesOnFunctionParameter", "[Parser][ParserRecovery]")
{
	const FString Source = TEXT("void Ok(UPARAM(DisplayName=\"Input Value\", ref) int& Value) {}");
	FSessionRun Run({{TEXT("UParamParameter.as"), Source}});
	REQUIRE(Run.Session->CloseDeclarationBarrier());
	CHECK(Run.Session->ResolveDeclarations(1));
	asCCollectingDiagnosticConsumer Consumer;
	Run.Diagnostics.EmitTo(Consumer);
	CHECK(Consumer.GetRecords().Num() == 0);
	auto* Unit = Run.Session->GetTranslationUnit();
	REQUIRE(Unit != nullptr);
	CHECK(Unit->Lookup(TEXT("Ok")).Num() == 1);
}

TEST_CASE("AngelscriptCore.Parser.ParserRecovery.AnnotationGroupBareStringsAndEscapedTrailingComma", "[Parser][ParserRecovery]")
{
	const FString Source = TEXT(
		"class UObject {}\n"
		"UCLASS(meta=(DisplayName=(\"List Display\"), ToolTip=\"He said \\\"Hi\\\"\",)) class UGroupStr : UObject {}\n");
	FSessionRun Run({{TEXT("AnnotationGroupStrings.as"), Source}});
	REQUIRE(Run.ResolveDeclarations());

	asCCollectingDiagnosticConsumer Consumer;
	Run.Diagnostics.EmitTo(Consumer);
	CHECK(Consumer.GetRecords().Num() == 0);

	AS_NAMESPACE_QUALIFIER asCRecordDecl* Record = Run.Record(TEXT("UGroupStr"));
	REQUIRE(Record != nullptr);
	REQUIRE(Record->GetAttrs().Num() == 1);

	const auto* Annotation = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCAnnotationAttr>(Record->GetAttrs()[0]);
	REQUIRE(Annotation != nullptr);
	CHECK(Annotation->GetAnnotationKind() == AS_NAMESPACE_QUALIFIER asEAnnotationKind::UClass);

	const TConstArrayView<AS_NAMESPACE_QUALIFIER asSAnnotationArgument> TopArgs = Annotation->GetArguments();
	REQUIRE(TopArgs.Num() == 1);
	CHECK(TopArgs[0].Name == TEXT("meta"));
	CHECK(TopArgs[0].Kind == AS_NAMESPACE_QUALIFIER asEAnnotationValueKind::Group);

	const TArray<AS_NAMESPACE_QUALIFIER asSAnnotationArgument>& MetaArgs = TopArgs[0].Arguments;
	REQUIRE(MetaArgs.Num() == 2);

	CHECK(MetaArgs[0].Name == TEXT("DisplayName"));
	CHECK(MetaArgs[0].Kind == AS_NAMESPACE_QUALIFIER asEAnnotationValueKind::Group);
	REQUIRE(MetaArgs[0].Arguments.Num() == 1);
	CHECK(MetaArgs[0].Arguments[0].Kind == AS_NAMESPACE_QUALIFIER asEAnnotationValueKind::Flag);
	CHECK(MetaArgs[0].Arguments[0].Name == TEXT("List Display"));

	CHECK(MetaArgs[1].Name == TEXT("ToolTip"));
	CHECK(MetaArgs[1].Kind == AS_NAMESPACE_QUALIFIER asEAnnotationValueKind::String);
	CHECK(MetaArgs[1].Value == TEXT("He said \"Hi\""));
}

TEST_CASE("AngelscriptCore.Parser.ParserRecovery.ScopedEnumWithUnderlyingTypeParsesConstants", "[Parser][ParserRecovery]")
{
	const FString Source = TEXT("enum class EScopedUnderlying : uint8 { First = 1, Second = 2 };");
	FSessionRun Run({{TEXT("ScopedEnumUnderlying.as"), Source}});
	REQUIRE(Run.ResolveDeclarations());

	asCCollectingDiagnosticConsumer Consumer;
	Run.Diagnostics.EmitTo(Consumer);
	CHECK(Consumer.GetRecords().Num() == 0);

	AS_NAMESPACE_QUALIFIER asCRecordDecl* EnumDecl = Run.Record(TEXT("EScopedUnderlying"));
	REQUIRE(EnumDecl != nullptr);
	CHECK(EnumDecl->GetDeclaredTypeKind() == AS_NAMESPACE_QUALIFIER asETypeDeclKind::Enum);

	const TConstArrayView<AS_NAMESPACE_QUALIFIER asCDecl*> Decls = EnumDecl->GetDecls();
	REQUIRE(Decls.Num() == 2);

	const auto* First = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCEnumConstantDecl>(Decls[0]);
	const auto* Second = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCEnumConstantDecl>(Decls[1]);
	REQUIRE(First != nullptr);
	REQUIRE(Second != nullptr);
	CHECK(First->GetName() == TEXT("First"));
	CHECK(First->GetValue() == 1);
	CHECK(Second->GetName() == TEXT("Second"));
	CHECK(Second->GetValue() == 2);
}

TEST_CASE("AngelscriptCore.Parser.ParserRecovery.UParamAttachesAnnotationToParameterVarDecl", "[Parser][ParserRecovery]")
{
	const FString Source = TEXT("void Take(UPARAM(ref, DisplayName=\"Out\") int& Value) {}");
	FSessionRun Run({{TEXT("UParamVarDecl.as"), Source}});
	REQUIRE(Run.ResolveDeclarations());

	asCCollectingDiagnosticConsumer Consumer;
	Run.Diagnostics.EmitTo(Consumer);
	CHECK(Consumer.GetRecords().Num() == 0);

	AS_NAMESPACE_QUALIFIER asCFunctionDecl* Function = Run.Function(TEXT("Take"));
	REQUIRE(Function != nullptr);

	const TConstArrayView<AS_NAMESPACE_QUALIFIER asCVarDecl*> Parameters = Function->GetParameters();
	REQUIRE(Parameters.Num() == 1);

	const AS_NAMESPACE_QUALIFIER asCVarDecl* ValueParam = Parameters[0];
	REQUIRE(ValueParam != nullptr);
	CHECK(ValueParam->GetName() == TEXT("Value"));
	REQUIRE(ValueParam->GetAttrs().Num() == 1);

	const auto* Annotation = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCAnnotationAttr>(ValueParam->GetAttrs()[0]);
	REQUIRE(Annotation != nullptr);
	CHECK(Annotation->GetAnnotationKind() == AS_NAMESPACE_QUALIFIER asEAnnotationKind::UParam);

	const TConstArrayView<AS_NAMESPACE_QUALIFIER asSAnnotationArgument> Args = Annotation->GetArguments();
	REQUIRE(Args.Num() == 2);
	CHECK(Args[0].Name == TEXT("ref"));
	CHECK(Args[0].Kind == AS_NAMESPACE_QUALIFIER asEAnnotationValueKind::Flag);
	CHECK(Args[1].Name == TEXT("DisplayName"));
	CHECK(Args[1].Kind == AS_NAMESPACE_QUALIFIER asEAnnotationValueKind::String);
	CHECK(Args[1].Value == TEXT("Out"));
}
