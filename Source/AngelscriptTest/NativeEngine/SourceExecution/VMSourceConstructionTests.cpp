#include "CQTest.h"
#include "NativeSourceExecutionTestSupport.h"
#include "frontend/AST/as_ast_codec.h"
#include "frontend/Compile/as_compilation_session.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
TEST_CLASS_WITH_FLAGS(VMSourceConstruction, "Angelscript.UnitTest.NativeEngine.SourceExecution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	void CheckInt(const FString& Source, int32 Expected, int32 Argument = 0)
	{
		FSourceExecutionInput Input(Source);
		asCBuilder Builder(Input.Sources, Input.Options);
		const bool bBuilt = Builder.RunThrough();
		ASSERT_THAT(IsTrue(bBuilt, DescribeBuilderFailure(Builder)));
		FSessionEmission Emitted = EmitFromSession(Builder);
		ASSERT_THAT(AreEqual(asEByteCodeImageStatus::Succeeded, Emitted.Status));
		asCScriptFunction* Run = FindSourceFunction(Builder, "Run");
		ASSERT_THAT(IsNotNull(Run));
		FNativeEngineOwner Engine;
		ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder)));
		asCExecutableSnapshot* Snapshot = nullptr;
		ASSERT_THAT(AreEqual(asEByteCodeLinkStatus::Succeeded, asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot)));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		ASSERT_THAT(AreEqual(0, Context->Prepare(Run)));
		if (Run->GetParamCount() > 0) ASSERT_THAT(AreEqual(0, Context->SetArgDWord(0, Argument)));
		const int32 Status = Context->Execute();
		const int32 Result = static_cast<int32>(Context->GetReturnDWord());
		Context->Release();
		Snapshot->Release();
		ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Status));
		ASSERT_THAT(AreEqual(Expected, Result));
	}
public:
    TEST_METHOD(ExpressionTemporariesEndBeforeTheNextStatement)
    {
        CheckInt(TEXT("int Count; class Leaf { ~Leaf() { Count+=1; } } int Run() { Leaf(); return Count; }"),1);
    }
    TEST_METHOD(HandleAssignmentReleasesItsConstructionTemporaryAtTheStatementBoundary)
    {
        CheckInt(TEXT("int Count; class Leaf { ~Leaf() { Count+=1; } } int Run() { Leaf@ Held; Held=Leaf(); Held=nullptr; return Count; }"),1);
    }
    TEST_METHOD(FullExpressionCleanupKeepsEarlierLexicalOwnersAlive)
    {
        CheckInt(TEXT("int Order; class Leaf { int Number; Leaf(int N) { Number=N; } ~Leaf() { Order=Order*10+Number; } } int Run() { Leaf Named(1); Leaf(2); return Order; }"),2);
    }
	TEST_METHOD(OwnedClassMemberIsDestroyedWithItsOwner)
	{
		CheckInt(TEXT("int Count; class Leaf { int Number = 9; ~Leaf() { Count += 1; } } class Owner { Leaf Value; } int Run() { { Owner V; } return Count; }"), 1);
	}
	TEST_METHOD(InheritedDestructorsRunDerivedThenBase)
	{
		CheckInt(TEXT("int Order; class Base { ~Base() { Order = Order * 10 + 1; } } class Derived : Base { ~Derived() { Order = Order * 10 + 2; } } int Run() { { Derived V; } return Order; }"), 21);
	}
	TEST_METHOD(ImplicitConstructorInitializesMembersInDeclarationOrder)
	{
		CheckInt(TEXT("class Value { int First = 17; int Second = First + 5; } int Run() { Value V; return V.First * 100 + V.Second; }"), 1722);
	}
	TEST_METHOD(ImplicitDerivedConstructorInitializesOwnAndInheritedFields)
	{
		CheckInt(TEXT("class Base { int ParentReplicatedValue = 11; int ParentTrackedValue = 12; } class Derived : Base { int ChildOwnerOnlyValue = 21; int ChildTrackedValue = 22; } int Run() { Derived Value; return Value.ParentReplicatedValue * 1000000 + Value.ParentTrackedValue * 10000 + Value.ChildOwnerOnlyValue * 100 + Value.ChildTrackedValue; }"), 11122122);
	}
	TEST_METHOD(AuthoredConstructorRunsAfterMemberInitialization)
	{
		CheckInt(TEXT("class Value { int First = 17; int Second = First + 5; Value() { Second += 5; } } int Run() { Value V; return V.First * 100 + V.Second; }"), 1727);
	}
	TEST_METHOD(InheritedConstructorInitializesBaseBeforeDerived)
	{
		CheckInt(TEXT("class Base { int B = 7; Base() { B += 3; } } class Derived : Base { int D = B + 5; Derived() { B += 2; D += 1; } } int Run() { Derived V; return V.B * 100 + V.D; }"), 1216);
	}
	TEST_METHOD(ImplicitConstructorInitializesEmbeddedValueMembers)
	{
		CheckInt(TEXT("class Leaf { int Number = 9; } class Owner { Leaf Value; } int Run() { Owner V; return V.Value.Number; }"), 9);
	}
	TEST_METHOD(AuthoredMemberInitializerRetainsItsValueUntilOwnerDestruction)
	{
		CheckInt(TEXT("int Count; class Leaf { int Number; Leaf(int N) { Number = N; } ~Leaf() { Count += 1; } } class Owner { Leaf Value = Leaf(9); } int Run() { int State; { Owner O; State = O.Value.Number * 100 + Count * 10; } return State + Count; }"), 901);
	}
	TEST_METHOD(EachOwnerReceivesAnIndependentDefaultConstructedMember)
	{
		CheckInt(TEXT("class Leaf { int Number = 9; } class Owner { Leaf Value; } int Run() { Owner A; Owner B; A.Value.Number = 17; return A.Value.Number * 100 + B.Value.Number; }"), 1709);
	}
	TEST_METHOD(ImportedPropertyIdentitySurvivesASTCodecRoundTrip)
	{
		auto Types = MakeShared<asCTypeContext, ESPMode::ThreadSafe>();
		FSourceExecutionInput BaseInput(TEXT("class ImportedBase { int Value = 7; }"), Types, nullptr);
		BaseInput.Options.StableScope = TEXT("construction-import-base");
		asCBuilder Base(BaseInput.Sources, BaseInput.Options);
		ASSERT_THAT(IsTrue(Base.RunThrough(asEBuilderStage::DefinitionsFrozen), DescribeBuilderFailure(Base)));
		TUniquePtr<asCDefinitions> Dependency = Base.TakeDefinitions();
		ASSERT_THAT(IsNotNull(Dependency.Get()));
		FSourceExecutionInput DerivedInput(TEXT("class ImportedDerived : ImportedBase { int Read() { return Value; } }"), Types, Dependency.Get());
		DerivedInput.Options.StableScope = TEXT("construction-import-derived");
		asCBuilder Derived(DerivedInput.Sources, DerivedInput.Options);
		ASSERT_THAT(IsTrue(Derived.RunThrough(asEBuilderStage::DefinitionsFrozen), DescribeBuilderFailure(Derived)));
		auto* Session = Derived.GetCompilationSession();
		asCASTProjection Projection;
		FString Error;
		ASSERT_THAT(IsTrue(asCASTProjection::Build(Session->GetASTContext(), Session->GetTranslationUnit(), Projection, Error), Error));
		int32 ExternalProperties = 0;
		for (const auto& Record : Projection.GetRecords())
			for (const auto& Reference : Record.CrossReferences)
				if (Reference.Kind == asEASTCrossReferenceKind::MemberDeclaration && Reference.LocalIndex == 0)
				{
					asSDeclarationIdentityDescriptor Identity;
					ASSERT_THAT(AreEqual(asETypeIdentityStatus::Succeeded, Types->GetIdentityRegistry().ResolveDeclaration(Reference.StableIdentity, Identity)));
					ASSERT_THAT(AreEqual(asEDeclarationIdentityKind::Property, Identity.Kind));
					ASSERT_THAT(AreEqual(FString(TEXT("Value")), Identity.Name));
					++ExternalProperties;
				}
		ASSERT_THAT(AreEqual(1, ExternalProperties));
		TArray<uint8> Bytes;
		ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Encode(Projection, Bytes)));
		asCASTProjection Decoded;
		ASSERT_THAT(AreEqual(asEASTCodecStatus::Succeeded, asCASTCodec::Decode(Bytes, Decoded)));
		ASSERT_THAT(IsTrue(Projection.Equals(Decoded)));
		ASSERT_THAT(IsTrue(Decoded.ValidateIdentities(Types->GetIdentityRegistry(), Error), Error));
	}
	TEST_METHOD(ParameterizedConstructorDoesNotInventADefaultOverload)
	{
		FSourceExecutionInput Input(TEXT("class Value { Value(int Number) {} } int Run() { Value V; return 0; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		const bool bBuilt = Builder.RunThrough();
		ASSERT_THAT(IsFalse(bBuilt, TEXT("A user-declared parameterized constructor suppresses an implicit zero-argument overload")));
	}
};
#endif
