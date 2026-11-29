#include "TestHarness.h"

#include "NativeEngineTestSupport.h"

#include "as_definitions.h"
#include "as_objecttype.h"
#include "as_scriptfunction.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_type_context.h"
#include "frontend/Sema/as_call_assessment.h"
#include "frontend/Sema/as_sema.h"
#include "Misc/ScopeExit.h"

namespace
{
using FSessionRun = AngelscriptNativeEngineTest::FFrontendSessionRun;

AS_NAMESPACE_QUALIFIER asSCallArgumentFact IntFact(const FString& Name, AS_NAMESPACE_QUALIFIER asCQualType Type)
{
	AS_NAMESPACE_QUALIFIER asSCallArgumentFact Fact;
	Fact.Name = Name;
	Fact.QualType = Type;
	return Fact;
}
}

TEST_CASE("AngelscriptCore.Tooling.CallAssessment.CompleteAndIncompleteMapping", "[Tooling][CallAssessment]")
{
	FSessionRun Run({{TEXT("Pick.as"), TEXT(
		"int Pick(int First,int Second=2);\n"
		"int F() { return Pick(Second:4,First:3); }\n")}});
	REQUIRE(Run.ResolveDeclarations());
	auto* Pick = Run.Function(TEXT("Pick"));
	REQUIRE(Pick != nullptr);
	REQUIRE(Pick->GetParameters().Num() == 2);
	const AS_NAMESPACE_QUALIFIER asCQualType IntType = Pick->GetParameters()[0]->GetResolvedQualType();
	REQUIRE(IntType.IsValid());

	AS_NAMESPACE_QUALIFIER asSCallAssessmentRequest Complete;
	Complete.ScriptCandidates.Add(Pick);
	Complete.Mode = AS_NAMESPACE_QUALIFIER asECallAssessmentMode::Complete;
	Complete.Arguments.Add(IntFact(TEXT("Second"), IntType));
	Complete.Arguments.Add(IntFact(TEXT("First"), IntType));
	const AS_NAMESPACE_QUALIFIER asSCallAssessment CompleteResult = Run.Session->GetSema().AssessCall(Complete);
	REQUIRE(CompleteResult.Candidates.Num() == 1);
	CHECK(CompleteResult.Candidates[0].bViable);
	REQUIRE(CompleteResult.Candidates[0].AuthoredToFormal.Num() == 2);
	CHECK(CompleteResult.Candidates[0].AuthoredToFormal[0] == 1);
	CHECK(CompleteResult.Candidates[0].AuthoredToFormal[1] == 0);

	AS_NAMESPACE_QUALIFIER asSCallAssessmentRequest Incomplete;
	Incomplete.ScriptCandidates.Add(Pick);
	Incomplete.Mode = AS_NAMESPACE_QUALIFIER asECallAssessmentMode::Incomplete;
	Incomplete.Arguments.Add(IntFact(FString(), IntType));
	const AS_NAMESPACE_QUALIFIER asSCallAssessment IncompleteResult = Run.Session->GetSema().AssessCall(Incomplete);
	REQUIRE(IncompleteResult.Candidates.Num() == 1);
	CHECK(IncompleteResult.Candidates[0].bViable);
	CHECK(static_cast<int32>(IncompleteResult.Candidates[0].Rejection)
		!= static_cast<int32>(AS_NAMESPACE_QUALIFIER asECandidateRejection::MissingRequiredArgument));
	REQUIRE(IncompleteResult.Candidates[0].FormalSlots.Num() == 2);
	CHECK(static_cast<int32>(IncompleteResult.Candidates[0].FormalSlots[0])
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEArgumentSlotKind::Supplied));
	CHECK(static_cast<int32>(IncompleteResult.Candidates[0].FormalSlots[1])
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asEArgumentSlotKind::UnknownFuture));

	AS_NAMESPACE_QUALIFIER asSCallAssessmentRequest Duplicate;
	Duplicate.ScriptCandidates.Add(Pick);
	Duplicate.Mode = AS_NAMESPACE_QUALIFIER asECallAssessmentMode::Incomplete;
	Duplicate.Arguments.Add(IntFact(TEXT("First"), IntType));
	Duplicate.Arguments.Add(IntFact(TEXT("First"), IntType));
	const AS_NAMESPACE_QUALIFIER asSCallAssessment DuplicateResult = Run.Session->GetSema().AssessCall(Duplicate);
	REQUIRE(DuplicateResult.Candidates.Num() == 1);
	CHECK_FALSE(DuplicateResult.Candidates[0].bViable);
	CHECK(static_cast<int32>(DuplicateResult.Candidates[0].Rejection)
		== static_cast<int32>(AS_NAMESPACE_QUALIFIER asECandidateRejection::DuplicateNamedArgument));
}

TEST_CASE("AngelscriptCore.Tooling.CallAssessment.CandidateLocalFailureAndImmutability", "[Tooling][CallAssessment]")
{
	TSharedRef<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe> TypeContext =
		MakeShared<AS_NAMESPACE_QUALIFIER asCTypeContext, ESPMode::ThreadSafe>();
	TUniquePtr<asCDefinitions> Set = MakeUnique<asCDefinitions>();
	REQUIRE(Set->SetIdentityContext(TypeContext) == asEDefinitionResult::Succeeded);
	AS_NAMESPACE_QUALIFIER asSStableKey IntType;
	REQUIRE(
		TypeContext->InternPrimitiveTypeUse(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32, IntType)
		== AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);

	asSFunctionIdentityDescriptor WideIdentity;
	WideIdentity.StableScope = TEXT("frozen-host");
	WideIdentity.NamespacePath = {TEXT("Host")};
	WideIdentity.Name = TEXT("Pick");
	WideIdentity.Kind = AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Global;
	WideIdentity.ReturnType = IntType;
	WideIdentity.Parameters.Add({IntType});
	WideIdentity.Parameters.Add({IntType});
	AS_NAMESPACE_QUALIFIER asSStableKey WideKey;
	asCScriptFunction* Wide = nullptr;
	asSDefinitionParameter First;
	First.Name = "First";
	First.Type = Set->Primitive(ttInt);
	asSDefinitionParameter Second;
	Second.Name = "Second";
	Second.Type = Set->Primitive(ttInt);
	Second.DefaultArgument = "2";
	REQUIRE(
		TypeContext->GetIdentityRegistry().InternFunction(WideIdentity, WideKey)
		== AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
	REQUIRE(Set->CreateFunction(WideKey, "Pick", "Host", asFUNC_SCRIPT, Wide) == asEDefinitionResult::Succeeded);
	REQUIRE(Set->DefineFunction(*Wide, Set->Primitive(ttInt), {First, Second}) == asEDefinitionResult::Succeeded);
	REQUIRE(
		Set->SetFunctionDeclarationFacts(*Wide, AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Global)
		== asEDefinitionResult::Succeeded);

	asSFunctionIdentityDescriptor NarrowIdentity = WideIdentity;
	NarrowIdentity.Parameters.Reset();
	NarrowIdentity.Parameters.Add({IntType});
	AS_NAMESPACE_QUALIFIER asSStableKey NarrowKey;
	asCScriptFunction* Narrow = nullptr;
	asSDefinitionParameter Value;
	Value.Name = "Value";
	Value.Type = Set->Primitive(ttInt);
	REQUIRE(
		TypeContext->GetIdentityRegistry().InternFunction(NarrowIdentity, NarrowKey)
		== AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
	REQUIRE(Set->CreateFunction(NarrowKey, "Pick", "Host", asFUNC_SCRIPT, Narrow) == asEDefinitionResult::Succeeded);
	REQUIRE(Set->DefineFunction(*Narrow, Set->Primitive(ttInt), {Value}) == asEDefinitionResult::Succeeded);
	REQUIRE(
		Set->SetFunctionDeclarationFacts(*Narrow, AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Global)
		== asEDefinitionResult::Succeeded);
	REQUIRE(Set->FinalizeLayouts() == asEDefinitionResult::Succeeded);
	REQUIRE(Set->Freeze() == asEDefinitionResult::Succeeded);
	REQUIRE(Set->ValidateFrozenDefinitions());

	FSessionRun Run(
		{{TEXT("Main.as"), TEXT("int F() { return Host::Pick(41); }")}},
		{},
		TypeContext);
	REQUIRE(Run.Session->AddExternalDefinitions(Set.Get()));
	REQUIRE(Run.ResolveDeclarations());
	AS_NAMESPACE_QUALIFIER asSExternalCallable WideCallable;
	WideCallable.Key = WideKey;
	WideCallable.Function = Wide;
	WideCallable.Set = Set.Get();
	WideCallable.QualifiedName = TEXT("Host::Pick");
	AS_NAMESPACE_QUALIFIER asSExternalCallable NarrowCallable;
	NarrowCallable.Key = NarrowKey;
	NarrowCallable.Function = Narrow;
	NarrowCallable.Set = Set.Get();
	NarrowCallable.QualifiedName = TEXT("Host::Pick");

	AS_NAMESPACE_QUALIFIER asCQualType ScriptInt;
	AS_NAMESPACE_QUALIFIER asCQualType::TryCreate(
		Run.Session->GetASTContext().GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32),
		AS_NAMESPACE_QUALIFIER asETypeQualifiers::None,
		ScriptInt);
	REQUIRE(ScriptInt.IsValid());

	AS_NAMESPACE_QUALIFIER asSCallAssessmentRequest Request;
	Request.HostCandidates.Add(WideCallable);
	Request.HostCandidates.Add(NarrowCallable);
	Request.Mode = AS_NAMESPACE_QUALIFIER asECallAssessmentMode::Complete;
	Request.Arguments.Add(IntFact(FString(), ScriptInt));

	const int32 Nodes = Run.Session->GetASTContext().GetNodeCount();
	const FString Projection = Run.Session->SerializeStableProjection();
	const FString BodyProjection = Run.Session->SerializeStableBodyProjection();
	const asUINT Pending = Run.Diagnostics.GetPendingCount();
	const TSharedRef<const AS_NAMESPACE_QUALIFIER asCDiagnosticResult, ESPMode::ThreadSafe> Before =
		Run.Diagnostics.CaptureResult();

	const AS_NAMESPACE_QUALIFIER asSCallAssessment FirstAssessment = Run.Session->GetSema().AssessCall(Request);
	const AS_NAMESPACE_QUALIFIER asSCallAssessment SecondAssessment = Run.Session->GetSema().AssessCall(Request);
	REQUIRE(FirstAssessment.Candidates.Num() == 2);
	int32 Unsupported = 0;
	int32 Viable = 0;
	const AS_NAMESPACE_QUALIFIER asSExternalCallable* Chosen = nullptr;
	for (const AS_NAMESPACE_QUALIFIER asSCandidateAssessment& Candidate : FirstAssessment.Candidates)
	{
		if (Candidate.Rejection == AS_NAMESPACE_QUALIFIER asECandidateRejection::UnsupportedDefault)
		{
			++Unsupported;
			CHECK_FALSE(Candidate.bViable);
		}
		if (Candidate.bViable)
		{
			++Viable;
			Chosen = Candidate.HostCallable.Function ? &Candidate.HostCallable : nullptr;
		}
	}
	CHECK(Unsupported == 1);
	CHECK(Viable == 1);
	REQUIRE(Chosen != nullptr);
	CHECK(Chosen->Function == Narrow);
	CHECK(SecondAssessment.SelectedIndex == FirstAssessment.SelectedIndex);
	CHECK(Run.Session->GetASTContext().GetNodeCount() == Nodes);
	CHECK(Run.Session->SerializeStableProjection() == Projection);
	CHECK(Run.Session->SerializeStableBodyProjection() == BodyProjection);
	CHECK(Run.Diagnostics.GetPendingCount() == Pending);
	CHECK(Run.Diagnostics.CaptureResult()->GetGroups().Num() == Before->GetGroups().Num());

	REQUIRE(Run.Session->AnalyzeBodies(1));
	auto* Function = Run.Function(TEXT("F"));
	REQUIRE(Function != nullptr);
	auto* Body = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCCompoundStmt>(Function->GetBody());
	REQUIRE(Body != nullptr);
	REQUIRE(Body->GetStatements().Num() == 1);
	auto* Return = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCReturnStmt>(Body->GetStatements()[0]);
	REQUIRE(Return != nullptr);
	auto* Call = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCCallExpr>(Return->GetValue());
	REQUIRE(Call != nullptr);
	auto* Callee = AS_NAMESPACE_QUALIFIER dyn_cast<AS_NAMESPACE_QUALIFIER asCDeclRefExpr>(Call->GetCallee());
	REQUIRE(Callee != nullptr);
	CHECK(Callee->GetExternalFunction() == Narrow);
}

TEST_CASE("AngelscriptCore.Tooling.CallAssessment.HostNumericInputsPreserveReferenceRulesAndExactOverloads", "[Tooling][CallAssessment]")
{
	FSessionRun Run({{TEXT("NumericAssessment.as"), TEXT("void F(int Value) {}")}});
	REQUIRE(Run.ResolveDeclarations());
	auto& Context = Run.Session->GetASTContext();
	auto& Registry = Context.GetTypeContext()->GetIdentityRegistry();
	const AS_NAMESPACE_QUALIFIER asCQualType Int = Run.Function(TEXT("F"))->GetParameters()[0]->GetResolvedQualType();
	AS_NAMESPACE_QUALIFIER asCQualType Bool;
	REQUIRE(AS_NAMESPACE_QUALIFIER asCQualType::TryCreate(
		Context.GetBuiltinType(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Bool),
		AS_NAMESPACE_QUALIFIER asETypeQualifiers::None,
		Bool));
	AS_NAMESPACE_QUALIFIER asSStableKey IntKey;
	REQUIRE(
		Context.GetTypeContext()->InternPrimitiveTypeUse(AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32, IntKey)
		== AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded);
	const auto Make = [&](const TCHAR* Name, AS_NAMESPACE_QUALIFIER asEPrimitiveType Primitive, AS_NAMESPACE_QUALIFIER asEParameterPassingMode Mode)
	{
		AS_NAMESPACE_QUALIFIER asSExternalCallable Callable;
		AS_NAMESPACE_QUALIFIER asETypeQualifiers Qualifiers = AS_NAMESPACE_QUALIFIER asETypeQualifiers::None;
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Parameter;
		Parameter.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Primitive;
		Parameter.Primitive = Primitive;
		if (Mode != AS_NAMESPACE_QUALIFIER asEParameterPassingMode::Value)
		{
			Parameter.Qualifiers = AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Reference;
			Qualifiers = AS_NAMESPACE_QUALIFIER asETypeQualifiers::Reference;
		}
		if (Mode == AS_NAMESPACE_QUALIFIER asEParameterPassingMode::In)
		{
			Parameter.Qualifiers = Parameter.Qualifiers | AS_NAMESPACE_QUALIFIER asETypeUseQualifiers::Const;
			Qualifiers = Qualifiers | AS_NAMESPACE_QUALIFIER asETypeQualifiers::Const;
		}
		AS_NAMESPACE_QUALIFIER asSStableKey ParameterKey;
		if (Registry.InternTypeUse(Parameter, ParameterKey) != AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded)
		{
			return Callable;
		}
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Identity;
		Identity.StableScope = TEXT("native-numeric-assessment");
		Identity.Name = Name;
		Identity.Kind = AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Global;
		Identity.ReturnType = IntKey;
		Identity.Parameters.Add({ParameterKey, Mode});
		if (Registry.InternFunction(Identity, Callable.Key) != AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded)
		{
			return Callable;
		}
		AS_NAMESPACE_QUALIFIER asSStableTypeUseDescriptor Signature;
		Signature.Kind = AS_NAMESPACE_QUALIFIER asETypeUseKind::Callable;
		Signature.ReturnType = IntKey;
		Signature.Parameters = Identity.Parameters;
		AS_NAMESPACE_QUALIFIER asSStableKey SignatureKey;
		AS_NAMESPACE_QUALIFIER asCQualType Formal;
		if (Registry.InternTypeUse(Signature, SignatureKey) != AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded
			|| !AS_NAMESPACE_QUALIFIER asCQualType::TryCreate(Context.GetBuiltinType(Primitive), Qualifiers, Formal))
		{
			return Callable;
		}
		Callable.Signature = Context.GetFunctionType(Int, {Formal}, SignatureKey, {Mode});
		Callable.ParameterNames.Add(TEXT("Value"));
		Callable.QualifiedName = Name;
		return Callable;
	};
	for (const auto Mode : {
		AS_NAMESPACE_QUALIFIER asEParameterPassingMode::Value,
		AS_NAMESPACE_QUALIFIER asEParameterPassingMode::In,
		AS_NAMESPACE_QUALIFIER asEParameterPassingMode::Out,
		AS_NAMESPACE_QUALIFIER asEParameterPassingMode::InOut})
	{
		const auto Callable = Make(TEXT("Convert"), AS_NAMESPACE_QUALIFIER asEPrimitiveType::Float64, Mode);
		CHECK(Callable.Signature != nullptr);
		CHECK_FALSE(Callable.Key.IsZero());
		AS_NAMESPACE_QUALIFIER asSCallAssessmentRequest Request;
		Request.Mode = AS_NAMESPACE_QUALIFIER asECallAssessmentMode::Complete;
		Request.HostCandidates.Add(Callable);
		auto Fact = IntFact(FString(), Int);
		Fact.ValueCategory = AS_NAMESPACE_QUALIFIER asEValueCategory::LValue;
		Request.Arguments.Add(Fact);
		const auto Result = Run.Session->GetSema().AssessCall(Request);
		REQUIRE(Result.Candidates.Num() == 1);
		const bool bExpectedViable =
			Mode == AS_NAMESPACE_QUALIFIER asEParameterPassingMode::Value
			|| Mode == AS_NAMESPACE_QUALIFIER asEParameterPassingMode::In;
		CHECK(Result.Candidates[0].bViable == bExpectedViable);
		Request.Arguments[0].QualType = Bool;
		CHECK_FALSE(Run.Session->GetSema().AssessCall(Request).Candidates[0].bViable);
	}
	AS_NAMESPACE_QUALIFIER asSCallAssessmentRequest Request;
	Request.Mode = AS_NAMESPACE_QUALIFIER asECallAssessmentMode::Complete;
	Request.HostCandidates.Add(Make(TEXT("Pick"), AS_NAMESPACE_QUALIFIER asEPrimitiveType::Float64, AS_NAMESPACE_QUALIFIER asEParameterPassingMode::Value));
	Request.HostCandidates.Add(Make(TEXT("Pick"), AS_NAMESPACE_QUALIFIER asEPrimitiveType::Int32, AS_NAMESPACE_QUALIFIER asEParameterPassingMode::Value));
	for (const auto& Callable : Request.HostCandidates)
	{
		CHECK(Callable.Signature != nullptr);
		CHECK_FALSE(Callable.Key.IsZero());
	}
	Request.Arguments.Add(IntFact(FString(), Int));
	const auto Result = Run.Session->GetSema().AssessCall(Request);
	REQUIRE(Result.Candidates.Num() == 2);
	CHECK(Result.Candidates[0].bViable);
	CHECK(Result.Candidates[1].bViable);
	CHECK(Result.SelectedIndex == 1);
	CHECK_FALSE(Result.bAmbiguous);
}
