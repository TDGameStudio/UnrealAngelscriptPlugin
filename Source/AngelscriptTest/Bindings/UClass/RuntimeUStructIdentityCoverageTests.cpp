#include "CQTest.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "ClassGenerator/ASClass.h"
#include "Engine/Blueprint.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/Guid.h"
#include "Misc/PackageName.h"
#include "UObject/GarbageCollection.h"
#include "UObject/Package.h"
#include "RuntimeTestPropertyPaths.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptTestPropertyPaths;

TEST_CLASS_WITH_FLAGS(UStructIdentityCoverage, "Angelscript.UnitTest.Runtime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	static UClass* CompileStructIdentityActorClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Name)
	{
		FCompileObservation Observation;
		const FName ModuleName(*FPaths::GetBaseFilename(File));
		return Runtime.Compile(ModuleName, File, Source, Observation) ? Runtime.CompiledOwner->FindScriptClass(Name) : nullptr;
	}

	static bool BeginStructIdentityActorPlay(FRuntimeLiteralFixture& Runtime, AActor& Actor)
	{
		auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		if (!Runtime.Test.TestNotNull(TEXT("Find the Runtime for actor BeginPlay"), Owner)) return false;
		FAngelscriptEngineScope Scope(*Owner, &Actor);
		if (!Actor.HasActorBegunPlay()) Actor.DispatchBeginPlay();
		return Actor.HasActorBegunPlay();
	}

	using FFunctionInvoker = AngelscriptBoundValueTest::FBoundValueUFunctionInvoker;



	static void SetStructItemFields(
		const FIntProperty& IDProperty,
		const FNameProperty& TagProperty,
		void* ItemAddress,
		int32 ID,
		FName Tag)
	{
		IDProperty.SetPropertyValue_InContainer(ItemAddress, ID);
		TagProperty.SetPropertyValue_InContainer(ItemAddress, Tag);
	}
	struct FScopedTransientBlueprint
	{
		UBlueprint* Blueprint = nullptr;
		UPackage* Package = nullptr;

		~FScopedTransientBlueprint()
		{
			Cleanup();
		}

		bool CreateAndCompile(FAutomationTestBase& Test, UClass* ParentClass, FStringView Suffix)
		{
			FNoDiscardAsserter LocalAssert(Test);
			if (!LocalAssert.IsNotNull(ParentClass, TEXT("UStruct Blueprint boundary test should have a script parent class")))
			{
				return false;
			}

			const FString PackagePath = FString::Printf(
				TEXT("/Temp/AngelscriptCoverageUStruct_%.*s_%s"),
				Suffix.Len(),
				Suffix.GetData(),
				*FGuid::NewGuid().ToString(EGuidFormats::Digits));
			Package = CreatePackage(*PackagePath);
			if (!LocalAssert.IsNotNull(Package, TEXT("UStruct Blueprint boundary test should create a transient package")))
			{
				return false;
			}

			Package->SetFlags(RF_Transient);
			const FName BlueprintName(*FPackageName::GetLongPackageAssetName(PackagePath));

			Blueprint = FKismetEditorUtilities::CreateBlueprint(
				ParentClass,
				Package,
				BlueprintName,
				BPTYPE_Normal,
				UBlueprint::StaticClass(),
				UBlueprintGeneratedClass::StaticClass(),
				TEXT("AngelscriptCoverageUStructTests"));
			if (!LocalAssert.IsNotNull(Blueprint, TEXT("UStruct Blueprint boundary test should create a transient Blueprint asset")))
			{
				return false;
			}

			FKismetEditorUtilities::CompileBlueprint(Blueprint);
			return LocalAssert.IsNotNull(Blueprint->GeneratedClass.Get(), TEXT("UStruct Blueprint boundary test should compile a generated class"));
		}

		UClass* GetGeneratedClass() const
		{
			return Blueprint != nullptr ? Blueprint->GeneratedClass.Get() : nullptr;
		}

		void Cleanup()
		{
			if (Blueprint == nullptr)
			{
				if (Package != nullptr)
				{
					Package->MarkAsGarbage();
					CollectGarbage(RF_NoFlags, true);
					Package = nullptr;
				}
				return;
			}

			if (UClass* BlueprintClass = Blueprint->GeneratedClass)
			{
				BlueprintClass->MarkAsGarbage();
			}

			if (UPackage* BlueprintPackage = Blueprint->GetOutermost())
			{
				BlueprintPackage->MarkAsGarbage();
			}

			Blueprint->MarkAsGarbage();
			CollectGarbage(RF_NoFlags, true);
			Blueprint = nullptr;
			Package = nullptr;
		}
	};


	TEST_METHOD(UStructBlueprintGeneratedClassBoundary)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FBlueprintBoundaryStruct
			{
				UPROPERTY(EditAnywhere, BlueprintReadWrite)
				int Count = 23;

				UPROPERTY(EditAnywhere, BlueprintReadWrite)
				FString Label = "StructDefault";
			}

			UCLASS()
			class ACoverageStructBlueprintBoundaryActor : AActor
			{
				UPROPERTY(EditAnywhere, BlueprintReadWrite)
				FBlueprintBoundaryStruct Payload;

				UPROPERTY()
				FBlueprintBoundaryStruct RuntimeCopy;

				UPROPERTY()
				int RuntimeCount = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					RuntimeCopy = Payload;
					RuntimeCopy.Count += 5;
					RuntimeCopy.Label = Payload.Label + "_Runtime";
					RuntimeCount = RuntimeCopy.Count;
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructIdentityActorClass(Runtime, TEXT("ASCoverageUStructBlueprintGeneratedClassBoundary.as"), Source, TEXT("ACoverageStructBlueprintBoundaryActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct Blueprint boundary actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UASClass* ParentASClass = Cast<UASClass>(ScriptClass);
		ASSERT_THAT(IsNotNull(ParentASClass, TEXT("UStruct Blueprint boundary parent should be an AS class")));
		if (ParentASClass == nullptr)
		{
			return;
		}

		FStructProperty* ParentPayloadProperty = FindFProperty<FStructProperty>(ScriptClass, TEXT("Payload"));
		ASSERT_THAT(IsNotNull(ParentPayloadProperty, TEXT("Script parent should expose the BlueprintType struct property")));
		if (ParentPayloadProperty == nullptr || ParentPayloadProperty->Struct == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FString(TEXT("true")), ParentPayloadProperty->Struct->GetMetaData(TEXT("BlueprintType")),
			TEXT("Blueprint boundary struct should preserve BlueprintType metadata")));
		ASSERT_THAT(IsTrue(ParentPayloadProperty->HasAnyPropertyFlags(CPF_BlueprintVisible),
			TEXT("Struct property should be Blueprint-visible on the script parent")));

		FScopedTransientBlueprint Blueprint;
		ASSERT_THAT(IsTrue(Blueprint.CreateAndCompile(*TestRunner, ScriptClass, TEXT("BlueprintStructBoundary"))));
		UClass* BlueprintClass = Blueprint.GetGeneratedClass();
		ASSERT_THAT(IsNotNull(BlueprintClass, TEXT("UStruct Blueprint boundary should produce a Blueprint generated class")));
		if (BlueprintClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(BlueprintClass->IsChildOf(ScriptClass), TEXT("Blueprint generated class should inherit from the script parent")));
		ASSERT_THAT(IsNull(Cast<UASClass>(BlueprintClass), TEXT("Blueprint generated class should remain a regular Blueprint class")));
		ASSERT_THAT(AreEqual(ParentASClass, UASClass::GetFirstASClass(BlueprintClass),
			TEXT("Blueprint generated class should retain the AS parent in its ancestry")));

		FStructProperty* BlueprintPayloadProperty = FindFProperty<FStructProperty>(BlueprintClass, TEXT("Payload"));
		ASSERT_THAT(IsNotNull(BlueprintPayloadProperty, TEXT("Blueprint generated class should inherit the struct property")));
		if (BlueprintPayloadProperty == nullptr || BlueprintPayloadProperty->Struct == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(ParentPayloadProperty->Struct, BlueprintPayloadProperty->Struct,
			TEXT("Blueprint child should reference the same generated script UScriptStruct")));
		ASSERT_THAT(IsTrue(BlueprintPayloadProperty->HasAnyPropertyFlags(CPF_BlueprintVisible),
			TEXT("Inherited struct property should stay Blueprint-visible on the Blueprint generated class")));

		UObject* BlueprintDefaultObject = BlueprintClass->GetDefaultObject();
		ASSERT_THAT(IsNotNull(BlueprintDefaultObject, TEXT("Blueprint generated class should expose a CDO")));
		if (BlueprintDefaultObject == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, BlueprintDefaultObject, TEXT("Payload.Count"), 23,
			TEXT("Blueprint CDO should preserve inherited struct int default"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, BlueprintDefaultObject, TEXT("Payload.Label"), FString(TEXT("StructDefault")),
			TEXT("Blueprint CDO should preserve inherited struct string default"))));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(BlueprintClass->IsChildOf(AActor::StaticClass())));
		AActor* BlueprintActor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), BlueprintClass);
		ASSERT_THAT(IsNotNull(BlueprintActor, TEXT("UStruct Blueprint boundary actor should spawn from the Blueprint generated class")));
		if (BlueprintActor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructIdentityActorPlay(Runtime, *BlueprintActor)));

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, BlueprintActor, TEXT("Payload.Count"), 23,
			TEXT("Blueprint actor should keep inherited struct int default"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, BlueprintActor, TEXT("Payload.Label"), FString(TEXT("StructDefault")),
			TEXT("Blueprint actor should keep inherited struct string default"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, BlueprintActor, TEXT("RuntimeCopy.Count"), 28,
			TEXT("Blueprint actor should copy and mutate struct int at runtime"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, BlueprintActor, TEXT("RuntimeCopy.Label"), FString(TEXT("StructDefault_Runtime")),
			TEXT("Blueprint actor should copy and mutate struct string at runtime"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, BlueprintActor, TEXT("RuntimeCount"), 28,
			TEXT("Blueprint actor should observe runtime struct field values after BeginPlay"))));
	}

	TEST_METHOD(UStructTypeIdentityAcrossReflectionSites)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FIdentityStruct
			{
				UPROPERTY()
				int Value = 0;

				UPROPERTY()
				FName Tag;

				bool opEquals(const FIdentityStruct& Other) const
				{
					return Value == Other.Value && Tag == Other.Tag;
				}

				uint32 Hash() const
				{
					return uint32(Value * 17) + Tag.GetHash();
				}
			}

			UCLASS()
			class ACoverageStructIdentityActor : AActor
			{
				UPROPERTY()
				FIdentityStruct Direct;

				UPROPERTY()
				TArray<FIdentityStruct> ArrayValues;

				UPROPERTY()
				TMap<int, FIdentityStruct> IntToStruct;

				UPROPERTY()
				TMap<FIdentityStruct, int> StructToInt;

				UPROPERTY()
				TSet<FIdentityStruct> StructSet;

				UPROPERTY()
				int LastAcceptValueScore = 0;

				UPROPERTY()
				int LastAcceptConstRefScore = 0;

				UPROPERTY()
				bool ReturnValueMatchesDirect = false;

				UFUNCTION(BlueprintCallable)
				void AcceptValue(FIdentityStruct Item)
				{
					Direct = Item;
					LastAcceptValueScore = Item.Value + (Item.Tag == FName("ValueCall") ? 1000 : 0);
				}

				UFUNCTION(BlueprintCallable)
				void AcceptConstRef(const FIdentityStruct& Item)
				{
					Direct = Item;
					LastAcceptConstRefScore = Item.Value + (Item.Tag == FName("ConstRefCall") ? 2000 : 0);
				}

				UFUNCTION(BlueprintCallable)
				FIdentityStruct ReturnValue()
				{
					FIdentityStruct Returned = Direct;
					ReturnValueMatchesDirect = Returned.Value == Direct.Value && Returned.Tag == Direct.Tag;
					return Returned;
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructIdentityActorClass(Runtime, TEXT("ASCoverageUStructTypeIdentityAcrossReflectionSites.as"), Source, TEXT("ACoverageStructIdentityActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct type identity actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FStructProperty* DirectProperty = FindFProperty<FStructProperty>(ScriptClass, TEXT("Direct"));
		FArrayProperty* ArrayProperty = FindFProperty<FArrayProperty>(ScriptClass, TEXT("ArrayValues"));
		FMapProperty* IntToStructProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("IntToStruct"));
		FMapProperty* StructToIntProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("StructToInt"));
		FSetProperty* StructSetProperty = FindFProperty<FSetProperty>(ScriptClass, TEXT("StructSet"));
		ASSERT_THAT(IsNotNull(DirectProperty, TEXT("Direct FIdentityStruct property should reflect")));
		ASSERT_THAT(IsNotNull(ArrayProperty, TEXT("TArray<FIdentityStruct> property should reflect")));
		ASSERT_THAT(IsNotNull(IntToStructProperty, TEXT("TMap<int,FIdentityStruct> property should reflect")));
		ASSERT_THAT(IsNotNull(StructToIntProperty, TEXT("TMap<FIdentityStruct,int> property should reflect")));
		ASSERT_THAT(IsNotNull(StructSetProperty, TEXT("TSet<FIdentityStruct> property should reflect")));
		if (DirectProperty == nullptr || DirectProperty->Struct == nullptr || ArrayProperty == nullptr
			|| IntToStructProperty == nullptr || StructToIntProperty == nullptr || StructSetProperty == nullptr)
		{
			return;
		}

		const UScriptStruct* IdentityStruct = DirectProperty->Struct;
		FStructProperty* ArrayInnerProperty = CastField<FStructProperty>(ArrayProperty->Inner);
		FStructProperty* MapValueProperty = CastField<FStructProperty>(IntToStructProperty->ValueProp);
		FStructProperty* MapKeyProperty = CastField<FStructProperty>(StructToIntProperty->KeyProp);
		FStructProperty* SetElementProperty = CastField<FStructProperty>(StructSetProperty->ElementProp);
		ASSERT_THAT(IsNotNull(ArrayInnerProperty, TEXT("TArray<FIdentityStruct> inner should be FStructProperty")));
		ASSERT_THAT(IsNotNull(MapValueProperty, TEXT("TMap<int,FIdentityStruct> value should be FStructProperty")));
		ASSERT_THAT(IsNotNull(MapKeyProperty, TEXT("TMap<FIdentityStruct,int> key should be FStructProperty")));
		ASSERT_THAT(IsNotNull(SetElementProperty, TEXT("TSet<FIdentityStruct> element should be FStructProperty")));
		if (ArrayInnerProperty == nullptr || MapValueProperty == nullptr || MapKeyProperty == nullptr || SetElementProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(IdentityStruct, ArrayInnerProperty->Struct,
			TEXT("UPROPERTY direct and TArray inner should reference the same generated UScriptStruct")));
		ASSERT_THAT(AreEqual(IdentityStruct, MapValueProperty->Struct,
			TEXT("UPROPERTY direct and TMap value should reference the same generated UScriptStruct")));
		ASSERT_THAT(AreEqual(IdentityStruct, MapKeyProperty->Struct,
			TEXT("UPROPERTY direct and TMap key should reference the same generated UScriptStruct")));
		ASSERT_THAT(AreEqual(IdentityStruct, SetElementProperty->Struct,
			TEXT("UPROPERTY direct and TSet element should reference the same generated UScriptStruct")));

		UFunction* AcceptValueFunction = ScriptClass->FindFunctionByName(TEXT("AcceptValue"));
		UFunction* AcceptConstRefFunction = ScriptClass->FindFunctionByName(TEXT("AcceptConstRef"));
		UFunction* ReturnValueFunction = ScriptClass->FindFunctionByName(TEXT("ReturnValue"));
		ASSERT_THAT(IsNotNull(AcceptValueFunction, TEXT("AcceptValue should reflect as UFunction")));
		ASSERT_THAT(IsNotNull(AcceptConstRefFunction, TEXT("AcceptConstRef should reflect as UFunction")));
		ASSERT_THAT(IsNotNull(ReturnValueFunction, TEXT("ReturnValue should reflect as UFunction")));
		if (AcceptValueFunction == nullptr || AcceptConstRefFunction == nullptr || ReturnValueFunction == nullptr)
		{
			return;
		}

		FStructProperty* ValueParameter = FindFProperty<FStructProperty>(AcceptValueFunction, TEXT("Item"));
		FStructProperty* ConstRefParameter = FindFProperty<FStructProperty>(AcceptConstRefFunction, TEXT("Item"));
		FStructProperty* ReturnProperty = CastField<FStructProperty>(ReturnValueFunction->GetReturnProperty());
		ASSERT_THAT(IsNotNull(ValueParameter, TEXT("Value UFUNCTION parameter should be FStructProperty")));
		ASSERT_THAT(IsNotNull(ConstRefParameter, TEXT("const ref UFUNCTION parameter should be FStructProperty")));
		ASSERT_THAT(IsNotNull(ReturnProperty, TEXT("UFUNCTION return should be FStructProperty")));
		if (ValueParameter == nullptr || ConstRefParameter == nullptr || ReturnProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(IdentityStruct, ValueParameter->Struct,
			TEXT("UFUNCTION value parameter should reference the same generated UScriptStruct")));
		ASSERT_THAT(AreEqual(IdentityStruct, ConstRefParameter->Struct,
			TEXT("UFUNCTION const ref parameter should reference the same generated UScriptStruct")));
		ASSERT_THAT(AreEqual(IdentityStruct, ReturnProperty->Struct,
			TEXT("UFUNCTION return should reference the same generated UScriptStruct")));

		FIntProperty* ValueProperty = FindFProperty<FIntProperty>(DirectProperty->Struct, TEXT("Value"));
		FNameProperty* TagProperty = FindFProperty<FNameProperty>(DirectProperty->Struct, TEXT("Tag"));
		ASSERT_THAT(IsNotNull(ValueProperty, TEXT("Identity USTRUCT should expose Value for reflected invocation")));
		ASSERT_THAT(IsNotNull(TagProperty, TEXT("Identity USTRUCT should expose Tag for reflected invocation")));
		if (ValueProperty == nullptr || TagProperty == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct type identity actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FFunctionInvoker AcceptValueInvoker(*TestRunner, Actor, TEXT("AcceptValue"));
		ASSERT_THAT(IsTrue(AcceptValueInvoker.IsValid(), TEXT("AcceptValue should be invokable")));
		if (!AcceptValueInvoker.IsValid())
		{
			return;
		}
		FProperty* ParamProperty = nullptr;
		void* ParamSlot = nullptr;
		ASSERT_THAT(IsTrue(AcceptValueInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("AcceptValue should expose an AS USTRUCT parameter slot")));
		FStructProperty* RuntimeValueParameter = CastField<FStructProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(RuntimeValueParameter, TEXT("AcceptValue runtime slot should be FStructProperty")));
		ASSERT_THAT(IsNotNull(ParamSlot, TEXT("AcceptValue runtime slot should expose writable memory")));
		if (RuntimeValueParameter == nullptr || ParamSlot == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(IdentityStruct, RuntimeValueParameter->Struct,
			TEXT("AcceptValue runtime slot should use the same generated UScriptStruct")));
		SetStructItemFields(*ValueProperty, *TagProperty, ParamSlot, 91, FName(TEXT("ValueCall")));
		ASSERT_THAT(IsTrue(AcceptValueInvoker.Call(), TEXT("AcceptValue should execute through reflected caller buffer")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("Direct.Value"), 91,
			TEXT("AcceptValue should copy reflected caller-buffer fields into script state"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FNameProperty, FName>(*TestRunner, Actor, TEXT("Direct.Tag"), FName(TEXT("ValueCall")),
			TEXT("AcceptValue should copy reflected caller-buffer FName fields into script state"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastAcceptValueScore"), 1091,
			TEXT("AcceptValue should execute AS logic after receiving the shared struct type"))));

		FFunctionInvoker AcceptConstRefInvoker(*TestRunner, Actor, TEXT("AcceptConstRef"));
		ASSERT_THAT(IsTrue(AcceptConstRefInvoker.IsValid(), TEXT("AcceptConstRef should be invokable")));
		if (!AcceptConstRefInvoker.IsValid())
		{
			return;
		}
		ParamProperty = nullptr;
		ParamSlot = nullptr;
		ASSERT_THAT(IsTrue(AcceptConstRefInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("AcceptConstRef should expose an AS USTRUCT parameter slot")));
		FStructProperty* RuntimeConstRefParameter = CastField<FStructProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(RuntimeConstRefParameter, TEXT("AcceptConstRef runtime slot should be FStructProperty")));
		ASSERT_THAT(IsNotNull(ParamSlot, TEXT("AcceptConstRef runtime slot should expose writable memory")));
		if (RuntimeConstRefParameter == nullptr || ParamSlot == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(IdentityStruct, RuntimeConstRefParameter->Struct,
			TEXT("AcceptConstRef runtime slot should use the same generated UScriptStruct")));
		SetStructItemFields(*ValueProperty, *TagProperty, ParamSlot, 92, FName(TEXT("ConstRefCall")));
		ASSERT_THAT(IsTrue(AcceptConstRefInvoker.Call(), TEXT("AcceptConstRef should execute through reflected caller buffer")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("Direct.Value"), 92,
			TEXT("AcceptConstRef should copy reflected caller-buffer fields into script state"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FNameProperty, FName>(*TestRunner, Actor, TEXT("Direct.Tag"), FName(TEXT("ConstRefCall")),
			TEXT("AcceptConstRef should copy reflected caller-buffer FName fields into script state"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastAcceptConstRefScore"), 2092,
			TEXT("AcceptConstRef should execute AS logic after receiving the shared struct type"))));

		FFunctionInvoker ReturnValueInvoker(*TestRunner, Actor, TEXT("ReturnValue"));
		ASSERT_THAT(IsTrue(ReturnValueInvoker.IsValid(), TEXT("ReturnValue should be invokable")));
		if (!ReturnValueInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ReturnValueInvoker.Call(), TEXT("ReturnValue should execute through reflected caller buffer")));
		void* ReturnSlot = ReturnProperty->ContainerPtrToValuePtr<void>(ReturnValueInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnSlot, TEXT("ReturnValue slot should expose readable struct memory")));
		if (ReturnSlot == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(92, ValueProperty->GetPropertyValue_InContainer(ReturnSlot),
			TEXT("ReturnValue should preserve the shared struct int field")));
		ASSERT_THAT(AreEqual(FName(TEXT("ConstRefCall")), TagProperty->GetPropertyValue_InContainer(ReturnSlot),
			TEXT("ReturnValue should preserve the shared struct FName field")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("ReturnValueMatchesDirect"), true,
			TEXT("ReturnValue should execute script-side identity check before returning"))));
	}
};

#endif
