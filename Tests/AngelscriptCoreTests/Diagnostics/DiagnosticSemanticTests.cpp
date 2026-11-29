#include "TestHarness.h"
#include "NativeEngineTestSupport.h"

#include "as_definitions.h"
#include "as_objecttype.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/Basic/as_source_edit.h"
#include "frontend/Sema/as_call_assessment.h"

namespace
{
	using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;

	static const AS_NAMESPACE_QUALIFIER asSDiagnosticGroup* FindGroup(
		const AS_NAMESPACE_QUALIFIER asCDiagnosticResult& Result,
		asUINT DiagnosticID)
	{
		for (const AS_NAMESPACE_QUALIFIER asSDiagnosticGroup& Group : Result.GetGroups())
		{
			if (Group.Primary.DiagnosticID == DiagnosticID)
			{
				return &Group;
			}
		}
		return nullptr;
	}
}

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticsSemantic.ViableTypoFix", "[Diagnostics][DiagnosticsSemantic]")
{
	const FString Source = TEXT("int F(){ int Count=1; return Cout; }");
	FSessionRun Run({{TEXT("Typo.as"), Source}});
	CHECK(Run.ResolveDeclarations());
	CHECK_FALSE(Run.Session->AnalyzeBodies(1));
	const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Result =
		Run.Diagnostics.CaptureResult();
	const AS_NAMESPACE_QUALIFIER asSDiagnosticGroup* Group = FindGroup(
		*Result,
		static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::UnresolvedReference));
	REQUIRE((Group) != nullptr);
	REQUIRE((Group->Primary.Arguments.Num()) == (1));
	CHECK((Group->Primary.Arguments[0].TextValue) == (FString(TEXT("Cout"))));
	const int32 Cout = Source.Find(TEXT("Cout"));
	CHECK(Cout != INDEX_NONE);
	CHECK((Group->Primary.PrimaryRange.Begin.ByteOffset) == (static_cast<asUINT>(Cout)));
	REQUIRE((Group->Notes.Num()) == (1));
	CHECK((Group->Notes[0].DiagnosticID) == (static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::DidYouMean)));
	CHECK((Group->Notes[0].Arguments[0].TextValue) == (FString(TEXT("Count"))));
	REQUIRE((Group->Fixes.Num()) == (1));
	REQUIRE((Group->Fixes[0].SourceEdits.Num()) == (1));
	const TArray<uint8>& Replacement = Group->Fixes[0].SourceEdits[0].ReplacementUtf8;
	REQUIRE((Replacement.Num()) == (5));
	CHECK((Replacement[0]) == (static_cast<uint8>('C')));
	CHECK((Replacement[4]) == (static_cast<uint8>('t')));

	FSessionRun Ambiguous({{TEXT("Both.as"), TEXT("int F(){ int Count=1; int Court=1; return Cout; }")}});
	CHECK(Ambiguous.ResolveDeclarations());
	CHECK_FALSE(Ambiguous.Session->AnalyzeBodies(1));
	const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> AmbiguousResult =
		Ambiguous.Diagnostics.CaptureResult();
	const AS_NAMESPACE_QUALIFIER asSDiagnosticGroup* AmbiguousGroup = FindGroup(
		*AmbiguousResult,
		static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::UnresolvedReference));
	REQUIRE((AmbiguousGroup) != nullptr);
	REQUIRE((AmbiguousGroup->Notes.Num()) == (2));
	REQUIRE((AmbiguousGroup->Fixes.Num()) == (0));
}

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticsSemantic.DistinctSemanticCauses", "[Diagnostics][DiagnosticsSemantic]")
{
	FSessionRun Missing({{TEXT("Missing.as"), TEXT("Missing F(){ return 1; }")}});
	CHECK(Missing.Session->CloseDeclarationBarrier());
	CHECK_FALSE(Missing.Session->ResolveDeclarations(1));
	REQUIRE((FindGroup(
		*Missing.Diagnostics.CaptureResult(),
		static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::UnknownType))) != nullptr);

	FSessionRun Divide({{TEXT("Enum.as"), TEXT("enum A { Value = 1/0 }")}});
	CHECK(Divide.Session->CloseDeclarationBarrier());
	CHECK_FALSE(Divide.Session->ResolveDeclarations(1));
	REQUIRE((FindGroup(
		*Divide.Diagnostics.CaptureResult(),
		static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::EnumConstantDivideByZero))) != nullptr);

	FSessionRun Shift({{TEXT("Shift.as"), TEXT("enum Shifted { Value = 1 << 99 }")}});
	CHECK(Shift.Session->CloseDeclarationBarrier());
	CHECK_FALSE(Shift.Session->ResolveDeclarations(1));
	REQUIRE((FindGroup(
		*Shift.Diagnostics.CaptureResult(),
		static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::EnumConstantInvalidShift))) != nullptr);

	FSessionRun Duplicates({
		{TEXT("A.as"), TEXT("int Shared;")},
		{TEXT("B.as"), TEXT("int Shared;")},
	});
	CHECK(Duplicates.Session->CloseDeclarationBarrier());
	CHECK_FALSE(Duplicates.Session->ResolveDeclarations(1));
	const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> DuplicateResult =
		Duplicates.Diagnostics.CaptureResult();
	const AS_NAMESPACE_QUALIFIER asSDiagnosticGroup* Duplicate = FindGroup(
		*DuplicateResult,
		static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::DuplicateDeclaration));
	REQUIRE((Duplicate) != nullptr);
	REQUIRE((Duplicate->Primary.RelatedRanges.Num()) == (1));
}

TEST_CASE("AngelscriptCore.Diagnostics.DiagnosticsSemantic.AcceptedSemanticBoundaries", "[Diagnostics][DiagnosticsSemantic]")
{
	FSessionRun Qualifier({{TEXT("Qual.as"), TEXT("int@ F(){ return nullptr; }")}});
	CHECK(Qualifier.Session->CloseDeclarationBarrier());
	CHECK_FALSE(Qualifier.Session->ResolveDeclarations(1));
	REQUIRE((FindGroup(
		*Qualifier.Diagnostics.CaptureResult(),
		static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::InvalidQualifier))) != nullptr);

	TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> Types =
		MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
	TUniquePtr<asCDefinitions> Set = MakeUnique<asCDefinitions>();
	AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Descriptor;
	Descriptor.StableScope = TEXT("semantic-host");
	Descriptor.Kind = AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct;
	Descriptor.Name = TEXT("TArray");
	Descriptor.GenericArity = 1;
	AS_NAMESPACE_QUALIFIER asSStableKey Key;
	asCObjectType* Type = nullptr;
	CHECK((Set->SetIdentityContext(Types) == asEDefinitionResult::Succeeded
		&& Types->GetIdentityRegistry().InternNominalType(Descriptor, Key)
			== AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded
		&& Set->CreateObjectType(Key, "TArray", "", asOBJ_VALUE | asOBJ_TEMPLATE, Type) == asEDefinitionResult::Succeeded
		&& Set->SetTypeDeclarationFacts(*Type, AS_NAMESPACE_QUALIFIER asETypeDeclKind::Struct, 1) == asEDefinitionResult::Succeeded
		&& Set->SetFixedTemplateLayout(*Type, 16, 8) == asEDefinitionResult::Succeeded
		&& Set->FinalizeLayouts() == asEDefinitionResult::Succeeded
		&& Set->Freeze() == asEDefinitionResult::Succeeded));
	FSessionRun Arity({{TEXT("Arity.as"), TEXT("TArray<int, bool> X;")}}, {}, Types);
	CHECK(Arity.Session->AddExternalDefinitions(Set.Get()));
	CHECK(Arity.Session->CloseDeclarationBarrier());
	CHECK_FALSE(Arity.Session->ResolveDeclarations(1));
	REQUIRE((FindGroup(
		*Arity.Diagnostics.CaptureResult(),
		static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::GenericArity))) != nullptr);

	FSessionRun Conversion({{TEXT("Conv.as"), TEXT("int F(){ return true; }")}});
	CHECK(Conversion.ResolveDeclarations());
	CHECK_FALSE(Conversion.Session->AnalyzeBodies(1));
	REQUIRE((FindGroup(
		*Conversion.Diagnostics.CaptureResult(),
		static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::IncompatibleReturnValue))) != nullptr);

	FSessionRun Pick({{TEXT("Pick.as"), TEXT(
		"int Pick(int First,int Second=2);\n"
		"int F(){ return Pick(Second:4,First:3); }\n")}});
	CHECK(Pick.ResolveDeclarations());
	auto* Function = Pick.Function(TEXT("Pick"));
	REQUIRE((Function) != nullptr);
	const AS_NAMESPACE_QUALIFIER asCQualType IntType = Function->GetParameters()[0]->GetResolvedQualType();
	AS_NAMESPACE_QUALIFIER asSCallAssessmentRequest Request;
	Request.ScriptCandidates.Add(Function);
	Request.Mode = AS_NAMESPACE_QUALIFIER asECallAssessmentMode::Complete;
	AS_NAMESPACE_QUALIFIER asSCallArgumentFact Second;
	Second.Name = TEXT("Second");
	Second.QualType = IntType;
	AS_NAMESPACE_QUALIFIER asSCallArgumentFact First;
	First.Name = TEXT("First");
	First.QualType = IntType;
	Request.Arguments.Add(Second);
	Request.Arguments.Add(First);
	const int32 Nodes = Pick.Session->GetASTContext().GetNodeCount();
	const AS_NAMESPACE_QUALIFIER asSCallAssessment FirstAssessment = Pick.Session->GetSema().AssessCall(Request);
	const AS_NAMESPACE_QUALIFIER asSCallAssessment SecondAssessment = Pick.Session->GetSema().AssessCall(Request);
	REQUIRE((FirstAssessment.Candidates.Num()) == (1));
	CHECK((SecondAssessment.Candidates[0].bViable) == (FirstAssessment.Candidates[0].bViable));
	CHECK((Pick.Session->GetASTContext().GetNodeCount()) == (Nodes));
	CHECK(Pick.Session->AnalyzeBodies(1));

	FSessionRun Fallthrough({{TEXT("Fall.as"), TEXT(
		"int F(int X){ switch(X){ case 1: X=1; case 2: return X; } return 0; }")}});
	CHECK(Fallthrough.ResolveDeclarations());
	CHECK(Fallthrough.Session->AnalyzeBodies(1));
	REQUIRE((FindGroup(
		*Fallthrough.Diagnostics.CaptureResult(),
		static_cast<asUINT>(AS_NAMESPACE_QUALIFIER asEDiagnosticCatalogID::ImplicitCaseFallthrough))) != nullptr);
}
