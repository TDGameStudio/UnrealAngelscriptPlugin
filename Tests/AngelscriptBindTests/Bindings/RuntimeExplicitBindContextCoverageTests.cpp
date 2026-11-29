#include "BindTestHarness.h"

#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptBindDatabase.h"
#include "Core/AngelscriptDocs.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptType.h"
#include "Binds/Helper_ToString.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeDataTableBindingTestTypes.h"
#include "Misc/Guid.h"
#include "UObject/UObjectIterator.h"

#include "StartAngelscriptHeaders.h"
#include "as_objecttype.h"
#include "EndAngelscriptHeaders.h"

#if WITH_ANGELSCRIPT_TESTS
namespace ExplicitBindContextCoveragePrivate
{
	struct FExplicitBindValue
	{
		int32 Value = 0;
	};

	static int32 ExplicitGlobalValue = 42;

	static int32 CDECL ReturnExplicitValue()
	{
		return ExplicitGlobalValue;
	}

	static void CDECL NoOpExplicitDirectGeneric(asIScriptGeneric*)
	{
	}

	static FString MakeUniqueIdentifier(const TCHAR* Prefix)
	{
		return FString::Printf(TEXT("%s_%s"), Prefix, *FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8));
	}

	static bool HasGlobalProperty(asIScriptEngine& ScriptEngine, const FString& PropertyName)
	{
		for (asUINT PropertyIndex = 0; PropertyIndex < ScriptEngine.GetGlobalPropertyCount(); ++PropertyIndex)
		{
			const char* RegisteredName = nullptr;
			if (ScriptEngine.GetGlobalPropertyByIndex(PropertyIndex, &RegisteredName) >= 0 && RegisteredName != nullptr && PropertyName == ANSI_TO_TCHAR(RegisteredName))
			{
				return true;
			}
		}
		return false;
	}

	static bool UStructSnapshotPreservesEnumerationOrder(const FAngelscriptBindState& BindState)
	{
		TSet<const UScriptStruct*> SnapshotMembers;
		SnapshotMembers.Reserve(BindState.UStructTypeSnapshot.Num());
		for (const TObjectPtr<UScriptStruct>& Struct : BindState.UStructTypeSnapshot)
		{
			SnapshotMembers.Add(Struct.Get());
		}

		int32 SnapshotIndex = 0;
		for (UScriptStruct* Struct : TObjectRange<UScriptStruct>())
		{
			if (!SnapshotMembers.Contains(Struct))
			{
				continue;
			}

			if (!BindState.UStructTypeSnapshot.IsValidIndex(SnapshotIndex)
				|| BindState.UStructTypeSnapshot[SnapshotIndex] != Struct)
			{
				return false;
			}
			++SnapshotIndex;
		}

		return SnapshotIndex == BindState.UStructTypeSnapshot.Num();
	}
    static asIScriptFunction* FindCurrentGlobal(asIScriptEngine& Engine,const FString& Name)
    {
        asIScriptFunction* Found=nullptr;
        for(asUINT Index=0;Index<Engine.GetGlobalFunctionCount();++Index)
        {
            asIScriptFunction* Function=Engine.GetGlobalFunctionByIndex(Index);
            if(!Function||Function->GetObjectType()!=nullptr||Name!=UTF8_TO_TCHAR(Function->GetName())
                ||FCStringAnsi::Strlen(Function->GetNamespace())!=0||Function->GetParamCount()!=0
                ||Function->GetReturnTypeId()!=asTYPEID_INT32)continue;
            if(Found)return nullptr;
            Found=Function;
        }
        return Found;
    }
    static asIScriptFunction* FindCurrentReadMethod(asITypeInfo& Type)
    {
        asIScriptFunction* Found=nullptr;
        for(asUINT Index=0;Index<Type.GetMethodCount();++Index)
        {
            asIScriptFunction* Function=Type.GetMethodByIndex(Index);
            if(!Function||Function->GetObjectType()!=&Type||FCStringAnsi::Strcmp(Function->GetName(),"Read")!=0
                ||Function->GetParamCount()!=0||Function->GetReturnTypeId()!=asTYPEID_INT32||!Function->IsReadOnly())continue;
            if(Found)return nullptr;
            Found=Function;
        }
        return Found;
    }
    struct FCurrentExplicitRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture;
        explicit FCurrentExplicitRuntime(FAutomationTestBase& Test):Fixture(Test){}
        FAngelscriptEngine* Start(const TCHAR* Name)
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Fixture.Compile(FName(Name),FString(Name)+TEXT(".as"),TEXT("int ExplicitHostSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Fixture.CompiledOwner->GetScriptEngine());
        }
    };

struct FBindFixture_RuntimeExplicitBindContextCoverageTests_ExplicitBindContextCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
public:
	void OrdinaryRuntimeEngineDoesNotAllocateGenerationFunctionProvenance()
	{
		FCurrentExplicitRuntime Runtime(*TestRunner);
		FAngelscriptEngine* Engine=Runtime.Start(TEXT("ASExplicitRuntime"));
		ASSERT_THAT(IsNotNull(Engine,
			TEXT("The ordinary Runtime engine should be created")));
		ASSERT_THAT(IsNull(
			Engine->GetBindState()->GenerationFunctionProvenance.Get(),
			TEXT("Ordinary Runtime engines must not allocate the broad StaticJIT generation provenance table")));
	}

	void ReferenceClassFacadeTargetsOneEngineAndFailsClosedOnIncompatibleReuse()
	{
		FCurrentExplicitRuntime RuntimeA(*TestRunner),RuntimeB(*TestRunner);
		FAngelscriptEngine* EngineA=RuntimeA.Start(TEXT("ASExplicitRuntimeA"));
		FAngelscriptEngine* EngineB=RuntimeB.Start(TEXT("ASExplicitRuntimeB"));
		ASSERT_THAT(IsTrue(
			EngineA!=nullptr && EngineB!=nullptr,
			TEXT("Both explicit reference-class engines should be created")));

		FAngelscriptBinds BindsA(*EngineA);
		FAngelscriptBinds BindsB(*EngineB);
		FAngelscriptBindState& BindStateA = BindsA.GetTargetBindState();
		TGuardValue<FName> OwnerGuard(BindStateA.ActiveBindOwnerModule, TEXT("ReferenceFacadeOwner"));
		TGuardValue<FName> ProviderGuard(BindStateA.ActiveBindProvider, TEXT("ReferenceFacade.Provider"));
		TGuardValue<EAngelscriptBindPhase> PhaseGuard(
			BindStateA.ActiveBindPhase,
			EAngelscriptBindPhase::TypeDeclarations);
		TGuardValue<const ANSICHAR*> SourceFileGuard(
			BindStateA.ActiveBindSourceFile,
			"ReferenceClassFacadeTest.cpp");
		TGuardValue<int32> SourceLineGuard(BindStateA.ActiveBindSourceLine, 4242);

		UClass* NativeClass = UObject::StaticClass();
		const FString TypeName = MakeUniqueIdentifier(TEXT("UExplicitReferenceFacade"));
		const asQWORD ExpectedFlags = asOBJ_REF | asOBJ_NOCOUNT | asOBJ_IMPLICIT_HANDLE;
		FAngelscriptBinds ReferenceA = BindsA.ReferenceClassForTarget(TypeName, NativeClass);
		asITypeInfo* TypeInfoA = ReferenceA.GetTypeInfo();

		ASSERT_THAT(IsNotNull(TypeInfoA, TEXT("The explicit reference-class facade should expose its registered type")));
		ASSERT_THAT(IsFalse(ReferenceA.HasRegistrationFailure(), TEXT("A valid explicit reference-class registration should not fail")));
		ASSERT_THAT(IsTrue(
			&ReferenceA.GetTargetEngine() == EngineA,
			TEXT("The returned reference-class facade should retain engine A")));
		ASSERT_THAT(IsTrue(
			EngineB->GetScriptEngine()->GetTypeInfoByName(TCHAR_TO_ANSI(*TypeName)) == nullptr,
			TEXT("The explicit reference class should not leak into engine B")));
		ASSERT_THAT(AreEqual(
			ExpectedFlags,
			TypeInfoA->GetFlags(),
			TEXT("The explicit reference class should preserve its exact reference flags")));
		ASSERT_THAT(AreEqual(
			NativeClass->GetStructureSize(),
			static_cast<int32>(TypeInfoA->GetSize()),
			TEXT("The explicit reference class should preserve its native size")));
		ASSERT_THAT(AreEqual(
			NativeClass->GetMinAlignment(),
			TypeInfoA->alignment,
			TEXT("The explicit reference class should preserve its native alignment")));
		ASSERT_THAT(IsTrue(
			TypeInfoA->GetUserData() == NativeClass,
			TEXT("The explicit reference class should preserve its associated UClass")));

		asCObjectType* SemanticType = static_cast<asCObjectType*>(TypeInfoA);
		SemanticType->flags |= asOBJ_EDITOR_ONLY | asOBJ_DISALLOW_INSTANTIATION;
		SemanticType->alignment = NativeClass->GetMinAlignment();

		FAngelscriptBinds CompatibleReference = BindsA.ReferenceClassForTarget(TypeName, NativeClass);
		ASSERT_THAT(IsTrue(
			CompatibleReference.GetTypeInfo() == SemanticType,
			TEXT("A compatible explicit reference-class duplicate should reuse the original type")));
		ASSERT_THAT(IsFalse(
			CompatibleReference.HasRegistrationFailure(),
			TEXT("A compatible explicit reference-class duplicate should allow provider-owned semantic flags")));

		const int32 IncompatibleAlignment = NativeClass->GetMinAlignment() == 1 ? 2 : 1;
		SemanticType->alignment = IncompatibleAlignment;
		FAngelscriptBinds IncompatibleReference = BindsA.ReferenceClassForTarget(TypeName, NativeClass);
		const FString& Diagnostic = IncompatibleReference.GetRegistrationFailureDiagnostic();

		ASSERT_THAT(IsTrue(
			IncompatibleReference.HasRegistrationFailure(),
			TEXT("An incompatible explicit reference-class duplicate should fail closed")));
		ASSERT_THAT(IsNull(
			IncompatibleReference.GetTypeInfo(),
			TEXT("A failed explicit reference-class facade should not lazily recover the incompatible type")));
		ASSERT_THAT(IsTrue(
			Diagnostic.Contains(TEXT("reference class alignment compatibility"))
				&& Diagnostic.Contains(TypeName)
				&& Diagnostic.Contains(TEXT("owner='ReferenceFacadeOwner'"))
				&& Diagnostic.Contains(TEXT("bind='ReferenceFacade.Provider'"))
				&& Diagnostic.Contains(TEXT("phase='TypeDeclarations'"))
				&& Diagnostic.Contains(TEXT("source='ReferenceClassFacadeTest.cpp:4242'")),
			TEXT("The facade-level failure diagnostic should preserve declaration and provider provenance")));
		ASSERT_THAT(IsFalse(
			BindsB.HasRegistrationFailure(),
			TEXT("Engine A's incompatible duplicate should not fail engine B's binding context")));

		const FString AssociatedTypeName = MakeUniqueIdentifier(TEXT("UExplicitReferenceAssociation"));
		FAngelscriptBinds AssociatedReference = BindsB.ReferenceClassForTarget(AssociatedTypeName, NativeClass);
		asITypeInfo* AssociatedType = AssociatedReference.GetTypeInfo();
		ASSERT_THAT(IsNotNull(
			AssociatedType,
			TEXT("Engine B should register an independent associated reference class")));
		AssociatedType->SetUserData(UClass::StaticClass());
		FAngelscriptBinds IncompatibleAssociation = BindsB.ReferenceClassForTarget(AssociatedTypeName, NativeClass);
		ASSERT_THAT(IsTrue(
			IncompatibleAssociation.HasRegistrationFailure()
				&& IncompatibleAssociation.GetTypeInfo() == nullptr
				&& IncompatibleAssociation.GetRegistrationFailureDiagnostic().Contains(
					TEXT("reference class association compatibility")),
			TEXT("A duplicate name associated with another UClass should fail closed")));
	}
	void DynamicStructValueClassPreservesLegacyFlagsLayoutAndEngineIsolation()
	{
		FCurrentExplicitRuntime RuntimeA(*TestRunner),RuntimeB(*TestRunner);
		FAngelscriptEngine* EngineA=RuntimeA.Start(TEXT("ASExplicitRuntimeA"));
		FAngelscriptEngine* EngineB=RuntimeB.Start(TEXT("ASExplicitRuntimeB"));
		ASSERT_THAT(IsTrue(
			EngineA!=nullptr && EngineB!=nullptr,
			TEXT("Both dynamic-struct registration engines should be created")));

		FAngelscriptBinds BindsA(*EngineA);
		UScriptStruct* NativeStruct = FAngelscriptBindingDataTableRow::StaticStruct();
		const FString TypeName = MakeUniqueIdentifier(TEXT("FDynamicStructFacade"));
		const FBindFlags Flags;
		FAngelscriptBinds StructBinds = BindsA.ValueClassForTarget(TypeName, NativeStruct, Flags);
		asITypeInfo* TypeInfo = StructBinds.GetTypeInfo();

		ASSERT_THAT(IsNotNull(
			TypeInfo,
			TEXT("The dynamic UScriptStruct facade should register its target value type")));
		ASSERT_THAT(AreEqual(
			static_cast<asQWORD>(asOBJ_VALUE | asOBJ_APP_CLASS),
			TypeInfo->GetFlags(),
			TEXT("The dynamic UScriptStruct facade should not add typed-CDAK flags")));

		UScriptStruct::ICppStructOps* StructOps = NativeStruct->GetCppStructOps();
		const int32 ExpectedSize = StructOps != nullptr
			? StructOps->GetSize()
			: NativeStruct->GetPropertiesSize();
		ASSERT_THAT(AreEqual(
			ExpectedSize,
			static_cast<int32>(TypeInfo->GetSize()),
			TEXT("The dynamic UScriptStruct facade should preserve reflected native size")));
		ASSERT_THAT(AreEqual(
			NativeStruct->GetMinAlignment(),
			TypeInfo->alignment,
			TEXT("The dynamic UScriptStruct facade should preserve reflected native alignment")));
		ASSERT_THAT(IsNull(
			EngineB->GetScriptEngine()->GetTypeInfoByName(TCHAR_TO_ANSI(*TypeName)),
			TEXT("The dynamic UScriptStruct registration should not leak into engine B")));
	}
	void DirectRawFunctionFacadesReturnExactTargetResultsWithoutCrossEngineMutation()
	{
		FCurrentExplicitRuntime RuntimeA(*TestRunner),RuntimeB(*TestRunner);
		FAngelscriptEngine* EngineA=RuntimeA.Start(TEXT("ASExplicitRuntimeA"));
		FAngelscriptEngine* EngineB=RuntimeB.Start(TEXT("ASExplicitRuntimeB"));
		ASSERT_THAT(IsTrue(
			EngineA!=nullptr && EngineB!=nullptr,
			TEXT("Both direct raw-registration engines should be created")));

		FAngelscriptBinds BindsA(*EngineA);
		const FString GlobalName = MakeUniqueIdentifier(TEXT("ExplicitDirectGlobal"));
		const FString GlobalDeclaration = FString::Printf(TEXT("int %s()"), *GlobalName);
		FAngelscriptBoundFunction GlobalResult = BindsA.BindGlobalFunctionDirectForTarget(
			GlobalDeclaration,
			asFUNCTION(NoOpExplicitDirectGeneric),
			asCALL_GENERIC,
			ASAutoCaller::FunctionCaller::Make());
		asIScriptFunction* GlobalFunctionA =
			FindCurrentGlobal(*EngineA->GetScriptEngine(),GlobalName);

		ASSERT_THAT(IsTrue(
			GlobalResult.IsValid()
				&& &GlobalResult.GetTargetEngine() == EngineA
				&& GlobalResult.GetFunction() == GlobalFunctionA,
			TEXT("The global direct facade should return the exact engine A function")));
		ASSERT_THAT(IsNull(
			FindCurrentGlobal(*EngineB->GetScriptEngine(),GlobalName),
			TEXT("The global direct facade should not register in engine B")));
		ASSERT_THAT(IsTrue(
			GlobalFunctionA != nullptr
				&& EngineA->GetBindState()->FunctionProvenanceByPointer.Contains(GlobalFunctionA),
			TEXT("The global direct facade should record provenance in engine A")));
		ASSERT_THAT(IsFalse(
			GlobalFunctionA != nullptr
				&& EngineB->GetBindState()->FunctionProvenanceByPointer.Contains(GlobalFunctionA),
			TEXT("The global direct facade should not record provenance in engine B")));

		const FString TypeName = MakeUniqueIdentifier(TEXT("FExplicitDirectMethod"));
		FBindFlags TypeFlags;
		TypeFlags.bPOD = true;
		FAngelscriptBinds TypeBindsA = BindsA.ValueClassForTarget<FExplicitBindValue>(TypeName, TypeFlags);
		FAngelscriptBoundFunction MethodResult = BindsA.BindMethodDirectForTarget(
			TypeName,
			"int Read() const",
			asFUNCTION(NoOpExplicitDirectGeneric),
			asCALL_GENERIC,
			ASAutoCaller::FunctionCaller::Make());
		asITypeInfo* TypeInfoA = TypeBindsA.GetTypeInfo();
		asIScriptFunction* MethodFunctionA =
			TypeInfoA != nullptr ? FindCurrentReadMethod(*TypeInfoA) : nullptr;

		ASSERT_THAT(IsTrue(
			MethodResult.IsValid()
				&& &MethodResult.GetTargetEngine() == EngineA
				&& MethodResult.GetFunction() == MethodFunctionA,
			TEXT("The object-method direct facade should return the exact engine A function")));
		ASSERT_THAT(IsNull(
			EngineB->GetScriptEngine()->GetTypeInfoByName(TCHAR_TO_ANSI(*TypeName)),
			TEXT("The object-method direct facade should not register its owning type in engine B")));
		ASSERT_THAT(IsTrue(
			MethodFunctionA != nullptr
				&& EngineA->GetBindState()->FunctionProvenanceByPointer.Contains(MethodFunctionA),
			TEXT("The object-method direct facade should record provenance in engine A")));
		ASSERT_THAT(IsFalse(
			MethodFunctionA != nullptr
				&& EngineB->GetBindState()->FunctionProvenanceByPointer.Contains(MethodFunctionA),
			TEXT("The object-method direct facade should not record provenance in engine B")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.ExplicitBindContextCoverage.OrdinaryRuntimeEngineDoesNotAllocateGenerationFunctionProvenance", "[Bindings][ExplicitBindContextCoverage]")
{
	FBindFixture_RuntimeExplicitBindContextCoverageTests_ExplicitBindContextCoverage_0 FixtureInstance;
	FixtureInstance.OrdinaryRuntimeEngineDoesNotAllocateGenerationFunctionProvenance();
}
TEST_CASE("AngelscriptBind.Bindings.ExplicitBindContextCoverage.ReferenceClassFacadeTargetsOneEngineAndFailsClosedOnIncompatibleReuse", "[Bindings][ExplicitBindContextCoverage]")
{
	FBindFixture_RuntimeExplicitBindContextCoverageTests_ExplicitBindContextCoverage_0 FixtureInstance;
	FixtureInstance.ReferenceClassFacadeTargetsOneEngineAndFailsClosedOnIncompatibleReuse();
}
TEST_CASE("AngelscriptBind.Bindings.ExplicitBindContextCoverage.DynamicStructValueClassPreservesLegacyFlagsLayoutAndEngineIsolation", "[Bindings][ExplicitBindContextCoverage]")
{
	FBindFixture_RuntimeExplicitBindContextCoverageTests_ExplicitBindContextCoverage_0 FixtureInstance;
	FixtureInstance.DynamicStructValueClassPreservesLegacyFlagsLayoutAndEngineIsolation();
}
TEST_CASE("AngelscriptBind.Bindings.ExplicitBindContextCoverage.DirectRawFunctionFacadesReturnExactTargetResultsWithoutCrossEngineMutation", "[Bindings][ExplicitBindContextCoverage]")
{
	FBindFixture_RuntimeExplicitBindContextCoverageTests_ExplicitBindContextCoverage_0 FixtureInstance;
	FixtureInstance.DirectRawFunctionFacadesReturnExactTargetResultsWithoutCrossEngineMutation();
}

}
#endif
