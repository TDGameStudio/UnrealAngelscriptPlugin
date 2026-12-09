#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "Bindings/RuntimeStructMemberTestAccess.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "GameFramework/Actor.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptStructMemberAccess;
using namespace AngelscriptTestPropertyPaths;

struct FBindFixture_RuntimeUStructShapesCoverageTests_UStructShapesCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using UStructShapesCoverage = FBindFixture_RuntimeUStructShapesCoverageTests_UStructShapesCoverage_0;

	static UClass* CompileStructShapesActorClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Name)
	{
		FCompileObservation Observation;
		const FName ModuleName(*FPaths::GetBaseFilename(File));
		return Runtime.Compile(ModuleName, File, Source, Observation) ? Runtime.CompiledOwner->FindScriptClass(Name) : nullptr;
	}

	static bool BeginStructShapesActorPlay(FRuntimeLiteralFixture& Runtime, AActor& Actor)
	{
		auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		if (!Runtime.Test.TestNotNull(TEXT("Find the Runtime for actor BeginPlay"), Owner)) return false;
		FAngelscriptEngineScope Scope(*Owner, &Actor);
		if (!Actor.HasActorBegunPlay()) Actor.DispatchBeginPlay();
		return Actor.HasActorBegunPlay();
	}



	static bool FailTest(FAutomationTestBase& Test, const FString& Message)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(false, *Message);
	}
	template <typename PointerType>
	static bool ExpectNotNull(FAutomationTestBase& Test, const TCHAR* Message, PointerType* Value)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsNotNull(Value, Message);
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

inline bool GetSetNumByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, int32& OutCount)
{
	FPropertyBindingPathIndirection Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FSetProperty* SetProp = CastField<const FSetProperty>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be a TSet"), Path.Len(), Path.GetData()),
			SetProp))
	{
		return false;
	}

	FScriptSetHelper Helper(SetProp, Leaf.GetPropertyAddress());
	OutCount = Helper.Num();
	return true;
}

	template <typename KeyPropertyType, typename KeyValueType>
	static bool GetMapStructValueByPath(
		FAutomationTestBase& Test,
		UObject* Object,
		FStringView Path,
		const KeyValueType& Key,
		const FStructProperty*& OutStructProperty,
		const void*& OutValueAddress)
	{
		FPropertyBindingPathIndirection Leaf;
		if (!ResolvePathOnObject(Test, Object, Path, Leaf))
		{
			return false;
		}

		const FMapProperty* MapProperty = CastField<const FMapProperty>(Leaf.GetProperty());
		if (!ExpectNotNull(Test,
				*FString::Printf(TEXT("Property '%.*s' should be a TMap"), Path.Len(), Path.GetData()),
				MapProperty))
		{
			return false;
		}

		const KeyPropertyType* KeyProperty = CastField<const KeyPropertyType>(MapProperty->KeyProp);
		if (!ExpectNotNull(Test,
				*FString::Printf(TEXT("TMap key property at '%.*s' should match the expected FProperty type"), Path.Len(), Path.GetData()),
				KeyProperty))
		{
			return false;
		}

		OutStructProperty = CastField<const FStructProperty>(MapProperty->ValueProp);
		if (!ExpectNotNull(Test,
				*FString::Printf(TEXT("TMap value property at '%.*s' should be FStructProperty"), Path.Len(), Path.GetData()),
				OutStructProperty))
		{
			return false;
		}

		FScriptMapHelper Helper(MapProperty, Leaf.GetPropertyAddress());
		for (int32 SparseIndex = 0; SparseIndex < Helper.GetMaxIndex(); ++SparseIndex)
		{
			if (!Helper.IsValidIndex(SparseIndex))
			{
				continue;
			}

			const KeyValueType ActualKey = KeyProperty->GetPropertyValue(Helper.GetKeyPtr(SparseIndex));
			if (ActualKey == Key)
			{
				OutValueAddress = Helper.GetValuePtr(SparseIndex);
				return true;
			}
		}

		FailTest(Test, FString::Printf(
			TEXT("TMap at '%.*s' does not contain the expected key"),
			Path.Len(), Path.GetData()));
		return false;
	}

	static bool GetMapStructValueByPath(
		FAutomationTestBase& Test,
		UObject* Object,
		FStringView Path,
		int32 Key,
		const FStructProperty*& OutStructProperty,
		const void*& OutValueAddress)
	{
		return GetMapStructValueByPath<FIntProperty, int32>(
			Test,
			Object,
			Path,
			Key,
			OutStructProperty,
			OutValueAddress);
	}

	void UStructFunctionShapeMatrix()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FShapeStruct
			{
				UPROPERTY()
				int Value = 0;

				UPROPERTY()
				FString Label;
			}

			UCLASS()
			class ACoverageStructFunctionShapeActor : AActor
			{
				UPROPERTY()
				FShapeStruct LocalResult;

				UPROPERTY()
				FShapeStruct ValueResult;

				UPROPERTY()
				FShapeStruct InResult;

				UPROPERTY()
				FShapeStruct OutResult;

				UPROPERTY()
				FShapeStruct InoutResult;

				UPROPERTY()
				FShapeStruct ReturnResult;

				UPROPERTY()
				TArray<FShapeStruct> ArrayResult;

				UPROPERTY()
				TMap<int, FShapeStruct> MapResult;

				FShapeStruct MakeStruct(int Value, FString Label)
				{
					FShapeStruct Result;
					Result.Value = Value;
					Result.Label = Label;
					return Result;
				}

				FShapeStruct AcceptValue(FShapeStruct Param)
				{
					// By-value UStruct params are immutable in this fork; mutate a local copy.
					FShapeStruct Result = Param;
					Result.Value += 10;
					Result.Label += "_Value";
					return Result;
				}

				FShapeStruct AcceptConstRef(const FShapeStruct& Param)
				{
					FShapeStruct Result;
					Result.Value = Param.Value + 20;
					Result.Label = Param.Label + "_In";
					return Result;
				}

				void FillOut(FShapeStruct& Param)
				{
					Param.Value = 30;
					Param.Label = "Out";
				}

				int MutateInout(FShapeStruct& Param)
				{
					Param.Value += 40;
					Param.Label += "_Inout";
					return Param.Value;
				}

				TArray<FShapeStruct> MakeArray(FShapeStruct First, const FShapeStruct& Second)
				{
					TArray<FShapeStruct> Result;
					Result.Add(First);
					Result.Add(Second);
					return Result;
				}

				TMap<int, FShapeStruct> MakeMap(const FShapeStruct& First, const FShapeStruct& Second)
				{
					TMap<int, FShapeStruct> Result;
					Result.Add(1, First);
					Result.Add(2, Second);
					return Result;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					FShapeStruct Local;
					Local.Value = 1;
					Local.Label = "Local";
					LocalResult = Local;

					ValueResult = AcceptValue(Local);
					InResult = AcceptConstRef(Local);
					FillOut(OutResult);

					InoutResult = Local;
					MutateInout(InoutResult);

					ReturnResult = MakeStruct(50, "Return");
					ArrayResult = MakeArray(ValueResult, InResult);
					MapResult = MakeMap(OutResult, InoutResult);
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructShapesActorClass(Runtime, TEXT("ASCoverageUStructFunctionShapeMatrix.as"), Source, TEXT("ACoverageStructFunctionShapeActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct function-shape actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct function-shape actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructShapesActorPlay(Runtime, *Actor)));

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LocalResult.Value"), 1, TEXT("local struct variable should assign to UPROPERTY"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("LocalResult.Label"), FString(TEXT("Local")), TEXT("local struct string field should assign to UPROPERTY"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ValueResult.Value"), 11, TEXT("value parameter should copy and return"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("ValueResult.Label"), FString(TEXT("Local_Value")), TEXT("value parameter string field should copy and return"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("InResult.Value"), 21, TEXT("const &in parameter should read source fields"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("InResult.Label"), FString(TEXT("Local_In")), TEXT("const &in parameter string field should read source fields"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("OutResult.Value"), 30, TEXT("&out parameter should write target fields"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("OutResult.Label"), FString(TEXT("Out")), TEXT("&out parameter string field should write target fields"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("InoutResult.Value"), 41, TEXT("&inout parameter should read and mutate target fields"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("InoutResult.Label"), FString(TEXT("Local_Inout")), TEXT("&inout parameter string field should mutate target fields"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ReturnResult.Value"), 50, TEXT("return value should preserve struct int field"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("ReturnResult.Label"), FString(TEXT("Return")), TEXT("return value should preserve struct string field"))));

		int32 ArrayCount = 0;
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("ArrayResult"), ArrayCount), TEXT("TArray<FStruct> return should be readable")));
		ASSERT_THAT(AreEqual(2, ArrayCount, TEXT("TArray<FStruct> return should contain two entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ArrayResult[0].Value"), 11, TEXT("TArray<FStruct> return first element should preserve fields"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("ArrayResult[1].Label"), FString(TEXT("Local_In")), TEXT("TArray<FStruct> return second element should preserve fields"))));

		int32 MapCount = 0;
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("MapResult"), MapCount), TEXT("TMap<int,FStruct> return should be readable")));
		ASSERT_THAT(AreEqual(2, MapCount, TEXT("TMap<int,FStruct> return should contain two entries")));

		const FStructProperty* MapValueStructProperty = nullptr;
		const void* FirstMapValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetMapStructValueByPath(*TestRunner, Actor, TEXT("MapResult"), 1, MapValueStructProperty, FirstMapValueAddress),
			TEXT("TMap<int,FStruct> first value should be readable")));
		if (MapValueStructProperty == nullptr || MapValueStructProperty->Struct == nullptr || FirstMapValueAddress == nullptr)
		{
			return;
		}

		FIntProperty* MapValueProperty = FindFProperty<FIntProperty>(MapValueStructProperty->Struct, TEXT("Value"));
		FStrProperty* MapLabelProperty = FindFProperty<FStrProperty>(MapValueStructProperty->Struct, TEXT("Label"));
		ASSERT_THAT(IsNotNull(MapValueProperty, TEXT("TMap<int,FStruct> value struct should expose Value")));
		ASSERT_THAT(IsNotNull(MapLabelProperty, TEXT("TMap<int,FStruct> value struct should expose Label")));
		if (MapValueProperty == nullptr || MapLabelProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(30, MapValueProperty->GetPropertyValue_InContainer(FirstMapValueAddress),
			TEXT("TMap<int,FStruct> first value should preserve int fields")));
		ASSERT_THAT(AreEqual(FString(TEXT("Out")), MapLabelProperty->GetPropertyValue_InContainer(FirstMapValueAddress),
			TEXT("TMap<int,FStruct> first value should preserve string fields")));

		const void* SecondMapValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetMapStructValueByPath(*TestRunner, Actor, TEXT("MapResult"), 2, MapValueStructProperty, SecondMapValueAddress),
			TEXT("TMap<int,FStruct> second value should be readable")));
		if (SecondMapValueAddress == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(41, MapValueProperty->GetPropertyValue_InContainer(SecondMapValueAddress),
			TEXT("TMap<int,FStruct> second value should preserve inout-mutated int fields")));
		ASSERT_THAT(AreEqual(FString(TEXT("Local_Inout")), MapLabelProperty->GetPropertyValue_InContainer(SecondMapValueAddress),
			TEXT("TMap<int,FStruct> second value should preserve inout-mutated string fields")));
	}

	void UStructContainerParameterShapeMatrix()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FStructContainerParamItem
			{
				UPROPERTY()
				int ID = 0;

				UPROPERTY()
				FName Tag;

				bool opEquals(const FStructContainerParamItem& Other) const
				{
					return ID == Other.ID && Tag == Other.Tag;
				}

				uint32 Hash() const
				{
					return uint32(ID * 131) + Tag.GetHash();
				}
			}

			UCLASS()
			class ACoverageStructContainerParamActor : AActor
			{
				UPROPERTY()
				TArray<FStructContainerParamItem> ArrayOut;

				UPROPERTY()
				TArray<FStructContainerParamItem> ArrayInout;

				UPROPERTY()
				TArray<FStructContainerParamItem> ArrayReturn;

				UPROPERTY()
				TMap<int, FStructContainerParamItem> MapOut;

				UPROPERTY()
				TMap<int, FStructContainerParamItem> MapInout;

				UPROPERTY()
				TMap<int, FStructContainerParamItem> MapReturn;

				UPROPERTY()
				TSet<FStructContainerParamItem> SetOut;

				UPROPERTY()
				TSet<FStructContainerParamItem> SetInout;

				UPROPERTY()
				TSet<FStructContainerParamItem> SetReturn;

				UPROPERTY()
				int ArrayValueCount = 0;

				UPROPERTY()
				int ArrayInCount = 0;

				UPROPERTY()
				int MapValueCount = 0;

				UPROPERTY()
				int MapInCount = 0;

				UPROPERTY()
				int SetValueCount = 0;

				UPROPERTY()
				int SetInCount = 0;

				UPROPERTY()
				bool SetReturnContains = false;

				FStructContainerParamItem MakeItem(int ID, FName Tag)
				{
					FStructContainerParamItem Item;
					Item.ID = ID;
					Item.Tag = Tag;
					return Item;
				}

				int CountArrayValue(TArray<FStructContainerParamItem> Items)
				{
					return Items.Num();
				}

				int CountArrayIn(const TArray<FStructContainerParamItem>& Items)
				{
					return Items.Num();
				}

				void FillArrayOut(TArray<FStructContainerParamItem>& Items)
				{
					Items.Add(MakeItem(10, FName("ArrayOutA")));
					Items.Add(MakeItem(11, FName("ArrayOutB")));
				}

				void MutateArrayInout(TArray<FStructContainerParamItem>& Items)
				{
					Items.Add(MakeItem(12, FName("ArrayInoutAdded")));
					FStructContainerParamItem First = Items[0];
					First.ID = 13;
					Items[0] = First;
				}

				TArray<FStructContainerParamItem> ReturnArray()
				{
					TArray<FStructContainerParamItem> Items;
					Items.Add(MakeItem(14, FName("ArrayReturnA")));
					Items.Add(MakeItem(15, FName("ArrayReturnB")));
					return Items;
				}

				int CountMapValue(TMap<int, FStructContainerParamItem> Items)
				{
					return Items.Num();
				}

				int CountMapIn(const TMap<int, FStructContainerParamItem>& Items)
				{
					return Items.Num();
				}

				void FillMapOut(TMap<int, FStructContainerParamItem>& Items)
				{
					Items.Add(20, MakeItem(20, FName("MapOutA")));
					Items.Add(21, MakeItem(21, FName("MapOutB")));
				}

				void MutateMapInout(TMap<int, FStructContainerParamItem>& Items)
				{
					Items.Add(22, MakeItem(22, FName("MapInoutAdded")));
					Items[1] = MakeItem(23, FName("MapInoutReplaced"));
				}

				TMap<int, FStructContainerParamItem> ReturnMap()
				{
					TMap<int, FStructContainerParamItem> Items;
					Items.Add(24, MakeItem(24, FName("MapReturnA")));
					Items.Add(25, MakeItem(25, FName("MapReturnB")));
					return Items;
				}

				int CountSetValue(TSet<FStructContainerParamItem> Items)
				{
					return Items.Num();
				}

				int CountSetIn(const TSet<FStructContainerParamItem>& Items)
				{
					return Items.Num();
				}

				void FillSetOut(TSet<FStructContainerParamItem>& Items)
				{
					Items.Add(MakeItem(30, FName("SetOutA")));
					Items.Add(MakeItem(31, FName("SetOutB")));
				}

				void MutateSetInout(TSet<FStructContainerParamItem>& Items)
				{
					Items.Add(MakeItem(32, FName("SetInoutAdded")));
					Items.Remove(MakeItem(2, FName("SetInitialB")));
				}

				TSet<FStructContainerParamItem> ReturnSet()
				{
					TSet<FStructContainerParamItem> Items;
					Items.Add(MakeItem(33, FName("SetReturnA")));
					Items.Add(MakeItem(34, FName("SetReturnB")));
					return Items;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					TArray<FStructContainerParamItem> LocalArray;
					LocalArray.Add(MakeItem(1, FName("ArrayInitialA")));
					LocalArray.Add(MakeItem(2, FName("ArrayInitialB")));
					ArrayValueCount = CountArrayValue(LocalArray);
					ArrayInCount = CountArrayIn(LocalArray);
					FillArrayOut(ArrayOut);
					ArrayInout = LocalArray;
					MutateArrayInout(ArrayInout);
					ArrayReturn = ReturnArray();

					TMap<int, FStructContainerParamItem> LocalMap;
					LocalMap.Add(1, MakeItem(1, FName("MapInitialA")));
					LocalMap.Add(2, MakeItem(2, FName("MapInitialB")));
					MapValueCount = CountMapValue(LocalMap);
					MapInCount = CountMapIn(LocalMap);
					FillMapOut(MapOut);
					MapInout = LocalMap;
					MutateMapInout(MapInout);
					MapReturn = ReturnMap();

					TSet<FStructContainerParamItem> LocalSet;
					LocalSet.Add(MakeItem(1, FName("SetInitialA")));
					LocalSet.Add(MakeItem(2, FName("SetInitialB")));
					SetValueCount = CountSetValue(LocalSet);
					SetInCount = CountSetIn(LocalSet);
					FillSetOut(SetOut);
					SetInout = LocalSet;
					MutateSetInout(SetInout);
					SetReturn = ReturnSet();
					SetReturnContains = SetReturn.Contains(MakeItem(34, FName("SetReturnB")));
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructShapesActorClass(Runtime, TEXT("ASCoverageUStructContainerParameterShapeMatrix.as"), Source, TEXT("ACoverageStructContainerParamActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct container-parameter actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FMapProperty* MapOutProperty = FindFProperty<FMapProperty>(ScriptClass, TEXT("MapOut"));
		FSetProperty* SetOutProperty = FindFProperty<FSetProperty>(ScriptClass, TEXT("SetOut"));
		ASSERT_THAT(IsNotNull(MapOutProperty, TEXT("TMap<int,FStruct> output property should reflect")));
		ASSERT_THAT(IsNotNull(SetOutProperty, TEXT("TSet<FStruct> output property should reflect")));
		if (MapOutProperty == nullptr || SetOutProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsNotNull(CastField<FStructProperty>(MapOutProperty->ValueProp), TEXT("TMap<int,FStruct> value should be an AS struct")));
		ASSERT_THAT(IsNotNull(CastField<FStructProperty>(SetOutProperty->ElementProp), TEXT("TSet<FStruct> element should be an AS struct")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct container-parameter actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructShapesActorPlay(Runtime, *Actor)));

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ArrayValueCount"), 2, TEXT("TArray<FStruct> value parameter should count elements"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ArrayInCount"), 2, TEXT("TArray<FStruct> &in parameter should count elements"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("MapValueCount"), 2, TEXT("TMap<int,FStruct> value parameter should count entries"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("MapInCount"), 2, TEXT("TMap<int,FStruct> &in parameter should count entries"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("SetValueCount"), 2, TEXT("TSet<FStruct> value parameter should count elements"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("SetInCount"), 2, TEXT("TSet<FStruct> &in parameter should count elements"))));

		int32 Count = 0;
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("ArrayOut"), Count), TEXT("TArray<FStruct> &out should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TArray<FStruct> &out should write two elements")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ArrayOut[1].ID"), 11, TEXT("TArray<FStruct> &out should preserve second element fields"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FNameProperty, FName>(*TestRunner, Actor, TEXT("ArrayOut[1].Tag"), FName(TEXT("ArrayOutB")), TEXT("TArray<FStruct> &out should preserve FName fields"))));

		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("ArrayInout"), Count), TEXT("TArray<FStruct> &inout should be readable")));
		ASSERT_THAT(AreEqual(3, Count, TEXT("TArray<FStruct> &inout should add one element")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ArrayInout[0].ID"), 13, TEXT("TArray<FStruct> &inout should mutate existing element fields"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FNameProperty, FName>(*TestRunner, Actor, TEXT("ArrayInout[2].Tag"), FName(TEXT("ArrayInoutAdded")), TEXT("TArray<FStruct> &inout should append struct elements"))));

		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("ArrayReturn"), Count), TEXT("TArray<FStruct> return should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TArray<FStruct> return should contain two elements")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ArrayReturn[0].ID"), 14, TEXT("TArray<FStruct> return should preserve first element fields"))));

		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("MapOut"), Count), TEXT("TMap<int,FStruct> &out should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<int,FStruct> &out should write two entries")));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("MapInout"), Count), TEXT("TMap<int,FStruct> &inout should be readable")));
		ASSERT_THAT(AreEqual(3, Count, TEXT("TMap<int,FStruct> &inout should add one entry")));
		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("MapReturn"), Count), TEXT("TMap<int,FStruct> return should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<int,FStruct> return should contain two entries")));

		const FStructProperty* MapValueStructProperty = nullptr;
		const void* MapValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetMapStructValueByPath(*TestRunner, Actor, TEXT("MapInout"), 1, MapValueStructProperty, MapValueAddress),
			TEXT("TMap<int,FStruct> &inout should expose replaced value")));
		if (MapValueStructProperty == nullptr || MapValueStructProperty->Struct == nullptr || MapValueAddress == nullptr)
		{
			return;
		}
		FIntProperty* IDProperty = FindFProperty<FIntProperty>(MapValueStructProperty->Struct, TEXT("ID"));
		FNameProperty* TagProperty = FindFProperty<FNameProperty>(MapValueStructProperty->Struct, TEXT("Tag"));
		ASSERT_THAT(IsNotNull(IDProperty, TEXT("Struct map value should expose ID")));
		ASSERT_THAT(IsNotNull(TagProperty, TEXT("Struct map value should expose Tag")));
		if (IDProperty == nullptr || TagProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(23, IDProperty->GetPropertyValue_InContainer(MapValueAddress),
			TEXT("TMap<int,FStruct> &inout should replace existing struct values")));
		ASSERT_THAT(AreEqual(FName(TEXT("MapInoutReplaced")), TagProperty->GetPropertyValue_InContainer(MapValueAddress),
			TEXT("TMap<int,FStruct> &inout should replace existing FName values")));

		ASSERT_THAT(IsTrue(GetSetNumByPath(*TestRunner, Actor, TEXT("SetOut"), Count), TEXT("TSet<FStruct> &out should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TSet<FStruct> &out should write two elements")));
		ASSERT_THAT(IsTrue(GetSetNumByPath(*TestRunner, Actor, TEXT("SetInout"), Count), TEXT("TSet<FStruct> &inout should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TSet<FStruct> &inout should remove one and add one element")));
		ASSERT_THAT(IsTrue(GetSetNumByPath(*TestRunner, Actor, TEXT("SetReturn"), Count), TEXT("TSet<FStruct> return should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("TSet<FStruct> return should contain two elements")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("SetReturnContains"), true, TEXT("TSet<FStruct> return should support Contains on hashable structs"))));
	}

	void UStructContainerMemberShapeMatrix()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FStructMemberContainerKey
			{
				UPROPERTY()
				int ID = 0;

				UPROPERTY()
				FName Tag;

				bool opEquals(const FStructMemberContainerKey& Other) const
				{
					return ID == Other.ID && Tag == Other.Tag;
				}

				uint32 Hash() const
				{
					return uint32(ID * 719) + Tag.GetHash();
				}
			}

			USTRUCT(BlueprintType)
			struct FStructMemberContainerValue
			{
				UPROPERTY()
				int Score = 0;

				UPROPERTY()
				FString Label;
			}

			USTRUCT(BlueprintType)
			struct FStructContainerOwner
			{
				UPROPERTY()
				TArray<FStructMemberContainerValue> Values;

				UPROPERTY()
				TMap<int, FStructMemberContainerValue> IntToValue;

				UPROPERTY()
				TMap<FStructMemberContainerKey, int> KeyToScore;

				UPROPERTY()
				TMap<FStructMemberContainerKey, FStructMemberContainerValue> KeyToValue;

				UPROPERTY()
				TSet<FStructMemberContainerKey> KeySet;
			}

			UCLASS()
			class ACoverageStructContainerMemberActor : AActor
			{
				UPROPERTY()
				FStructContainerOwner Data;

				UPROPERTY()
				bool KeyToScoreFindWorked = false;

				UPROPERTY()
				int KeyToScoreFound = 0;

				UPROPERTY()
				bool KeyToValueFindWorked = false;

				UPROPERTY()
				int KeyToValueFoundScore = 0;

				UPROPERTY()
				bool KeySetContainsWorked = false;

				UPROPERTY()
				bool KeySetRemoveWorked = false;

				FStructMemberContainerKey MakeKey(int ID, FName Tag)
				{
					FStructMemberContainerKey Key;
					Key.ID = ID;
					Key.Tag = Tag;
					return Key;
				}

				FStructMemberContainerValue MakeValue(int Score, FString Label)
				{
					FStructMemberContainerValue Value;
					Value.Score = Score;
					Value.Label = Label;
					return Value;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Data.Values.Add(MakeValue(10, "ArrayA"));
					Data.Values.Add(MakeValue(11, "ArrayB"));

					Data.IntToValue.Add(20, MakeValue(20, "MapValueA"));
					Data.IntToValue.Add(21, MakeValue(21, "MapValueB"));

					FStructMemberContainerKey Alpha = MakeKey(30, FName("Alpha"));
					FStructMemberContainerKey AlphaDuplicate = MakeKey(30, FName("Alpha"));
					FStructMemberContainerKey Beta = MakeKey(31, FName("Beta"));

					Data.KeyToScore.Add(Alpha, 300);
					Data.KeyToScore.Add(Beta, 310);
					KeyToScoreFindWorked = Data.KeyToScore.Find(AlphaDuplicate, KeyToScoreFound);

					Data.KeyToValue.Add(Alpha, MakeValue(400, "StructMapA"));
					Data.KeyToValue.Add(Beta, MakeValue(410, "StructMapB"));
					FStructMemberContainerValue FoundValue;
					KeyToValueFindWorked = Data.KeyToValue.Find(AlphaDuplicate, FoundValue);
					KeyToValueFoundScore = FoundValue.Score;

					Data.KeySet.Add(Alpha);
					Data.KeySet.Add(AlphaDuplicate);
					Data.KeySet.Add(Beta);
					KeySetContainsWorked = Data.KeySet.Contains(AlphaDuplicate) && Data.KeySet.Num() == 2;
					KeySetRemoveWorked = Data.KeySet.Remove(AlphaDuplicate) && !Data.KeySet.Contains(Alpha) && Data.KeySet.Contains(Beta);
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructShapesActorClass(Runtime, TEXT("ASCoverageUStructContainerMemberShapeMatrix.as"), Source, TEXT("ACoverageStructContainerMemberActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct container-member actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FStructProperty* DataProperty = FindFProperty<FStructProperty>(ScriptClass, TEXT("Data"));
		ASSERT_THAT(IsNotNull(DataProperty, TEXT("Container-owner USTRUCT property should reflect")));
		if (DataProperty == nullptr || DataProperty->Struct == nullptr)
		{
			return;
		}

		FArrayProperty* ValuesProperty = FindFProperty<FArrayProperty>(DataProperty->Struct, TEXT("Values"));
		FMapProperty* IntToValueProperty = FindFProperty<FMapProperty>(DataProperty->Struct, TEXT("IntToValue"));
		FMapProperty* KeyToScoreProperty = FindFProperty<FMapProperty>(DataProperty->Struct, TEXT("KeyToScore"));
		FMapProperty* KeyToValueProperty = FindFProperty<FMapProperty>(DataProperty->Struct, TEXT("KeyToValue"));
		FSetProperty* KeySetProperty = FindFProperty<FSetProperty>(DataProperty->Struct, TEXT("KeySet"));
		ASSERT_THAT(IsNotNull(ValuesProperty, TEXT("USTRUCT member TArray<FStruct> should reflect")));
		ASSERT_THAT(IsNotNull(IntToValueProperty, TEXT("USTRUCT member TMap<int,FStruct> should reflect")));
		ASSERT_THAT(IsNotNull(KeyToScoreProperty, TEXT("USTRUCT member TMap<FStruct,int> should reflect")));
		ASSERT_THAT(IsNotNull(KeyToValueProperty, TEXT("USTRUCT member TMap<FStruct,FStruct> should reflect")));
		ASSERT_THAT(IsNotNull(KeySetProperty, TEXT("USTRUCT member TSet<FStruct> should reflect")));
		if (ValuesProperty == nullptr || IntToValueProperty == nullptr || KeyToScoreProperty == nullptr
			|| KeyToValueProperty == nullptr || KeySetProperty == nullptr)
		{
			return;
		}

		FStructProperty* ArrayInnerProperty = CastField<FStructProperty>(ValuesProperty->Inner);
		FStructProperty* IntMapValueProperty = CastField<FStructProperty>(IntToValueProperty->ValueProp);
		FStructProperty* StructMapKeyProperty = CastField<FStructProperty>(KeyToScoreProperty->KeyProp);
		FStructProperty* StructMapValueKeyProperty = CastField<FStructProperty>(KeyToValueProperty->KeyProp);
		FStructProperty* StructMapValueProperty = CastField<FStructProperty>(KeyToValueProperty->ValueProp);
		FStructProperty* SetElementProperty = CastField<FStructProperty>(KeySetProperty->ElementProp);
		ASSERT_THAT(IsNotNull(ArrayInnerProperty, TEXT("USTRUCT member TArray inner should be FStructProperty")));
		ASSERT_THAT(IsNotNull(IntMapValueProperty, TEXT("USTRUCT member TMap<int,FStruct> value should be FStructProperty")));
		ASSERT_THAT(IsNotNull(StructMapKeyProperty, TEXT("USTRUCT member TMap<FStruct,int> key should be FStructProperty")));
		ASSERT_THAT(IsNotNull(StructMapValueKeyProperty, TEXT("USTRUCT member TMap<FStruct,FStruct> key should be FStructProperty")));
		ASSERT_THAT(IsNotNull(StructMapValueProperty, TEXT("USTRUCT member TMap<FStruct,FStruct> value should be FStructProperty")));
		ASSERT_THAT(IsNotNull(SetElementProperty, TEXT("USTRUCT member TSet<FStruct> element should be FStructProperty")));
		if (ArrayInnerProperty == nullptr || IntMapValueProperty == nullptr || StructMapKeyProperty == nullptr
			|| StructMapValueKeyProperty == nullptr || StructMapValueProperty == nullptr || SetElementProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(ArrayInnerProperty->Struct, IntMapValueProperty->Struct,
			TEXT("USTRUCT member array and int-map values should share the same value struct type")));
		ASSERT_THAT(AreEqual(StructMapKeyProperty->Struct, StructMapValueKeyProperty->Struct,
			TEXT("USTRUCT member struct-key maps should share the same key struct type")));
		ASSERT_THAT(AreEqual(StructMapKeyProperty->Struct, SetElementProperty->Struct,
			TEXT("USTRUCT member struct-key map and set should share the same key struct type")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct container-member actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructShapesActorPlay(Runtime, *Actor)));

		int32 Count = 0;
		ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("Data.Values"), Count),
			TEXT("USTRUCT member TArray<FStruct> should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("USTRUCT member TArray<FStruct> should contain two entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("Data.Values[1].Score"), 11,
			TEXT("USTRUCT member TArray<FStruct> should preserve struct fields"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("Data.Values[1].Label"), FString(TEXT("ArrayB")),
			TEXT("USTRUCT member TArray<FStruct> should preserve string fields"))));

		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("Data.IntToValue"), Count),
			TEXT("USTRUCT member TMap<int,FStruct> should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("USTRUCT member TMap<int,FStruct> should contain two entries")));
		const FStructProperty* IntMapValueStructProperty = nullptr;
		const void* IntMapValueAddress = nullptr;
		ASSERT_THAT(IsTrue(GetMapStructValueByPath(*TestRunner, Actor, TEXT("Data.IntToValue"), 21, IntMapValueStructProperty, IntMapValueAddress),
			TEXT("USTRUCT member TMap<int,FStruct> value should be readable by key")));
		if (IntMapValueStructProperty == nullptr || IntMapValueStructProperty->Struct == nullptr || IntMapValueAddress == nullptr)
		{
			return;
		}
		FIntProperty* ScoreProperty = FindFProperty<FIntProperty>(IntMapValueStructProperty->Struct, TEXT("Score"));
		FStrProperty* LabelProperty = FindFProperty<FStrProperty>(IntMapValueStructProperty->Struct, TEXT("Label"));
		ASSERT_THAT(IsNotNull(ScoreProperty, TEXT("USTRUCT member map value should expose Score")));
		ASSERT_THAT(IsNotNull(LabelProperty, TEXT("USTRUCT member map value should expose Label")));
		if (ScoreProperty == nullptr || LabelProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(21, ScoreProperty->GetPropertyValue_InContainer(IntMapValueAddress),
			TEXT("USTRUCT member TMap<int,FStruct> should preserve int fields")));
		ASSERT_THAT(AreEqual(FString(TEXT("MapValueB")), LabelProperty->GetPropertyValue_InContainer(IntMapValueAddress),
			TEXT("USTRUCT member TMap<int,FStruct> should preserve string fields")));

		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("Data.KeyToScore"), Count),
			TEXT("USTRUCT member TMap<FStruct,int> should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("USTRUCT member TMap<FStruct,int> should contain two entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("KeyToScoreFindWorked"), true,
			TEXT("USTRUCT member TMap<FStruct,int> should support Find with equivalent struct keys"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("KeyToScoreFound"), 300,
			TEXT("USTRUCT member TMap<FStruct,int> should preserve integer values"))));

		ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("Data.KeyToValue"), Count),
			TEXT("USTRUCT member TMap<FStruct,FStruct> should be readable")));
		ASSERT_THAT(AreEqual(2, Count, TEXT("USTRUCT member TMap<FStruct,FStruct> should contain two entries")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("KeyToValueFindWorked"), true,
			TEXT("USTRUCT member TMap<FStruct,FStruct> should support Find with equivalent struct keys"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("KeyToValueFoundScore"), 400,
			TEXT("USTRUCT member TMap<FStruct,FStruct> should preserve struct value fields"))));

		ASSERT_THAT(IsTrue(GetSetNumByPath(*TestRunner, Actor, TEXT("Data.KeySet"), Count),
			TEXT("USTRUCT member TSet<FStruct> should be readable")));
		ASSERT_THAT(AreEqual(1, Count, TEXT("USTRUCT member TSet<FStruct> should contain only Beta after remove")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("KeySetContainsWorked"), true,
			TEXT("USTRUCT member TSet<FStruct> should deduplicate equivalent struct elements"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("KeySetRemoveWorked"), true,
			TEXT("USTRUCT member TSet<FStruct> should remove equivalent struct elements"))));
	}
};

TEST_CASE("AngelscriptBind.Game.UStructShapesCoverage.UStructFunctionShapeMatrix", "[Game][UStructShapesCoverage]")
{
	FBindFixture_RuntimeUStructShapesCoverageTests_UStructShapesCoverage_0 FixtureInstance;
	FixtureInstance.UStructFunctionShapeMatrix();
}
TEST_CASE("AngelscriptBind.Game.UStructShapesCoverage.UStructContainerParameterShapeMatrix", "[Game][UStructShapesCoverage]")
{
	FBindFixture_RuntimeUStructShapesCoverageTests_UStructShapesCoverage_0 FixtureInstance;
	FixtureInstance.UStructContainerParameterShapeMatrix();
}
TEST_CASE("AngelscriptBind.Game.UStructShapesCoverage.UStructContainerMemberShapeMatrix", "[Game][UStructShapesCoverage]")
{
	FBindFixture_RuntimeUStructShapesCoverageTests_UStructShapesCoverage_0 FixtureInstance;
	FixtureInstance.UStructContainerMemberShapeMatrix();
}


#endif
