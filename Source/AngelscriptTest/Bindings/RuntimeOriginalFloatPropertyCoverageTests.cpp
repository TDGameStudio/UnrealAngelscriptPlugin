#include "CQTest.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "RuntimeTestPropertyPaths.h"
#include "RuntimeCompilerStringMetadataUtils.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"
#include "Math/NumericLimits.h"
#include <cmath>
#include <limits>
#include "UObject/UnrealType.h"
#include "ClassGenerator/ASClass.h"
#include "UObject/CoreNet.h"
#include "UObject/FieldIterator.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace OriginalFloatPropertyCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
struct FCurrentPropertyLeaf
{
    const FProperty* Property=nullptr;const void* Address=nullptr;
    const FProperty* GetProperty()const{return Property;}
    const void* GetPropertyAddress()const{return Address;}
    void* GetMutablePropertyAddress()const{return const_cast<void*>(Address);}
};
static bool ResolvePathOnObject(FAutomationTestBase& Test,UObject* Object,FStringView Path,FCurrentPropertyLeaf& Out)
{
    if(!Test.TestNotNull(TEXT("Reflective access requires a valid UObject"),Object))return false;
    const FString OwnedPath(Path);
    if(!Test.TestTrue(TEXT("Resolve original scalar/container/nested path through actual native reflection"),
        !OwnedPath.IsEmpty()&&AngelscriptTestPropertyPaths::ResolvePropertyPath(Object,*OwnedPath,Out.Property,Out.Address)))return false;
    return Test.TestNotNull(TEXT("Original reflected leaf has real value storage"),Out.Address);
}
template <typename PropertyType, typename ValueType>
bool GetByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, ValueType& OutValue)
{
	FCurrentPropertyLeaf Leaf;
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

template <typename PropertyType, typename ValueType>
bool SetByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, const ValueType& InValue)
{
	FCurrentPropertyLeaf Leaf;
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

	Typed->SetPropertyValue(Leaf.GetMutablePropertyAddress(), InValue);
	return true;
}

template <typename PropertyType, typename ValueType>
bool VerifyByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, const ValueType& Expected, const TCHAR* What = nullptr)
{
	ValueType Actual{};
	if (!GetByPath<PropertyType, ValueType>(Test, Object, Path, Actual))
	{
		return false;
	}

	const FString Description = What != nullptr
		? FString(What)
		: FString::Printf(TEXT("Property '%.*s' should equal expected value"), Path.Len(), Path.GetData());
	return Test.TestEqual(*Description, Actual, Expected);
}

inline bool GetArrayNumByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, int32& OutCount)
{
	FCurrentPropertyLeaf Leaf;
	if (!ResolvePathOnObject(Test, Object, Path, Leaf))
	{
		return false;
	}

	const FArrayProperty* ArrayProp = CastField<const FArrayProperty>(Leaf.GetProperty());
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("Property '%.*s' should be a TArray"), Path.Len(), Path.GetData()),
			ArrayProp))
	{
		return false;
	}

	FScriptArrayHelper Helper(ArrayProp, Leaf.GetPropertyAddress());
	OutCount = Helper.Num();
	return true;
}

inline bool GetMapNumByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, int32& OutCount)
{
	FCurrentPropertyLeaf Leaf;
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

template <typename KeyType, typename ValuePropertyType, typename ValueType>
bool GetMapValueByPath(
	FAutomationTestBase& Test,
	UObject* Object,
	FStringView Path,
	const KeyType& Key,
	ValueType& OutValue)
{
	FCurrentPropertyLeaf Leaf;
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

	const ValuePropertyType* TypedValueProp = CastField<const ValuePropertyType>(MapProp->ValueProp);
	if (!Test.TestNotNull(
			*FString::Printf(TEXT("TMap value property at '%.*s' should be %s"),
				Path.Len(), Path.GetData(), *ValuePropertyType::StaticClass()->GetName()),
			TypedValueProp))
	{
		return false;
	}

	for (int32 SparseIndex = 0; SparseIndex < Helper.GetMaxIndex(); ++SparseIndex)
	{
		if (!Helper.IsValidIndex(SparseIndex))
		{
			continue;
		}

		const void* KeyPtr = Helper.GetKeyPtr(SparseIndex);
		if (*static_cast<const KeyType*>(KeyPtr) == Key)
		{
			const void* ValuePtr = Helper.GetValuePtr(SparseIndex);
			OutValue = TypedValueProp->GetPropertyValue(ValuePtr);
			return true;
		}
	}

	Test.AddError(FString::Printf(
		TEXT("TMap at '%.*s' does not contain the requested key"),
		Path.Len(), Path.GetData()));
	return false;
}

inline bool GetSetNumByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, int32& OutCount)
{
	FCurrentPropertyLeaf Leaf;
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

template <typename ElementType>
bool SetContainsByPath(
	FAutomationTestBase& Test,
	UObject* Object,
	FStringView Path,
	const ElementType& Element)
{
	FCurrentPropertyLeaf Leaf;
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
	for (int32 SparseIndex = 0; SparseIndex < Helper.GetMaxIndex(); ++SparseIndex)
	{
		if (!Helper.IsValidIndex(SparseIndex))
		{
			continue;
		}

		const void* ElementPtr = Helper.GetElementPtr(SparseIndex);
		if (*static_cast<const ElementType*>(ElementPtr) == Element)
		{
			return true;
		}
	}
	return false;
}
using CompilerStringMetadataUtils::FAngelscriptCompileTraceSummary;
using CompilerStringMetadataUtils::FAngelscriptCompileTraceDiagnosticSummary;
static bool CompileRejectedSource(FAutomationTestBase& Test,FAngelscriptEngine* Engine,ECompileType Type,FName ModuleName,
    const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary,bool)
{
    Summary={};if(!Engine)return false;
    if(!Test.TestEqual(TEXT("Original rejection uses complete compilation"),Type,ECompileType::FullReload)
        ||!Test.TestTrue(TEXT("Original rejection uses actual preprocessing"),UsePreprocessor))return false;
    AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Candidate(Test);
    AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
    Summary.bCompileSucceeded=Candidate.Compile(ModuleName,Filename,Source,Observation);
    Summary.bUsedPreprocessor=Observation.bUsedPreprocessor;
    Summary.CompileResult=Observation.CompileResult;Summary.ModuleDescCount=1;
    Summary.CompiledModuleCount=Observation.CompiledModuleCount;Summary.ModuleNames.Add(ModuleName.ToString());
    for(const auto& D:Observation.Diagnostics)Summary.Diagnostics.Add({Filename,0,0,D.bIsError,false,D.Message});
    return Summary.bCompileSucceeded;
}
inline bool CompileAndExpectFailure(
	FAutomationTestBase& Test,
	FAngelscriptEngine& Engine,
	const TCHAR* ModuleName,
	const TCHAR* Source,
	const TCHAR* CaseLabel,
	TArrayView<const FString> ExpectedDiagnosticFragments)
{
	Test.AddInfo(FString(CaseLabel));

	for (const FString& ExpectedFragment : ExpectedDiagnosticFragments)
	{
		Test.AddExpectedErrorPlain(
			ExpectedFragment,
			EAutomationExpectedErrorFlags::Contains,
			-1);
	}
	Test.AddExpectedErrorPlain(
		TEXT("Hot reload failed due to script compile errors"),
		EAutomationExpectedErrorFlags::Contains,
		-1);
	Test.AddExpectedErrorPlain(
		TEXT("An error was encountered during angelscript hot reload"),
		EAutomationExpectedErrorFlags::Contains,
		-1);

	FAngelscriptCompileTraceSummary Summary;
	const FString ModuleNameString(ModuleName);
	const FString Filename = FString::Printf(TEXT("%s.as"), *ModuleNameString);
	CompileRejectedSource(
		Test, &Engine,
		ECompileType::FullReload,
		FName(*ModuleNameString),
		Filename,
		FString(Source),
		true,
		Summary,
		true);

	bool bPassed = true;
	bPassed &= Test.TestFalse(
		*FString::Printf(TEXT("%s should fail to compile as an explicit binding boundary"), *FString(CaseLabel)),
		Summary.bCompileSucceeded);
	bPassed &= Test.TestEqual(
		*FString::Printf(TEXT("%s compile result should be Error"), *FString(CaseLabel)),
		Summary.CompileResult,
		ECompileResult::Error);

	for (const FString& ExpectedFragment : ExpectedDiagnosticFragments)
	{
		bool bFoundFragment = false;
		for (const FAngelscriptCompileTraceDiagnosticSummary& Diagnostic : Summary.Diagnostics)
		{
			if (Diagnostic.bIsError && Diagnostic.Message.Contains(ExpectedFragment))
			{
				bFoundFragment = true;
				break;
			}
		}

		bPassed &= Test.TestTrue(
			*FString::Printf(TEXT("%s diagnostics should contain '%s'"),
				*FString(CaseLabel),
				*ExpectedFragment),
			bFoundFragment);
	}

	if (!bPassed || Summary.Diagnostics.Num() == 0)
	{
		Test.AddInfo(FString::Printf(TEXT("%s compile diagnostics: %d"),
			*FString(CaseLabel),
			Summary.Diagnostics.Num()));
		for (const FAngelscriptCompileTraceDiagnosticSummary& Diagnostic : Summary.Diagnostics)
		{
			Test.AddInfo(FString::Printf(
				TEXT("  %s Row%d:Col%d %s"),
				Diagnostic.bIsError ? TEXT("ERROR") : (Diagnostic.bIsInfo ? TEXT("INFO") : TEXT("WARN")),
				Diagnostic.Row,
				Diagnostic.Column,
				*Diagnostic.Message));
		}
	}

	Engine.DiscardModule(*ModuleNameString);
	return bPassed;
}

inline bool CompileAndExpectFailure(
	FAutomationTestBase& Test,
	FAngelscriptEngine& Engine,
	const TCHAR* ModuleName,
	const FString& Source,
	const TCHAR* CaseLabel,
	TArrayView<const FString> ExpectedDiagnosticFragments)
{
	return CompileAndExpectFailure(
		Test,
		Engine,
		ModuleName,
		*Source,
		CaseLabel,
		ExpectedDiagnosticFragments);
}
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
TEST_CLASS_WITH_FLAGS(OriginalFloatPropertyCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	using FScriptFloatProperty = FDoubleProperty;
	using FScriptFloatValue = double;

	static constexpr FScriptFloatValue AsScriptFloat(float Value)
	{
		return static_cast<FScriptFloatValue>(Value);
	}

	static FName ResolveReplicatedPropertyName(const UClass* OwnerClass, const FLifetimeProperty& LifetimeProperty)
	{
		for (TFieldIterator<FProperty> It(OwnerClass); It; ++It)
		{
			if (It->RepIndex == LifetimeProperty.RepIndex)
			{
				return It->GetFName();
			}
		}

		return NAME_None;
	}

	static TSet<FName> CollectReplicatedPropertyNames(
		const UClass* OwnerClass,
		const TArray<FLifetimeProperty>& LifetimeProperties)
	{
		TSet<FName> PropertyNames;
		for (const FLifetimeProperty& LifetimeProperty : LifetimeProperties)
		{
			const FName PropertyName = ResolveReplicatedPropertyName(OwnerClass, LifetimeProperty);
			if (PropertyName != NAME_None)
			{
				PropertyNames.Add(PropertyName);
			}
		}

		return PropertyNames;
	}

	TEST_METHOD(FloatFamilyDeclarationDefaults)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFloatProperty_Defaults"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFloatPropertyDefaults.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageFloatDefaultsActor : AActor
			{
				UPROPERTY()
				float FloatValue;

				UPROPERTY()
				double DoubleValue;

				UPROPERTY()
				float InitializedFloat = 1.25f;

				UPROPERTY()
				double InitializedDouble = 2.5;
			}
			)AS")),
			TEXT("ACoverageFloatDefaultsActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Float-defaults actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Float-defaults actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(VerifyByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatValue"), AsScriptFloat(0.0f),
			TEXT("AS float UPROPERTY defaults to 0.0 and reflects as FDoubleProperty"))));

		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), 0.0, TEXT("double UPROPERTY defaults to 0.0"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("InitializedFloat"), AsScriptFloat(1.25f),
			TEXT("AS float UPROPERTY initializer should read back through reflection"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("InitializedDouble"), 2.5, TEXT("double UPROPERTY initializer should read back through reflection"))));

		AActor* DefaultActor = Cast<AActor>(ScriptClass->GetDefaultObject());
		ASSERT_THAT(IsNotNull(DefaultActor, TEXT("Float-defaults actor CDO should be available")));
		if (DefaultActor == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(VerifyByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, DefaultActor, TEXT("FloatValue"), AsScriptFloat(0.0f),
			TEXT("AS float UPROPERTY CDO default should remain zero"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, DefaultActor, TEXT("DoubleValue"), 0.0,
			TEXT("double UPROPERTY CDO default should remain zero"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, DefaultActor, TEXT("InitializedFloat"), AsScriptFloat(1.25f),
			TEXT("AS float UPROPERTY initializer should be present on CDO"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, DefaultActor, TEXT("InitializedDouble"), 2.5,
			TEXT("double UPROPERTY initializer should be present on CDO"))));
	}

	TEST_METHOD(FloatFamilyWriteRoundTrip)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFloatProperty_WriteRoundTrip"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFloatPropertyWriteRoundTrip.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageFloatWriteActor : AActor
			{
				UPROPERTY()
				float FloatValue;

				UPROPERTY()
				double DoubleValue;
			}
			)AS")),
			TEXT("ACoverageFloatWriteActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Float-write actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Float-write actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(SetByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatValue"), AsScriptFloat(3.14159f))));
		ASSERT_THAT(IsTrue(VerifyByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatValue"), AsScriptFloat(3.14159f),
			TEXT("AS float UPROPERTY write round-trip"))));

		ASSERT_THAT(IsTrue(SetByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatValue"), AsScriptFloat(-2.71828f))));
		ASSERT_THAT(IsTrue(VerifyByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatValue"), AsScriptFloat(-2.71828f),
			TEXT("AS float UPROPERTY negative write round-trip"))));

		// Double write round-trip
		ASSERT_THAT(IsTrue(SetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), 1.4142135623730951)));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), 1.4142135623730951, TEXT("double write round-trip"))));

		ASSERT_THAT(IsTrue(SetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), -1.7320508075688772)));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), -1.7320508075688772, TEXT("double negative write round-trip"))));
	}

	TEST_METHOD(FloatPropertyScriptMutationRoundTrip)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFloatProperty_ScriptMutation"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFloatPropertyScriptMutation.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageFloatScriptMutationActor : AActor
			{
				UPROPERTY()
				float FloatValue = 1.5f;

				UPROPERTY()
				double DoubleValue = 2.25;

				UFUNCTION()
				void AssignValues(float NewFloat, double NewDouble)
				{
					FloatValue = NewFloat;
					DoubleValue = NewDouble;
				}

				UFUNCTION()
				float AddToFloat(float Delta)
				{
					FloatValue += Delta;
					return FloatValue;
				}

				UFUNCTION()
				double AddToDouble(double Delta)
				{
					DoubleValue += Delta;
					return DoubleValue;
				}
			}
			)AS")),
			TEXT("ACoverageFloatScriptMutationActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Float script-mutation actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Float script-mutation actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		{
			FFunctionInvoker Invoker(*TestRunner, Actor, TEXT("AssignValues"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("AssignValues should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}

			Invoker.AddParam<double>(12.5).AddParam<double>(42.75);
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("AssignValues should execute")));
		}

		ASSERT_THAT(IsTrue(VerifyByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatValue"), AsScriptFloat(12.5f),
			TEXT("AS float UPROPERTY should reflect script-assigned value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), 42.75,
			TEXT("double UPROPERTY should reflect script-assigned value"))));

		{
			FFunctionInvoker Invoker(*TestRunner, Actor, TEXT("AddToFloat"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("AddToFloat should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}

			Invoker.AddParam<double>(0.25);
			const double Result = Invoker.CallAndReturn<double>(0.0);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Result, 12.75, 0.001),
				TEXT("AS float UFUNCTION return should expose the mutated UPROPERTY value")));
		}

		ASSERT_THAT(IsTrue(VerifyByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatValue"), AsScriptFloat(12.75f),
			TEXT("AS float UPROPERTY should retain script arithmetic mutation"))));

		{
			FFunctionInvoker Invoker(*TestRunner, Actor, TEXT("AddToDouble"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("AddToDouble should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}

			Invoker.AddParam<double>(0.125);
			const double Result = Invoker.CallAndReturn<double>(0.0);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Result, 42.875, 0.0001),
				TEXT("double UFUNCTION return should expose the mutated UPROPERTY value")));
		}

		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), 42.875,
			TEXT("double UPROPERTY should retain script arithmetic mutation"))));
	}

	TEST_METHOD(FloatFamilyBoundaryValues)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFloatProperty_Boundary"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFloatPropertyBoundary.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageFloatBoundaryActor : AActor
			{
				UPROPERTY()
				float FloatValue;

				UPROPERTY()
				double DoubleValue;
			}
			)AS")),
			TEXT("ACoverageFloatBoundaryActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Float-boundary actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Float-boundary actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		const FScriptFloatValue FloatMin = AsScriptFloat(std::numeric_limits<float>::min());
		const FScriptFloatValue FloatMax = AsScriptFloat(std::numeric_limits<float>::max());
		const FScriptFloatValue FloatEpsilon = AsScriptFloat(std::numeric_limits<float>::epsilon());

		ASSERT_THAT(IsTrue(SetByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatValue"), FloatMin)));
		ASSERT_THAT(IsTrue(VerifyByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatValue"), FloatMin, TEXT("AS float min"))));

		ASSERT_THAT(IsTrue(SetByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatValue"), FloatMax)));
		ASSERT_THAT(IsTrue(VerifyByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatValue"), FloatMax, TEXT("AS float max"))));

		ASSERT_THAT(IsTrue(SetByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatValue"), FloatEpsilon)));
		ASSERT_THAT(IsTrue(VerifyByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatValue"), FloatEpsilon, TEXT("AS float epsilon"))));

		// Double boundaries
		const double DoubleMin = std::numeric_limits<double>::min();
		const double DoubleMax = std::numeric_limits<double>::max();
		const double DoubleEpsilon = std::numeric_limits<double>::epsilon();

		ASSERT_THAT(IsTrue(SetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), DoubleMin)));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), DoubleMin, TEXT("double min"))));

		ASSERT_THAT(IsTrue(SetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), DoubleMax)));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), DoubleMax, TEXT("double max"))));

		ASSERT_THAT(IsTrue(SetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), DoubleEpsilon)));
		ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), DoubleEpsilon, TEXT("double epsilon"))));
	}

	TEST_METHOD(FloatFamilySpecialValues)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFloatProperty_Special"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFloatPropertySpecial.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageFloatSpecialActor : AActor
			{
				UPROPERTY()
				float FloatValue;

				UPROPERTY()
				double DoubleValue;
			}
			)AS")),
			TEXT("ACoverageFloatSpecialActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Float-special actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Float-special actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		const FScriptFloatValue FloatNaN = AsScriptFloat(std::numeric_limits<float>::quiet_NaN());
		const FScriptFloatValue FloatInf = AsScriptFloat(std::numeric_limits<float>::infinity());
		const FScriptFloatValue FloatNegInf = AsScriptFloat(-std::numeric_limits<float>::infinity());
		const FScriptFloatValue FloatPosZero = AsScriptFloat(0.0f);
		const FScriptFloatValue FloatNegZero = AsScriptFloat(-0.0f);

		ASSERT_THAT(IsTrue(SetByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatValue"), FloatNaN)));
		FScriptFloatValue ReadNaN = 0.0;
		ASSERT_THAT(IsTrue(GetByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatValue"), ReadNaN)));
		ASSERT_THAT(IsTrue(std::isnan(ReadNaN), TEXT("float NaN write round-trip")));

		ASSERT_THAT(IsTrue(SetByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatValue"), FloatInf)));
		FScriptFloatValue ReadInf = 0.0;
		ASSERT_THAT(IsTrue(GetByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatValue"), ReadInf)));
		ASSERT_THAT(IsTrue(std::isinf(ReadInf) && ReadInf > 0.0, TEXT("AS float Inf write round-trip")));

		ASSERT_THAT(IsTrue(SetByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatValue"), FloatNegInf)));
		FScriptFloatValue ReadNegInf = 0.0;
		ASSERT_THAT(IsTrue(GetByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatValue"), ReadNegInf)));
		ASSERT_THAT(IsTrue(std::isinf(ReadNegInf) && ReadNegInf < 0.0, TEXT("AS float -Inf write round-trip")));

		ASSERT_THAT(IsTrue(SetByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatValue"), FloatPosZero)));
		FScriptFloatValue ReadPosZero = 1.0;
		ASSERT_THAT(IsTrue(GetByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatValue"), ReadPosZero)));
		ASSERT_THAT(IsTrue(ReadPosZero == 0.0, TEXT("AS float +0.0 should compare equal to zero")));
		ASSERT_THAT(IsFalse(std::signbit(ReadPosZero), TEXT("AS float +0.0 should not carry a negative sign bit")));

		ASSERT_THAT(IsTrue(SetByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatValue"), FloatNegZero)));
		FScriptFloatValue ReadNegZero = 1.0;
		ASSERT_THAT(IsTrue(GetByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatValue"), ReadNegZero)));
		ASSERT_THAT(IsTrue(ReadNegZero == 0.0, TEXT("AS float -0.0 should compare equal to zero")));
		ASSERT_THAT(IsTrue(std::signbit(ReadNegZero), TEXT("AS float -0.0 should preserve its sign bit")));

		// Double special values
		const double DoubleNaN = std::numeric_limits<double>::quiet_NaN();
		const double DoubleInf = std::numeric_limits<double>::infinity();
		const double DoubleNegInf = -std::numeric_limits<double>::infinity();
		const double DoublePosZero = 0.0;
		const double DoubleNegZero = -0.0;

		ASSERT_THAT(IsTrue(SetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), DoubleNaN)));
		double ReadDoubleNaN = 0.0;
		ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), ReadDoubleNaN)));
		ASSERT_THAT(IsTrue(std::isnan(ReadDoubleNaN), TEXT("double NaN write round-trip")));

		ASSERT_THAT(IsTrue(SetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), DoubleInf)));
		double ReadDoubleInf = 0.0;
		ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), ReadDoubleInf)));
		ASSERT_THAT(IsTrue(std::isinf(ReadDoubleInf) && ReadDoubleInf > 0.0, TEXT("double Inf write round-trip")));

		ASSERT_THAT(IsTrue(SetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), DoubleNegInf)));
		double ReadDoubleNegInf = 0.0;
		ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), ReadDoubleNegInf)));
		ASSERT_THAT(IsTrue(std::isinf(ReadDoubleNegInf) && ReadDoubleNegInf < 0.0, TEXT("double -Inf write round-trip")));

		ASSERT_THAT(IsTrue(SetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), DoublePosZero)));
		double ReadDoublePosZero = 1.0;
		ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), ReadDoublePosZero)));
		ASSERT_THAT(IsTrue(ReadDoublePosZero == 0.0, TEXT("double +0.0 should compare equal to zero")));
		ASSERT_THAT(IsFalse(std::signbit(ReadDoublePosZero), TEXT("double +0.0 should not carry a negative sign bit")));

		ASSERT_THAT(IsTrue(SetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), DoubleNegZero)));
		double ReadDoubleNegZero = 1.0;
		ASSERT_THAT(IsTrue(GetByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleValue"), ReadDoubleNegZero)));
		ASSERT_THAT(IsTrue(ReadDoubleNegZero == 0.0, TEXT("double -0.0 should compare equal to zero")));
		ASSERT_THAT(IsTrue(std::signbit(ReadDoubleNegZero), TEXT("double -0.0 should preserve its sign bit")));
	}

	TEST_METHOD(FloatContainerProperties)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFloatProperty_Container"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFloatPropertyContainer.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageFloatContainerActor : AActor
			{
				UPROPERTY()
				TArray<float> FloatArray;

				UPROPERTY()
				TArray<double> DoubleArray;

				UPROPERTY()
				TMap<int, float> IntToFloatMap;

				UPROPERTY()
				TMap<FString, double> StringToDoubleMap;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					FloatArray.Add(1.1f);
					FloatArray.Add(2.2f);
					FloatArray.Add(3.3f);

					DoubleArray.Add(4.4);
					DoubleArray.Add(5.5);

					IntToFloatMap.Add(10, 100.5f);
					IntToFloatMap.Add(20, 200.5f);

					StringToDoubleMap.Add("Pi", 3.141592653589793);
					StringToDoubleMap.Add("E", 2.718281828459045);
				}
			}
			)AS")),
			TEXT("ACoverageFloatContainerActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Float-container actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Float-container actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		// TArray<float>
		{
			int32 Length = 0;
			ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("FloatArray"), Length)));
			ASSERT_THAT(AreEqual(3, Length, TEXT("TArray<float> should have 3 elements")));

			ASSERT_THAT(IsTrue(VerifyByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatArray[0]"), AsScriptFloat(1.1f), TEXT("TArray<float>[0]"))));
			ASSERT_THAT(IsTrue(VerifyByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatArray[1]"), AsScriptFloat(2.2f), TEXT("TArray<float>[1]"))));
			ASSERT_THAT(IsTrue(VerifyByPath<FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("FloatArray[2]"), AsScriptFloat(3.3f), TEXT("TArray<float>[2]"))));
		}

		// TArray<double>
		{
			int32 Length = 0;
			ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("DoubleArray"), Length)));
			ASSERT_THAT(AreEqual(2, Length, TEXT("TArray<double> should have 2 elements")));

			ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleArray[0]"), 4.4, TEXT("TArray<double>[0]"))));
			ASSERT_THAT(IsTrue(VerifyByPath<FDoubleProperty, double>(*TestRunner, Actor, TEXT("DoubleArray[1]"), 5.5, TEXT("TArray<double>[1]"))));
		}

		// TMap<int, float>
		{
			int32 Count = 0;
			ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("IntToFloatMap"), Count)));
			ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<int,float> should have 2 entries")));

			FScriptFloatValue Value = 0.0;
			ASSERT_THAT(IsTrue(GetMapValueByPath<int32, FScriptFloatProperty, FScriptFloatValue>(*TestRunner, Actor, TEXT("IntToFloatMap"), 10, Value)));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Value, AsScriptFloat(100.5f), 0.001), TEXT("TMap<int,float>[10] ~= 100.5f")));
		}

		// TMap<FString, double>
		{
			int32 Count = 0;
			ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("StringToDoubleMap"), Count)));
			ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<FString,double> should have 2 entries")));

			double Value = 0.0;
			ASSERT_THAT(IsTrue(GetMapValueByPath<FString, FDoubleProperty, double>(*TestRunner, Actor, TEXT("StringToDoubleMap"), FString(TEXT("Pi")), Value)));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Value, 3.141592653589793, 0.0001), TEXT("TMap<FString,double>[\"Pi\"] ~= 3.14159")));
		}
	}

	TEST_METHOD(FloatNestedContainerBoundary)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		const TArray<FString> ExpectedDiagnostics = { TEXT("Containers cannot be nested in other containers") };

		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Engine,
			TEXT("ASCoverageFloatProperty_NestedArrayUnsupported"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageFloatNestedArrayActor : AActor
			{
				UPROPERTY()
				TArray<TArray<float>> Matrix;
			}
			)AS")),
			TEXT("TArray<TArray<float>> should remain an explicit unsupported boundary"),
			MakeArrayView(ExpectedDiagnostics))));
	}

	TEST_METHOD(FloatReplicatedProperties)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFloatProperty_Replication"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFloatPropertyReplication.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageFloatReplicationActor : AActor
			{
				default SetReplicates(true);

				UPROPERTY(Replicated)
				float ReplicatedFloat = 1.25f;

				UPROPERTY(Replicated)
				double ReplicatedDouble = 2.5;

				UPROPERTY(ReplicatedUsing=OnRep_RepNotifyFloat)
				float RepNotifyFloat = 3.75f;

				UPROPERTY(ReplicatedUsing=OnRep_PreciseValue)
				double PreciseValue = 4.5;

				UFUNCTION()
				void OnRep_RepNotifyFloat()
				{
				}

				UFUNCTION()
				void OnRep_PreciseValue()
				{
				}
			}
			)AS")),
			TEXT("ACoverageFloatReplicationActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Float-replication actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		const FScriptFloatProperty* ReplicatedFloatProperty = CastField<FScriptFloatProperty>(ScriptClass->FindPropertyByName(FName(TEXT("ReplicatedFloat"))));
		const FDoubleProperty* ReplicatedDoubleProperty = CastField<FDoubleProperty>(ScriptClass->FindPropertyByName(FName(TEXT("ReplicatedDouble"))));
		const FScriptFloatProperty* RepNotifyFloatProperty = CastField<FScriptFloatProperty>(ScriptClass->FindPropertyByName(FName(TEXT("RepNotifyFloat"))));
		const FDoubleProperty* PreciseValueProperty = CastField<FDoubleProperty>(ScriptClass->FindPropertyByName(FName(TEXT("PreciseValue"))));
		ASSERT_THAT(IsNotNull(ReplicatedFloatProperty, TEXT("Replicated float property should be generated as FDoubleProperty under float64 mode")));
		ASSERT_THAT(IsNotNull(ReplicatedDoubleProperty, TEXT("Replicated double property should be generated as FDoubleProperty")));
		ASSERT_THAT(IsNotNull(RepNotifyFloatProperty, TEXT("RepNotify float property should be generated as FDoubleProperty under float64 mode")));
		ASSERT_THAT(IsNotNull(PreciseValueProperty, TEXT("RepNotify double property should be generated as FDoubleProperty")));
		if (ReplicatedFloatProperty == nullptr || ReplicatedDoubleProperty == nullptr || RepNotifyFloatProperty == nullptr || PreciseValueProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ReplicatedFloatProperty->HasAnyPropertyFlags(CPF_Net), TEXT("Replicated float should carry CPF_Net")));
		ASSERT_THAT(IsFalse(ReplicatedFloatProperty->HasAnyPropertyFlags(CPF_RepNotify), TEXT("plain Replicated float should not carry CPF_RepNotify")));
		ASSERT_THAT(IsTrue(ReplicatedDoubleProperty->HasAnyPropertyFlags(CPF_Net), TEXT("Replicated double should carry CPF_Net")));
		ASSERT_THAT(IsFalse(ReplicatedDoubleProperty->HasAnyPropertyFlags(CPF_RepNotify), TEXT("plain Replicated double should not carry CPF_RepNotify")));
		ASSERT_THAT(IsTrue(RepNotifyFloatProperty->HasAnyPropertyFlags(CPF_Net), TEXT("ReplicatedUsing float should carry CPF_Net")));
		ASSERT_THAT(IsTrue(RepNotifyFloatProperty->HasAnyPropertyFlags(CPF_RepNotify), TEXT("ReplicatedUsing float should carry CPF_RepNotify")));
		ASSERT_THAT(AreEqual(FName(TEXT("OnRep_RepNotifyFloat")), RepNotifyFloatProperty->RepNotifyFunc,
			TEXT("ReplicatedUsing float should preserve the RepNotify function name")));
		ASSERT_THAT(IsTrue(PreciseValueProperty->HasAnyPropertyFlags(CPF_Net), TEXT("ReplicatedUsing double should carry CPF_Net")));
		ASSERT_THAT(IsTrue(PreciseValueProperty->HasAnyPropertyFlags(CPF_RepNotify), TEXT("ReplicatedUsing double should carry CPF_RepNotify")));
		ASSERT_THAT(AreEqual(FName(TEXT("OnRep_PreciseValue")), PreciseValueProperty->RepNotifyFunc,
			TEXT("ReplicatedUsing double should preserve the RepNotify function name")));

		const UFunction* RepNotifyFloatFunction = FindGeneratedFunction(ScriptClass, TEXT("OnRep_RepNotifyFloat"));
		const UFunction* RepNotifyDoubleFunction = FindGeneratedFunction(ScriptClass, TEXT("OnRep_PreciseValue"));
		ASSERT_THAT(IsNotNull(RepNotifyFloatFunction, TEXT("float RepNotify callback should be generated")));
		ASSERT_THAT(IsNotNull(RepNotifyDoubleFunction, TEXT("double RepNotify callback should be generated")));
		if (RepNotifyFloatFunction == nullptr || RepNotifyDoubleFunction == nullptr)
		{
			return;
		}

		UASClass* ScriptASClass = Cast<UASClass>(ScriptClass);
		ASSERT_THAT(IsNotNull(ScriptASClass, TEXT("Float-replication actor should be backed by UASClass")));
		if (ScriptASClass == nullptr)
		{
			return;
		}

		TArray<FLifetimeProperty> LifetimeProperties;
		ScriptASClass->GetLifetimeScriptReplicationList(LifetimeProperties);
		const TSet<FName> LifetimePropertyNames = CollectReplicatedPropertyNames(ScriptClass, LifetimeProperties);

		ASSERT_THAT(AreEqual(4, LifetimeProperties.Num(),
			TEXT("float lifetime replication list should contain all script replicated float-family properties")));
		ASSERT_THAT(AreEqual(4, LifetimePropertyNames.Num(),
			TEXT("float lifetime replication entries should resolve to unique property names")));
		ASSERT_THAT(IsTrue(LifetimePropertyNames.Contains(FName(TEXT("ReplicatedFloat"))),
			TEXT("float lifetime replication list should include ReplicatedFloat")));
		ASSERT_THAT(IsTrue(LifetimePropertyNames.Contains(FName(TEXT("ReplicatedDouble"))),
			TEXT("float lifetime replication list should include ReplicatedDouble")));
		ASSERT_THAT(IsTrue(LifetimePropertyNames.Contains(FName(TEXT("RepNotifyFloat"))),
			TEXT("float lifetime replication list should include RepNotifyFloat")));
		ASSERT_THAT(IsTrue(LifetimePropertyNames.Contains(FName(TEXT("PreciseValue"))),
			TEXT("float lifetime replication list should include PreciseValue")));
	}

	TEST_METHOD(FloatPropertySpecifierFlags)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFloatProperty_Specifiers"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFloatPropertySpecifiers.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageFloatSpecifierActor : AActor
			{
				UPROPERTY(EditAnywhere)
				float EditAnywhereFloat = 1.0f;

				UPROPERTY(EditDefaultsOnly)
				float EditDefaultsOnlyFloat = 2.0f;

				UPROPERTY(EditInstanceOnly)
				float EditInstanceOnlyFloat = 3.0f;

				UPROPERTY(NotEditable)
				float NotEditableFloat = 4.0f;

				UPROPERTY(EditConst)
				float EditConstFloat = 5.0f;

				UPROPERTY(VisibleAnywhere)
				float VisibleAnywhereFloat = 6.0f;

				UPROPERTY(BlueprintReadWrite)
				float BlueprintReadWriteFloat = 7.0f;

				UPROPERTY(BlueprintReadOnly)
				float BlueprintReadOnlyFloat = 8.0f;

				UPROPERTY(Transient)
				float TransientFloat = 9.0f;

				UPROPERTY(meta = (ClampMin = "0.0", ClampMax = "1.0"))
				float ClampedFloat = 0.5f;

				UPROPERTY(meta = (UIMin = "0.0", UIMax = "100.0"))
				float UIFloat = 50.0f;

				UPROPERTY(meta = (Units = "Degrees"))
				float AngleDegrees = 90.0f;

				UPROPERTY(meta = (Units = "Centimeters"))
				float DistanceCentimeters = 100.0f;

				UPROPERTY(Category = "FloatCoverage")
				float CategorizedFloat = 1.0f;

				UPROPERTY(EditAnywhere, meta = (ClampMin = "0.0", ClampMax = "1.0"))
				float EditableClampedFloat = 0.25f;

				UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "DoubleCoverage", meta = (ClampMin = "-10.0", ClampMax = "10.0", UIMin = "-5.0", UIMax = "5.0", Units = "Seconds"))
				double EditableReadonlySeconds = 1.5;
			}
			)AS")),
			TEXT("ACoverageFloatSpecifierActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Float-specifier actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

#if WITH_EDITOR
		auto FindProperty = [&](const TCHAR* PropertyName) -> const FProperty*
		{
			return ScriptClass->FindPropertyByName(FName(PropertyName));
		};

		auto CheckFlag = [&](const TCHAR* PropertyName, EPropertyFlags Flag, bool bExpected, const TCHAR* Label)
		{
			const FProperty* Property = FindProperty(PropertyName);
			ASSERT_THAT(IsNotNull(Property, *FString::Printf(TEXT("%s should be registered"), PropertyName)));
			if (Property == nullptr)
			{
				return;
			}

			if (bExpected)
			{
				ASSERT_THAT(IsTrue(Property->HasAnyPropertyFlags(Flag), Label));
			}
			else
			{
				ASSERT_THAT(IsFalse(Property->HasAnyPropertyFlags(Flag), Label));
			}
		};

		auto VerifyMeta = [&](const TCHAR* PropertyName, const TCHAR* MetaKey, const TCHAR* ExpectedValue) -> bool
		{
			FNoDiscardAsserter LocalAssert(*TestRunner);
			const FProperty* Property = FindProperty(PropertyName);
			if (!LocalAssert.IsNotNull(Property, *FString::Printf(TEXT("%s should be registered"), PropertyName)))
			{
				return false;
			}

			const FString ActualValue = Property->GetMetaData(MetaKey);
			return LocalAssert.AreEqual(
				FString(ExpectedValue),
				ActualValue,
				*FString::Printf(TEXT("%s %s meta should round-trip"), PropertyName, MetaKey));
		};

		CheckFlag(TEXT("EditAnywhereFloat"), CPF_Edit, true, TEXT("EditAnywhere float -> CPF_Edit"));
		CheckFlag(TEXT("EditAnywhereFloat"), CPF_DisableEditOnInstance, false, TEXT("EditAnywhere float -> editable on instance"));
		CheckFlag(TEXT("EditAnywhereFloat"), CPF_DisableEditOnTemplate, false, TEXT("EditAnywhere float -> editable on defaults"));

		CheckFlag(TEXT("EditDefaultsOnlyFloat"), CPF_Edit, true, TEXT("EditDefaultsOnly float -> CPF_Edit"));
		CheckFlag(TEXT("EditDefaultsOnlyFloat"), CPF_DisableEditOnInstance, true, TEXT("EditDefaultsOnly float -> disabled on instance"));
		CheckFlag(TEXT("EditDefaultsOnlyFloat"), CPF_DisableEditOnTemplate, false, TEXT("EditDefaultsOnly float -> editable on defaults"));

		CheckFlag(TEXT("EditInstanceOnlyFloat"), CPF_Edit, true, TEXT("EditInstanceOnly float -> CPF_Edit"));
		CheckFlag(TEXT("EditInstanceOnlyFloat"), CPF_DisableEditOnTemplate, true, TEXT("EditInstanceOnly float -> disabled on defaults"));
		CheckFlag(TEXT("EditInstanceOnlyFloat"), CPF_DisableEditOnInstance, false, TEXT("EditInstanceOnly float -> editable on instance"));

		CheckFlag(TEXT("NotEditableFloat"), CPF_Edit, false, TEXT("NotEditable float -> clears CPF_Edit"));

		CheckFlag(TEXT("EditConstFloat"), CPF_Edit, true, TEXT("EditConst float keeps default CPF_Edit"));
		CheckFlag(TEXT("EditConstFloat"), CPF_EditConst, true, TEXT("EditConst float -> CPF_EditConst"));

		CheckFlag(TEXT("VisibleAnywhereFloat"), CPF_Edit, true, TEXT("VisibleAnywhere float -> CPF_Edit"));
		CheckFlag(TEXT("VisibleAnywhereFloat"), CPF_EditConst, true, TEXT("VisibleAnywhere float -> CPF_EditConst"));
		CheckFlag(TEXT("VisibleAnywhereFloat"), CPF_DisableEditOnInstance, false, TEXT("VisibleAnywhere float -> visible on instance"));
		CheckFlag(TEXT("VisibleAnywhereFloat"), CPF_DisableEditOnTemplate, false, TEXT("VisibleAnywhere float -> visible on defaults"));

		CheckFlag(TEXT("BlueprintReadWriteFloat"), CPF_BlueprintVisible, true, TEXT("BlueprintReadWrite float -> CPF_BlueprintVisible"));
		CheckFlag(TEXT("BlueprintReadWriteFloat"), CPF_BlueprintReadOnly, false, TEXT("BlueprintReadWrite float -> not read-only"));

		CheckFlag(TEXT("BlueprintReadOnlyFloat"), CPF_BlueprintVisible, true, TEXT("BlueprintReadOnly float -> CPF_BlueprintVisible"));
		CheckFlag(TEXT("BlueprintReadOnlyFloat"), CPF_BlueprintReadOnly, true, TEXT("BlueprintReadOnly float -> CPF_BlueprintReadOnly"));

		CheckFlag(TEXT("TransientFloat"), CPF_Transient, true, TEXT("Transient float -> CPF_Transient"));
		CheckFlag(TEXT("EditableClampedFloat"), CPF_Edit, true, TEXT("EditAnywhere+Clamp float -> CPF_Edit"));
		CheckFlag(TEXT("EditableReadonlySeconds"), CPF_Edit, true, TEXT("EditAnywhere double -> CPF_Edit"));
		CheckFlag(TEXT("EditableReadonlySeconds"), CPF_BlueprintVisible, true, TEXT("BlueprintReadOnly double -> CPF_BlueprintVisible"));
		CheckFlag(TEXT("EditableReadonlySeconds"), CPF_BlueprintReadOnly, true, TEXT("BlueprintReadOnly double -> CPF_BlueprintReadOnly"));

		const FProperty* ClampedFloat = FindProperty(TEXT("ClampedFloat"));
		ASSERT_THAT(IsNotNull(ClampedFloat, TEXT("ClampedFloat should be registered")));
		if (ClampedFloat == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ClampedFloat->IsA<FScriptFloatProperty>(), TEXT("ClampMin/ClampMax coverage target should be an AS float property")));

		const FProperty* UIFloat = FindProperty(TEXT("UIFloat"));
		ASSERT_THAT(IsNotNull(UIFloat, TEXT("UIFloat should be registered")));
		if (UIFloat == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(UIFloat->IsA<FScriptFloatProperty>(), TEXT("UIMin/UIMax coverage target should be an AS float property")));

		const FProperty* AngleDegrees = FindProperty(TEXT("AngleDegrees"));
		ASSERT_THAT(IsNotNull(AngleDegrees, TEXT("AngleDegrees should be registered")));
		if (AngleDegrees == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AngleDegrees->IsA<FScriptFloatProperty>(), TEXT("Units=\"Degrees\" coverage target should be an AS float property")));

		const FProperty* DistanceCentimeters = FindProperty(TEXT("DistanceCentimeters"));
		ASSERT_THAT(IsNotNull(DistanceCentimeters, TEXT("DistanceCentimeters should be registered")));
		if (DistanceCentimeters == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(DistanceCentimeters->IsA<FScriptFloatProperty>(), TEXT("Units=\"Centimeters\" coverage target should be an AS float property")));

		const FProperty* EditableReadonlySeconds = FindProperty(TEXT("EditableReadonlySeconds"));
		ASSERT_THAT(IsNotNull(EditableReadonlySeconds, TEXT("EditableReadonlySeconds should be registered")));
		if (EditableReadonlySeconds == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(EditableReadonlySeconds->IsA<FDoubleProperty>(), TEXT("double specifier coverage target should be a double property")));

		ASSERT_THAT(IsTrue(VerifyMeta(TEXT("ClampedFloat"), TEXT("ClampMin"), TEXT("0.0"))));
		ASSERT_THAT(IsTrue(VerifyMeta(TEXT("ClampedFloat"), TEXT("ClampMax"), TEXT("1.0"))));
		ASSERT_THAT(IsTrue(VerifyMeta(TEXT("UIFloat"), TEXT("UIMin"), TEXT("0.0"))));
		ASSERT_THAT(IsTrue(VerifyMeta(TEXT("UIFloat"), TEXT("UIMax"), TEXT("100.0"))));
		ASSERT_THAT(IsTrue(VerifyMeta(TEXT("AngleDegrees"), TEXT("Units"), TEXT("Degrees"))));
		ASSERT_THAT(IsTrue(VerifyMeta(TEXT("DistanceCentimeters"), TEXT("Units"), TEXT("Centimeters"))));
		ASSERT_THAT(IsTrue(VerifyMeta(TEXT("CategorizedFloat"), TEXT("Category"), TEXT("FloatCoverage"))));
		ASSERT_THAT(IsTrue(VerifyMeta(TEXT("EditableClampedFloat"), TEXT("ClampMin"), TEXT("0.0"))));
		ASSERT_THAT(IsTrue(VerifyMeta(TEXT("EditableClampedFloat"), TEXT("ClampMax"), TEXT("1.0"))));
		ASSERT_THAT(IsTrue(VerifyMeta(TEXT("EditableReadonlySeconds"), TEXT("ClampMin"), TEXT("-10.0"))));
		ASSERT_THAT(IsTrue(VerifyMeta(TEXT("EditableReadonlySeconds"), TEXT("ClampMax"), TEXT("10.0"))));
		ASSERT_THAT(IsTrue(VerifyMeta(TEXT("EditableReadonlySeconds"), TEXT("UIMin"), TEXT("-5.0"))));
		ASSERT_THAT(IsTrue(VerifyMeta(TEXT("EditableReadonlySeconds"), TEXT("UIMax"), TEXT("5.0"))));
		ASSERT_THAT(IsTrue(VerifyMeta(TEXT("EditableReadonlySeconds"), TEXT("Units"), TEXT("Seconds"))));
		ASSERT_THAT(IsTrue(VerifyMeta(TEXT("EditableReadonlySeconds"), TEXT("Category"), TEXT("DoubleCoverage"))));
#endif
	}
};
}
#endif

#include "CQTest.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"
#include "Math/NumericLimits.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace OriginalFloatFunctionCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
static FString FormatIntegerType(asIScriptEngine& Engine,int32 Id)
{
    switch(Id)
    {
    case asTYPEID_INT8:return TEXT("int8");case asTYPEID_INT16:return TEXT("int16");
    case asTYPEID_INT64:return TEXT("int64");case asTYPEID_UINT8:return TEXT("uint8");
    case asTYPEID_UINT16:return TEXT("uint16");case asTYPEID_UINT64:return TEXT("uint64");
    default:return AngelscriptBoundValueTest::FormatType(Engine,Id);
    }
}
	inline asIScriptFunction* FindOriginalIntegerGlobal(asIScriptModule& Module, const TCHAR* Declaration)
	{
		const FString Signature(Declaration);
		int32 Open = INDEX_NONE;
		FString ReturnType, Name;
		if (!Signature.FindChar(TEXT('('), Open) || !Signature.EndsWith(TEXT(")"))) return nullptr;
		const FString Prefix = Signature.Left(Open).TrimStartAndEnd();
		int32 Separator = INDEX_NONE;
		if (!Prefix.FindLastChar(TEXT(' '), Separator)) return nullptr;
		ReturnType = Prefix.Left(Separator).TrimStartAndEnd();
		ReturnType.ReplaceInline(TEXT(" "), TEXT(""));
		Name = Prefix.Mid(Separator + 1);

		TArray<FString> Params;
		const FString Parameters = Signature.Mid(Open + 1, Signature.Len() - Open - 2);
		int32 Depth = 0, Begin = 0;
		for (int32 Index = 0; Index < Parameters.Len(); ++Index)
		{
			if (Parameters[Index] == TEXT('<')) ++Depth;
			else if (Parameters[Index] == TEXT('>')) { if (--Depth < 0) return nullptr; }
			else if (Parameters[Index] == TEXT(',') && Depth == 0)
			{
				const FString Parameter = Parameters.Mid(Begin, Index - Begin).TrimStartAndEnd();
				if (Parameter.IsEmpty()) return nullptr;
				Params.Add(Parameter); Begin = Index + 1;
			}
		}
		if (Depth != 0) return nullptr;
		const FString Last = Parameters.Mid(Begin).TrimStartAndEnd();
		if (!Last.IsEmpty()) Params.Add(Last);
		else if (!Params.IsEmpty()) return nullptr;
		asIScriptEngine& Engine = *Module.GetEngine();
		const TCHAR* FloatType = Engine.GetEngineProperty(asEP_FLOAT_IS_FLOAT64) ? TEXT("float64") : TEXT("float32");
        const auto NormalizeParameter=[FloatType](FString Param)
        {
            Param.ReplaceInline(TEXT(" "),TEXT(""));
            const bool IsConst=Param.StartsWith(TEXT("const"));
            if(IsConst)Param.RightChopInline(5);
            int32 Reference=INDEX_NONE;Param.FindChar(TEXT('&'),Reference);
            FString Base=Reference==INDEX_NONE?Param:Param.Left(Reference);
            const FString Suffix=Reference==INDEX_NONE?FString():Param.Mid(Reference);
            if(Base==TEXT("float"))Base=FloatType;
            if(Base==TEXT("double"))Base=TEXT("float64");
            if(Base==TEXT("int32"))Base=TEXT("int");
            return (IsConst?FString(TEXT("const")):FString())+Base+Suffix;
        };
        for(FString& Param:Params)Param=NormalizeParameter(Param);
		if (ReturnType == TEXT("float")) ReturnType = FloatType;
		if (ReturnType == TEXT("double")) ReturnType = TEXT("float64");
		if (ReturnType == TEXT("int32")) ReturnType = TEXT("int");
		asIScriptFunction* Match = nullptr;
		for (asUINT Index = 0; Index < Module.GetFunctionCount(); ++Index)
		{
			auto* Function = Module.GetFunctionByIndex(Index);
			if (!Function || Function->GetObjectType() || *Function->GetNamespace() ||
				Name != UTF8_TO_TCHAR(Function->GetName()) || Function->GetParamCount() != asUINT(Params.Num()) ||
				ReturnType != FormatIntegerType(Engine, Function->GetReturnTypeId())) continue;

			bool bMatches = true;
			for (int32 ParamIndex = 0; ParamIndex < Params.Num(); ++ParamIndex)
			{
				int32 TypeId = 0;
				asDWORD Flags = 0;
				if (Function->GetParam(ParamIndex, &TypeId, &Flags) < 0) { bMatches = false; break; }
				FString Param = FormatIntegerType(Engine, TypeId);
				// The callable metadata preserves which references were authored as values.
				const asDWORD Reference = AngelscriptBoundValueTest::BorrowsAuthoredValue(*Function, ParamIndex) ? 0 : Flags & asTM_INOUTREF;
				if (Reference && (Flags & asTM_CONST)) Param = TEXT("const") + Param;
				switch (Reference)
				{
				case asTM_INREF: Param += TEXT("&in"); break;
				case asTM_OUTREF: Param += TEXT("&out"); break;
				case asTM_INOUTREF: Param += TEXT("&inout"); break;
				default: break;
				}
				if (Param != Params[ParamIndex]) { bMatches = false; break; }
			}
			if (!bMatches) continue;
			if (Match) return nullptr;
			Match = Function;
		}
		return Match;
	}

static asIScriptFunction* ResolveFunctionByDecl(FAutomationTestBase& Test,asIScriptModule& Module,FStringView Declaration)
{
    const FString Signature(Declaration);
    auto* Function=FindOriginalIntegerGlobal(Module,*Signature);
    Test.TestNotNull(TEXT("Exact original function signature resolves through current callable metadata"),Function);
    return Function;
}
static asIScriptModule* BuildModule(FAutomationTestBase& Test,FCurrentScriptClassRuntime& Fixture,const char* ModuleName,const FString& Source)
{
    const FString Name=UTF8_TO_TCHAR(ModuleName);
    const FString Path=Fixture.Runtime.Root/FString::Printf(TEXT("Compile-%d"),Fixture.Runtime.CompileIndex)/(Name+TEXT(".as"));
    if(!Test.TestTrue(TEXT("Full original global function script stays inside Runtime root"),FPaths::IsUnderDirectory(Path,Fixture.Runtime.Root))
        ||!Test.TestTrue(TEXT("Full original global function script reaches disk"),FFileHelper::SaveStringToFile(Source,*Path)))return nullptr;
    auto* Engine=FAngelscriptEngine::TryGetByScriptEngine(Fixture.Runtime.CompiledOwner->GetScriptEngine());
    TGuardValue<bool> Imports(Engine->bUseAutomaticImportMethod,false);
    auto* SDK=Engine->GetScriptEngine();const auto Previous=SDK->GetEngineProperty(asEP_AUTOMATIC_IMPORTS);SDK->SetEngineProperty(asEP_AUTOMATIC_IMPORTS,0);
    ON_SCOPE_EXIT{SDK->SetEngineProperty(asEP_AUTOMATIC_IMPORTS,Previous);};
    const bool Applied=Fixture.Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural)==EAngelscriptSourceReloadResult::Applied;
    if(!Applied)Test.AddInfo(Fixture.Runtime.CompiledOwner->GetDiagnostic());
    if(!Test.TestTrue(TEXT("Complete original global function module actually publishes"),Applied))return nullptr;
    auto* Module=SDK->GetModule(ModuleName);Test.TestNotNull(TEXT("Original module has a real owning SDK shell"),Module);return Module;
}
template<typename T>struct TIntegerProperty;
template<>struct TIntegerProperty<int8>{using Type=FInt8Property;};
template<>struct TIntegerProperty<int16>{using Type=FInt16Property;};
template<>struct TIntegerProperty<int32>{using Type=FIntProperty;};
template<>struct TIntegerProperty<int64>{using Type=FInt64Property;};
template<>struct TIntegerProperty<uint8>{using Type=FByteProperty;};
template<>struct TIntegerProperty<uint16>{using Type=FUInt16Property;};
template<>struct TIntegerProperty<uint32>{using Type=FUInt32Property;};
template<>struct TIntegerProperty<uint64>{using Type=FUInt64Property;};
struct FAngelscriptTestExecutor
{
	FAngelscriptTestExecutor(
		FAutomationTestBase& InTest,
		FAngelscriptEngine& InEngine,
		asIScriptFunction& InFunction)
		: Test(InTest)
		, Engine(InEngine)
		, Function(&InFunction)
	{
		EngineScope = MakeUnique<FAngelscriptEngineScope>(Engine);
		Context = Engine.CreateContext();
		if (!Test.TestNotNull(TEXT("AS global invoker should create an execution context"), Context))
		{
			return;
		}

		const int PrepareResult = Context->Prepare(Function);
		if (!Test.TestEqual(
				*FString::Printf(TEXT("AS global invoker should Prepare '%s' (code %d)"),
					UTF8_TO_TCHAR(Function->GetDeclaration()), PrepareResult),
				PrepareResult,
				static_cast<int32>(asSUCCESS)))
		{
			Context->Release();
			Context = nullptr;
			return;
		}

		bValid = true;
	}

	/** Overload that takes a script module + AS declaration for the common case. */
	FAngelscriptTestExecutor(
		FAutomationTestBase& InTest,
		FAngelscriptEngine& InEngine,
		asIScriptModule& Module,
		FStringView Declaration)
		: Test(InTest)
		, Engine(InEngine)
		, Function(ResolveFunctionByDecl(InTest, Module, Declaration))
	{
		if (Function == nullptr)
		{
			return;
		}

		EngineScope = MakeUnique<FAngelscriptEngineScope>(Engine);
		Context = Engine.CreateContext();
		if (!Test.TestNotNull(TEXT("AS global invoker should create an execution context"), Context))
		{
			return;
		}

		const int PrepareResult = Context->Prepare(Function);
		if (!Test.TestEqual(
				*FString::Printf(TEXT("AS global invoker should Prepare '%s' (code %d)"),
					*FString(Declaration), PrepareResult),
				PrepareResult,
				static_cast<int32>(asSUCCESS)))
		{
			Context->Release();
			Context = nullptr;
			return;
		}

		bValid = true;
	}

	~FAngelscriptTestExecutor()
	{
		if (Context != nullptr)
		{
			Context->Release();
			Context = nullptr;
		}
		EngineScope.Reset();
	}

	FAngelscriptTestExecutor(const FAngelscriptTestExecutor&) = delete;
	FAngelscriptTestExecutor& operator=(const FAngelscriptTestExecutor&) = delete;

	bool IsValid() const { return bValid; }
	asIScriptContext* GetContext() const { return Context; }

	// Typed argument setters -- each advances the cursor by one AS slot.
	FAngelscriptTestExecutor& AddArg(bool    Value)    { return SetArg([&]{ return Context->SetArgByte  (NextArgIndex, Value ? 1 : 0); }); }
	FAngelscriptTestExecutor& AddArg(uint8   Value)    { return SetArg([&]{ return Context->SetArgByte  (NextArgIndex, Value); }); }
	FAngelscriptTestExecutor& AddArg(int8    Value)    { return SetArg([&]{ return Context->SetArgByte  (NextArgIndex, static_cast<uint8>(Value)); }); }
	FAngelscriptTestExecutor& AddArg(uint16  Value)    { return SetArg([&]{ return Context->SetArgWord  (NextArgIndex, Value); }); }
	FAngelscriptTestExecutor& AddArg(int16   Value)    { return SetArg([&]{ return Context->SetArgWord  (NextArgIndex, static_cast<uint16>(Value)); }); }
	FAngelscriptTestExecutor& AddArg(uint32  Value)    { return SetArg([&]{ return Context->SetArgDWord (NextArgIndex, Value); }); }
	FAngelscriptTestExecutor& AddArg(int32   Value)    { return SetArg([&]{ return Context->SetArgDWord (NextArgIndex, static_cast<uint32>(Value)); }); }
	FAngelscriptTestExecutor& AddArg(uint64  Value)    { return SetArg([&]{ return Context->SetArgQWord (NextArgIndex, Value); }); }
	FAngelscriptTestExecutor& AddArg(int64   Value)    { return SetArg([&]{ return Context->SetArgQWord (NextArgIndex, static_cast<uint64>(Value)); }); }
	FAngelscriptTestExecutor& AddArg(float   Value)    { return SetArg([&]{ return Context->SetArgFloat (NextArgIndex, Value); }); }
	FAngelscriptTestExecutor& AddArg(double  Value)    { return SetArg([&]{ return Context->SetArgDouble(NextArgIndex, Value); }); }
	FAngelscriptTestExecutor& AddArgObject(void* Obj)  { return SetArg([&]{ return Context->SetArgObject(NextArgIndex, Obj); }); }
	FAngelscriptTestExecutor& AddArgAddress(void* Ptr) { return SetArg([&]{ return Context->SetArgAddress(NextArgIndex, Ptr); }); }

	/**
	 * Bind a reference-style argument (AS `&in` / `&out` / `&inout`) to the
	 * supplied live storage. The caller owns the lifetime and can read out
	 * any modifications after `Execute()` returns.
	 */
	template <typename T>
	FAngelscriptTestExecutor& AddArgRef(T& InOutRef)
	{
		return AddArgAddress(const_cast<std::remove_const_t<T>*>(&InOutRef));
	}

	/**
	 * Bind a value-style struct argument (AS USTRUCT passed by value) by
	 * copying through SetArgObject. The AS engine does NOT destroy the
	 * argument -- our live C++ temporary is torn down by the normal scope.
	 */
	template <typename T>
	FAngelscriptTestExecutor& AddArgStruct(T& LiveValue)
	{
		return AddArgObject(static_cast<void*>(&LiveValue));
	}

	/** Execute the function. Returns true if it ran to completion. */
	bool Execute()
	{
		if (!bValid)
		{
			return false;
		}

		if (!Test.TestEqual(
				*FString::Printf(TEXT("AS global '%s' should receive the declared number of arguments"),
					UTF8_TO_TCHAR(Function->GetDeclaration())),
				NextArgIndex,
				static_cast<uint32>(Function->GetParamCount())))
		{
			return false;
		}

		const int ExecuteResult = Context->Execute();
		if (ExecuteResult != asEXECUTION_FINISHED)
		{
			const char* ExceptionText = Context->GetExceptionString();
			Test.AddError(FString::Printf(
				TEXT("AS global '%s' failed to execute (code %d%s%s)"),
				UTF8_TO_TCHAR(Function->GetDeclaration()),
				ExecuteResult,
				ExceptionText != nullptr ? TEXT(": ") : TEXT(""),
				ExceptionText != nullptr ? UTF8_TO_TCHAR(ExceptionText) : TEXT("")));
			return false;
		}

		bHasRun = true;
		return true;
	}

	/** Execute the function and return the integer-family / pointer return value. */
	template <typename ReturnType>
	ReturnType ExecuteAndGet(const ReturnType& Fallback = ReturnType{})
	{
		if (!Execute())
		{
			return Fallback;
		}
		return ReadReturn<ReturnType>(Fallback);
	}

	/**
	 * Execute the function and read a USTRUCT return value out of the
	 * return register. Caller owns the copy. Returns true if the call ran
	 * and the address was readable.
	 */
	template <typename StructType>
	bool ExecuteAndExtractStruct(StructType& OutValue)
	{
		if (!Execute())
		{
			return false;
		}
		return ReadReturnStructInternal(OutValue);
	}

	/** Return whether `Execute()` has been invoked. */
	bool HasRun() const { return bHasRun; }

	// ---- Permanent inline aliases (legacy method names from Phase 2) ----
	// New code MUST use Execute / ExecuteAndGet / ExecuteAndExtractStruct.
	bool Call() { return Execute(); }

	template <typename ReturnType>
	ReturnType CallAndReturn(const ReturnType& Fallback = ReturnType{})
	{
		return ExecuteAndGet<ReturnType>(Fallback);
	}

	template <typename StructType>
	bool ReadReturnStruct(StructType& OutValue)
	{
		// Legacy semantics: caller had already invoked Call(), so we should
		// NOT execute again -- just read the existing return value off the
		// already-completed context. This preserves the original two-step
		// pattern (Call() + ReadReturnStruct(...)).
		if (!bHasRun)
		{
			Test.AddError(TEXT("ReadReturnStruct called before Call() completed"));
			return false;
		}
		return ReadReturnStructInternal(OutValue);
	}

private:
	template <typename SetArgFn>
	FAngelscriptTestExecutor& SetArg(SetArgFn&& Fn)
	{
		if (!bValid)
		{
			return *this;
		}

		if (NextArgIndex >= Function->GetParamCount())
		{
			Test.AddError(FString::Printf(
				TEXT("AS global '%s' has %u parameters; AddArg cursor out of range at %u"),
				UTF8_TO_TCHAR(Function->GetDeclaration()),
				static_cast<uint32>(Function->GetParamCount()),
				NextArgIndex));
			bValid = false;
			return *this;
		}

		const int Code = Fn();
		if (Code != asSUCCESS)
		{
			Test.AddError(FString::Printf(
				TEXT("AS global '%s' SetArg index %u failed with code %d"),
				UTF8_TO_TCHAR(Function->GetDeclaration()), NextArgIndex, Code));
			bValid = false;
			return *this;
		}
		++NextArgIndex;
		return *this;
	}

	// Return-value extractors. We specialise via if-constexpr so callers
	// just say `ExecuteAndGet<int32>()`.
	template <typename R>
	R ReadReturn(const R& Fallback)
	{
		if constexpr (std::is_same_v<R, bool>)
		{
			return Context->GetReturnByte() != 0;
		}
		else if constexpr (std::is_same_v<R, uint8> || std::is_same_v<R, int8>)
		{
			return static_cast<R>(Context->GetReturnByte());
		}
		else if constexpr (std::is_same_v<R, uint16> || std::is_same_v<R, int16>)
		{
			return static_cast<R>(Context->GetReturnWord());
		}
		else if constexpr (std::is_same_v<R, uint32> || std::is_same_v<R, int32>)
		{
			return static_cast<R>(Context->GetReturnDWord());
		}
		else if constexpr (std::is_same_v<R, uint64> || std::is_same_v<R, int64>)
		{
			return static_cast<R>(Context->GetReturnQWord());
		}
		else if constexpr (std::is_same_v<R, float>)
		{
			return Context->GetReturnFloat();
		}
		else if constexpr (std::is_same_v<R, double>)
		{
			return Context->GetReturnDouble();
		}
		else if constexpr (std::is_pointer_v<R>)
		{
			// Object-pointer return (e.g. UObject*, script-class handle).
			return static_cast<R>(Context->GetReturnObject());
		}
		else
		{
			static_assert(sizeof(R) == 0, "Unsupported return type for FAngelscriptTestExecutor::ExecuteAndGet -- "
				"use ExecuteAndExtractStruct<T>() for USTRUCTs or call through a dedicated helper.");
			return Fallback;
		}
	}

	template <typename StructType>
	bool ReadReturnStructInternal(StructType& OutValue)
	{
		const void* Address = Context->GetAddressOfReturnValue();
		if (!Test.TestNotNull(TEXT("AS global return should provide a value address"), Address))
		{
			return false;
		}
		OutValue = *static_cast<const StructType*>(Address);
		return true;
	}

private:
	FAutomationTestBase& Test;
	FAngelscriptEngine& Engine;
	asIScriptFunction* Function = nullptr;
	asIScriptContext* Context = nullptr;
	TUniquePtr<FAngelscriptEngineScope> EngineScope;
	asUINT NextArgIndex = 0;
	bool bValid = false;
	bool bHasRun = false;
};

/** Legacy alias for FAngelscriptTestExecutor. */
using FASGlobalFunctionInvoker = FAngelscriptTestExecutor;
template<>struct TIntegerProperty<float>{using Type=FFloatProperty;};
template<>struct TIntegerProperty<double>{using Type=FDoubleProperty;};
struct FFunctionInvoker : AngelscriptBoundValueTest::FBoundValueUFunctionInvoker
{
    FAutomationTestBase& Test;UFunction* ActualFunction;bool ArgumentsValid=true;
    FFunctionInvoker(FAutomationTestBase& InTest,UObject* Object,const TCHAR* Name)
        :FBoundValueUFunctionInvoker(InTest,Object,Name,Object->FindFunction(FName(Name))),Test(InTest),ActualFunction(Object->FindFunction(FName(Name))){}
    bool IsValid()const{return ArgumentsValid&&FBoundValueUFunctionInvoker::IsValid();}
    template<typename T>FFunctionInvoker& AddParam(const T& Value)
    {
        if(!IsValid())return *this;
        FProperty* Property=nullptr;void* Storage=nullptr;
        if(!AddParamSlot(Property,Storage)){ArgumentsValid=false;return *this;}
        using P=typename TIntegerProperty<T>::Type;
        auto* Typed=CastField<P>(Property);ArgumentsValid=Test.TestNotNull(TEXT("Original integer parameter matches exact native width/signedness"),Typed);
        if(ArgumentsValid)Typed->SetPropertyValue(Storage,Value);return *this;
    }
    bool Call(){return IsValid()&&FBoundValueUFunctionInvoker::Call();}
    template<typename T>T CallAndReturn(T Fallback=T())
    {
        if(!IsValid())return Fallback;using P=typename TIntegerProperty<T>::Type;
        auto* Return=CastField<P>(ActualFunction->GetReturnProperty());
        if(!Test.TestNotNull(TEXT("Original integer return matches exact native width/signedness"),Return)||!Call())return Fallback;
        return Return->GetPropertyValue_InContainer(GetParamsMemory());
    }
};
static bool CompileAnnotatedModuleFromMemory(FCurrentScriptClassRuntime* Fixture,FName ModuleName,const FString& Filename,const FString& Source)
{
    if(!Fixture)return false;
    Fixture->Runtime.Test.AddInfo(TEXT("OriginalFloatFunctionDiagnosticFilename: ")+Filename);
    return BuildModule(Fixture->Runtime.Test,*Fixture,TCHAR_TO_UTF8(*ModuleName.ToString()),Source)!=nullptr;
}
TEST_CLASS_WITH_FLAGS(OriginalFloatFunctionCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(FunctionParametersValue)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovFloatFunc_ParamValue", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			float AcceptFloat(float X)
			{
				return X + 1.5f;
			}

			double AcceptDouble(double X)
			{
				return X + 2.5;
			}
			)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ASSERT_THAT(IsNotNull(Module, TEXT("Float value-parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("float AcceptFloat(float)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("AcceptFloat should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddArg(10.5);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(12.0, Invoker.CallAndReturn<double>(0.0), 0.001), TEXT("float value parameter should pass exact value")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("double AcceptDouble(double)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("AcceptDouble should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddArg(20.5);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(23.0, Invoker.CallAndReturn<double>(0.0), 0.001), TEXT("double value parameter should pass exact value")));
		}
	}

	TEST_METHOD(FunctionParametersIn)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovFloatFunc_ParamIn", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			float AcceptFloatIn(const float&in X)
			{
				return X * 2.0f;
			}

			double AcceptDoubleIn(const double&in X)
			{
				return X * 3.0;
			}
			)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ASSERT_THAT(IsNotNull(Module, TEXT("Float const&in parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("float AcceptFloatIn(const float&in)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("AcceptFloatIn should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			const double Input = 5.5;
			Invoker.AddArgRef(Input);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(11.0, Invoker.CallAndReturn<double>(0.0), 0.001), TEXT("float const&in parameter should read input value")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("double AcceptDoubleIn(const double&in)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("AcceptDoubleIn should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			const double Input = 10.5;
			Invoker.AddArgRef(Input);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(31.5, Invoker.CallAndReturn<double>(0.0), 0.001), TEXT("double const&in parameter should read input value")));
		}
	}

	TEST_METHOD(FunctionParametersOut)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovFloatFunc_ParamOut", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			void WriteFloat(float&out X)
			{
				X = 3.14159f;
			}

			void WriteDouble(double&out X)
			{
				X = 2.71828;
			}

			void WriteFloatPair(float Seed, float&out A, float&out B)
			{
				A = Seed + 1.0f;
				B = Seed + 2.0f;
			}

			void WriteDoublePair(double Seed, double&out A, double&out B)
			{
				A = Seed + 1.0;
				B = Seed + 2.0;
			}
			)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ASSERT_THAT(IsNotNull(Module, TEXT("Float out-parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("void WriteFloat(float&out)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("WriteFloat should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			double OutValue = 0.0;
			Invoker.AddArgRef(OutValue);
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("float &out function should execute")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(3.14159, OutValue, 0.00001), TEXT("float &out parameter should copy double-backed output value")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("void WriteDouble(double&out)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("WriteDouble should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			double OutValue = 0.0;
			Invoker.AddArgRef(OutValue);
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("double &out function should execute")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(2.71828, OutValue, 0.00001), TEXT("double &out parameter should copy output value")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("void WriteFloatPair(float, float&out, float&out)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("WriteFloatPair should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			double A = 0.0;
			double B = 0.0;
			Invoker.AddArg(10.0).AddArgRef(A).AddArgRef(B);
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("float multi-&out function should execute")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(11.0, A, 0.001), TEXT("first float &out parameter should preserve order in double-backed storage")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(12.0, B, 0.001), TEXT("second float &out parameter should preserve order in double-backed storage")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("void WriteDoublePair(double, double&out, double&out)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("WriteDoublePair should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			double A = 0.0;
			double B = 0.0;
			Invoker.AddArg(20.0).AddArgRef(A).AddArgRef(B);
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("double multi-&out function should execute")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(21.0, A, 0.001), TEXT("first double &out parameter should preserve order")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(22.0, B, 0.001), TEXT("second double &out parameter should preserve order")));
		}
	}

	TEST_METHOD(FunctionParametersInOut)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovFloatFunc_ParamInOut", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			void SquareFloat(float&inout X)
			{
				X = X * X;
			}

			void SquareDouble(double&inout X)
			{
				X = X * X;
			}
			)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ASSERT_THAT(IsNotNull(Module, TEXT("Float inout-parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("void SquareFloat(float&inout)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("SquareFloat should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			double Value = 5.0;
			Invoker.AddArgRef(Value);
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("float &inout function should execute")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(25.0, Value, 0.001), TEXT("float &inout parameter should mutate double-backed storage")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("void SquareDouble(double&inout)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("SquareDouble should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			double Value = 10.0;
			Invoker.AddArgRef(Value);
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("double &inout function should execute")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(100.0, Value, 0.001), TEXT("double &inout parameter should mutate original value")));
		}
	}

	TEST_METHOD(FunctionReturnValues)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovFloatFunc_ReturnValues", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			float ReturnFloat()
			{
				return 42.25f;
			}

			double ReturnDouble()
			{
				return 84.5;
			}
			)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ASSERT_THAT(IsNotNull(Module, TEXT("Float return-value module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("float ReturnFloat()"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("ReturnFloat should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(42.25, Invoker.CallAndReturn<double>(0.0), 0.001), TEXT("float return value should cross global invoker")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("double ReturnDouble()"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("ReturnDouble should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(84.5, Invoker.CallAndReturn<double>(0.0), 0.001), TEXT("double return value should cross global invoker")));
		}
	}

	TEST_METHOD(FunctionDefaultParameters)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovFloatFunc_DefaultParams", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			float AddFloatDefault(float X, float Y = 1.5f)
			{
				return X + Y;
			}

			double AddDoubleDefault(double X, double Y = 2.5)
			{
				return X + Y;
			}

			float AddFloatDefaultImplicit(float X)
			{
				return AddFloatDefault(X);
			}

			double AddDoubleDefaultImplicit(double X)
			{
				return AddDoubleDefault(X);
			}
			)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ASSERT_THAT(IsNotNull(Module, TEXT("Float default-parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("float AddFloatDefaultImplicit(float)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("AddFloatDefaultImplicit wrapper should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddArg(10.0);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(11.5, Invoker.CallAndReturn<double>(0.0), 0.001), TEXT("float default parameter should use f-suffix literal")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("float AddFloatDefault(float, float)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("AddFloatDefault two-arg overload should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddArg(10.0).AddArg(4.0);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(14.0, Invoker.CallAndReturn<double>(0.0), 0.001), TEXT("explicit float parameter should override default")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("double AddDoubleDefaultImplicit(double)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("AddDoubleDefaultImplicit wrapper should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddArg(20.0);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(22.5, Invoker.CallAndReturn<double>(0.0), 0.001), TEXT("double default parameter should use default double literal")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("double AddDoubleDefault(double, double)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("AddDoubleDefault two-arg overload should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddArg(20.0).AddArg(5.0);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(25.0, Invoker.CallAndReturn<double>(0.0), 0.001), TEXT("explicit double parameter should override default")));
		}
	}

	TEST_METHOD(FunctionOverloading)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovFloatFunc_Overloading", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			int ProcessFloat(float X, bool bUseFloatPath)
			{
				return bUseFloatPath ? int(X * 10.0f) + 1 : -1;
			}

			int ProcessDouble(double X, int Bias)
			{
				return int(X * 10.0) + Bias;
			}

			float ReturnFloatByPrecision(float X, bool bUseFloatPath)
			{
				return bUseFloatPath ? X + 1.0f : -1.0f;
			}

			double ReturnDoubleByPrecision(double X, int Bias)
			{
				return X + double(Bias);
			}
			)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ASSERT_THAT(IsNotNull(Module, TEXT("Float overload module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("int ProcessFloat(float, bool)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("ProcessFloat should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddArg(4.0).AddArg(true);
			ASSERT_THAT(AreEqual(41, Invoker.CallAndReturn<int32>(INDEX_NONE), TEXT("float parameter signature should resolve with explicit discriminator")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("int ProcessDouble(double, int)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("ProcessDouble should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddArg(4.0).AddArg(2);
			ASSERT_THAT(AreEqual(42, Invoker.CallAndReturn<int32>(INDEX_NONE), TEXT("double parameter signature should resolve with explicit discriminator")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("float ReturnFloatByPrecision(float, bool)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("ReturnFloatByPrecision should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddArg(10.0).AddArg(true);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(11.0, Invoker.CallAndReturn<double>(0.0), 0.001), TEXT("float signature should return float value")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("double ReturnDoubleByPrecision(double, int)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("ReturnDoubleByPrecision should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddArg(10.0).AddArg(2);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(12.0, Invoker.CallAndReturn<double>(0.0), 0.001), TEXT("double signature should return double value")));
		}
	}

	TEST_METHOD(UFunctionParametersAndReturn)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCovFloatFunc_UFunction"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		const FString ScriptSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageFloatFunctionActor : AActor
			{
				UFUNCTION()
				float AddFloats(float A, float B)
				{
					return A + B;
				}

				UFUNCTION()
				double MultiplyDoubles(double A, double B)
				{
					return A * B;
				}

				UFUNCTION()
				void WriteFloatOut(float Seed, float&out Result)
				{
					Result = Seed + 0.75f;
				}

				UFUNCTION()
				void WriteDoubleOut(double Seed, double&out Result)
				{
					Result = Seed + 1.25;
				}

				UFUNCTION()
				float MutateFloat(float&inout Value)
				{
					Value = Value * 2.0f;
					return Value + 1.0f;
				}

				UFUNCTION()
				double MutateDouble(double&inout Value)
				{
					Value = Value * 3.0;
					return Value + 1.0;
				}
			}
			)AS"));

		ASSERT_THAT(IsTrue(CompileAnnotatedModuleFromMemory(
			&Fixture,
			ModuleName,
			TEXT("ASCovFloatFunc_UFunction.as"),
			ScriptSource),
			TEXT("Float UFUNCTION module should compile")));

		UClass* ScriptClass = FindGeneratedClass(&Engine, TEXT("ACoverageFloatFunctionActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Float UFUNCTION actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Float UFUNCTION actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);

		{
			FFunctionInvoker Invoker(*TestRunner, Actor, TEXT("AddFloats"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("AddFloats should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddParam<double>(10.5).AddParam<double>(1.5);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(12.0, Invoker.CallAndReturn<double>(0.0), 0.001), TEXT("UFUNCTION AS float value parameters and return should execute through FDoubleProperty storage")));
		}
		{
			FFunctionInvoker Invoker(*TestRunner, Actor, TEXT("MultiplyDoubles"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("MultiplyDoubles should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddParam<double>(4.25).AddParam<double>(2.0);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(8.5, Invoker.CallAndReturn<double>(0.0), 0.001), TEXT("UFUNCTION double value parameters and return should execute")));
		}
		{
			FFunctionInvoker Invoker(*TestRunner, Actor, TEXT("WriteFloatOut"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("WriteFloatOut should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddParam<double>(20.0).AddParam<double>(0.0);
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("UFUNCTION float &out should execute through FFunctionInvoker")));

			double OutValue = 0.0;
			ASSERT_THAT(IsTrue(Invoker.ReadParamAfterCall(1, OutValue), TEXT("WriteFloatOut should expose float out value after call")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(20.75, OutValue, 0.001), TEXT("UFUNCTION AS float &out should copy result by parameter index through FDoubleProperty storage")));
		}
		{
			FFunctionInvoker Invoker(*TestRunner, Actor, TEXT("WriteDoubleOut"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("WriteDoubleOut should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddParam<double>(30.0).AddParam<double>(0.0);
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("UFUNCTION double &out should execute through FFunctionInvoker")));

			double OutValue = 0.0;
			ASSERT_THAT(IsTrue(Invoker.ReadParamAfterCall(1, OutValue), TEXT("WriteDoubleOut should expose double out value after call")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(31.25, OutValue, 0.001), TEXT("UFUNCTION double &out should copy result by parameter index")));
		}
		{
			FFunctionInvoker Invoker(*TestRunner, Actor, TEXT("MutateFloat"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("MutateFloat should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddParam<double>(7.0);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(15.0, Invoker.CallAndReturn<double>(0.0), 0.001), TEXT("UFUNCTION AS float &inout return should execute through FDoubleProperty storage")));

			double Value = 0.0;
			ASSERT_THAT(IsTrue(Invoker.ReadParamAfterCall(0, Value), TEXT("MutateFloat should expose float inout value after call")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(14.0, Value, 0.001), TEXT("UFUNCTION AS float &inout should mutate reflected FDoubleProperty parameter buffer")));
		}
		{
			FFunctionInvoker Invoker(*TestRunner, Actor, TEXT("MutateDouble"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("MutateDouble should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddParam<double>(8.0);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(25.0, Invoker.CallAndReturn<double>(0.0), 0.001), TEXT("UFUNCTION double &inout return should execute")));

			double Value = 0.0;
			ASSERT_THAT(IsTrue(Invoker.ReadParamAfterCall(0, Value), TEXT("MutateDouble should expose double inout value after call")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(24.0, Value, 0.001), TEXT("UFUNCTION double &inout should mutate reflected parameter buffer")));
		}
	}
};
}
#endif
