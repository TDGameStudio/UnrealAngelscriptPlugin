#include "BindTestHarness.h"
#include "NativeEngine/SourceExecution/NativeSourceExecutionTestSupport.h"

#if WITH_ANGELSCRIPT_TESTS

struct FBindFixture_VMLinkingTests_VMLinking_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
public:
	void LinkResolvesOriginalFunctionPointers()
	{
		FSourceExecutionInput Input(TEXT("int Run() { return 42; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(), DescribeBuilderFailure(Builder)));
		asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
		ASSERT_THAT(IsNotNull(Function));
		FNativeEngineOwner Engine;
		ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder, true)));
		ASSERT_THAT(IsTrue(Engine.Ptr->FindFunction(Function->GetStableKey()) == Function));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		ASSERT_THAT(IsNotNull(Context));
		ASSERT_THAT(AreEqual(0, Context->Prepare(Function)));
		ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Context->Execute()));
		ASSERT_THAT(AreEqual(42, static_cast<int32>(Context->GetReturnDWord())));
		Context->Release();
	}

	void MissingDeclarationAndDuplicateModuleReject()
	{
		FSourceExecutionInput Input(TEXT("int Run() { return 1; } class Dup { int V; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(), DescribeBuilderFailure(Builder)));
		asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
		ASSERT_THAT(IsNotNull(Function));
		FNativeEngineOwner Engine;
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		ASSERT_THAT(AreNotEqual(0, Context->Prepare(Function)));
		ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder, true)));
		ASSERT_THAT(AreEqual(0, Context->Prepare(Function)));
		ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Context->Execute()));
		ASSERT_THAT(AreEqual(1, static_cast<int32>(Context->GetReturnDWord())));
		FSourceExecutionInput SecondInput(TEXT("class Dup { int V; }"));
		asCBuilder Second(SecondInput.Sources, SecondInput.Options);
		ASSERT_THAT(IsTrue(Second.RunThrough(), DescribeBuilderFailure(Second)));
		asCTypeInfo* Published = Engine.Ptr->FindType("", "Dup");
		asCTypeInfo* Candidate = nullptr;
		for (asCTypeInfo* Type : Second.GetDefinitions()->GetTypes()) if (Type->name == "Dup") Candidate = Type;
		ASSERT_THAT(IsNotNull(Published));
		ASSERT_THAT(IsNotNull(Candidate));
		ASSERT_THAT(IsTrue(Published->GetStableKey() == Candidate->GetStableKey(), TEXT("The same authored class keeps its declaration key across module changes")));

		ASSERT_THAT(AreEqual(asUINT(1), Engine.Ptr->GetModuleCount()));
		auto* PublishedModule = Engine.Ptr->GetModuleByIndex(0);
		const auto Before = Engine.Ptr->GetRegistrationCounts();
		ASSERT_THAT(IsNotNull(PublishedModule));
		ASSERT_THAT(AreEqual(asERegistrationResult::NameConflict, RegisterCompiledDefinitions(*Engine.Ptr, Second)));
		ASSERT_THAT(IsTrue(Engine.Ptr->GetModuleByIndex(0) == PublishedModule));
		ASSERT_THAT(IsTrue(Engine.Ptr->GetRegistrationCounts() == Before));
		ASSERT_THAT(IsTrue(Engine.Ptr->FindType("", "Dup") == Published));
		ASSERT_THAT(AreEqual(0, Context->Prepare(Function)));
		ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Context->Execute()));
		ASSERT_THAT(AreEqual(1, static_cast<int32>(Context->GetReturnDWord())));
		Context->Release();
	}
};

TEST_CASE("AngelscriptBind.NativeEngine.VMLinking.LinkResolvesOriginalFunctionPointers", "[NativeEngine][VMLinking]")
{
	FBindFixture_VMLinkingTests_VMLinking_0 FixtureInstance;
	FixtureInstance.LinkResolvesOriginalFunctionPointers();
}
TEST_CASE("AngelscriptBind.NativeEngine.VMLinking.MissingDeclarationAndDuplicateModuleReject", "[NativeEngine][VMLinking]")
{
	FBindFixture_VMLinkingTests_VMLinking_0 FixtureInstance;
	FixtureInstance.MissingDeclarationAndDuplicateModuleReject();
}


#endif
