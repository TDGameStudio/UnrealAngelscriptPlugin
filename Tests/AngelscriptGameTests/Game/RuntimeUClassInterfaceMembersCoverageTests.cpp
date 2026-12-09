#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "RuntimeReloadNativeInterfaceTestTypes.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "GameFramework/Actor.h"
#include "Components/ActorComponent.h"
#include "GameFramework/HUD.h"
#include "Bindings/RuntimeStructMemberTestAccess.h"
#include "UObject/Class.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptTestPropertyPaths;
using namespace AngelscriptStructMemberAccess;

struct FBindFixture_RuntimeUClassInterfaceMembersCoverageTests_UClassInterfaceMembersCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using UClassInterfaceMembersCoverage = FBindFixture_RuntimeUClassInterfaceMembersCoverageTests_UClassInterfaceMembersCoverage_0;

    static bool CompileUClassPropertyFixture(FAutomationTestBase& Test, FRuntimeLiteralFixture& Runtime,
        FName OriginalModuleName, const FString& Filename, const FString& ScriptSource)
    {
        FCompileObservation Observation;
        const FName ActualModuleName(*FPaths::GetBaseFilename(Filename));
        const bool bCompiled = Runtime.Compile(ActualModuleName, Filename, ScriptSource, Observation);
        if (!bCompiled)
        {
            FString DiagText;
            for (const FCompileDiagnosticObservation& D : Observation.Diagnostics)
            {
                DiagText += FString::Printf(TEXT("[%s] "), *D.Message);
            }
            Test.AddError(FString::Printf(TEXT("CompileUClassPropertyFixture diagnostics: %s"), *DiagText));
        }
        return Test.TestTrue(*FString::Printf(TEXT("UCLASS coverage module '%s' should compile"), *OriginalModuleName.ToString()), bCompiled);
    }

	inline void BeginPlayActor(FAngelscriptEngine& Engine, AActor& Actor)
	{
		FAngelscriptEngineScope ActorScope(Engine, &Actor);

		if (!Actor.HasActorBegunPlay())
		{
			Actor.DispatchBeginPlay();
		}
	}

	template <typename ActorType = AActor>
	inline ActorType* SpawnScriptActor(
		FAutomationTestBase& Test,
		FActorTestSpawner& Spawner,
		UClass* ScriptClass,
		const FActorSpawnParameters& SpawnParameters = FActorSpawnParameters(),
		const FVector& Location = FVector::ZeroVector,
		const FRotator& Rotation = FRotator::ZeroRotator)
	{
		if (!Test.TestNotNull(TEXT("Test actor class should be valid for spawning"), ScriptClass))
		{
			return nullptr;
		}

		return &Spawner.SpawnActorAt<ActorType>(Location, Rotation, SpawnParameters, ScriptClass);
	}

inline bool GetEnumByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, int64& OutValue)
{
	FPropertyBindingPathIndirection Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FProperty* Prop = Leaf.GetProperty();
	if (const FEnumProperty* EnumProp = CastField<const FEnumProperty>(Prop))
	{
		OutValue = EnumProp->GetUnderlyingProperty()->GetSignedIntPropertyValue(Leaf.GetPropertyAddress());
		return true;
	}
	if (const FByteProperty* ByteProp = CastField<const FByteProperty>(Prop))
	{
		OutValue = static_cast<int64>(ByteProp->GetPropertyValue(Leaf.GetPropertyAddress()));
		return true;
	}

	Test.AddError(FString::Printf(
		TEXT("Property '%.*s' is not an enum-backed property (type=%s)"),
		Path.Len(), Path.GetData(),
		Prop != nullptr ? *Prop->GetClass()->GetName() : TEXT("<null>")));
	return false;
}

inline bool GetClassByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, UClass*& OutClass)
{
	FPropertyBindingPathIndirection Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FClassProperty* ClassProp = CastField<const FClassProperty>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be a UClass reference"), Path.Len(), Path.GetData()),
			ClassProp))
	{
		return false;
	}

	OutClass = Cast<UClass>(ClassProp->GetObjectPropertyValue(Leaf.GetPropertyAddress()));
	return true;
}

template <typename PropertyType, typename ValueType>
bool GetByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, ValueType& OutValue)
{
	FPropertyBindingPathIndirection Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const PropertyType* Typed = CastField<const PropertyType>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be %s"), Path.Len(), Path.GetData(), *PropertyType::StaticClass()->GetName()),
			Typed))
	{
		return false;
	}

	OutValue = Typed->GetPropertyValue(Leaf.GetPropertyAddress());
	return true;
}

	void UClassInterfaceMemberMatrix()
	{
		UAngelscriptNativeParentInterface::StaticClass();
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClassProperty_InterfaceMemberMatrix"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class ACoverageUClassInterfaceMemberActor : AActor, UAngelscriptNativeParentInterface
			{
				UAngelscriptNativeParentInterface InterfaceRef;

				UAngelscriptNativeParentInterface ClearedInterfaceRef;

				UPROPERTY()
				int NativeValue = 37;

				UPROPERTY()
				int DispatchValue = 0;

				UPROPERTY()
				int AdjustedValue = 0;

				UPROPERTY()
				FName NativeMarker = NAME_None;

				UPROPERTY()
				bool bDefaultNull = false;

				UPROPERTY()
				bool bAssignmentWorked = false;

				UPROPERTY()
				bool bDispatchWorked = false;

				UPROPERTY()
				bool bNullResetWorked = false;

				UFUNCTION()
				int GetNativeValue() const
				{
					return NativeValue;
				}

				UFUNCTION()
				void SetNativeMarker(FName Marker)
				{
					NativeMarker = Marker;
				}

				UFUNCTION()
				void AdjustNativeValue(int Delta, int& Value)
				{
					Value += Delta;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UAngelscriptNativeParentInterface EmptyRef;
					bDefaultNull = EmptyRef == nullptr;

					UObject SelfObject = this;
					InterfaceRef = Cast<UAngelscriptNativeParentInterface>(SelfObject);
					bAssignmentWorked = InterfaceRef != nullptr;

					if (InterfaceRef != nullptr)
					{
						DispatchValue = InterfaceRef.GetNativeValue();
						AdjustedValue = 40;
						InterfaceRef.AdjustNativeValue(2, AdjustedValue);
						InterfaceRef.SetNativeMarker(FName("FromUClassPropertyInterface"));
						bDispatchWorked = DispatchValue == 37 && AdjustedValue == 42;
					}

					ClearedInterfaceRef = InterfaceRef;
					ClearedInterfaceRef = nullptr;
					bNullResetWorked = ClearedInterfaceRef == nullptr;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassPropertyFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassPropertyInterfaceMemberMatrix.as"), ScriptSource)));
		auto* CompiledEngine = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		ASSERT_THAT(IsNotNull(CompiledEngine));
		if (!CompiledEngine) return;
		FAngelscriptEngine& Engine = *CompiledEngine;
		FAngelscriptEngineScope Scope(Engine);

		UClass* ScriptClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassInterfaceMemberActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("interface member actor should be generated")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ScriptClass->ImplementsInterface(UAngelscriptNativeParentInterface::StaticClass()), TEXT("interface member actor should implement the native parent interface")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("interface member actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bDefaultNull"), true, TEXT("native interface member should default to null"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bAssignmentWorked"), true, TEXT("native interface member assignment should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bDispatchWorked"), true, TEXT("native interface member should dispatch calls"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("DispatchValue"), 37, TEXT("native interface member should return interface call values"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("AdjustedValue"), 42, TEXT("native interface member should pass ref parameters"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bNullResetWorked"), true, TEXT("native interface member should reset to null"))));

		FName NativeMarker = NAME_None;
		ASSERT_THAT(IsTrue(GetByPath<FNameProperty, FName>(*TestRunner, Actor, TEXT("NativeMarker"), NativeMarker), TEXT("native interface setter result should be readable")));
		ASSERT_THAT(AreEqual(FName(TEXT("FromUClassPropertyInterface")), NativeMarker, TEXT("native interface setter should mutate actor state")));
	}
};

TEST_CASE("AngelscriptBind.Game.UClassInterfaceMembersCoverage.UClassInterfaceMemberMatrix", "[Game][UClassInterfaceMembersCoverage]")
{
	FBindFixture_RuntimeUClassInterfaceMembersCoverageTests_UClassInterfaceMembersCoverage_0 FixtureInstance;
	FixtureInstance.UClassInterfaceMemberMatrix();
}


#endif
