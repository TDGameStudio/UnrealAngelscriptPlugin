#include "BindTestHarness.h"
#include "NativeEngine/SourceExecution/NativeSourceExecutionTestSupport.h"
#include "as_compile_output.h"
#include "as_engine_compile_registration.h"
#include "as_module.h"

#if WITH_ANGELSCRIPT_TESTS
struct FBindFixture_RegisteredGlobalFunctionsTests_RegisteredGlobalFunctions_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    void ModulesExposeTheirOwnGlobalFunctions()
    {
        FSourceExecutionInput Input(TArray<TPair<FString, FString>>{
            {TEXT("First.as"), TEXT("int First() { return 17; } namespace Names { int Scoped() { return 23; } } class Unit { int Method() { return 1; } }")},
            {TEXT("Second.as"), TEXT("int Second() { return 29; }")},
        });
        asCBuilder Builder(Input.Sources, Input.Options);
        ASSERT_THAT(IsTrue(Builder.RunThrough(), *DescribeBuilderFailure(Builder)));
        asCScriptFunction* First = FindSourceFunction(Builder, "First");
        asCScriptFunction* Second = FindSourceFunction(Builder, "Second");
        ASSERT_THAT(IsNotNull(First)); ASSERT_THAT(IsNotNull(Second));
        FNativeEngineOwner Engine; ASSERT_THAT(IsNotNull(Engine.Ptr));
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder)));
        asCModule* A = static_cast<asCModule*>(Engine.Ptr->GetModule("First.as"));
        asCModule* B = static_cast<asCModule*>(Engine.Ptr->GetModule("Second.as"));
        ASSERT_THAT(IsNotNull(A)); ASSERT_THAT(IsNotNull(B));
        ASSERT_THAT(AreEqual(asUINT(2), A->GetFunctionCount()));
        ASSERT_THAT(AreEqual(asUINT(1), B->GetFunctionCount()));
        ASSERT_THAT(IsTrue(A->GetFunctionByName("First") == First));
        ASSERT_THAT(IsTrue(B->GetFunctionByName("Second") == Second));
        ASSERT_THAT(IsNull(A->GetFunctionByName("Second")));
        ASSERT_THAT(IsNull(B->GetFunctionByName("First")));
        ASSERT_THAT(IsTrue(First->module == A));
        ASSERT_THAT(IsTrue(Second->module == B));
        ASSERT_THAT(AreEqual(0, A->SetDefaultNamespace("Names")));
        asCScriptFunction* Scoped = static_cast<asCScriptFunction*>(A->GetFunctionByName("Scoped"));
        ASSERT_THAT(IsNotNull(Scoped)); ASSERT_THAT(IsTrue(Scoped->module == A));
    }

    void GlobalOnlyModuleSupportsIndexAndNameLookup()
    {
        FSourceExecutionInput Input(TEXT("int Answer() { return 41; }"));
        asCBuilder Builder(Input.Sources, Input.Options);
        ASSERT_THAT(IsTrue(Builder.RunThrough(), *DescribeBuilderFailure(Builder)));
        asCScriptFunction* Answer = FindSourceFunction(Builder, "Answer"); ASSERT_THAT(IsNotNull(Answer));
        FNativeEngineOwner Engine; ASSERT_THAT(IsNotNull(Engine.Ptr));
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder)));
        asCModule* Module = static_cast<asCModule*>(Engine.Ptr->GetModule("Main.as")); ASSERT_THAT(IsNotNull(Module));
        ASSERT_THAT(AreEqual(asUINT(1), Module->GetFunctionCount()));
        ASSERT_THAT(IsTrue(Module->GetFunctionByIndex(0) == Answer));
        ASSERT_THAT(IsTrue(Module->GetFunctionByName("Answer") == Answer));
        ASSERT_THAT(IsNull(Module->GetFunctionByIndex(1)));
    }

    void DiscardClearsOnlyTheOwningModuleAssociation()
    {
        FSourceExecutionInput Input(TArray<TPair<FString, FString>>{
            {TEXT("First.as"), TEXT("int First() { return 17; }")},
            {TEXT("Second.as"), TEXT("int Second() { return 29; }")},
        });
        asCBuilder Builder(Input.Sources, Input.Options);
        ASSERT_THAT(IsTrue(Builder.RunThrough(), *DescribeBuilderFailure(Builder)));
        asCScriptFunction* First = FindSourceFunction(Builder, "First");
        asCScriptFunction* Second = FindSourceFunction(Builder, "Second");
        ASSERT_THAT(IsNotNull(First)); ASSERT_THAT(IsNotNull(Second));
        FNativeEngineOwner Engine; ASSERT_THAT(IsNotNull(Engine.Ptr));
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder)));
        asCModule* A = static_cast<asCModule*>(Engine.Ptr->GetModule("First.as"));
        asCModule* B = static_cast<asCModule*>(Engine.Ptr->GetModule("Second.as"));
        ASSERT_THAT(IsNotNull(A)); ASSERT_THAT(IsNotNull(B));
        ASSERT_THAT(IsTrue(First->module == A));
        A->Discard(); Engine.Ptr->DeleteDiscardedModules();
        ASSERT_THAT(IsNull(Engine.Ptr->GetModule("First.as")));
        ASSERT_THAT(IsNull(First->module));
        ASSERT_THAT(IsTrue(Second->module == B));
        ASSERT_THAT(IsTrue(B->GetFunctionByName("Second") == Second));
    }
    void RemovingGlobalPreservesDefinitionOwnedMetadata()
    {
        FSourceExecutionInput Input(TEXT("int First() { return 17; } int Second() { return 29; }"));
        asCBuilder Builder(Input.Sources, Input.Options);
        ASSERT_THAT(IsTrue(Builder.RunThrough(), *DescribeBuilderFailure(Builder)));
        asCScriptFunction* First = FindSourceFunction(Builder, "First");
        asCScriptFunction* Second = FindSourceFunction(Builder, "Second");
        ASSERT_THAT(IsNotNull(First)); ASSERT_THAT(IsNotNull(Second));
        FNativeEngineOwner Engine; ASSERT_THAT(IsNotNull(Engine.Ptr));
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder)));
        auto* Module = static_cast<asCModule*>(Engine.Ptr->GetModule("Main.as")); ASSERT_THAT(IsNotNull(Module));
        ASSERT_THAT(AreEqual(asUINT(2), Module->GetFunctionCount()));
        const auto Key = First->GetStableKey();
        ASSERT_THAT(AreEqual(0, Module->RemoveFunction(First)));
        ASSERT_THAT(AreEqual(asUINT(1), Module->GetFunctionCount()));
        ASSERT_THAT(IsNull(Module->GetFunctionByName("First")));
        ASSERT_THAT(IsNull(First->module));
        ASSERT_THAT(IsNotNull(First->GetDefinitions()));
        ASSERT_THAT(IsTrue(First->GetStableKey() == Key));
        ASSERT_THAT(IsTrue(First->GetStableByteCode().Num() > 0));
        ASSERT_THAT(IsTrue(Module->GetFunctionByName("Second") == Second));
    }
    void RetiringDefinitionsClearsBorrowedModuleFunctionViews()
    {
        FSourceExecutionInput Input(TEXT("int First() { return 17; } int Second() { return 29; }"));
        asCBuilder Builder(Input.Sources, Input.Options);
        ASSERT_THAT(IsTrue(Builder.RunThrough(), *DescribeBuilderFailure(Builder)));
        asCDefinitions* Definitions = Builder.GetDefinitions(); ASSERT_THAT(IsNotNull(Definitions));
        FNativeEngineOwner Engine; ASSERT_THAT(IsNotNull(Engine.Ptr));
        ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder)));
        auto* Module = static_cast<asCModule*>(Engine.Ptr->GetModule("Main.as")); ASSERT_THAT(IsNotNull(Module));
        ASSERT_THAT(AreEqual(asUINT(2), Module->GetFunctionCount()));
        Engine.Ptr->RetireDefinitionSets(MakeArrayView(&Definitions, 1));
        ASSERT_THAT(AreEqual(asUINT(0), Module->GetFunctionCount()));
        ASSERT_THAT(IsNull(Module->GetFunctionByName("First")));
        ASSERT_THAT(IsNull(Module->GetFunctionByIndex(0)));
    }
};

TEST_CASE("AngelscriptBind.NativeEngine.RegisteredGlobalFunctions.ModulesExposeTheirOwnGlobalFunctions", "[NativeEngine][RegisteredGlobalFunctions]")
{
	FBindFixture_RegisteredGlobalFunctionsTests_RegisteredGlobalFunctions_0 FixtureInstance;
	FixtureInstance.ModulesExposeTheirOwnGlobalFunctions();
}
TEST_CASE("AngelscriptBind.NativeEngine.RegisteredGlobalFunctions.GlobalOnlyModuleSupportsIndexAndNameLookup", "[NativeEngine][RegisteredGlobalFunctions]")
{
	FBindFixture_RegisteredGlobalFunctionsTests_RegisteredGlobalFunctions_0 FixtureInstance;
	FixtureInstance.GlobalOnlyModuleSupportsIndexAndNameLookup();
}
TEST_CASE("AngelscriptBind.NativeEngine.RegisteredGlobalFunctions.DiscardClearsOnlyTheOwningModuleAssociation", "[NativeEngine][RegisteredGlobalFunctions]")
{
	FBindFixture_RegisteredGlobalFunctionsTests_RegisteredGlobalFunctions_0 FixtureInstance;
	FixtureInstance.DiscardClearsOnlyTheOwningModuleAssociation();
}
TEST_CASE("AngelscriptBind.NativeEngine.RegisteredGlobalFunctions.RemovingGlobalPreservesDefinitionOwnedMetadata", "[NativeEngine][RegisteredGlobalFunctions]")
{
	FBindFixture_RegisteredGlobalFunctionsTests_RegisteredGlobalFunctions_0 FixtureInstance;
	FixtureInstance.RemovingGlobalPreservesDefinitionOwnedMetadata();
}
TEST_CASE("AngelscriptBind.NativeEngine.RegisteredGlobalFunctions.RetiringDefinitionsClearsBorrowedModuleFunctionViews", "[NativeEngine][RegisteredGlobalFunctions]")
{
	FBindFixture_RegisteredGlobalFunctionsTests_RegisteredGlobalFunctions_0 FixtureInstance;
	FixtureInstance.RetiringDefinitionsClearsBorrowedModuleFunctionViews();
}

#endif
