#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "Bindings/RuntimeStructMemberTestAccess.h"
#include "GameFramework/Actor.h"
#include "UObject/Class.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptTestPropertyPaths;
using namespace AngelscriptStructMemberAccess;
struct FBindFixture_RuntimeGeometricReflectionCoverageTests_GeometricReflectionCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using GeometricReflectionCoverage = FBindFixture_RuntimeGeometricReflectionCoverageTests_GeometricReflectionCoverage_0;

    static UClass* CompileGeometricFixture(FAutomationTestBase& Test, FRuntimeLiteralFixture& Runtime,
        FName OriginalModuleName, const FString& Filename, const FString& Source, FName ExpectedClass)
    {
        FCompileObservation Observation;
        const bool Ready = Runtime.Compile(*FPaths::GetBaseFilename(Filename), Filename, Source, Observation);
        if (!Test.TestTrue(*FString::Printf(TEXT("Test module %s should compile"), *OriginalModuleName.ToString()), Ready)) return nullptr;
        UClass* Class = Runtime.CompiledOwner->FindScriptClass(*ExpectedClass.ToString());
        Test.TestNotNull(*FString::Printf(TEXT("Test class %s should be generated"), *ExpectedClass.ToString()), Class);
        return Class;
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


inline bool GetMapNumByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, int32& OutCount)
{
	FPropertyBindingPathIndirection Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FMapProperty* MapProp = CastField<const FMapProperty>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be a TMap"), Path.Len(), Path.GetData()),
			MapProp))
	{
		return false;
	}

	FScriptMapHelper Helper(MapProp, Leaf.GetPropertyAddress());
	OutCount = Helper.Num();
	return true;
}

	void Vector4IntPointIntVectorReflection()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageMathGeom_Vector4IntStructReflection"));

		UClass* ScriptClass = CompileGeometricFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageMathGeomVector4IntStructReflection.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageMathVector4IntStructActor : AActor
			{
				UPROPERTY()
				FVector4 Vector4Value = FVector4(1, 2, 3, 4);

				UPROPERTY()
				FIntPoint IntPointValue = FIntPoint(5, 6);

				UPROPERTY()
				FIntVector IntVectorValue = FIntVector(7, 8, 9);

				UPROPERTY()
				TArray<FVector4> Vector4Array;

				UPROPERTY()
				TArray<FIntPoint> IntPointArray;

				UPROPERTY()
				TArray<FIntVector> IntVectorArray;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Vector4Array.Add(FVector4(10, 11, 12, 13));
					IntPointArray.Add(FIntPoint(14, 15));
					IntVectorArray.Add(FIntVector(16, 17, 18));
				}
			}
			)AS"),
			TEXT("ACoverageMathVector4IntStructActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FVector4/FIntPoint/FIntVector reflection actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		auto ExpectStructProperty = [this, ScriptClass](const TCHAR* PropertyName, UScriptStruct* ExpectedStruct, const TCHAR* Message)
		{
			const FProperty* Property = ScriptClass->FindPropertyByName(FName(PropertyName));
			ASSERT_THAT(IsNotNull(Property, Message));
			const FStructProperty* StructProperty = CastField<const FStructProperty>(Property);
			ASSERT_THAT(IsNotNull(StructProperty, Message));
			if (StructProperty != nullptr)
			{
				ASSERT_THAT(AreEqual(ExpectedStruct, StructProperty->Struct, Message));
			}
		};

		ExpectStructProperty(TEXT("Vector4Value"), TBaseStructure<FVector4>::Get(), TEXT("FVector4 UPROPERTY should reflect as FVector4 struct"));
		ExpectStructProperty(TEXT("IntPointValue"), TBaseStructure<FIntPoint>::Get(), TEXT("FIntPoint UPROPERTY should reflect as FIntPoint struct"));
		ExpectStructProperty(TEXT("IntVectorValue"), TBaseStructure<FIntVector>::Get(), TEXT("FIntVector UPROPERTY should reflect as FIntVector struct"));

		auto* SDKOwner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		if (!TestRunner->TestNotNull(TEXT("Find the geometric actor Runtime SDK"), SDKOwner)) return;
		FAngelscriptEngine& Engine = *SDKOwner;
		FAngelscriptEngineScope Scope(Engine);
		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FVector4/FIntPoint/FIntVector reflection actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("Vector4Value.X"), 1.0, TEXT("FVector4.X via nested path"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("Vector4Value.W"), 4.0, TEXT("FVector4.W via nested path"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("IntPointValue.X"), 5, TEXT("FIntPoint.X via nested path"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("IntPointValue.Y"), 6, TEXT("FIntPoint.Y via nested path"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("IntVectorValue.X"), 7, TEXT("FIntVector.X via nested path"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("IntVectorValue.Z"), 9, TEXT("FIntVector.Z via nested path"))));

		int32 ArrayNum = 0;
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("Vector4Array"), ArrayNum)));
		ASSERT_THAT(AreEqual(1, ArrayNum, TEXT("TArray<FVector4> should reflect one element")));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("Vector4Array[0].W"), 13.0, TEXT("TArray<FVector4>[0].W via nested path"))));

		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("IntPointArray"), ArrayNum)));
		ASSERT_THAT(AreEqual(1, ArrayNum, TEXT("TArray<FIntPoint> should reflect one element")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("IntPointArray[0].Y"), 15, TEXT("TArray<FIntPoint>[0].Y via nested path"))));

		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("IntVectorArray"), ArrayNum)));
		ASSERT_THAT(AreEqual(1, ArrayNum, TEXT("TArray<FIntVector> should reflect one element")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("IntVectorArray[0].Z"), 18, TEXT("TArray<FIntVector>[0].Z via nested path"))));
	}

	void GeometricStructReflectionPropertiesAndContainers()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);

		static const FName ModuleName(TEXT("ASCoverageMathGeom_GeometricStructReflection"));

		UClass* ScriptClass = CompileGeometricFixture(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("ASCoverageMathGeomGeometricStructReflection.as"),
			TEXT(R"AS(
			UCLASS()
			class ACoverageMathGeometricStructActor : AActor
			{
				UPROPERTY()
				FBox BoxValue = FBox(FVector(-1, -2, -3), FVector(4, 5, 6));

				UPROPERTY()
				FPlane PlaneValue = FPlane(FVector(0, 0, 10), FVector(0, 0, 1));

				UPROPERTY()
				TArray<FBox> BoxArray;

				UPROPERTY()
				TArray<FPlane> PlaneArray;

				UPROPERTY()
				TMap<int, FBox> BoxMap;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					BoxArray.Add(FBox(FVector(1, 2, 3), FVector(4, 5, 6)));
					BoxArray.Add(FBox(FVector(-10, -20, -30), FVector(-1, -2, -3)));

					PlaneArray.Add(FPlane(FVector(0, 0, 8), FVector(0, 0, 1)));
					PlaneArray.Add(FPlane(FVector(2, 0, 0), FVector(1, 0, 0)));

					BoxMap.Add(7, FBox(FVector(10, 20, 30), FVector(40, 50, 60)));
					BoxMap.Add(8, FBox(FVector(-4, -5, -6), FVector(-1, -2, -3)));
				}
			}
			)AS"),
			TEXT("ACoverageMathGeometricStructActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("FBox/FPlane reflection actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		auto ExpectStructProperty = [this, ScriptClass](const TCHAR* PropertyName, const TCHAR* ExpectedStructCppName, const TCHAR* Message)
		{
			const FProperty* Property = ScriptClass->FindPropertyByName(FName(PropertyName));
			ASSERT_THAT(IsNotNull(Property, Message));
			if (Property == nullptr)
			{
				return;
			}

			const FStructProperty* StructProperty = CastField<const FStructProperty>(Property);
			ASSERT_THAT(IsNotNull(StructProperty, Message));
			if (StructProperty == nullptr)
			{
				return;
			}

			ASSERT_THAT(IsNotNull(StructProperty->Struct, Message));
			if (StructProperty->Struct == nullptr)
			{
				return;
			}

			ASSERT_THAT(AreEqual(FString(ExpectedStructCppName), StructProperty->Struct->GetStructCPPName(), Message));
		};

		auto ExpectArrayStructProperty = [this, ScriptClass](const TCHAR* PropertyName, const TCHAR* ExpectedStructCppName, const TCHAR* Message)
		{
			const FProperty* Property = ScriptClass->FindPropertyByName(FName(PropertyName));
			ASSERT_THAT(IsNotNull(Property, Message));
			if (Property == nullptr)
			{
				return;
			}

			const FArrayProperty* ArrayProperty = CastField<const FArrayProperty>(Property);
			ASSERT_THAT(IsNotNull(ArrayProperty, Message));
			if (ArrayProperty == nullptr)
			{
				return;
			}

			const FStructProperty* ElementProperty = CastField<const FStructProperty>(ArrayProperty->Inner);
			ASSERT_THAT(IsNotNull(ElementProperty, Message));
			if (ElementProperty == nullptr)
			{
				return;
			}

			ASSERT_THAT(IsNotNull(ElementProperty->Struct, Message));
			if (ElementProperty->Struct == nullptr)
			{
				return;
			}

			ASSERT_THAT(AreEqual(FString(ExpectedStructCppName), ElementProperty->Struct->GetStructCPPName(), Message));
		};

		ExpectStructProperty(TEXT("BoxValue"), TEXT("FBox"), TEXT("FBox UPROPERTY should reflect as FBox struct"));
		ExpectStructProperty(TEXT("PlaneValue"), TEXT("FPlane"), TEXT("FPlane UPROPERTY should reflect as FPlane struct"));
		ExpectArrayStructProperty(TEXT("BoxArray"), TEXT("FBox"), TEXT("TArray<FBox> element should reflect as FBox struct"));
		ExpectArrayStructProperty(TEXT("PlaneArray"), TEXT("FPlane"), TEXT("TArray<FPlane> element should reflect as FPlane struct"));

		const FProperty* BoxMapPropertyBase = ScriptClass->FindPropertyByName(FName(TEXT("BoxMap")));
		ASSERT_THAT(IsNotNull(BoxMapPropertyBase, TEXT("TMap<int, FBox> property should reflect")));
		if (BoxMapPropertyBase == nullptr)
		{
			return;
		}

		const FMapProperty* BoxMapProperty = CastField<const FMapProperty>(BoxMapPropertyBase);
		ASSERT_THAT(IsNotNull(BoxMapProperty, TEXT("BoxMap should reflect as FMapProperty")));
		if (BoxMapProperty == nullptr)
		{
			return;
		}

		const FStructProperty* BoxMapValueProperty = CastField<const FStructProperty>(BoxMapProperty->ValueProp);
		ASSERT_THAT(IsNotNull(BoxMapValueProperty, TEXT("TMap<int, FBox> value should reflect as FStructProperty")));
		if (BoxMapValueProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsNotNull(BoxMapValueProperty->Struct, TEXT("TMap<int, FBox> value should expose a struct")));
		if (BoxMapValueProperty->Struct == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(FString(TEXT("FBox")), BoxMapValueProperty->Struct->GetStructCPPName(), TEXT("TMap<int, FBox> value should use FBox struct")));

		auto* SDKOwner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		if (!TestRunner->TestNotNull(TEXT("Find the geometric actor Runtime SDK"), SDKOwner)) return;
		FAngelscriptEngine& Engine = *SDKOwner;
		FAngelscriptEngineScope Scope(Engine);
		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("FBox/FPlane reflection actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("BoxValue.Min.X"), -1.0, TEXT("FBox.Min.X via nested path"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("BoxValue.Max.Z"), 6.0, TEXT("FBox.Max.Z via nested path"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("PlaneValue.Z"), 1.0, TEXT("FPlane.Z via nested path"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("PlaneValue.W"), 10.0, TEXT("FPlane.W via nested path"))));

		int32 Count = 0;
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("BoxArray"), Count), TEXT("TArray<FBox> length should resolve")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TArray<FBox> should have two elements")));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("BoxArray[0].Min.Y"), 2.0, TEXT("TArray<FBox>[0].Min.Y via nested path"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("BoxArray[1].Max.Z"), -3.0, TEXT("TArray<FBox>[1].Max.Z via nested path"))));

		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("PlaneArray"), Count), TEXT("TArray<FPlane> length should resolve")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TArray<FPlane> should have two elements")));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("PlaneArray[0].W"), 8.0, TEXT("TArray<FPlane>[0].W via nested path"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("PlaneArray[1].X"), 1.0, TEXT("TArray<FPlane>[1].X via nested path"))));

		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("BoxMap"), Count), TEXT("TMap<int, FBox> length should resolve")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<int, FBox> should have two entries")));
		// NOTE: the reflective property-path resolver treats `[N]` as a static-array
		// index, so keyed TMap value access (`BoxMap[7].Max.Z`) is unsupported. The
		// map is still verified above through FMapProperty reflection + entry count.
	}
};

TEST_CASE("AngelscriptBind.Game.GeometricReflectionCoverage.Vector4IntPointIntVectorReflection", "[Game][GeometricReflectionCoverage]")
{
	FBindFixture_RuntimeGeometricReflectionCoverageTests_GeometricReflectionCoverage_0 FixtureInstance;
	FixtureInstance.Vector4IntPointIntVectorReflection();
}
TEST_CASE("AngelscriptBind.Game.GeometricReflectionCoverage.GeometricStructReflectionPropertiesAndContainers", "[Game][GeometricReflectionCoverage]")
{
	FBindFixture_RuntimeGeometricReflectionCoverageTests_GeometricReflectionCoverage_0 FixtureInstance;
	FixtureInstance.GeometricStructReflectionPropertiesAndContainers();
}

#endif
