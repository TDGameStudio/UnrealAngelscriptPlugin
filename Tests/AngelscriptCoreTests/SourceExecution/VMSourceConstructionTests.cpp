#include "TestHarness.h"
#include "NativeSourceExecutionTestSupport.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/Compile/as_compilation_session.h"


namespace VMSourceConstructionTestHelpers
{
void CheckInt(const FString& Source, int32 Expected, int32 Argument = 0)
{
	FSourceExecutionInput Input(Source);
	asCBuilder Builder(Input.Sources, Input.Options);
	const bool bBuilt = Builder.RunThrough();
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Builder)))); CHECK(bBuilt); }
	FSessionEmission Emitted = EmitFromSession(Builder);
	CHECK(Emitted.Status == asEByteCodeImageStatus::Succeeded);
	asCScriptFunction* Run = FindSourceFunction(Builder, "Run");
	REQUIRE(Run != nullptr);
	FNativeEngineOwner Engine;
	CHECK(RegisterCompiledDefinitions(*Engine.Ptr, Builder) == asERegistrationResult::Succeeded);
	asCExecutableSnapshot* Snapshot = nullptr;
	CHECK(asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) == asEByteCodeLinkStatus::Succeeded);
	asIScriptContext* Context = Engine.Ptr->CreateContext();
	CHECK(Context->Prepare(Run) == 0);
	if (Run->GetParamCount() > 0) CHECK(Context->SetArgDWord(0, Argument) == 0);
	const int32 Status = Context->Execute();
	const int32 Result = static_cast<int32>(Context->GetReturnDWord());
	Context->Release();
	Snapshot->Release();
	CHECK(Status == asEXECUTION_FINISHED);
	CHECK(Result == Expected);
}


TEST_CASE("AngelscriptCore.SourceExecution.VMSourceConstruction.ExpressionTemporariesEndBeforeTheNextStatement", "[SourceExecution][VMSourceConstruction]")
{
    CheckInt(TEXT("int Count; class Leaf { ~Leaf() { Count+=1; } } int Run() { Leaf(); return Count; }"),1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceConstruction.HandleAssignmentReleasesItsConstructionTemporaryAtTheStatementBoundary", "[SourceExecution][VMSourceConstruction]")
{
    CheckInt(TEXT("int Count; class Leaf { ~Leaf() { Count+=1; } } int Run() { Leaf@ Held; Held=Leaf(); Held=nullptr; return Count; }"),1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceConstruction.FullExpressionCleanupKeepsEarlierLexicalOwnersAlive", "[SourceExecution][VMSourceConstruction]")
{
    CheckInt(TEXT("int Order; class Leaf { int Number; Leaf(int N) { Number=N; } ~Leaf() { Order=Order*10+Number; } } int Run() { Leaf Named(1); Leaf(2); return Order; }"),2);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceConstruction.OwnedClassMemberIsDestroyedWithItsOwner", "[SourceExecution][VMSourceConstruction]")
{
	CheckInt(TEXT("int Count; class Leaf { int Number = 9; ~Leaf() { Count += 1; } } class Owner { Leaf Value; } int Run() { { Owner V; } return Count; }"), 1);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceConstruction.InheritedDestructorsRunDerivedThenBase", "[SourceExecution][VMSourceConstruction]")
{
	CheckInt(TEXT("int Order; class Base { ~Base() { Order = Order * 10 + 1; } } class Derived : Base { ~Derived() { Order = Order * 10 + 2; } } int Run() { { Derived V; } return Order; }"), 21);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceConstruction.ImplicitConstructorInitializesMembersInDeclarationOrder", "[SourceExecution][VMSourceConstruction]")
{
	CheckInt(TEXT("class Value { int First = 17; int Second = First + 5; } int Run() { Value V; return V.First * 100 + V.Second; }"), 1722);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceConstruction.ImplicitDerivedConstructorInitializesOwnAndInheritedFields", "[SourceExecution][VMSourceConstruction]")
{
	CheckInt(TEXT("class Base { int ParentReplicatedValue = 11; int ParentTrackedValue = 12; } class Derived : Base { int ChildOwnerOnlyValue = 21; int ChildTrackedValue = 22; } int Run() { Derived Value; return Value.ParentReplicatedValue * 1000000 + Value.ParentTrackedValue * 10000 + Value.ChildOwnerOnlyValue * 100 + Value.ChildTrackedValue; }"), 11122122);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceConstruction.AuthoredConstructorRunsAfterMemberInitialization", "[SourceExecution][VMSourceConstruction]")
{
	CheckInt(TEXT("class Value { int First = 17; int Second = First + 5; Value() { Second += 5; } } int Run() { Value V; return V.First * 100 + V.Second; }"), 1727);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceConstruction.InheritedConstructorInitializesBaseBeforeDerived", "[SourceExecution][VMSourceConstruction]")
{
	CheckInt(TEXT("class Base { int B = 7; Base() { B += 3; } } class Derived : Base { int D = B + 5; Derived() { B += 2; D += 1; } } int Run() { Derived V; return V.B * 100 + V.D; }"), 1216);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceConstruction.ImplicitConstructorInitializesEmbeddedValueMembers", "[SourceExecution][VMSourceConstruction]")
{
	CheckInt(TEXT("class Leaf { int Number = 9; } class Owner { Leaf Value; } int Run() { Owner V; return V.Value.Number; }"), 9);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceConstruction.AuthoredMemberInitializerRetainsItsValueUntilOwnerDestruction", "[SourceExecution][VMSourceConstruction]")
{
	CheckInt(TEXT("int Count; class Leaf { int Number; Leaf(int N) { Number = N; } ~Leaf() { Count += 1; } } class Owner { Leaf Value = Leaf(9); } int Run() { int State; { Owner O; State = O.Value.Number * 100 + Count * 10; } return State + Count; }"), 901);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceConstruction.EachOwnerReceivesAnIndependentDefaultConstructedMember", "[SourceExecution][VMSourceConstruction]")
{
	CheckInt(TEXT("class Leaf { int Number = 9; } class Owner { Leaf Value; } int Run() { Owner A; Owner B; A.Value.Number = 17; return A.Value.Number * 100 + B.Value.Number; }"), 1709);
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceConstruction.ImportedPropertyIdentitySurvivesASTCodecRoundTrip", "[SourceExecution][VMSourceConstruction]")
{
	auto Types = MakeShared<asCTypeContext, ESPMode::ThreadSafe>();
	FSourceExecutionInput BaseInput(TEXT("class ImportedBase { int Value = 7; }"), Types, nullptr);
	BaseInput.Options.StableScope = TEXT("construction-import-base");
	asCBuilder Base(BaseInput.Sources, BaseInput.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Base)))); CHECK(Base.RunThrough(asEBuilderStage::DefinitionsFrozen)); }
	TUniquePtr<asCDefinitions> Dependency = Base.TakeDefinitions();
	REQUIRE(Dependency.Get() != nullptr);
	FSourceExecutionInput DerivedInput(TEXT("class ImportedDerived : ImportedBase { int Read() { return Value; } }"), Types, Dependency.Get());
	DerivedInput.Options.StableScope = TEXT("construction-import-derived");
	asCBuilder Derived(DerivedInput.Sources, DerivedInput.Options);
	{ INFO(TCHAR_TO_UTF8(*(DescribeBuilderFailure(Derived)))); CHECK(Derived.RunThrough(asEBuilderStage::DefinitionsFrozen)); }
	auto* Session = Derived.GetCompilationSession();
	asCASTProjection Projection;
	FString Error;
	{ INFO(TCHAR_TO_UTF8(*(Error))); CHECK(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error)); }
	int32 ExternalProperties = 0;
	for (const auto& Record : Projection.GetRecords())
		for (const auto& Reference : Record.CrossReferences)
			if (Reference.Kind == asEASTCrossReferenceKind::MemberDeclaration && Reference.LocalIndex == 0)
			{
				asSDeclarationIdentityDescriptor Identity;
				CHECK(Types->GetIdentityRegistry().ResolveDeclaration(Reference.StableIdentity, Identity) == asETypeIdentityStatus::Succeeded);
				CHECK(Identity.Kind == asEDeclarationIdentityKind::Property);
				CHECK(Identity.Name == FString(TEXT("Value")));
				++ExternalProperties;
			}
	CHECK(ExternalProperties == 1);
	TArray<uint8> Bytes;
	CHECK(asCASTCodec::Encode(Projection, Bytes) == asEASTCodecStatus::Succeeded);
	asCASTProjection Decoded;
	CHECK(asCASTCodec::Decode(Bytes, Decoded) == asEASTCodecStatus::Succeeded);
	CHECK(Projection.Equals(Decoded));
	{ INFO(TCHAR_TO_UTF8(*(Error))); CHECK(Decoded.ValidateIdentities(Types->GetIdentityRegistry(), Error)); }
}

TEST_CASE("AngelscriptCore.SourceExecution.VMSourceConstruction.ParameterizedConstructorDoesNotInventADefaultOverload", "[SourceExecution][VMSourceConstruction]")
{
	FSourceExecutionInput Input(TEXT("class Value { Value(int Number) {} } int Run() { Value V; return 0; }"));
	asCBuilder Builder(Input.Sources, Input.Options);
	const bool bBuilt = Builder.RunThrough();
	{ INFO(TCHAR_TO_UTF8(TEXT("A user-declared parameterized constructor suppresses an implicit zero-argument overload"))); CHECK_FALSE(bBuilt); }
}
}

