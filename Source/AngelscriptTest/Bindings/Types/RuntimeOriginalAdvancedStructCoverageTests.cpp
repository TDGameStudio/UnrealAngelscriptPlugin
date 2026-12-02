#include "CQTest.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "RuntimeTestPropertyPaths.h"
#include "Engine/EngineTypes.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"
#include "UObject/UObjectGlobals.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace OriginalAdvancedStructCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
using namespace AngelscriptTestPropertyPaths;
struct FFunctionInvoker : AngelscriptBoundValueTest::FBoundValueUFunctionInvoker
{
    FAutomationTestBase& Test;bool ArgumentsValid=true;
    FFunctionInvoker(FAutomationTestBase& InTest,UObject* Object,const TCHAR* Name)
        :FBoundValueUFunctionInvoker(InTest,Object,Name,Object->FindFunction(FName(Name))),Test(InTest){}
    bool IsValid()const{return ArgumentsValid&&FBoundValueUFunctionInvoker::IsValid();}
    template<typename T> FFunctionInvoker& AddParam(const T& Value)
    {
        if(!ArgumentsValid)return *this;
        if constexpr(std::is_pointer_v<T> && std::is_base_of_v<UObject,std::remove_pointer_t<T>>)
        {
            FProperty* Property=nullptr;void* Storage=nullptr;
            if(!AddParamSlot(Property,Storage)){ArgumentsValid=false;return *this;}
            auto* ObjectProperty=CastField<FObjectPropertyBase>(Property);
            ArgumentsValid=Test.TestNotNull(TEXT("Actual UObject reflection argument"),ObjectProperty);
            if(!ArgumentsValid)return *this;
            ArgumentsValid=Test.TestTrue(TEXT("Original object argument matches reflected class"),!Value||Value->IsA(ObjectProperty->PropertyClass));
            if(ArgumentsValid)ObjectProperty->SetObjectPropertyValue(Storage,Value);
        }
        else FBoundValueUFunctionInvoker::AddParam<T>(Value);
        return *this;
    }
    bool Call(){return ArgumentsValid&&FBoundValueUFunctionInvoker::Call();}
    template<typename T>T CallAndReturn(T Fallback)
    {return ArgumentsValid?FBoundValueUFunctionInvoker::CallAndReturn<T>(Fallback):Fallback;}
};
TEST_CLASS_WITH_FLAGS(OriginalAdvancedStructCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	static UFunction* RequireGeneratedFunction(UClass* ScriptClass, const TCHAR* FunctionName)
	{
		return ScriptClass != nullptr ? FindGeneratedFunction(ScriptClass, FName(FunctionName)) : nullptr;
	}

	static TArray<FProperty*> GetOrderedParameters(UFunction* Function)
	{
		TArray<FProperty*> Parameters;
		if (Function == nullptr)
		{
			return Parameters;
		}

		for (TFieldIterator<FProperty> It(Function); It; ++It)
		{
			FProperty* Property = *It;
			if (Property != nullptr
				&& Property->HasAnyPropertyFlags(CPF_Parm)
				&& !Property->HasAnyPropertyFlags(CPF_ReturnParm))
			{
				Parameters.Add(Property);
			}
		}

		Parameters.Sort([](const FProperty& Left, const FProperty& Right)
		{
			return Left.GetOffset_ForUFunction() < Right.GetOffset_ForUFunction();
		});

		return Parameters;
	}

	static FProperty* GetSingleParameter(UFunction* Function)
	{
		const TArray<FProperty*> Parameters = GetOrderedParameters(Function);
		return Parameters.Num() == 1 ? Parameters[0] : nullptr;
	}

	static FProperty* FindScriptProperty(UClass* ScriptClass, const TCHAR* PropertyName)
	{
		return ScriptClass != nullptr ? ScriptClass->FindPropertyByName(FName(PropertyName)) : nullptr;
	}

	static FString GetClassMetadata(UClass* ScriptClass, const TCHAR* MetadataKey)
	{
		return ScriptClass != nullptr ? ScriptClass->GetMetaData(MetadataKey) : FString();
	}

	static FString GetParameterDisplayName(const FProperty* Parameter)
	{
		return Parameter != nullptr ? Parameter->GetMetaData(TEXT("DisplayName")) : FString();
	}

public:
	TEST_METHOD(UStructAdvancedUsage)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageMacros_UStructAdvanced"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageMacrosUStruct.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Advanced USTRUCT with custom constructor and operators
			USTRUCT(BlueprintType)
			struct FAdvancedStruct
			{
				UPROPERTY(BlueprintReadWrite, Category="Data")
				int Value = 0;

				UPROPERTY(BlueprintReadWrite, Category="Data")
				FString Name = "Default";

				UPROPERTY(BlueprintReadWrite, Category="Data")
				FVector Position;

				// Custom constructor
				FAdvancedStruct()
				{
					Value = 0;
					Name = "Default";
					Position = FVector(0, 0, 0);
				}

				FAdvancedStruct(int InValue, FString InName)
				{
					Value = InValue;
					Name = InName;
					Position = FVector(0, 0, 0);
				}

				// Operator overloads
				bool opEquals(const FAdvancedStruct&in Other) const
				{
					return Value == Other.Value && Name == Other.Name;
				}

				int opCmp(const FAdvancedStruct&in Other) const
				{
					if (Value < Other.Value)
					{
						return -1;
					}

					if (Value > Other.Value)
					{
						return 1;
					}

					return 0;
				}

				FAdvancedStruct opAdd(const FAdvancedStruct&in Other) const
				{
					FAdvancedStruct Result;
					Result.Value = Value + Other.Value;
					Result.Name = Name + Other.Name;
					Result.Position = Position + Other.Position;
					return Result;
				}
			}

			// Nested struct within struct
			USTRUCT(BlueprintType)
			struct FComplexStruct
			{
				UPROPERTY(BlueprintReadWrite)
				FAdvancedStruct Inner;

				UPROPERTY(BlueprintReadWrite)
				TArray<FAdvancedStruct> StructArray;

				UPROPERTY(BlueprintReadWrite)
				TMap<int, FAdvancedStruct> StructMap;
			}

			UCLASS()
			class ACoverageMacrosUStructActor : AActor
			{
				UPROPERTY(BlueprintReadWrite)
				FAdvancedStruct Data1;

				UPROPERTY(BlueprintReadWrite)
				FAdvancedStruct Data2;

				UPROPERTY(BlueprintReadWrite)
				FComplexStruct ComplexData;

				UPROPERTY()
				int ComparisonResult = -1;

				UPROPERTY()
				int AdditionValue = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Test constructor
					Data1 = FAdvancedStruct(100, "First");
					Data2 = FAdvancedStruct(200, "Second");

					// Test comparison operators
					ComparisonResult = (Data1 == Data2) ? 0 : 1;
					check(ComparisonResult == 1);

					// Test addition operator
					FAdvancedStruct Sum = Data1 + Data2;
					AdditionValue = Sum.Value;
					check(AdditionValue == 300);
					check(Sum.Name == "FirstSecond");

					// Test nested struct
					ComplexData.Inner = FAdvancedStruct(500, "Inner");
					ComplexData.StructArray.Add(Data1);
					ComplexData.StructArray.Add(Data2);
					ComplexData.StructMap.Add(1, Data1);
					ComplexData.StructMap.Add(2, Data2);

					// Verify array access
					check(ComplexData.StructArray.Num() == 2);
					check(ComplexData.StructArray[0].Value == 100);
					check(ComplexData.StructArray[1].Value == 200);

					// Verify map access
					check(ComplexData.StructMap.Num() == 2);
					check(ComplexData.StructMap[1].Value == 100);
					check(ComplexData.StructMap[2].Value == 200);
				}
			}
			)AS")),
			TEXT("ACoverageMacrosUStructActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Advanced USTRUCT actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Advanced USTRUCT actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		// Verify struct operations
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ComparisonResult"), 1,
			TEXT("Struct comparison should return 1 for different structs")),
			TEXT("Struct comparison result should verify")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("AdditionValue"), 300,
			TEXT("Struct addition should sum values")),
			TEXT("Struct addition result should verify")));

		// Verify nested struct
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ComplexData.Inner.Value"), 500,
			TEXT("Nested struct value should be set")),
			TEXT("Nested struct value should verify")));
	}
};
}
#endif
