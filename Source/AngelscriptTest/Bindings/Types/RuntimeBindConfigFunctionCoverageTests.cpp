#include "CQTest.h"
#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptType.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeUhtCoverageTestTypes.h"
#include "Binds/Helper_FunctionSignature.h"
#include "Testing/AngelscriptUhtOverloadCoverageTypes.h"
#include "ClassGenerator/ASClass.h"
#include "FunctionLibraries/RuntimeFloatCurveMixinLibrary.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "StartAngelscriptHeaders.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace BindConfigFunctionCoveragePrivate
{
    struct FCurrentBindConfigRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture;
        explicit FCurrentBindConfigRuntime(FAutomationTestBase& Test):Fixture(Test){}
        FAngelscriptEngine* Start(const TCHAR* Name)
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Fixture.Compile(FName(Name),FString(Name)+TEXT(".as"),TEXT("int BindConfigHostSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Fixture.CompiledOwner->GetScriptEngine());
        }
    };
TEST_CLASS_WITH_FLAGS(BindConfigFunctionCoverage, "Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	static bool IsFunctionEntryBound(const FAngelscriptFunctionBinding& Entry)
	{
		FGenericFuncPtr FuncPtr = Entry.FunctionPointer;
		return FuncPtr.IsBound() && Entry.FunctionCaller.IsBound();
	}

	static bool AreFunctionEntriesEqual(
		const FAngelscriptFunctionBinding& Left,
		const FAngelscriptFunctionBinding& Right)
	{
		return FMemory::Memcmp(&Left.FunctionPointer, &Right.FunctionPointer, sizeof(FGenericFuncPtr)) == 0
			&& FMemory::Memcmp(
				&Left.FunctionCaller,
				&Right.FunctionCaller,
				sizeof(ASAutoCaller::FunctionCaller)) == 0;
	}

	static void CDECL NoOpGeneric(asIScriptGeneric* Generic)
	{
		(void)Generic;
	}

public:
	TEST_METHOD(GeneratedBlueprintCallableEntriesPopulateClassMaps)
	{
		UFunction* DestroyActorFunction = AActor::StaticClass()->FindFunctionByName(TEXT("K2_DestroyActor"));
		UFunction* GetPlayerControllerFunction = UGameplayStatics::StaticClass()->FindFunctionByName(TEXT("GetPlayerController"));
		UFunction* IsDeveloperOnlyFunction = UASClass::StaticClass()->FindFunctionByName(TEXT("IsDeveloperOnly"));
		if (!this->Assert.IsNotNull(DestroyActorFunction, TEXT("GeneratedBlueprintCallableEntriesPopulateClassMaps should find AActor::K2_DestroyActor"))
			|| !this->Assert.IsNotNull(GetPlayerControllerFunction, TEXT("GeneratedBlueprintCallableEntriesPopulateClassMaps should find UGameplayStatics::GetPlayerController"))
			|| !this->Assert.IsNotNull(IsDeveloperOnlyFunction, TEXT("GeneratedBlueprintCallableEntriesPopulateClassMaps should find UASClass::IsDeveloperOnly")))
		{ return; }

		FCurrentBindConfigRuntime Runtime(*TestRunner);
		FAngelscriptEngine* Engine=Runtime.Start(TEXT("ASBindConfigNative"));
		if (!this->Assert.IsTrue(Engine!=nullptr, TEXT("GeneratedBlueprintCallableEntriesPopulateClassMaps should create a testing engine"))) { return; }
		FAngelscriptEngineScope EngineScope(*Engine);
		FAngelscriptBinds Binds(*Engine);

		auto& ClassFunctionBindings = Binds.GetTargetBindState().ClassFunctionBindings;
		const TMap<FString, FAngelscriptFunctionBinding>* ActorEntries = ClassFunctionBindings.Find(AActor::StaticClass());
		const TMap<FString, FAngelscriptFunctionBinding>* GameplayStaticsEntries = ClassFunctionBindings.Find(UGameplayStatics::StaticClass());
		const TMap<FString, FAngelscriptFunctionBinding>* ScriptClassEntries = ClassFunctionBindings.Find(UASClass::StaticClass());
		if (!this->Assert.IsNotNull(ActorEntries, TEXT("GeneratedBlueprintCallableEntriesPopulateClassMaps should populate entries for AActor"))
			|| !this->Assert.IsNotNull(GameplayStaticsEntries, TEXT("GeneratedBlueprintCallableEntriesPopulateClassMaps should populate entries for UGameplayStatics"))
			|| !this->Assert.IsNotNull(ScriptClassEntries, TEXT("GeneratedBlueprintCallableEntriesPopulateClassMaps should populate entries for UASClass")))
		{ return; }

		const FAngelscriptFunctionBinding* DestroyActorEntry = ActorEntries->Find(DestroyActorFunction->GetName());
		const FAngelscriptFunctionBinding* GetPlayerControllerEntry = GameplayStaticsEntries->Find(GetPlayerControllerFunction->GetName());
		const FAngelscriptFunctionBinding* IsDeveloperOnlyEntry = ScriptClassEntries->Find(IsDeveloperOnlyFunction->GetName());
		if (!this->Assert.IsNotNull(DestroyActorEntry, TEXT("GeneratedBlueprintCallableEntriesPopulateClassMaps should register AActor::K2_DestroyActor"))
			|| !this->Assert.IsNotNull(GetPlayerControllerEntry, TEXT("GeneratedBlueprintCallableEntriesPopulateClassMaps should register UGameplayStatics::GetPlayerController"))
			|| !this->Assert.IsNotNull(IsDeveloperOnlyEntry, TEXT("GeneratedBlueprintCallableEntriesPopulateClassMaps should register UASClass::IsDeveloperOnly")))
		{ return; }

		(void)this->Assert.IsTrue(IsFunctionEntryBound(*IsDeveloperOnlyEntry), TEXT("GeneratedBlueprintCallableEntriesPopulateClassMaps should bind UASClass::IsDeveloperOnly to a direct native function entry"));
	}
	TEST_METHOD(RegisterFunctionBindingPreservesFirstRegistration)
	{
		FCurrentBindConfigRuntime Runtime(*TestRunner);
		FAngelscriptEngine* Engine=Runtime.Start(TEXT("ASBindConfigNative"));
		ASSERT_THAT(IsTrue(Engine!=nullptr, TEXT("The first-registration test should create an explicit engine")));
		FAngelscriptBinds Binds(*Engine);

		const FString FunctionName = TEXT("Automation_FirstRegistrationWins");
		const FAngelscriptFunctionBinding FirstEntry = { ERASE_METHOD_PTR(AActor, K2_DestroyActor, (), ERASE_ARGUMENT_PACK(void)) };
		const FAngelscriptFunctionBinding SecondEntry = { ERASE_NO_FUNCTION() };
		Binds.RegisterFunctionBindingForTarget(AActor::StaticClass(), FunctionName, FirstEntry);
		Binds.RegisterFunctionBindingForTarget(AActor::StaticClass(), FunctionName, SecondEntry);

		const TMap<FString, FAngelscriptFunctionBinding>* ActorEntries =
			Binds.GetTargetBindState().ClassFunctionBindings.Find(AActor::StaticClass());
		if (!this->Assert.IsNotNull(ActorEntries, TEXT("RegisterFunctionBindingPreservesFirstRegistration should create a function entry map for AActor"))) { return; }
		const FAngelscriptFunctionBinding* StoredEntry = ActorEntries->Find(FunctionName);
		if (!this->Assert.IsNotNull(StoredEntry, TEXT("RegisterFunctionBindingPreservesFirstRegistration should keep the first function entry"))) { return; }

		bool bOk = true;
		bOk &= this->Assert.IsTrue(IsFunctionEntryBound(*StoredEntry), TEXT("RegisterFunctionBindingPreservesFirstRegistration should keep the first registration bound"));
		bOk &= this->Assert.IsTrue(AreFunctionEntriesEqual(*StoredEntry, FirstEntry), TEXT("RegisterFunctionBindingPreservesFirstRegistration should preserve the first stored function pointer and caller"));
		bOk &= this->Assert.IsFalse(AreFunctionEntriesEqual(*StoredEntry, SecondEntry), TEXT("RegisterFunctionBindingPreservesFirstRegistration should ignore the later duplicate registration"));
		(void)bOk;
	}
	TEST_METHOD(BlueprintInternalUseOnlyCanBeOverriddenForAngelscript)
	{
UFunction* WithOverride = UAngelscriptUhtCoverageTestLibrary::StaticClass()->FindFunctionByName(TEXT("InternalCallableWithOverride"));
		UFunction* WithoutOverride = UAngelscriptUhtCoverageTestLibrary::StaticClass()->FindFunctionByName(TEXT("InternalCallableWithoutOverride"));
		if (!this->Assert.IsNotNull(WithOverride, TEXT("BlueprintInternalUseOnlyCanBeOverriddenForAngelscript should find the override test function"))
			|| !this->Assert.IsNotNull(WithoutOverride, TEXT("BlueprintInternalUseOnlyCanBeOverriddenForAngelscript should find the control test function")))
		{ return; }

		bool bOk = true;
		bOk &= this->Assert.IsTrue(WithoutOverride->HasMetaData(TEXT("BlueprintInternalUseOnly")), TEXT("BlueprintInternalUseOnlyCanBeOverriddenForAngelscript should keep the control function marked as BlueprintInternalUseOnly"));
		bOk &= this->Assert.IsTrue(WithOverride->HasMetaData(TEXT("UsableInAngelscript")), TEXT("BlueprintInternalUseOnlyCanBeOverriddenForAngelscript should mark the override function as UsableInAngelscript"));
		bOk &= this->Assert.IsFalse(FAngelscriptBinds::ShouldSkipBlueprintCallableFunction(WithOverride), TEXT("BlueprintInternalUseOnlyCanBeOverriddenForAngelscript should not skip override-marked functions"));
		bOk &= this->Assert.IsTrue(FAngelscriptBinds::ShouldSkipBlueprintCallableFunction(WithoutOverride), TEXT("BlueprintInternalUseOnlyCanBeOverriddenForAngelscript should still skip BlueprintInternalUseOnly functions without an override"));
		(void)bOk;
	}
	TEST_METHOD(FunctionLevelScriptMethodUsesFirstParameterAsMixin)
	{
		FCurrentBindConfigRuntime Runtime(*TestRunner);
		FAngelscriptEngine* Engine=Runtime.Start(TEXT("ASBindConfigNative"));
		if (!this->Assert.IsTrue(Engine!=nullptr, TEXT("FunctionLevelScriptMethodUsesFirstParameterAsMixin should create a testing engine"))) { return; }
		FAngelscriptEngineScope EngineScope(*Engine);
		FAngelscriptBinds Binds(*Engine);

		TSharedPtr<FAngelscriptType> HostType = FAngelscriptType::GetByClass(
			Binds.GetTargetTypeDatabase(),
			UObject::StaticClass());
		UFunction* ScriptMethodFunction = UAngelscriptUhtCoverageTestLibrary::StaticClass()->FindFunctionByName(TEXT("GetCoverageValue"));
		if (!this->Assert.IsTrue(HostType.IsValid(), TEXT("FunctionLevelScriptMethodUsesFirstParameterAsMixin should resolve a host type for signature construction"))
			|| !this->Assert.IsNotNull(ScriptMethodFunction, TEXT("FunctionLevelScriptMethodUsesFirstParameterAsMixin should find the ScriptMethod test function")))
		{ return; }

		FAngelscriptFunctionSignature Signature(HostType.ToSharedRef(), ScriptMethodFunction);
		bool bOk = true;
		bOk &= this->Assert.IsTrue(Signature.bStaticInUnreal, TEXT("FunctionLevelScriptMethodUsesFirstParameterAsMixin should keep the Unreal function static"));
		bOk &= this->Assert.IsFalse(Signature.bStaticInScript, TEXT("FunctionLevelScriptMethodUsesFirstParameterAsMixin should bind ScriptMethod functions as script members"));
		bOk &= this->Assert.AreEqual(0, Signature.ArgumentTypes.Num(), TEXT("FunctionLevelScriptMethodUsesFirstParameterAsMixin should remove the first parameter from the exposed signature"));
		bOk &= this->Assert.IsTrue(Signature.Declaration.Contains(TEXT("const")), TEXT("FunctionLevelScriptMethodUsesFirstParameterAsMixin should expose a const member declaration when the first parameter is const"));
		bOk &= this->Assert.IsTrue(Signature.Declaration.Contains(TEXT("GetCoverageValue")), TEXT("FunctionLevelScriptMethodUsesFirstParameterAsMixin should keep the generated script name"));
		(void)bOk;
	}
	TEST_METHOD(CallableWithoutWorldContextKeepsHiddenWorldContextButClearsTrait)
	{
		FCurrentBindConfigRuntime Runtime(*TestRunner);
		FAngelscriptEngine* Engine=Runtime.Start(TEXT("ASBindConfigNative"));
		if (!this->Assert.IsTrue(Engine!=nullptr, TEXT("CallableWithoutWorldContextKeepsHiddenWorldContextButClearsTrait should create a testing engine"))) { return; }
		FAngelscriptEngineScope EngineScope(*Engine);
		FAngelscriptBinds Binds(*Engine);

		TSharedPtr<FAngelscriptType> HostType = FAngelscriptType::GetByClass(
			Binds.GetTargetTypeDatabase(),
			UObject::StaticClass());
		UFunction* RequiredWorldContextFunction = UAngelscriptUhtCoverageTestLibrary::StaticClass()->FindFunctionByName(TEXT("RequiresWorldContext"));
		UFunction* OptionalWorldContextFunction = UAngelscriptUhtCoverageTestLibrary::StaticClass()->FindFunctionByName(TEXT("CallableWithoutWorldContext"));
		if (!this->Assert.IsTrue(HostType.IsValid(), TEXT("CallableWithoutWorldContextKeepsHiddenWorldContextButClearsTrait should resolve a host type for signature construction"))
			|| !this->Assert.IsNotNull(RequiredWorldContextFunction, TEXT("CallableWithoutWorldContextKeepsHiddenWorldContextButClearsTrait should find the required world-context function"))
			|| !this->Assert.IsNotNull(OptionalWorldContextFunction, TEXT("CallableWithoutWorldContextKeepsHiddenWorldContextButClearsTrait should find the optional world-context function")))
		{ return; }

		FAngelscriptFunctionSignature RequiredSignature(HostType.ToSharedRef(), RequiredWorldContextFunction);
		FAngelscriptFunctionSignature OptionalSignature(HostType.ToSharedRef(), OptionalWorldContextFunction);
		FAngelscriptBoundFunction RequiredBoundFunction =
			Binds.BindGlobalGenericFunctionForTarget(RequiredSignature.Declaration, &NoOpGeneric);
		FAngelscriptBoundFunction OptionalBoundFunction =
			Binds.BindGlobalGenericFunctionForTarget(OptionalSignature.Declaration, &NoOpGeneric);
		RequiredSignature.ModifyScriptFunction(RequiredBoundFunction);
		OptionalSignature.ModifyScriptFunction(OptionalBoundFunction);

		auto* RequiredScriptFunction = reinterpret_cast<asCScriptFunction*>(
			Engine->GetScriptEngine()->GetFunctionById(RequiredBoundFunction.GetFunctionId()));
		auto* OptionalScriptFunction = reinterpret_cast<asCScriptFunction*>(
			Engine->GetScriptEngine()->GetFunctionById(OptionalBoundFunction.GetFunctionId()));
		if (!this->Assert.IsNotNull(RequiredScriptFunction, TEXT("CallableWithoutWorldContextKeepsHiddenWorldContextButClearsTrait should create a script function for the required world-context case"))
			|| !this->Assert.IsNotNull(OptionalScriptFunction, TEXT("CallableWithoutWorldContextKeepsHiddenWorldContextButClearsTrait should create a script function for the optional world-context case")))
		{ return; }

		bool bOk = true;
		bOk &= this->Assert.AreEqual(0, RequiredScriptFunction->hiddenArgumentIndex, TEXT("CallableWithoutWorldContextKeepsHiddenWorldContextButClearsTrait should hide the world-context argument for required functions"));
		bOk &= this->Assert.AreEqual(0, OptionalScriptFunction->hiddenArgumentIndex, TEXT("CallableWithoutWorldContextKeepsHiddenWorldContextButClearsTrait should hide the world-context argument for callable-without-world-context functions"));
		bOk &= this->Assert.IsTrue(RequiredScriptFunction->traits.GetTrait(asTRAIT_USES_WORLDCONTEXT), TEXT("CallableWithoutWorldContextKeepsHiddenWorldContextButClearsTrait should mark required world-context functions with the world-context trait"));
		bOk &= this->Assert.IsFalse(OptionalScriptFunction->traits.GetTrait(asTRAIT_USES_WORLDCONTEXT), TEXT("CallableWithoutWorldContextKeepsHiddenWorldContextButClearsTrait should not mark callable-without-world-context functions with the world-context trait"));
		(void)bOk;
	}
	TEST_METHOD(ScriptAllowTemporaryThisAppendsAcceptTemporaryThis)
	{
		FCurrentBindConfigRuntime Runtime(*TestRunner);
		FAngelscriptEngine* Engine=Runtime.Start(TEXT("ASBindConfigNative"));
		if (!this->Assert.IsTrue(Engine!=nullptr, TEXT("ScriptAllowTemporaryThisAppendsAcceptTemporaryThis should create a testing engine"))) { return; }
		FAngelscriptEngineScope EngineScope(*Engine);
		FAngelscriptBinds Binds(*Engine);

		TSharedPtr<FAngelscriptType> HostType = FAngelscriptType::GetByClass(
			Binds.GetTargetTypeDatabase(),
			UObject::StaticClass());
		UFunction* TemporaryThisFunction = UAngelscriptUhtCoverageTestLibrary::StaticClass()->FindFunctionByName(TEXT("GetTemporaryThisValue"));
		if (!this->Assert.IsTrue(HostType.IsValid(), TEXT("ScriptAllowTemporaryThisAppendsAcceptTemporaryThis should resolve the host type"))
			|| !this->Assert.IsNotNull(TemporaryThisFunction, TEXT("ScriptAllowTemporaryThisAppendsAcceptTemporaryThis should find the test function")))
		{ return; }

		FAngelscriptFunctionSignature Signature(HostType.ToSharedRef(), TemporaryThisFunction);
		bool bOk = true;
		bOk &= this->Assert.IsTrue(!Signature.bStaticInScript, TEXT("ScriptAllowTemporaryThisAppendsAcceptTemporaryThis should bind ScriptMethod functions as members"));
		bOk &= this->Assert.IsTrue(Signature.Declaration.Contains(TEXT(" accept_temporary_this")), TEXT("ScriptAllowTemporaryThisAppendsAcceptTemporaryThis should append accept_temporary_this to the declaration"));
		(void)bOk;
	}
	TEST_METHOD(UnsafeDuringActorConstructionSetsUnsafeTrait)
	{
		FCurrentBindConfigRuntime Runtime(*TestRunner);
		FAngelscriptEngine* Engine=Runtime.Start(TEXT("ASBindConfigNative"));
		if (!this->Assert.IsTrue(Engine!=nullptr, TEXT("UnsafeDuringActorConstructionSetsUnsafeTrait should create a testing engine"))) { return; }
		FAngelscriptEngineScope EngineScope(*Engine);
		FAngelscriptBinds Binds(*Engine);

		TSharedPtr<FAngelscriptType> HostType = FAngelscriptType::GetByClass(
			Binds.GetTargetTypeDatabase(),
			UObject::StaticClass());
		UFunction* UnsafeFunction = UAngelscriptUhtCoverageTestLibrary::StaticClass()->FindFunctionByName(TEXT("UnsafeDuringConstruction"));
		UFunction* SafeFunction = UAngelscriptUhtCoverageTestLibrary::StaticClass()->FindFunctionByName(TEXT("SafeDuringConstruction"));
		if (!this->Assert.IsTrue(HostType.IsValid(), TEXT("UnsafeDuringActorConstructionSetsUnsafeTrait should resolve the host type"))
			|| !this->Assert.IsNotNull(UnsafeFunction, TEXT("UnsafeDuringActorConstructionSetsUnsafeTrait should find the unsafe test function"))
			|| !this->Assert.IsNotNull(SafeFunction, TEXT("UnsafeDuringActorConstructionSetsUnsafeTrait should find the safe test function")))
		{ return; }

		FAngelscriptFunctionSignature UnsafeSignature(HostType.ToSharedRef(), UnsafeFunction);
		FAngelscriptFunctionSignature SafeSignature(HostType.ToSharedRef(), SafeFunction);
		FAngelscriptBoundFunction UnsafeBoundFunction =
			Binds.BindGlobalGenericFunctionForTarget(UnsafeSignature.Declaration, &NoOpGeneric);
		FAngelscriptBoundFunction SafeBoundFunction =
			Binds.BindGlobalGenericFunctionForTarget(SafeSignature.Declaration, &NoOpGeneric);
		UnsafeSignature.ModifyScriptFunction(UnsafeBoundFunction);
		SafeSignature.ModifyScriptFunction(SafeBoundFunction);

		auto* UnsafeScriptFunction = reinterpret_cast<asCScriptFunction*>(
			Engine->GetScriptEngine()->GetFunctionById(UnsafeBoundFunction.GetFunctionId()));
		auto* SafeScriptFunction = reinterpret_cast<asCScriptFunction*>(
			Engine->GetScriptEngine()->GetFunctionById(SafeBoundFunction.GetFunctionId()));
		if (!this->Assert.IsNotNull(UnsafeScriptFunction, TEXT("UnsafeDuringActorConstructionSetsUnsafeTrait should create the unsafe script function"))
			|| !this->Assert.IsNotNull(SafeScriptFunction, TEXT("UnsafeDuringActorConstructionSetsUnsafeTrait should create the safe script function")))
		{ return; }

		bool bOk = true;
		bOk &= this->Assert.IsTrue(UnsafeScriptFunction->traits.GetTrait(asTRAIT_UNSAFE_DURING_CONSTRUCTION), TEXT("UnsafeDuringActorConstructionSetsUnsafeTrait should mark meta-present functions as unsafe during construction"));
		bOk &= this->Assert.IsFalse(SafeScriptFunction->traits.GetTrait(asTRAIT_UNSAFE_DURING_CONSTRUCTION), TEXT("UnsafeDuringActorConstructionSetsUnsafeTrait should not mark explicit false meta functions as unsafe during construction"));
		(void)bOk;
	}
	TEST_METHOD(OverloadedExportedFunctionsCanRecoverDirectBind)
	{
		FCurrentBindConfigRuntime Runtime(*TestRunner);
		FAngelscriptEngine* Engine=Runtime.Start(TEXT("ASBindConfigNative"));
		if (!this->Assert.IsTrue(Engine!=nullptr, TEXT("OverloadedExportedFunctionsCanRecoverDirectBind should create a testing engine"))) { return; }
		FAngelscriptEngineScope EngineScope(*Engine);
		FAngelscriptBinds Binds(*Engine);

		UFunction* OverloadFunction = UAngelscriptUhtOverloadCoverageLibrary::StaticClass()->FindFunctionByName(TEXT("ResolveCoverageOverload"));
		if (!this->Assert.IsNotNull(OverloadFunction, TEXT("OverloadedExportedFunctionsCanRecoverDirectBind should find the reflected overload function"))) { return; }

		const TMap<FString, FAngelscriptFunctionBinding>* OverloadEntries =
			Binds.GetTargetBindState().ClassFunctionBindings.Find(UAngelscriptUhtOverloadCoverageLibrary::StaticClass());
		if (!this->Assert.IsNotNull(OverloadEntries, TEXT("OverloadedExportedFunctionsCanRecoverDirectBind should populate entries for the overload test library"))) { return; }

		const FAngelscriptFunctionBinding* OverloadEntry = OverloadEntries->Find(OverloadFunction->GetName());
		if (!this->Assert.IsNotNull(OverloadEntry, TEXT("OverloadedExportedFunctionsCanRecoverDirectBind should register the reflected overload function"))) { return; }

		(void)this->Assert.IsTrue(IsFunctionEntryBound(*OverloadEntry), TEXT("OverloadedExportedFunctionsCanRecoverDirectBind should recover a direct bind instead of ERASE_NO_FUNCTION"));
	}
	TEST_METHOD(InlineDefinitionFunctionsCanRecoverDirectBind)
	{
		FCurrentBindConfigRuntime Runtime(*TestRunner);
		FAngelscriptEngine* Engine=Runtime.Start(TEXT("ASBindConfigNative"));
		if (!this->Assert.IsTrue(Engine!=nullptr, TEXT("InlineDefinitionFunctionsCanRecoverDirectBind should create a testing engine"))) { return; }
		FAngelscriptEngineScope EngineScope(*Engine);
		FAngelscriptBinds Binds(*Engine);

		UFunction* InlineFunction = URuntimeFloatCurveMixinLibrary::StaticClass()->FindFunctionByName(TEXT("GetNumKeys"));
		if (!this->Assert.IsNotNull(InlineFunction, TEXT("InlineDefinitionFunctionsCanRecoverDirectBind should find the reflected inline function"))) { return; }
		const TMap<FString, FAngelscriptFunctionBinding>* InlineEntries =
			Binds.GetTargetBindState().ClassFunctionBindings.Find(URuntimeFloatCurveMixinLibrary::StaticClass());
		if (!this->Assert.IsNotNull(InlineEntries, TEXT("InlineDefinitionFunctionsCanRecoverDirectBind should populate entries for the inline function library"))) { return; }
		const FAngelscriptFunctionBinding* InlineEntry = InlineEntries->Find(InlineFunction->GetName());
		if (!this->Assert.IsNotNull(InlineEntry, TEXT("InlineDefinitionFunctionsCanRecoverDirectBind should register the reflected inline function"))) { return; }

		(void)this->Assert.IsTrue(IsFunctionEntryBound(*InlineEntry), TEXT("InlineDefinitionFunctionsCanRecoverDirectBind should recover a direct bind instead of ERASE_NO_FUNCTION"));
	}
	TEST_METHOD(InlineOutRefFunctionsCanRecoverDirectBind)
	{
		FCurrentBindConfigRuntime Runtime(*TestRunner);
		FAngelscriptEngine* Engine=Runtime.Start(TEXT("ASBindConfigNative"));
		if (!this->Assert.IsTrue(Engine!=nullptr, TEXT("InlineOutRefFunctionsCanRecoverDirectBind should create a testing engine"))) { return; }
		FAngelscriptEngineScope EngineScope(*Engine);
		FAngelscriptBinds Binds(*Engine);

		UFunction* InlineFunction = URuntimeFloatCurveMixinLibrary::StaticClass()->FindFunctionByName(TEXT("GetTimeRange"));
		if (!this->Assert.IsNotNull(InlineFunction, TEXT("InlineOutRefFunctionsCanRecoverDirectBind should find the reflected out-ref function"))) { return; }
		const TMap<FString, FAngelscriptFunctionBinding>* InlineEntries =
			Binds.GetTargetBindState().ClassFunctionBindings.Find(URuntimeFloatCurveMixinLibrary::StaticClass());
		if (!this->Assert.IsNotNull(InlineEntries, TEXT("InlineOutRefFunctionsCanRecoverDirectBind should populate entries for the inline function library"))) { return; }
		const FAngelscriptFunctionBinding* InlineEntry = InlineEntries->Find(InlineFunction->GetName());
		if (!this->Assert.IsNotNull(InlineEntry, TEXT("InlineOutRefFunctionsCanRecoverDirectBind should register the reflected out-ref function"))) { return; }

		(void)this->Assert.IsTrue(IsFunctionEntryBound(*InlineEntry), TEXT("InlineOutRefFunctionsCanRecoverDirectBind should recover a direct bind instead of ERASE_NO_FUNCTION"));
	}
};
}
#endif
