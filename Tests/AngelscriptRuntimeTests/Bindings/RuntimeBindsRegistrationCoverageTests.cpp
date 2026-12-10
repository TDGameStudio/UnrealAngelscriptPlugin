#include "Core/AngelscriptBinds.h"
#include "Core/AngelscriptEngine.h"
#include "RuntimePreprocessorTestUtils.h"

#include "BindTestHarness.h"
#include "GameFramework/Actor.h"
#include "Math/IntPoint.h"
#include "Misc/Guid.h"
#include "Misc/ScopeExit.h"
#include "UObject/UnrealType.h"

#include "StartAngelscriptHeaders.h"
#include "as_scriptfunction.h"
#include "EndAngelscriptHeaders.h"

#if WITH_ANGELSCRIPT_TESTS
namespace BindsRegistrationCoveragePrivate
{
    struct FCurrentRegistrationRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture;
        explicit FCurrentRegistrationRuntime(FAutomationTestBase& Test):Fixture(Test){}
        FAngelscriptEngine* Start(const TCHAR* Name)
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Fixture.Compile(FName(Name),FString(Name)+TEXT(".as"),TEXT("int RegistrationHostSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Fixture.CompiledOwner->GetScriptEngine());
        }
    };
struct FBindFixture_RuntimeBindsRegistrationCoverageTests_BindsRegistrationCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
private:
static FString GetCurrentNamespace(asIScriptEngine* ScriptEngine)
{
	return ScriptEngine != nullptr ? FString(ANSI_TO_TCHAR(ScriptEngine->GetDefaultNamespace())) : FString();
}

static asITypeInfo* FindTypeInfoInNamespace(asIScriptEngine* ScriptEngine, const FString& NamespaceName, const FString& TypeName)
{
	if (ScriptEngine == nullptr)
	{
		return nullptr;
	}

	const FString PreviousNamespace = GetCurrentNamespace(ScriptEngine);
	ScriptEngine->SetDefaultNamespace(TCHAR_TO_ANSI(*NamespaceName));
	ON_SCOPE_EXIT
	{
		ScriptEngine->SetDefaultNamespace(TCHAR_TO_ANSI(*PreviousNamespace));
	};

	asITypeInfo* Type = ScriptEngine->GetTypeInfoByName(TCHAR_TO_ANSI(*TypeName));
	return Type != nullptr && NamespaceName == UTF8_TO_TCHAR(Type->GetNamespace()) ? Type : nullptr;
}

static int32 GetEnumValueCount(asITypeInfo* EnumType)
{
	return EnumType != nullptr ? static_cast<int32>(EnumType->GetEnumValueCount()) : 0;
}

static bool FindEnumValueByName(asITypeInfo* EnumType, const FString& ValueName, int32& OutValue)
{
	if (EnumType == nullptr)
	{
		return false;
	}

	for (asUINT ValueIndex = 0, ValueCount = EnumType->GetEnumValueCount(); ValueIndex < ValueCount; ++ValueIndex)
	{
		int32 CurrentValue = 0;
		const char* CurrentName = EnumType->GetEnumValueByIndex(ValueIndex, &CurrentValue);
		if (CurrentName != nullptr && ValueName == ANSI_TO_TCHAR(CurrentName))
		{
			OutValue = CurrentValue;
			return true;
		}
	}

	return false;
}

static FString MakeAutomationBindTypeName(const TCHAR* Prefix)
{
	return FString::Printf(
		TEXT("%s_%s"),
		Prefix,
		*FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8));
}

struct FFailedBindIsolationValue
{
	int32 Value = 0;
};

static void CDECL NoOpFailedBindGuard(FFailedBindIsolationValue*)
{
}

public:
	void NamespaceGuardRestoresDefaultNamespaceAndEnumBindDeduplicatesValues()
	{
FCurrentRegistrationRuntime Runtime(*TestRunner);
FAngelscriptEngine* RuntimeEngine=Runtime.Start(TEXT("ASBindsRegistration"));
ASSERT_THAT(IsNotNull(RuntimeEngine,TEXT("Current disk Runtime owner must be created")));
FAngelscriptEngine& Engine=*RuntimeEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		asIScriptEngine* ScriptEngine = Engine.GetScriptEngine();
		ASSERT_THAT(IsNotNull(ScriptEngine, TEXT("Binds namespace guard test should expose a script engine")));
		FAngelscriptBinds Binds(Engine);

		const FString BaselineNamespace = GetCurrentNamespace(ScriptEngine);
		ON_SCOPE_EXIT
		{
			ScriptEngine->SetDefaultNamespace(TCHAR_TO_ANSI(*BaselineNamespace));
		};

		const FString UniqueSuffix = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
		const FString OuterNamespace = FString::Printf(TEXT("AutomationBindEnum%s"), *UniqueSuffix);
		const FString InnerNamespace = FString::Printf(TEXT("AutomationBindInner%s"), *UniqueSuffix);
		const FString EnumTypeName = TEXT("EAutomationBindEnum");

		int32 FirstTypeId = asINVALID_TYPE;
		int32 DuplicateTypeId = asINVALID_TYPE;
		{
			FAngelscriptBinds::FNamespace OuterGuard(Engine, OuterNamespace);
			ASSERT_THAT(AreEqual(
				OuterNamespace,
				GetCurrentNamespace(ScriptEngine),
				TEXT("FNamespace should set the current default namespace while the outer guard is active")));

			{
				FAngelscriptBinds::FNamespace InnerGuard(Engine, InnerNamespace);
				ASSERT_THAT(AreEqual(
					InnerNamespace,
					GetCurrentNamespace(ScriptEngine),
					TEXT("Nested FNamespace should override the default namespace inside the inner scope")));
			}

			ASSERT_THAT(AreEqual(
				OuterNamespace,
				GetCurrentNamespace(ScriptEngine),
				TEXT("Destroying the inner FNamespace should restore the outer namespace")));

			FAngelscriptBinds::FEnumBind EnumBind = Binds.EnumForTarget(EnumTypeName);
			EnumBind[FString(TEXT("Ready"))] = 1;
			EnumBind[FString(TEXT("Ready"))] = 99;
			EnumBind[FString(TEXT("Done"))] = 2;
			FirstTypeId = EnumBind.TypeId;

			FAngelscriptBinds::FEnumBind DuplicateEnumBind = Binds.EnumForTarget(EnumTypeName);
			DuplicateTypeId = DuplicateEnumBind.TypeId;
		}

		ASSERT_THAT(AreEqual(
			BaselineNamespace,
			GetCurrentNamespace(ScriptEngine),
			TEXT("Destroying the outer FNamespace should restore the baseline namespace")));

		asITypeInfo* GlobalEnumType = FindTypeInfoInNamespace(ScriptEngine, TEXT(""), EnumTypeName);
		asITypeInfo* NamespacedEnumType = FindTypeInfoInNamespace(ScriptEngine, OuterNamespace, EnumTypeName);

		ASSERT_THAT(IsNull(GlobalEnumType, TEXT("The namespaced enum should not leak into the global namespace")));

		ASSERT_THAT(IsNotNull(NamespacedEnumType, TEXT("The enum should be discoverable in the namespace that registered it")));

		ASSERT_THAT(AreEqual(
			FirstTypeId,
			DuplicateTypeId,
			TEXT("Repeated FEnumBind construction should reuse the existing enum type id")));

		ASSERT_THAT(AreEqual(
			2,
			GetEnumValueCount(NamespacedEnumType),
			TEXT("Repeated enum value registration should keep only distinct element names")));

		int32 ReadyValue = INDEX_NONE;
		int32 DoneValue = INDEX_NONE;
		ASSERT_THAT(IsTrue(FindEnumValueByName(NamespacedEnumType, TEXT("Ready"), ReadyValue), TEXT("The enum should contain the Ready value")));
		ASSERT_THAT(IsTrue(FindEnumValueByName(NamespacedEnumType, TEXT("Done"), DoneValue), TEXT("The enum should contain the Done value")));

		ASSERT_THAT(AreEqual(
			1,
			ReadyValue,
			TEXT("The first enum element should keep its original value when assigned again with the same name")));

		ASSERT_THAT(AreEqual(2, DoneValue, TEXT("The second enum element should preserve its registered value")));

		}
	}
	void ReferenceAndValueClassPreserveLayoutAndReuseExistingTypeInfo()
	{
FCurrentRegistrationRuntime Runtime(*TestRunner);
FAngelscriptEngine* RuntimeEngine=Runtime.Start(TEXT("ASBindsRegistration"));
ASSERT_THAT(IsNotNull(RuntimeEngine,TEXT("Current disk Runtime owner must be created")));
FAngelscriptEngine& Engine=*RuntimeEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		asIScriptEngine* ScriptEngine = Engine.GetScriptEngine();
		UClass* ActorClass = AActor::StaticClass();
		UScriptStruct* IntPointStruct = TBaseStructure<FIntPoint>::Get();
		ASSERT_THAT(IsNotNull(ScriptEngine, TEXT("ReferenceAndValueClass test should expose a script engine")));
		ASSERT_THAT(IsNotNull(ActorClass, TEXT("ReferenceAndValueClass test should resolve AActor")));
		ASSERT_THAT(IsNotNull(IntPointStruct, TEXT("ReferenceAndValueClass test should resolve FIntPoint")));

		const FString ReferenceTypeName = MakeAutomationBindTypeName(TEXT("AutomationBindRefActor"));
		const FString ValueTypeName = MakeAutomationBindTypeName(TEXT("AutomationBindValuePoint"));
		FAngelscriptBinds Binds(Engine);

		FAngelscriptBinds ReferenceBinds = Binds.ReferenceClassForTarget(ReferenceTypeName, ActorClass);
		asITypeInfo* ReferenceTypeInfo = ReferenceBinds.GetTypeInfo();
		ASSERT_THAT(IsNotNull(ReferenceTypeInfo, TEXT("ReferenceAndValueClass test should register a reference type")));

		const asDWORD ReferenceFlags = ReferenceTypeInfo->GetFlags();
		ASSERT_THAT(AreEqual(ActorClass->GetStructureSize(), static_cast<int32>(ReferenceTypeInfo->GetSize()), TEXT("ReferenceClass should preserve the native class structure size")));
		ASSERT_THAT(AreEqual(ActorClass->GetMinAlignment(), ReferenceTypeInfo->alignment, TEXT("ReferenceClass should preserve the native class alignment")));
		ASSERT_THAT(IsTrue((ReferenceFlags & asOBJ_REF) != 0, TEXT("ReferenceClass should register the type as a reference type")));
		ASSERT_THAT(IsTrue((ReferenceFlags & asOBJ_NOCOUNT) != 0, TEXT("ReferenceClass should preserve the no-count trait")));
		ASSERT_THAT(IsTrue((ReferenceFlags & asOBJ_IMPLICIT_HANDLE) != 0, TEXT("ReferenceClass should preserve the implicit-handle trait")));

		FBindFlags ValueFlags;
		ValueFlags.Alignment = alignof(FIntPoint);
		ValueFlags.bPOD = true;

		FAngelscriptBinds ValueBinds = Binds.ValueClassForTarget(ValueTypeName, IntPointStruct, ValueFlags);
		asITypeInfo* ValueTypeInfo = ValueBinds.GetTypeInfo();
		ASSERT_THAT(IsNotNull(ValueTypeInfo, TEXT("ReferenceAndValueClass test should register a value type")));

		const asDWORD RegisteredValueFlags = ValueTypeInfo->GetFlags();
		ASSERT_THAT(AreEqual(static_cast<int32>(sizeof(FIntPoint)), static_cast<int32>(ValueTypeInfo->GetSize()), TEXT("ValueClass should preserve the native struct size")));
		ASSERT_THAT(AreEqual(static_cast<int32>(alignof(FIntPoint)), ValueTypeInfo->alignment, TEXT("ValueClass should preserve the requested struct alignment")));
		ASSERT_THAT(IsTrue((RegisteredValueFlags & asOBJ_VALUE) != 0, TEXT("ValueClass should register the type as a value type")));
		ASSERT_THAT(IsTrue((RegisteredValueFlags & asOBJ_APP_CLASS) != 0, TEXT("ValueClass should preserve the app-class trait")));
		ASSERT_THAT(IsTrue((RegisteredValueFlags & asOBJ_POD) != 0, TEXT("ValueClass should preserve the POD trait when requested")));

		FAngelscriptBinds ExistingValueBinds = Binds.ExistingClassForTarget(ValueTypeName);
		asITypeInfo* ExistingValueTypeInfo = ExistingValueBinds.GetTypeInfo();
		ASSERT_THAT(IsNotNull(ExistingValueTypeInfo, TEXT("ExistingClass should find the previously registered value type")));

		FAngelscriptBinds DuplicateValueBinds = Binds.ValueClassForTarget(ValueTypeName, IntPointStruct, ValueFlags);
		asITypeInfo* DuplicateValueTypeInfo = DuplicateValueBinds.GetTypeInfo();
		ASSERT_THAT(IsNotNull(DuplicateValueTypeInfo, TEXT("ValueClass should return the registered type when called with the same name twice")));

		ASSERT_THAT(AreEqual(ValueTypeInfo->GetTypeId(), ExistingValueTypeInfo->GetTypeId(), TEXT("ExistingClass should reuse the original value type id")));
		ASSERT_THAT(IsTrue(ExistingValueTypeInfo == ValueTypeInfo, TEXT("ExistingClass should reuse the original value type info pointer")));
		ASSERT_THAT(AreEqual(ValueTypeInfo->GetTypeId(), DuplicateValueTypeInfo->GetTypeId(), TEXT("Repeated ValueClass registration should reuse the original type id")));
		ASSERT_THAT(IsTrue(DuplicateValueTypeInfo == ValueTypeInfo, TEXT("Repeated ValueClass registration should reuse the original type info pointer")));

		}
	}
	void InvalidExactResultDoesNotMutateEarlierSuccessfulBinding()
	{
		// A direct-registration failure is intentionally sticky for the lifetime of
		// its engine, so this negative test must not poison the shared test engine.
		FCurrentRegistrationRuntime Runtime(*TestRunner);
		FAngelscriptEngine* RuntimeEngine=Runtime.Start(TEXT("ASBindsRegistration"));
		ASSERT_THAT(IsNotNull(RuntimeEngine,TEXT("Current disk Runtime owner must be created")));
		FAngelscriptEngine& Engine=*RuntimeEngine;
		{
			FAngelscriptEngineScope AutoEngineScope(Engine);

			FAngelscriptBinds Binds(Engine);
			const FString TypeName = MakeAutomationBindTypeName(TEXT("AutomationFailedBindIsolation"));
			FBindFlags TypeFlags;
			TypeFlags.bPOD = true;
			FAngelscriptBinds Type = Binds.ValueClassForTarget<FFailedBindIsolationValue>(TypeName, TypeFlags);
			FAngelscriptBoundFunction Successful = Type.Method("void Stable()", &NoOpFailedBindGuard);
			asCScriptFunction* SuccessfulFunction = static_cast<asCScriptFunction*>(Successful.GetFunction());
			ASSERT_THAT(IsNotNull(
				SuccessfulFunction,
				TEXT("The failure-isolation fixture should register its first exact function")));


			FAngelscriptBoundFunction Invalid = Type.Method("void Stable()", &NoOpFailedBindGuard);
			Invalid
				.EditorOnly()
				.NoDiscard()
				.CompileOutEntirely();
			FAngelscriptBoundFunction PostFailure = Type.Method("void PostFailure()", &NoOpFailedBindGuard);

			ASSERT_THAT(IsFalse(
				Invalid.IsValid(),
				TEXT("The duplicate registration should return an invalid exact result")));
			ASSERT_THAT(IsFalse(
				PostFailure.IsValid(),
				TEXT("The first registration failure should reject later registrations")));
			ASSERT_THAT(IsTrue(
				Binds.HasRegistrationFailure(),
				TEXT("The explicit target context should preserve the first registration failure")));
			ASSERT_THAT(IsFalse(
				SuccessfulFunction->traits.GetTrait(asTRAIT_EDITOR_ONLY)
					|| SuccessfulFunction->traits.GetTrait(asTRAIT_NODISCARD)
					|| SuccessfulFunction->compileOutType != asECompileOutType::CompileCalls,
				TEXT("Fluent mutations on an invalid exact result must not cross-write the earlier successful function")));

			const FString OriginalDiagnosticFragment = TEXT("and 'void Stable()' (Code: asALREADY_REGISTERED");
			int32 DiagnosticMatches = 0;
			for (const auto& Bucket : Engine.Diagnostics)
			for (const auto& Diagnostic : Bucket.Value.Diagnostics)
			{
				if (Diagnostic.bIsError && Diagnostic.Message.Contains(OriginalDiagnosticFragment))
				{
					++DiagnosticMatches;
					TestRunner->AddInfo(TEXT("ActualDuplicateMethodMessage: ") + Diagnostic.Message);
				}
			}
			TestRunner->TestEqual(TEXT("The exact original SDK duplicate-method message is captured once"), DiagnosticMatches, 1);
			TestRunner->TestTrue(TEXT("The actual facade failure preserves asALREADY_REGISTERED"), Binds.GetRegistrationFailureDiagnostic().Contains(TEXT("result -13")));

		}
	}
};

TEST_CASE("AngelscriptBind.Bindings.BindsRegistrationCoverage.NamespaceGuardRestoresDefaultNamespaceAndEnumBindDeduplicatesValues", "[Bindings][BindsRegistrationCoverage]")
{
	FBindFixture_RuntimeBindsRegistrationCoverageTests_BindsRegistrationCoverage_0 FixtureInstance;
	FixtureInstance.NamespaceGuardRestoresDefaultNamespaceAndEnumBindDeduplicatesValues();
}
TEST_CASE("AngelscriptBind.Bindings.BindsRegistrationCoverage.ReferenceAndValueClassPreserveLayoutAndReuseExistingTypeInfo", "[Bindings][BindsRegistrationCoverage]")
{
	FBindFixture_RuntimeBindsRegistrationCoverageTests_BindsRegistrationCoverage_0 FixtureInstance;
	FixtureInstance.ReferenceAndValueClassPreserveLayoutAndReuseExistingTypeInfo();
}
TEST_CASE("AngelscriptBind.Bindings.BindsRegistrationCoverage.InvalidExactResultDoesNotMutateEarlierSuccessfulBinding", "[Bindings][BindsRegistrationCoverage]")
{
	FBindFixture_RuntimeBindsRegistrationCoverageTests_BindsRegistrationCoverage_0 FixtureInstance;
	FixtureInstance.InvalidExactResultDoesNotMutateEarlierSuccessfulBinding();
}

}
#endif
