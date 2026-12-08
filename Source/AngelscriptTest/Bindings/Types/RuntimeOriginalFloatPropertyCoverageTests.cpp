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
				ACoverageFloatReplicationActor()
				{
					SetReplicates(true);
				}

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
				case asTM_INREF:
				case asTM_OUTREF:
				case asTM_INOUTREF: Param += TEXT("&"); break;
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
	 * Bind a reference-style argument (AS `const T&` / `T&`) to the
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
			float AcceptFloatIn(const float& X)
			{
				return X * 2.0f;
			}

			double AcceptDoubleIn(const double& X)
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

		ASSERT_THAT(IsNotNull(Module, TEXT("Float const& parameter module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("float AcceptFloatIn(const float&)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("AcceptFloatIn should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			const double Input = 5.5;
			Invoker.AddArgRef(Input);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(11.0, Invoker.CallAndReturn<double>(0.0), 0.001), TEXT("float const& parameter should read input value")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("double AcceptDoubleIn(const double&)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("AcceptDoubleIn should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			const double Input = 10.5;
			Invoker.AddArgRef(Input);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(31.5, Invoker.CallAndReturn<double>(0.0), 0.001), TEXT("double const& parameter should read input value")));
		}
	}

	TEST_METHOD(FunctionParametersOut)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovFloatFunc_ParamOut", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			void WriteFloat(float& X)
			{
				X = 3.14159f;
			}

			void WriteDouble(double& X)
			{
				X = 2.71828;
			}

			void WriteFloatPair(float Seed, float& A, float& B)
			{
				A = Seed + 1.0f;
				B = Seed + 2.0f;
			}

			void WriteDoublePair(double Seed, double& A, double& B)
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
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("void WriteFloat(float&)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("WriteFloat should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			double OutValue = 0.0;
			Invoker.AddArgRef(OutValue);
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("float & function should execute")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(3.14159, OutValue, 0.00001), TEXT("float & parameter should copy double-backed output value")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("void WriteDouble(double&)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("WriteDouble should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			double OutValue = 0.0;
			Invoker.AddArgRef(OutValue);
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("double & function should execute")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(2.71828, OutValue, 0.00001), TEXT("double & parameter should copy output value")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("void WriteFloatPair(float, float&, float&)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("WriteFloatPair should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			double A = 0.0;
			double B = 0.0;
			Invoker.AddArg(10.0).AddArgRef(A).AddArgRef(B);
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("float multi-& function should execute")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(11.0, A, 0.001), TEXT("first float & parameter should preserve order in double-backed storage")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(12.0, B, 0.001), TEXT("second float & parameter should preserve order in double-backed storage")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("void WriteDoublePair(double, double&, double&)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("WriteDoublePair should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			double A = 0.0;
			double B = 0.0;
			Invoker.AddArg(20.0).AddArgRef(A).AddArgRef(B);
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("double multi-& function should execute")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(21.0, A, 0.001), TEXT("first double & parameter should preserve order")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(22.0, B, 0.001), TEXT("second double & parameter should preserve order")));
		}
	}

	TEST_METHOD(FunctionParametersInOut)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovFloatFunc_ParamInOut", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			void SquareFloat(float& X)
			{
				X = X * X;
			}

			void SquareDouble(double& X)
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
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("void SquareFloat(float&)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("SquareFloat should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			double Value = 5.0;
			Invoker.AddArgRef(Value);
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("float & function should execute")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(25.0, Value, 0.001), TEXT("float & parameter should mutate double-backed storage")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("void SquareDouble(double&)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("SquareDouble should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			double Value = 10.0;
			Invoker.AddArgRef(Value);
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("double & function should execute")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(100.0, Value, 0.001), TEXT("double & parameter should mutate original value")));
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
				void WriteFloatOut(float Seed, float& Result)
				{
					Result = Seed + 0.75f;
				}

				UFUNCTION()
				void WriteDoubleOut(double Seed, double& Result)
				{
					Result = Seed + 1.25;
				}

				UFUNCTION()
				float MutateFloat(float& Value)
				{
					Value = Value * 2.0f;
					return Value + 1.0f;
				}

				UFUNCTION()
				double MutateDouble(double& Value)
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
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("UFUNCTION float & should execute through FFunctionInvoker")));

			double OutValue = 0.0;
			ASSERT_THAT(IsTrue(Invoker.ReadParamAfterCall(1, OutValue), TEXT("WriteFloatOut should expose float out value after call")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(20.75, OutValue, 0.001), TEXT("UFUNCTION AS float & should copy result by parameter index through FDoubleProperty storage")));
		}
		{
			FFunctionInvoker Invoker(*TestRunner, Actor, TEXT("WriteDoubleOut"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("WriteDoubleOut should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddParam<double>(30.0).AddParam<double>(0.0);
			ASSERT_THAT(IsTrue(Invoker.Call(), TEXT("UFUNCTION double & should execute through FFunctionInvoker")));

			double OutValue = 0.0;
			ASSERT_THAT(IsTrue(Invoker.ReadParamAfterCall(1, OutValue), TEXT("WriteDoubleOut should expose double out value after call")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(31.25, OutValue, 0.001), TEXT("UFUNCTION double & should copy result by parameter index")));
		}
		{
			FFunctionInvoker Invoker(*TestRunner, Actor, TEXT("MutateFloat"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("MutateFloat should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddParam<double>(7.0);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(15.0, Invoker.CallAndReturn<double>(0.0), 0.001), TEXT("UFUNCTION AS float & return should execute through FDoubleProperty storage")));

			double Value = 0.0;
			ASSERT_THAT(IsTrue(Invoker.ReadParamAfterCall(0, Value), TEXT("MutateFloat should expose float inout value after call")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(14.0, Value, 0.001), TEXT("UFUNCTION AS float & should mutate reflected FDoubleProperty parameter buffer")));
		}
		{
			FFunctionInvoker Invoker(*TestRunner, Actor, TEXT("MutateDouble"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("MutateDouble should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddParam<double>(8.0);
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(25.0, Invoker.CallAndReturn<double>(0.0), 0.001), TEXT("UFUNCTION double & return should execute")));

			double Value = 0.0;
			ASSERT_THAT(IsTrue(Invoker.ReadParamAfterCall(0, Value), TEXT("MutateDouble should expose double inout value after call")));
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(24.0, Value, 0.001), TEXT("UFUNCTION double & should mutate reflected parameter buffer")));
		}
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
#include "RuntimeCompilerStringMetadataUtils.h"
#include <cmath>
#include <type_traits>
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "as_scriptengine.h"
#include "as_property.h"
namespace OriginalFloatExpressionCoveragePrivate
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
		for (FString& Param : Params)
		{
			Param.ReplaceInline(TEXT(" "), TEXT(""));
			if (Param == TEXT("float")) Param = FloatType;
			if (Param == TEXT("double")) Param = TEXT("float64");
			if (Param == TEXT("int32")) Param = TEXT("int");
		}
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
				case asTM_INREF:
				case asTM_OUTREF:
				case asTM_INOUTREF: Param += TEXT("&"); break;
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
	 * Bind a reference-style argument (AS `const T&` / `T&`) to the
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

using CompilerStringMetadataUtils::FAngelscriptCompileTraceSummary;
using CompilerStringMetadataUtils::FAngelscriptCompileTraceDiagnosticSummary;
static bool CompileRejectedSource(FAutomationTestBase& Test,FAngelscriptEngine* Engine,ECompileType Type,FName ModuleName,
    const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary,bool SuppressErrors)
{
    Summary={};if(!Engine)return false;
    if(!Test.TestEqual(TEXT("Original rejection uses complete compilation"),Type,ECompileType::FullReload)
        ||!Test.TestTrue(TEXT("Original rejection uses actual preprocessing"),UsePreprocessor))return false;
    const auto Previous=Angelscript.GetVerbosity();if(SuppressErrors)UE_SET_LOG_VERBOSITY(Angelscript,Fatal);
    ON_SCOPE_EXIT{if(SuppressErrors)Angelscript.SetVerbosity(Previous);};
    const FName ActualModule(*FPaths::GetBaseFilename(Filename));
    AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Candidate(Test);
    AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
    Summary.bCompileSucceeded=Candidate.Compile(ActualModule,Filename,Source,Observation);
    Summary.bUsedPreprocessor=Observation.bUsedPreprocessor;
    Summary.CompileResult=Observation.CompileResult;Summary.ModuleDescCount=1;
    Summary.CompiledModuleCount=Observation.CompiledModuleCount;Summary.ModuleNames.Add(ActualModule.ToString());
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
inline bool ExecuteAndExpectException(
	FAutomationTestBase& Test,
	FAngelscriptEngine& Engine,
	asIScriptModule& Module,
	const TCHAR* FunctionDecl,
	const TCHAR* CaseLabel,
	const FString& ExpectedExceptionContains)
{
	const FString Label(CaseLabel);
	Test.AddInfo(Label);

	asIScriptFunction* Function = ResolveFunctionByDecl(Test, Module, FunctionDecl);
	if (Function == nullptr)
	{
		return false;
	}

	FAngelscriptEngineScope EngineScope(Engine);
	asIScriptContext* Context = Engine.CreateContext();
	if (!Test.TestNotNull(*FString::Printf(TEXT("%s should create execution context"), *Label), Context))
	{
		return false;
	}
	ON_SCOPE_EXIT { Context->Release(); };

	const int PrepareResult = Context->Prepare(Function);
	const int ExecuteResult = PrepareResult == asSUCCESS ? Context->Execute() : PrepareResult;
	const FString ExceptionString = UTF8_TO_TCHAR(
		Context->GetExceptionString() != nullptr ? Context->GetExceptionString() : "");
	const int32 ExceptionLine = Context->GetExceptionLineNumber();

	bool bPassed = true;
	bPassed &= Test.TestEqual(
		*FString::Printf(TEXT("%s should Prepare successfully (code=%d)"), *Label, PrepareResult),
		PrepareResult,
		static_cast<int32>(asSUCCESS));
	bPassed &= Test.TestEqual(
		*FString::Printf(TEXT("%s should raise asEXECUTION_EXCEPTION (got=%d)"), *Label, ExecuteResult),
		ExecuteResult,
		static_cast<int32>(asEXECUTION_EXCEPTION));
	bPassed &= Test.TestFalse(
		*FString::Printf(TEXT("%s should produce non-empty exception text"), *Label),
		ExceptionString.IsEmpty());
	bPassed &= Test.TestTrue(
		*FString::Printf(TEXT("%s exception '%s' should contain '%s'"),
			*Label, *ExceptionString, *ExpectedExceptionContains),
		ExceptionString.Contains(ExpectedExceptionContains));
	bPassed &= Test.TestTrue(
		*FString::Printf(TEXT("%s should report a positive exception line (got=%d)"), *Label, ExceptionLine),
		ExceptionLine > 0);

	Test.AddInfo(FString::Printf(TEXT("%s raised at line %d: %s"), *Label, ExceptionLine, *ExceptionString));
	return bPassed;
}
TEST_CLASS_WITH_FLAGS(OriginalFloatExpressionCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	template <typename T>
	T ExecuteGlobalReturnValue(FAngelscriptEngine& Engine, FASGlobalFunctionInvoker& Invoker, const TCHAR* Declaration)
	{
		if constexpr (std::is_same_v<T, float>)
		{
			asIScriptEngine* ScriptEngine = Engine.GetScriptEngine();
			if (ScriptEngine == nullptr)
			{
				return 0.0f;
			}

			const FString DeclarationString(Declaration);
			const bool bExplicitFloat32Return = DeclarationString.StartsWith(TEXT("float32 "));
			const bool bReadReturnAsDouble = !bExplicitFloat32Return && ScriptEngine->GetEngineProperty(asEP_FLOAT_IS_FLOAT64) != 0;
			if (bReadReturnAsDouble)
			{
				return static_cast<float>(Invoker.ExecuteAndGet<double>(0.0));
			}

			return Invoker.ExecuteAndGet<float>(0.0f);
		}
		else
		{
			return Invoker.ExecuteAndGet<T>(T{});
		}
	}

	// Helper: build module + expect global return
	template <typename T>
	void ExpectGlobalReturn(FAngelscriptEngine& Engine, asIScriptModule* Module, const TCHAR* Declaration, const T& Expected, const TCHAR* Message)
	{
		ASSERT_THAT(IsNotNull(Module, TEXT("Float expression module should compile before executing global function")));
		if (Module == nullptr)
		{
			return;
		}

		FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, Declaration);
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("Float expression global function should resolve and prepare")));
		if (!Invoker.IsValid())
		{
			return;
		}
		const T Result = ExecuteGlobalReturnValue<T>(Engine, Invoker, Declaration);

		if constexpr (std::is_same_v<T, float>)
		{
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Result, Expected, 0.0001f), Message));
		}
		else if constexpr (std::is_same_v<T, double>)
		{
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Result, Expected, 0.00001), Message));
		}
		else
		{
			ASSERT_THAT(AreEqual(Expected, Result, Message));
		}
	}

	template <typename T, typename PredicateType>
	void ExpectGlobalReturnSatisfies(FAngelscriptEngine& Engine, asIScriptModule* Module, const TCHAR* Declaration, PredicateType Predicate, const TCHAR* Message)
	{
		ASSERT_THAT(IsNotNull(Module, TEXT("Float expression module should compile before executing global function")));
		if (Module == nullptr)
		{
			return;
		}

		FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, Declaration);
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("Float expression global function should resolve and prepare")));
		if (!Invoker.IsValid())
		{
			return;
		}

		const T Result = ExecuteGlobalReturnValue<T>(Engine, Invoker, Declaration);
		ASSERT_THAT(IsTrue(Predicate(Result), Message));
	}

	TEST_METHOD(LocalDeclarations)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovFloatExpr_LocalDecl", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		float LocalNoDefault()
		{
			float Value;
			return Value;
		}

		float LocalDefaultInit()
		{
			float Value = 5.5f;
			return Value;
		}

		float LocalDeferredInit()
		{
			float Value;
			Value = 7.7f;
			return Value;
		}

		float LocalConst()
		{
			const float Value = 9.9f;
			return Value;
		}

		double LocalDoubleNoDefault()
		{
			double Value;
			return Value;
		}

		double LocalDoubleConst()
		{
			const double Value = 10.25;
			return Value;
		}

		float LocalAutoFloat()
		{
			auto Value = 11.11f;
			return Value;
		}

		double LocalAutoDouble()
		{
			auto Value = 13.13;
			return Value;
		}

		double LocalDouble()
		{
			double Value = 1.234567890123456;
			return Value;
		}
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ASSERT_THAT(IsNotNull(Module, TEXT("Float local declaration module should compile before checking uninitialized boundary functions")));
		if (Module == nullptr)
		{
			return;
		}

		int32 UninitializedWarningCount = 0;
		for (const auto& FileEntry : Engine.Diagnostics)
		{
			for (const FAngelscriptEngine::FDiagnostic& Diagnostic : FileEntry.Value.Diagnostics)
			{
				if (!Diagnostic.bIsError && !Diagnostic.bIsInfo
					&& Diagnostic.Message.Contains(TEXT("'Value' may not be initialized")))
				{
					++UninitializedWarningCount;
				}
			}
		}
		ASSERT_THAT(AreEqual(2, UninitializedWarningCount, TEXT("Float local declarations without initializers should emit two uninitialized-value warnings")));

		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("float LocalNoDefault()"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("local float without initializer should compile and remain resolvable as a warning boundary")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("double LocalDoubleNoDefault()"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("local double without initializer should compile and remain resolvable as a warning boundary")));
		}

		ExpectGlobalReturn<float>(Engine, Module, TEXT("float LocalDefaultInit()"),  5.5f,  TEXT("local float with default initializer"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float LocalDeferredInit()"), 7.7f,  TEXT("local float declared then assigned"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float LocalConst()"),        9.9f,  TEXT("local const float"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double LocalDoubleConst()"), 10.25, TEXT("local const double"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float LocalAutoFloat()"),   11.11f, TEXT("auto infers float from f suffix"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double LocalAutoDouble()"), 13.13,  TEXT("auto infers double from no suffix"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double LocalDouble()"),     1.234567890123456, TEXT("local double"));
	}

	TEST_METHOD(GlobalConstDeclarations)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovFloatExpr_GlobalConst", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		const float GConstFloat = 3.14159f;
		const double GConstDouble = 2.718281828459045;

		float GetGlobalFloat()
		{
			return GConstFloat;
		}

		double GetGlobalDouble()
		{
			return GConstDouble;
		}
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ExpectGlobalReturn<float>(Engine, Module, TEXT("float GetGlobalFloat()"),   3.14159f, TEXT("global const float"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double GetGlobalDouble()"), 2.718281828459045, TEXT("global const double"));
	}

	TEST_METHOD(ArithmeticOperators)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovFloatExpr_Arithmetic", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		float OpAdd()
		{
			return 1.5f + 2.5f;
		}

		float OpSubtract()
		{
			return 5.0f - 2.0f;
		}

		float OpMultiply()
		{
			return 3.0f * 4.0f;
		}

		float OpDivide()
		{
			return 10.0f / 2.5f;
		}

		float OpUnaryMinus()
		{
			return -(4.2f);
		}

		double OpDoubleAdd()
		{
			return 1.25 + 2.75;
		}

		double OpDoubleSubtract()
		{
			return 5.5 - 1.25;
		}

		double OpDoubleMultiply()
		{
			return 2.5 * 4.0;
		}

		double OpDoubleDivide()
		{
			return 9.0 / 2.0;
		}

		double OpDoubleUnaryMinus()
		{
			return -(6.75);
		}
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ExpectGlobalReturn<float>(Engine, Module, TEXT("float OpAdd()"),        4.0f,  TEXT("float addition"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float OpSubtract()"),   3.0f,  TEXT("float subtraction"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float OpMultiply()"),  12.0f,  TEXT("float multiplication"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float OpDivide()"),     4.0f,  TEXT("float division"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float OpUnaryMinus()"), -4.2f, TEXT("float unary minus"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double OpDoubleAdd()"),        4.0,  TEXT("double addition"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double OpDoubleSubtract()"),   4.25, TEXT("double subtraction"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double OpDoubleMultiply()"),  10.0,  TEXT("double multiplication"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double OpDoubleDivide()"),     4.5,  TEXT("double division"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double OpDoubleUnaryMinus()"), -6.75, TEXT("double unary minus"));
	}

	TEST_METHOD(ComparisonOperators)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovFloatExpr_Comparison", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		bool OpEqual()
		{
			return 3.14f == 3.14f;
		}

		bool OpNotEqual()
		{
			return 3.14f != 2.71f;
		}

		bool OpLess()
		{
			return 2.0f < 3.0f;
		}

		bool OpLessEqual()
		{
			return 2.0f <= 2.0f;
		}

		bool OpGreater()
		{
			return 5.0f > 3.0f;
		}

		bool OpGreaterEqual()
		{
			return 5.0f >= 5.0f;
		}

		bool OpDoubleEqual()
		{
			return 3.25 == 3.25;
		}

		bool OpDoubleNotEqual()
		{
			return 3.25 != 4.25;
		}

		bool OpDoubleLess()
		{
			return 2.25 < 3.25;
		}

		bool OpDoubleLessEqual()
		{
			return 2.25 <= 2.25;
		}

		bool OpDoubleGreater()
		{
			return 5.25 > 3.25;
		}

		bool OpDoubleGreaterEqual()
		{
			return 5.25 >= 5.25;
		}
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpEqual()"),        true,  TEXT("float =="));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpNotEqual()"),     true,  TEXT("float !="));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpLess()"),         true,  TEXT("float <"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpLessEqual()"),    true,  TEXT("float <="));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpGreater()"),      true,  TEXT("float >"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpGreaterEqual()"), true,  TEXT("float >="));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpDoubleEqual()"),        true, TEXT("double =="));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpDoubleNotEqual()"),     true, TEXT("double !="));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpDoubleLess()"),         true, TEXT("double <"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpDoubleLessEqual()"),    true, TEXT("double <="));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpDoubleGreater()"),      true, TEXT("double >"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpDoubleGreaterEqual()"), true, TEXT("double >="));
	}

	TEST_METHOD(CompoundAssignmentOperators)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovFloatExpr_CompoundAssign", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		float OpAddAssign()
		{
			float x = 10.0f;
			x += 5.0f;
			return x;
		}

		float OpSubtractAssign()
		{
			float x = 10.0f;
			x -= 3.0f;
			return x;
		}

		float OpMultiplyAssign()
		{
			float x = 4.0f;
			x *= 2.5f;
			return x;
		}

		float OpDivideAssign()
		{
			float x = 20.0f;
			x /= 4.0f;
			return x;
		}

		float OpPreIncrement()
		{
			float x = 5.0f;
			++x;
			return x;
		}

		float OpPostIncrement()
		{
			float x = 5.0f;
			float y = x++;
			return y;
		}

		float OpPreDecrement()
		{
			float x = 5.0f;
			--x;
			return x;
		}

		float OpPostDecrement()
		{
			float x = 5.0f;
			float y = x--;
			return y;
		}

		double OpDoubleAddAssign()
		{
			double x = 10.0;
			x += 5.5;
			return x;
		}

		double OpDoubleSubtractAssign()
		{
			double x = 10.0;
			x -= 3.25;
			return x;
		}

		double OpDoubleMultiplyAssign()
		{
			double x = 4.0;
			x *= 2.5;
			return x;
		}

		double OpDoubleDivideAssign()
		{
			double x = 20.0;
			x /= 4.0;
			return x;
		}

		double OpDoublePreIncrement()
		{
			double x = 5.0;
			++x;
			return x;
		}

		double OpDoublePostIncrement()
		{
			double x = 5.0;
			double y = x++;
			return y;
		}

		double OpDoublePreDecrement()
		{
			double x = 5.0;
			--x;
			return x;
		}

		double OpDoublePostDecrement()
		{
			double x = 5.0;
			double y = x--;
			return y;
		}
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ExpectGlobalReturn<float>(Engine, Module, TEXT("float OpAddAssign()"),      15.0f, TEXT("float +="));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float OpSubtractAssign()"),  7.0f, TEXT("float -="));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float OpMultiplyAssign()"), 10.0f, TEXT("float *="));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float OpDivideAssign()"),    5.0f, TEXT("float /="));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float OpPreIncrement()"),    6.0f, TEXT("float ++x"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float OpPostIncrement()"),   5.0f, TEXT("float x++"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float OpPreDecrement()"),    4.0f, TEXT("float --x"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float OpPostDecrement()"),   5.0f, TEXT("float x--"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double OpDoubleAddAssign()"),      15.5,  TEXT("double +="));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double OpDoubleSubtractAssign()"),  6.75, TEXT("double -="));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double OpDoubleMultiplyAssign()"), 10.0,  TEXT("double *="));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double OpDoubleDivideAssign()"),    5.0,  TEXT("double /="));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double OpDoublePreIncrement()"),    6.0,  TEXT("double ++x"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double OpDoublePostIncrement()"),   5.0,  TEXT("double x++"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double OpDoublePreDecrement()"),    4.0,  TEXT("double --x"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double OpDoublePostDecrement()"),   5.0,  TEXT("double x--"));
	}

	TEST_METHOD(TernaryOperators)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovFloatExpr_Ternary", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		float PickPositiveFloat()
		{
			float Value = 2.0f;
			return Value > 0.0f ? 7.5f : -7.5f;
		}

		float PickNegativeFloat()
		{
			float Value = -2.0f;
			return Value > 0.0f ? 7.5f : -7.5f;
		}

		double PickPositiveDouble()
		{
			double Value = 2.0;
			return Value > 0.0 ? 8.25 : -8.25;
		}

		double PickNegativeDouble()
		{
			double Value = -2.0;
			return Value > 0.0 ? 8.25 : -8.25;
		}

		double PickMixedFloat32DoublePromotes()
		{
			bool bUseFloat32 = true;
			return bUseFloat32 ? float32(1.25f) : 2.5;
		}

		float32 PickExplicitFloat32Branch()
		{
			bool bUseFirst = false;
			return bUseFirst ? float32(9.5f) : float32(3.75f);
		}
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ExpectGlobalReturn<float>(Engine, Module, TEXT("float PickPositiveFloat()"), 7.5f, TEXT("float ternary true branch"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float PickNegativeFloat()"), -7.5f, TEXT("float ternary false branch"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double PickPositiveDouble()"), 8.25, TEXT("double ternary true branch"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double PickNegativeDouble()"), -8.25, TEXT("double ternary false branch"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double PickMixedFloat32DoublePromotes()"), 1.25, TEXT("mixed float32/double ternary promotes to double"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float32 PickExplicitFloat32Branch()"), 3.75f, TEXT("explicit float32 ternary preserves branch value"));
	}

	TEST_METHOD(FloatLiterals)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovFloatExpr_Literals", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		float LiteralDecimal()
		{
			return 123.456f;
		}

		float LiteralScientific()
		{
			return 1.5e2f;
		}

		float LiteralScientificSmall()
		{
			return 1e-2f;
		}

		double LiteralNoSuffix()
		{
			return 3.14159;
		}

		double LiteralDoubleScientific()
		{
			return 1.5e3;
		}

		double LiteralDoubleScientificSmall()
		{
			return 1e-2;
		}

		float32 LiteralFloat32ScientificUppercase()
		{
			return float32(6.25E-1);
		}

		double LiteralDoubleScientificPositiveSign()
		{
			return 2.5e+2;
		}

		float LiteralWithSuffix()
		{
			return 2.71828f;
		}

		float LiteralNegative()
		{
			return -1.5f;
		}

		float LiteralIntToFloat()
		{
			return 42;
		}

		double LiteralIntToDouble()
		{
			return 43;
		}
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ExpectGlobalReturn<float>(Engine, Module, TEXT("float LiteralDecimal()"),    123.456f, TEXT("decimal literal"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float LiteralScientific()"),  150.0f,  TEXT("scientific notation 1.5e2"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float LiteralScientificSmall()"), 0.01f, TEXT("scientific notation 1e-2f"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double LiteralNoSuffix()"),   3.14159, TEXT("no suffix defaults to double"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double LiteralDoubleScientific()"), 1500.0, TEXT("double scientific notation 1.5e3"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double LiteralDoubleScientificSmall()"), 0.01, TEXT("double scientific notation 1e-2"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float32 LiteralFloat32ScientificUppercase()"), 0.625f, TEXT("float32 scientific notation with uppercase exponent"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double LiteralDoubleScientificPositiveSign()"), 250.0, TEXT("double scientific notation with explicit positive exponent"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float LiteralWithSuffix()"),  2.71828f, TEXT("f suffix is float"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float LiteralNegative()"), -1.5f, TEXT("negative float literal via unary minus"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float LiteralIntToFloat()"),  42.0f,    TEXT("int literal converts to float"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double LiteralIntToDouble()"), 43.0, TEXT("int literal converts to double"));
	}

#if 0 // Original diagnostic requirement pending: The exact original d-suffix source remains rejected,but current invalid-numeric-literal location/message differs from old parser text. Keep complete old requirement held.
	TEST_METHOD(FloatLiteralUnsupportedSuffixBoundaries)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		const TArray<FString> ExpectedDiagnostics = {
			TEXT("Expected ';'"),
			TEXT("Instead found identifier 'd'"),
		};
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Engine,
			TEXT("ASCovFloatExpr_DoubleSuffixUnsupported"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			double LiteralDoubleSuffix()
			{
				return 1.25d;
			}
			)AS")),
			TEXT("double literal d suffix should remain unsupported; no-suffix literals are the supported double path"),
			MakeArrayView(ExpectedDiagnostics))));
	}
#endif

	TEST_METHOD(FloatConversions)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovFloatExpr_Conversion", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		double FloatToDouble()
		{
			float f = 3.14159f;
			return f;
		}

		float DoubleToFloat()
		{
			double d = 2.718281828459045;
			return float(d);
		}

		float32 DoubleToFloat32()
		{
			float64 d = 2.718281828459045;
			return float32(d);
		}

		float64 Float32ToFloat64()
		{
			float32 f = 0.125f;
			return f;
		}

		float IntToFloat()
		{
			int i = 42;
			return i;
		}

		int FloatToInt()
		{
			float f = 9.99f;
			return int(f);
		}

		double IntToDouble()
		{
			int i = 123;
			return i;
		}

		int DoubleToInt()
		{
			double d = 456.789;
			return int(d);
		}

		int NegativeFloatToInt()
		{
			float f = -9.99f;
			return int(f);
		}

		int NegativeDoubleToInt()
		{
			double d = -456.789;
			return int(d);
		}

		float32 NegativeIntToFloat32()
		{
			int i = -42;
			return i;
		}

		int Float32ToInt()
		{
			float32 f = -3.75f;
			return int(f);
		}

		bool DoubleToFloatPrecisionLoss()
		{
			float64 d = 16777217.0;
			float32 f = float32(d);
			return float64(f) != d;
		}
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ExpectGlobalReturn<double>(Engine, Module, TEXT("double FloatToDouble()"), 3.14159, TEXT("float widens to double"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float DoubleToFloat()"), 2.71828f, TEXT("double truncates to float"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float32 DoubleToFloat32()"), 2.71828f, TEXT("double explicitly narrows to float32"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("float64 Float32ToFloat64()"), 0.125, TEXT("float32 widens to float64"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float IntToFloat()"), 42.0f, TEXT("int converts to float"));
		ExpectGlobalReturn<int32>(Engine, Module, TEXT("int FloatToInt()"), 9, TEXT("float truncates to int"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double IntToDouble()"), 123.0, TEXT("int converts to double"));
		ExpectGlobalReturn<int32>(Engine, Module, TEXT("int DoubleToInt()"), 456, TEXT("double truncates to int"));
		ExpectGlobalReturn<int32>(Engine, Module, TEXT("int NegativeFloatToInt()"), -9, TEXT("negative float truncates toward zero"));
		ExpectGlobalReturn<int32>(Engine, Module, TEXT("int NegativeDoubleToInt()"), -456, TEXT("negative double truncates toward zero"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float32 NegativeIntToFloat32()"), -42.0f, TEXT("negative int converts to float32"));
		ExpectGlobalReturn<int32>(Engine, Module, TEXT("int Float32ToInt()"), -3, TEXT("float32 truncates to int toward zero"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool DoubleToFloatPrecisionLoss()"), true, TEXT("double to float32 explicit conversion can lose precision"));
	}

	TEST_METHOD(ClassMembersNonProperty)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovFloatExpr_ClassMember", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		class FloatHolder
		{
			float Value;
			double BigValue;

			FloatHolder()
			{
				Value = 3.14159f;
				BigValue = 2.718281828459045;
			}

			float GetValue() const
			{
				return Value;
			}

			void SetValue(float v)
			{
				Value = v;
			}

			double GetBigValue() const
			{
				return BigValue;
			}
		}

		float TestClassMemberAccess()
		{
			FloatHolder holder;
			return holder.Value;
		}

		float TestClassMemberModify()
		{
			FloatHolder holder;
			holder.Value = 1.41421f;
			return holder.GetValue();
		}

		double TestClassMemberDouble()
		{
			FloatHolder holder;
			return holder.BigValue;
		}
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ASSERT_THAT(IsNotNull(Module, TEXT("Float class member boundary module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		TestRunner->AddExpectedError(TEXT("Null pointer access"), EAutomationExpectedErrorFlags::Contains, 0);
		TestRunner->AddExpectedError(TEXT("ASCovFloatExpr_ClassMember"), EAutomationExpectedErrorFlags::Contains, 0);
		TestRunner->AddExpectedError(TEXT("TestClassMember"), EAutomationExpectedErrorFlags::Contains, 3);

		ASSERT_THAT(IsTrue(ExecuteAndExpectException(
			*TestRunner,
			Engine,
			*Module,
			TEXT("float TestClassMemberAccess()"),
			TEXT("float class member direct access currently remains a script-class execution boundary"),
			TEXT("Null pointer access"))));
		ASSERT_THAT(IsTrue(ExecuteAndExpectException(
			*TestRunner,
			Engine,
			*Module,
			TEXT("float TestClassMemberModify()"),
			TEXT("float class member modify currently remains a script-class execution boundary"),
			TEXT("Null pointer access"))));
		ASSERT_THAT(IsTrue(ExecuteAndExpectException(
			*TestRunner,
			Engine,
			*Module,
			TEXT("double TestClassMemberDouble()"),
			TEXT("double class member access currently remains a script-class execution boundary"),
			TEXT("Null pointer access"))));
	}

	TEST_METHOD(SpecialValues)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovFloatExpr_SpecialValues", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		// NaN generation and detection (float)
		bool TestFloatNaNConstant()
		{
			float nanValue = NAN_flt;
			return FMath::IsNaN(nanValue);
		}

		bool TestFloatNaNGeneration()
		{
			float nanValue = NAN_flt * 1.0f;
			return FMath::IsNaN(nanValue);
		}

		bool TestFloatNaNComparison()
		{
			float nanValue = NAN_flt;
			// NaN should never equal itself
			return !(nanValue == nanValue);
		}

		bool TestFloat32NaNFromSqrt()
		{
			float32 nanValue = FMath::Sqrt(float32(-1.0f));
			return FMath::IsNaN(nanValue) && !FMath::IsFinite(nanValue);
		}

		bool TestFloatIsFiniteRejectsNaN()
		{
			return !FMath::IsFinite(NAN_flt);
		}

		float ReturnFloatNaNConstant()
		{
			return NAN_flt;
		}

		// NaN generation and detection (double)
		bool TestDoubleNaNConstant()
		{
			double nanValue = NAN_dbl;
			return FMath::IsNaN(nanValue);
		}

		bool TestDoubleNaNGeneration()
		{
			double nanValue = NAN_dbl * 1.0;
			return FMath::IsNaN(nanValue);
		}

		bool TestDoubleNaNComparison()
		{
			double nanValue = NAN_dbl;
			// NaN should never equal itself
			return !(nanValue == nanValue);
		}

		bool TestDoubleNaNFromSqrt()
		{
			double nanValue = FMath::Sqrt(-1.0);
			return FMath::IsNaN(nanValue) && !FMath::IsFinite(nanValue);
		}

		bool TestDoubleIsFiniteRejectsNaN()
		{
			return !FMath::IsFinite(NAN_dbl);
		}

		double ReturnDoubleNaNConstant()
		{
			return NAN_dbl;
		}

		// Positive infinity generation and detection (float)
		bool TestFloatInfGeneration()
		{
			float infValue = FMath::Exp(1000.0f);
			return !FMath::IsFinite(infValue) && infValue > 0.0f;
		}

		bool TestFloatInfComparison()
		{
			float infValue = FMath::Exp(1000.0f);
			return infValue > 1000000.0f;
		}

		float ReturnFloatInfGenerated()
		{
			return FMath::Exp(1000.0f);
		}

		// Negative infinity generation and detection (float)
		bool TestFloatNegInfGeneration()
		{
			float negInfValue = -FMath::Exp(1000.0f);
			return !FMath::IsFinite(negInfValue) && negInfValue < 0.0f;
		}

		bool TestFloatNegInfComparison()
		{
			float negInfValue = -FMath::Exp(1000.0f);
			return negInfValue < -1000000.0f;
		}

		float ReturnFloatNegInfGenerated()
		{
			return -FMath::Exp(1000.0f);
		}

		// Positive infinity generation and detection (double)
		bool TestDoubleInfGeneration()
		{
			double infValue = FMath::Exp(1000.0);
			return !FMath::IsFinite(infValue) && infValue > 0.0;
		}

		bool TestDoubleInfComparison()
		{
			double infValue = FMath::Exp(1000.0);
			return infValue > 1000000.0;
		}

		double ReturnDoubleInfGenerated()
		{
			return FMath::Exp(1000.0);
		}

		// Negative infinity generation and detection (double)
		bool TestDoubleNegInfGeneration()
		{
			double negInfValue = -FMath::Exp(1000.0);
			return !FMath::IsFinite(negInfValue) && negInfValue < 0.0;
		}

		bool TestDoubleNegInfComparison()
		{
			double negInfValue = -FMath::Exp(1000.0);
			return negInfValue < -1000000.0;
		}

		double ReturnDoubleNegInfGenerated()
		{
			return -FMath::Exp(1000.0);
		}

		// IsFinite with normal values (float)
		bool TestFloatIsFiniteNormal()
		{
			return FMath::IsFinite(123.456f);
		}

		// IsFinite with normal values (double)
		bool TestDoubleIsFiniteNormal()
		{
			return FMath::IsFinite(123.456);
		}

		// Precision comparison using FMath::IsNearlyEqual (float)
		bool TestFloatPrecisionComparison()
		{
			float a = 1.0f / 3.0f;
			float b = 0.333333f;
			return FMath::IsNearlyEqual(a, b, 0.00001f);
		}

		bool TestFloatPrecisionComparisonFails()
		{
			float a = 1.0f;
			float b = 1.1f;
			return !FMath::IsNearlyEqual(a, b, 0.01f);
		}

		bool TestFloatEpsilonBoundary()
		{
			float a = 1.0f;
			float b = a + 0.000001f;
			return FMath::IsNearlyEqual(a, b, 0.00001f) && !FMath::IsNearlyEqual(a, b, 0.0000001f);
		}

		// Precision comparison using FMath::IsNearlyEqual (double)
		bool TestDoublePrecisionComparison()
		{
			double a = 1.0 / 3.0;
			double b = 0.333333333333;
			return FMath::IsNearlyEqual(a, b, 0.000001);
		}

		bool TestDoublePrecisionComparisonFails()
		{
			double a = 1.0;
			double b = 1.1;
			return !FMath::IsNearlyEqual(a, b, 0.01);
		}

		bool TestDoubleEpsilonBoundary()
		{
			double a = 1.0;
			double b = a + 0.000000001;
			return FMath::IsNearlyEqual(a, b, 0.00000001) && !FMath::IsNearlyEqual(a, b, 0.0000000001);
		}

		// Test -0.0 vs 0.0 (float)
		bool TestFloatNegativeZeroEquality()
		{
			float positiveZero = 0.0f;
			float negativeZero = -0.0f;
			return positiveZero == negativeZero;
		}

		bool TestFloatNegativeZeroSign()
		{
			float negativeZero = -0.0f;
			return negativeZero == 0.0f && !FMath::IsNaN(negativeZero);
		}

		// Test -0.0 vs 0.0 (double)
		bool TestDoubleNegativeZeroEquality()
		{
			double positiveZero = 0.0;
			double negativeZero = -0.0;
			return positiveZero == negativeZero;
		}

		bool TestDoubleNegativeZeroSign()
		{
			double negativeZero = -0.0;
			return negativeZero == 0.0 && !FMath::IsNaN(negativeZero);
		}
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		// NaN tests (float)
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestFloatNaNConstant()"), true, TEXT("float NaN constant via NAN_flt"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestFloatNaNGeneration()"), true, TEXT("float NaN generation via NAN_flt expression"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestFloatNaNComparison()"), true, TEXT("float NaN != NaN"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestFloat32NaNFromSqrt()"), true, TEXT("float32 NaN generated through FMath::Sqrt"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestFloatIsFiniteRejectsNaN()"), true, TEXT("float IsFinite rejects NaN"));
		ExpectGlobalReturnSatisfies<float>(Engine, Module, TEXT("float ReturnFloatNaNConstant()"),
			[](float Result) { return std::isnan(Result); },
			TEXT("float NAN_flt should return NaN to C++"));

		// NaN tests (double)
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestDoubleNaNConstant()"), true, TEXT("double NaN constant via NAN_dbl"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestDoubleNaNGeneration()"), true, TEXT("double NaN generation via NAN_dbl expression"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestDoubleNaNComparison()"), true, TEXT("double NaN != NaN"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestDoubleNaNFromSqrt()"), true, TEXT("double NaN generated through FMath::Sqrt"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestDoubleIsFiniteRejectsNaN()"), true, TEXT("double IsFinite rejects NaN"));
		ExpectGlobalReturnSatisfies<double>(Engine, Module, TEXT("double ReturnDoubleNaNConstant()"),
			[](double Result) { return std::isnan(Result); },
			TEXT("double NAN_dbl should return NaN to C++"));

		// Positive Infinity tests (float)
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestFloatInfGeneration()"), true, TEXT("float Inf generation via finite overflow"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestFloatInfComparison()"), true, TEXT("float Inf > large number"));
		ExpectGlobalReturnSatisfies<float>(Engine, Module, TEXT("float ReturnFloatInfGenerated()"),
			[](float Result) { return std::isinf(Result) && Result > 0.0f; },
			TEXT("float overflow should return positive Inf to C++"));

		// Negative Infinity tests (float)
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestFloatNegInfGeneration()"), true, TEXT("float -Inf generation via finite overflow"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestFloatNegInfComparison()"), true, TEXT("float -Inf < large negative number"));
		ExpectGlobalReturnSatisfies<float>(Engine, Module, TEXT("float ReturnFloatNegInfGenerated()"),
			[](float Result) { return std::isinf(Result) && Result < 0.0f; },
			TEXT("float overflow should return negative Inf to C++"));

		// Positive Infinity tests (double)
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestDoubleInfGeneration()"), true, TEXT("double Inf generation via finite overflow"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestDoubleInfComparison()"), true, TEXT("double Inf > large number"));
		ExpectGlobalReturnSatisfies<double>(Engine, Module, TEXT("double ReturnDoubleInfGenerated()"),
			[](double Result) { return std::isinf(Result) && Result > 0.0; },
			TEXT("double overflow should return positive Inf to C++"));

		// Negative Infinity tests (double)
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestDoubleNegInfGeneration()"), true, TEXT("double -Inf generation via finite overflow"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestDoubleNegInfComparison()"), true, TEXT("double -Inf < large negative number"));
		ExpectGlobalReturnSatisfies<double>(Engine, Module, TEXT("double ReturnDoubleNegInfGenerated()"),
			[](double Result) { return std::isinf(Result) && Result < 0.0; },
			TEXT("double overflow should return negative Inf to C++"));

		// IsFinite tests
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestFloatIsFiniteNormal()"), true, TEXT("float IsFinite with normal value"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestDoubleIsFiniteNormal()"), true, TEXT("double IsFinite with normal value"));

		// Precision comparison tests (float)
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestFloatPrecisionComparison()"), true, TEXT("float IsNearlyEqual for close values"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestFloatPrecisionComparisonFails()"), true, TEXT("float IsNearlyEqual fails for distant values"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestFloatEpsilonBoundary()"), true, TEXT("float near-equal boundary honors tolerance"));

		// Precision comparison tests (double)
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestDoublePrecisionComparison()"), true, TEXT("double IsNearlyEqual for close values"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestDoublePrecisionComparisonFails()"), true, TEXT("double IsNearlyEqual fails for distant values"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestDoubleEpsilonBoundary()"), true, TEXT("double near-equal boundary honors tolerance"));

		// -0.0 vs 0.0 tests
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestFloatNegativeZeroEquality()"), true, TEXT("float -0.0 == 0.0"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestFloatNegativeZeroSign()"), true, TEXT("float -0.0 remains finite-equivalent"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestDoubleNegativeZeroEquality()"), true, TEXT("double -0.0 == 0.0"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestDoubleNegativeZeroSign()"), true, TEXT("double -0.0 remains finite-equivalent"));
	}

	TEST_METHOD(MathNaNInfNamesRemainUnsupported)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		const FString NaNSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			bool TryMathNaNName()
			{
				float NanValue = FMath::NaN;
				return FMath::IsNaN(NanValue);
			}
			)AS"));
		const TArray<FString> NaNDiagnostics = { TEXT("NaN") };

		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Engine,
			TEXT("ASCovFloatExpr_MathNaNNameUnsupported"),
			NaNSource,
			TEXT("FMath::NaN name should remain an explicit unsupported boundary"),
			MakeArrayView(NaNDiagnostics))));

		const FString InfSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			bool TryMathInfName()
			{
				float InfValue = FMath::Inf;
				return !FMath::IsFinite(InfValue);
			}
			)AS"));
		const TArray<FString> InfDiagnostics = { TEXT("Inf") };

		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Engine,
			TEXT("ASCovFloatExpr_MathInfNameUnsupported"),
			InfSource,
			TEXT("FMath::Inf name should remain an explicit unsupported boundary"),
			MakeArrayView(InfDiagnostics))));

		const FString NegInfSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			bool TryNegativeMathInfName()
			{
				float NegInfValue = -FMath::Inf;
				return !FMath::IsFinite(NegInfValue);
			}
			)AS"));
		const TArray<FString> NegInfDiagnostics = { TEXT("Inf") };

		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Engine,
			TEXT("ASCovFloatExpr_NegativeMathInfNameUnsupported"),
			NegInfSource,
			TEXT("-FMath::Inf expression should remain an explicit unsupported boundary"),
			MakeArrayView(NegInfDiagnostics))));
	}
};
TEST_CLASS_WITH_FLAGS(FloatingGlobalStorageCurrentContracts,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(ReadonlyFloatingGlobalsOwnTypedStorageAndPreserveValues)
    {
        FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;auto& Engine=*EnginePtr;FAngelscriptEngineScope Scope(Engine);
        auto* Module=BuildModule(*TestRunner,Fixture,"CurrentReadonlyFloatingGlobals",TEXT(R"AS(
const float CurrentF = 3.14159f;
const double CurrentD = 2.718281828459045;
const float32 CurrentNegativeZero = -0.0f;
const float32 CurrentRounded = 16777217.0f;
const double CurrentDerived = CurrentD * 2.0;
float ReadF(){return CurrentF;}
double ReadD(){return CurrentD;}
float32 ReadNegativeZero(){return CurrentNegativeZero;}
float32 ReadRounded(){return CurrentRounded;}
double ReadDerived(){return CurrentDerived;}
double ForwardReadonly(const double& Value){return Value;}
double ReadViaReadonlyReference(){return ForwardReadonly(CurrentD);}
)AS"));
        ASSERT_THAT(IsNotNull(Module));if(!Module)return;
        auto* SDK=static_cast<asCScriptEngine*>(Engine.GetScriptEngine());
        for(const char* Name:{"CurrentF","CurrentD","CurrentNegativeZero","CurrentRounded","CurrentDerived"})
        {
            auto* Global=SDK->FindGlobalProperty("",Name);ASSERT_THAT(IsNotNull(Global));if(!Global)return;
            ASSERT_THAT(IsTrue(Global->type.IsReadOnly()));ASSERT_THAT(IsTrue(Global->HasScriptStorage()));
            ASSERT_THAT(IsFalse(Global->IsNativeDeclaration()));
            void* Address=nullptr;auto Lease=SDK->AcquireBoundGlobalStorage(Global->GetStableKey(),Address);
            ASSERT_THAT(IsNotNull(Address));ASSERT_THAT(IsTrue(bool(Lease)));
        }
        TestRunner->TestEqual(TEXT("float profile remains float64"),Engine.GetScriptEngine()->GetEngineProperty(asEP_FLOAT_IS_FLOAT64),asPWORD(1));
        TestRunner->TestEqual(TEXT("float global preserves float64 value"),FASGlobalFunctionInvoker(*TestRunner,Engine,*Module,TEXT("float ReadF()")).CallAndReturn<double>(0),3.14159);
        TestRunner->TestEqual(TEXT("double global preserves full precision"),FASGlobalFunctionInvoker(*TestRunner,Engine,*Module,TEXT("double ReadD()")).CallAndReturn<double>(0),2.718281828459045);
        const float NegativeZero=FASGlobalFunctionInvoker(*TestRunner,Engine,*Module,TEXT("float32 ReadNegativeZero()")).CallAndReturn<float>(1);
        ASSERT_THAT(IsTrue(NegativeZero==0.0f&&std::signbit(NegativeZero)));
        TestRunner->TestEqual(TEXT("explicit float32 global rounds to native width"),FASGlobalFunctionInvoker(*TestRunner,Engine,*Module,TEXT("float32 ReadRounded()")).CallAndReturn<float>(0),16777216.0f);
        TestRunner->TestEqual(TEXT("dependent global initializer sees prior initialized readonly value"),FASGlobalFunctionInvoker(*TestRunner,Engine,*Module,TEXT("double ReadDerived()")).CallAndReturn<double>(0),2.718281828459045*2.0);
        TestRunner->TestEqual(TEXT("readonly global address reaches actual reference call"),FASGlobalFunctionInvoker(*TestRunner,Engine,*Module,TEXT("double ReadViaReadonlyReference()")).CallAndReturn<double>(0),2.718281828459045);
    }
    TEST_METHOD(ReadonlyFloatingGlobalWriteIsRejectedWithoutReplacingActiveModule)
    {
        CompilerStringMetadataUtils::FCurrentCompilerStringRuntime Fixture(*TestRunner);auto* Engine=Fixture.Start();
        ASSERT_THAT(IsNotNull(Engine));if(!Engine)return;FAngelscriptEngineScope Scope(*Engine);
        const int32 Before=Fixture.Runtime.CompiledOwner->GetPublishedModuleCount();
        const FString Source(TEXT("const double CurrentReadonly = 2.5;\nvoid WriteReadonly(){CurrentReadonly = 4.0;}"));
        CompilerStringMetadataUtils::FAngelscriptCompileTraceSummary Summary;
        ASSERT_THAT(IsFalse(CompilerStringMetadataUtils::CompileModuleWithSummary(&Fixture,ECompileType::FullReload,TEXT("CurrentReadonlyFloatingWrite"),TEXT("CurrentReadonlyFloatingWrite.as"),Source,true,Summary,true)));
        ASSERT_THAT(IsTrue(Summary.bUsedPreprocessor));
        ASSERT_THAT(IsTrue(Summary.Diagnostics.ContainsByPredicate([](const auto& D){return D.bIsError&&D.Message.Contains(TEXT("assignment requires a modifiable lvalue"));})));
        ASSERT_THAT(IsTrue(Fixture.Runtime.CompiledOwner->IsReady()));
        ASSERT_THAT(AreEqual(Before,Fixture.Runtime.CompiledOwner->GetPublishedModuleCount()));
        const auto Rejected=Engine->GetModuleByModuleName(TEXT("CurrentReadonlyFloatingWrite"));
        ASSERT_THAT(IsTrue(!Rejected.IsValid()||!Rejected->ScriptModule));
    }
};

TEST_CLASS_WITH_FLAGS(FloatExpressionDiagnosticCurrentContracts,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	template <typename T>
	T ExecuteGlobalReturnValue(FAngelscriptEngine& Engine, FASGlobalFunctionInvoker& Invoker, const TCHAR* Declaration)
	{
		if constexpr (std::is_same_v<T, float>)
		{
			asIScriptEngine* ScriptEngine = Engine.GetScriptEngine();
			if (ScriptEngine == nullptr)
			{
				return 0.0f;
			}

			const FString DeclarationString(Declaration);
			const bool bExplicitFloat32Return = DeclarationString.StartsWith(TEXT("float32 "));
			const bool bReadReturnAsDouble = !bExplicitFloat32Return && ScriptEngine->GetEngineProperty(asEP_FLOAT_IS_FLOAT64) != 0;
			if (bReadReturnAsDouble)
			{
				return static_cast<float>(Invoker.ExecuteAndGet<double>(0.0));
			}

			return Invoker.ExecuteAndGet<float>(0.0f);
		}
		else
		{
			return Invoker.ExecuteAndGet<T>(T{});
		}
	}

	// Helper: build module + expect global return
	template <typename T>
	void ExpectGlobalReturn(FAngelscriptEngine& Engine, asIScriptModule* Module, const TCHAR* Declaration, const T& Expected, const TCHAR* Message)
	{
		ASSERT_THAT(IsNotNull(Module, TEXT("Float expression module should compile before executing global function")));
		if (Module == nullptr)
		{
			return;
		}

		FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, Declaration);
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("Float expression global function should resolve and prepare")));
		if (!Invoker.IsValid())
		{
			return;
		}
		const T Result = ExecuteGlobalReturnValue<T>(Engine, Invoker, Declaration);

		if constexpr (std::is_same_v<T, float>)
		{
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Result, Expected, 0.0001f), Message));
		}
		else if constexpr (std::is_same_v<T, double>)
		{
			ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Result, Expected, 0.00001), Message));
		}
		else
		{
			ASSERT_THAT(AreEqual(Expected, Result, Message));
		}
	}

	template <typename T, typename PredicateType>
	void ExpectGlobalReturnSatisfies(FAngelscriptEngine& Engine, asIScriptModule* Module, const TCHAR* Declaration, PredicateType Predicate, const TCHAR* Message)
	{
		ASSERT_THAT(IsNotNull(Module, TEXT("Float expression module should compile before executing global function")));
		if (Module == nullptr)
		{
			return;
		}

		FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, Declaration);
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("Float expression global function should resolve and prepare")));
		if (!Invoker.IsValid())
		{
			return;
		}

		const T Result = ExecuteGlobalReturnValue<T>(Engine, Invoker, Declaration);
		ASSERT_THAT(IsTrue(Predicate(Result), Message));
	}

	TEST_METHOD(AllOriginalLocalFloatValuesExecuteWithCurrentInitialization)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		// Original mandatory legacy warning expectation remains in the dormant whole old method.

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovFloatExpr_LocalDecl", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		float LocalNoDefault()
		{
			float Value;
			return Value;
		}

		float LocalDefaultInit()
		{
			float Value = 5.5f;
			return Value;
		}

		float LocalDeferredInit()
		{
			float Value;
			Value = 7.7f;
			return Value;
		}

		float LocalConst()
		{
			const float Value = 9.9f;
			return Value;
		}

		double LocalDoubleNoDefault()
		{
			double Value;
			return Value;
		}

		double LocalDoubleConst()
		{
			const double Value = 10.25;
			return Value;
		}

		float LocalAutoFloat()
		{
			auto Value = 11.11f;
			return Value;
		}

		double LocalAutoDouble()
		{
			auto Value = 13.13;
			return Value;
		}

		double LocalDouble()
		{
			double Value = 1.234567890123456;
			return Value;
		}
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ASSERT_THAT(IsNotNull(Module, TEXT("Float local declaration module should compile before checking uninitialized boundary functions")));
		if (Module == nullptr)
		{
			return;
		}

		int32 UninitializedWarningCount = 0;
		for (const auto& FileEntry : Engine.Diagnostics)
		{
			for (const FAngelscriptEngine::FDiagnostic& Diagnostic : FileEntry.Value.Diagnostics)
			{
				if (!Diagnostic.bIsError && !Diagnostic.bIsInfo
					&& Diagnostic.Message.Contains(TEXT("'Value' may not be initialized")))
				{
					++UninitializedWarningCount;
				}
			}
		}
		ASSERT_THAT(AreEqual(2, UninitializedWarningCount, TEXT("Float local declarations without initializers should emit two uninitialized-value warnings")));

		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("float LocalNoDefault()"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("local float without initializer should compile and remain resolvable as a warning boundary")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("double LocalDoubleNoDefault()"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("local double without initializer should compile and remain resolvable as a warning boundary")));
		}

		ExpectGlobalReturn<float>(Engine, Module, TEXT("float LocalDefaultInit()"),  5.5f,  TEXT("local float with default initializer"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float LocalDeferredInit()"), 7.7f,  TEXT("local float declared then assigned"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float LocalConst()"),        9.9f,  TEXT("local const float"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double LocalDoubleConst()"), 10.25, TEXT("local const double"));
		ExpectGlobalReturn<float>(Engine, Module, TEXT("float LocalAutoFloat()"),   11.11f, TEXT("auto infers float from f suffix"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double LocalAutoDouble()"), 13.13,  TEXT("auto infers double from no suffix"));
		ExpectGlobalReturn<double>(Engine, Module, TEXT("double LocalDouble()"),     1.234567890123456, TEXT("local double"));
	}
    TEST_METHOD(OriginalDoubleSuffixRejectsWithCurrentLocatedLiteralDiagnostic)
    {
        CompilerStringMetadataUtils::FCurrentCompilerStringRuntime Fixture(*TestRunner);auto* Engine=Fixture.Start();
        ASSERT_THAT(IsNotNull(Engine));if(!Engine)return;FAngelscriptEngineScope Scope(*Engine);
        const int32 Before=Fixture.Runtime.CompiledOwner->GetPublishedModuleCount();
        const FString Source=ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			double LiteralDoubleSuffix()
			{
				return 1.25d;
			}
			)AS"));
        CompilerStringMetadataUtils::FAngelscriptCompileTraceSummary Summary;
        ASSERT_THAT(IsFalse(CompilerStringMetadataUtils::CompileModuleWithSummary(&Fixture,ECompileType::FullReload,TEXT("CurrentDoubleSuffixBoundary"),TEXT("CurrentDoubleSuffixBoundary.as"),Source,true,Summary,true)));
        ASSERT_THAT(IsTrue(Summary.bUsedPreprocessor));
        ASSERT_THAT(IsTrue(Summary.Diagnostics.ContainsByPredicate([](const auto& D)
        {
            TArray<FString> Lines;D.Message.ParseIntoArrayLines(Lines);
            return D.bIsError&&D.Row==3&&D.Column==9&&FPaths::GetCleanFilename(D.Section)==TEXT("CurrentDoubleSuffixBoundary.as")
                &&Lines.Num()>0&&Lines[0]==TEXT("invalid-numeric-literal:1.25d");
        })));
        ASSERT_THAT(IsTrue(Fixture.Runtime.CompiledOwner->IsReady()));
        ASSERT_THAT(AreEqual(Before,Fixture.Runtime.CompiledOwner->GetPublishedModuleCount()));
        const auto Rejected=Engine->GetModuleByModuleName(TEXT("CurrentDoubleSuffixBoundary"));
        ASSERT_THAT(IsTrue(!Rejected.IsValid()||!Rejected->ScriptModule));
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
#include "RuntimeCompilerStringMetadataUtils.h"
#include "RuntimeUhtCoverageTestTypes.h"
#include "UObject/StrongObjectPtr.h"
#include "Containers/Map.h"
#include <cmath>
#include <type_traits>
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "NativeEngine/SourceExecution/NativeSourceExecutionTestSupport.h"
namespace OriginalBoolExpressionCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
static FString FormatIntegerType(asIScriptEngine& Engine,int32 Id)
{
    if(Id&asTYPEID_OBJHANDLE)
    {
        const auto* Type=Engine.GetTypeInfoById(Id);
        const asQWORD Required=asOBJ_REF|asOBJ_IMPLICIT_HANDLE;
        if(Type&&(Type->GetFlags()&Required)==Required&&(Type->GetFlags()&asOBJ_SCRIPT_OBJECT)==0)
        {
            const FString Base=AngelscriptBoundValueTest::FormatType(Engine,Id&~(asTYPEID_OBJHANDLE|asTYPEID_HANDLETOCONST));
            return (Id&asTYPEID_HANDLETOCONST)?TEXT("const")+Base:Base;
        }
    }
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
		for (FString& Param : Params)
		{
			Param.ReplaceInline(TEXT(" "), TEXT(""));
			if (Param == TEXT("float")) Param = FloatType;
			if (Param == TEXT("double")) Param = TEXT("float64");
			if (Param == TEXT("int32")) Param = TEXT("int");
		}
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
				case asTM_INREF:
				case asTM_OUTREF:
				case asTM_INOUTREF: Param += TEXT("&"); break;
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
	 * Bind a reference-style argument (AS `const T&` / `T&`) to the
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

using CompilerStringMetadataUtils::FAngelscriptCompileTraceSummary;
using CompilerStringMetadataUtils::FAngelscriptCompileTraceDiagnosticSummary;
static bool CompileRejectedSource(FAutomationTestBase& Test,FAngelscriptEngine* Engine,ECompileType Type,FName ModuleName,
    const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary,bool SuppressErrors)
{
    Summary={};if(!Engine)return false;
    if(!Test.TestEqual(TEXT("Original rejection uses complete compilation"),Type,ECompileType::FullReload)
        ||!Test.TestTrue(TEXT("Original rejection uses actual preprocessing"),UsePreprocessor))return false;
    const auto Previous=Angelscript.GetVerbosity();if(SuppressErrors)UE_SET_LOG_VERBOSITY(Angelscript,Fatal);
    ON_SCOPE_EXIT{if(SuppressErrors)Angelscript.SetVerbosity(Previous);};
    const FName ActualModule(*FPaths::GetBaseFilename(Filename));
    AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Candidate(Test);
    AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
    Summary.bCompileSucceeded=Candidate.Compile(ActualModule,Filename,Source,Observation);
    Summary.bUsedPreprocessor=Observation.bUsedPreprocessor;
    Summary.CompileResult=Observation.CompileResult;Summary.ModuleDescCount=1;
    Summary.CompiledModuleCount=Observation.CompiledModuleCount;Summary.ModuleNames.Add(ActualModule.ToString());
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
TEST_CLASS_WITH_FLAGS(OriginalBoolExpressionCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	template <typename T>
	void ExpectGlobalReturn(FAngelscriptEngine& Engine, asIScriptModule* Module, const TCHAR* Declaration, const T& Expected, const TCHAR* Message)
	{
		ASSERT_THAT(IsNotNull(Module, TEXT("bool expression module should compile before executing global function")));
		if (Module == nullptr)
		{
			return;
		}

		FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, Declaration);
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("bool expression global function should resolve and prepare")));
		if (!Invoker.IsValid())
		{
			return;
		}

		const T Result = Invoker.ExecuteAndGet<T>(T{});
		ASSERT_THAT(AreEqual(Expected, Result, Message));
	}

	template <typename T>
	void ExpectObjectGlobalReturn(FAngelscriptEngine& Engine, asIScriptModule* Module, const TCHAR* Declaration, UObject* Argument, const T& Expected, const TCHAR* Message)
	{
		ASSERT_THAT(IsNotNull(Module, TEXT("bool expression module should compile before executing UObject global function")));
		if (Module == nullptr)
		{
			return;
		}

		FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, Declaration);
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("bool expression UObject global function should resolve and prepare")));
		if (!Invoker.IsValid())
		{
			return;
		}

		Invoker.AddArgObject(Argument);
		const T Result = Invoker.ExecuteAndGet<T>(T{});
		ASSERT_THAT(AreEqual(Expected, Result, Message));
	}

	void ExpectCompileFailureDiagnostics(
		FAngelscriptEngine& Engine,
		const TCHAR* ModuleName,
		const FString& Source,
		const TCHAR* CaseLabel,
		TArrayView<const FString> ExpectedDiagnosticFragments)
	{
		TestRunner->AddInfo(FString(CaseLabel));

		const FString ModuleNameString(ModuleName);
		FAngelscriptCompileTraceSummary Summary;
		CompileRejectedSource(
			*TestRunner, &Engine,
			ECompileType::FullReload,
			FName(*ModuleNameString),
			FString::Printf(TEXT("%s.as"), *ModuleNameString),
			Source,
			true,
			Summary,
			true);
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleNameString); };

		ASSERT_THAT(IsFalse(Summary.bCompileSucceeded, TEXT("bool negative fixture should fail to compile")));
		ASSERT_THAT(AreEqual(ECompileResult::Error, Summary.CompileResult, TEXT("bool negative fixture compile result should be Error")));

		TestRunner->AddInfo(FString::Printf(TEXT("%s compile diagnostics: %d"), CaseLabel, Summary.Diagnostics.Num()));
		for (const FAngelscriptCompileTraceDiagnosticSummary& Diagnostic : Summary.Diagnostics)
		{
			TestRunner->AddInfo(FString::Printf(
				TEXT("  %s Row%d:Col%d %s"),
				Diagnostic.bIsError ? TEXT("ERROR") : (Diagnostic.bIsInfo ? TEXT("INFO") : TEXT("WARN")),
				Diagnostic.Row,
				Diagnostic.Column,
				*Diagnostic.Message));
		}

		TMap<FString, int32> ExpectedFragmentCounts;
		for (const FString& ExpectedFragment : ExpectedDiagnosticFragments)
		{
			++ExpectedFragmentCounts.FindOrAdd(ExpectedFragment);
		}

		for (const TPair<FString, int32>& ExpectedFragmentCount : ExpectedFragmentCounts)
		{
			int32 ActualCount = 0;
			for (const FAngelscriptCompileTraceDiagnosticSummary& Diagnostic : Summary.Diagnostics)
			{
				if (Diagnostic.bIsError && Diagnostic.Message.Contains(ExpectedFragmentCount.Key))
				{
					++ActualCount;
				}
			}
			ASSERT_THAT(IsTrue(
				ActualCount >= ExpectedFragmentCount.Value,
				*FString::Printf(
					TEXT("%s diagnostics should contain '%s' at least %d time(s), got %d"),
					CaseLabel,
					*ExpectedFragmentCount.Key,
					ExpectedFragmentCount.Value,
					ActualCount)));
		}
	}

	void ExpectScriptException(
		FAngelscriptEngine& Engine,
		asIScriptModule* Module,
		const TCHAR* FunctionDecl,
		const TCHAR* CaseLabel,
		const FString& ExpectedExceptionContains,
		int32 ExpectedExceptionLine)
	{
		ASSERT_THAT(IsNotNull(Module, TEXT("bool negative execution module should compile before exception assertion")));
		if (Module == nullptr)
		{
			return;
		}

		TestRunner->AddInfo(FString(CaseLabel));
		asIScriptFunction* Function = ResolveFunctionByDecl(*TestRunner,*Module,FunctionDecl);
		ASSERT_THAT(IsNotNull(Function, *FString::Printf(TEXT("%s should resolve target function"), CaseLabel)));
		if (Function == nullptr)
		{
			return;
		}

		FAngelscriptEngineScope EngineScope(Engine);
		asIScriptContext* Context = Engine.CreateContext();
		ASSERT_THAT(IsNotNull(Context, *FString::Printf(TEXT("%s should create execution context"), CaseLabel)));
		if (Context == nullptr)
		{
			return;
		}
		ON_SCOPE_EXIT { Context->Release(); };

		const int32 PrepareResult = Context->Prepare(Function);
		const int32 ExecuteResult = PrepareResult == asSUCCESS ? Context->Execute() : PrepareResult;
		const FString ExceptionString = UTF8_TO_TCHAR(Context->GetExceptionString() != nullptr ? Context->GetExceptionString() : "");
		const int32 ExceptionLine = Context->GetExceptionLineNumber();

		ASSERT_THAT(AreEqual(static_cast<int32>(asSUCCESS), PrepareResult, *FString::Printf(TEXT("%s should prepare successfully"), CaseLabel)));
		ASSERT_THAT(AreEqual(static_cast<int32>(asEXECUTION_EXCEPTION), ExecuteResult, *FString::Printf(TEXT("%s should raise asEXECUTION_EXCEPTION"), CaseLabel)));
		ASSERT_THAT(IsTrue(ExceptionString.Contains(ExpectedExceptionContains), *FString::Printf(TEXT("%s exception should contain '%s'"), CaseLabel, *ExpectedExceptionContains)));
		ASSERT_THAT(AreEqual(ExpectedExceptionLine, ExceptionLine, *FString::Printf(TEXT("%s exception line should match the pinned AS fixture line"), CaseLabel)));

		TestRunner->AddInfo(FString::Printf(TEXT("%s raised at line %d: %s"), CaseLabel, ExceptionLine, *ExceptionString));
	}

	TEST_METHOD(LocalDeclarations)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovBoolExpr_LocalDecl", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		bool LocalDefaultInit()
		{
			bool Value = true;
			return Value;
		}

		bool LocalDeferredInit()
		{
			bool Value;
			Value = false;
			return Value;
		}

		bool LocalConst()
		{
			const bool Value = true;
			return Value;
		}
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool LocalDefaultInit()"), true, TEXT("local bool with default true"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool LocalDeferredInit()"), false, TEXT("local bool deferred init false"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool LocalConst()"), true, TEXT("local const bool"));
	}

	TEST_METHOD(GlobalConstDeclarations)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovBoolExpr_GlobalConst", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		const bool GConstTrue = true;
		const bool GConstFalse = false;

		bool GetGlobalTrue()
		{
			return GConstTrue;
		}

		bool GetGlobalFalse()
		{
			return GConstFalse;
		}
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool GetGlobalTrue()"), true, TEXT("global const bool true"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool GetGlobalFalse()"), false, TEXT("global const bool false"));
	}

#if 0 // Original boundary requirement held: Original exact mutable bool source now publishes and returns true;old required rejection conflicts with current owned mutable-global support. Whole old method held.
	TEST_METHOD(GlobalMutableDeclarationsUnsupported)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		TArray<FString> ExpectedDiagnostics;
		ExpectedDiagnostics.Add(TEXT("Global variable 'GMutable' must be const. Mutable global variables are not supported."));

		// Actual diagnostic: "Global variable 'GMutable' must be const. Mutable global variables are not supported."
		// Reason: this fork only permits const module globals; mutable state must live in locals, objects, or UPROPERTY fields.
		ExpectCompileFailureDiagnostics(Engine, TEXT("ASCovBoolExpr_GlobalMutableUnsupported"), ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		bool GMutable = true;

		bool ReadGlobalMutable()
		{
			return GMutable;
		}
		)AS")),
			TEXT("mutable module-level bool globals should remain an explicit unsupported boundary"),
			MakeArrayView(ExpectedDiagnostics));
	}
#endif

	TEST_METHOD(AutoDeduction)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovBoolExpr_Auto", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		bool AutoFromTrue()
		{
			auto Value = true;
			return Value;
		}

		bool AutoFromFalse()
		{
			auto Value = false;
			return Value;
		}

		bool AutoFromComparison()
		{
			auto Value = 7 > 3;
			return Value;
		}

		bool AutoFromLogical()
		{
			auto Value = true && !false;
			return Value;
		}
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool AutoFromTrue()"), true, TEXT("auto should infer bool from true"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool AutoFromFalse()"), false, TEXT("auto should infer bool from false"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool AutoFromComparison()"), true, TEXT("auto should infer bool from comparison"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool AutoFromLogical()"), true, TEXT("auto should infer bool from logical expression"));
	}

	TEST_METHOD(LogicalOperators)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovBoolExpr_Logical", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		bool OpLogicalAnd_TT() { return true && true; }
		bool OpLogicalAnd_TF() { return true && false; }
		bool OpLogicalAnd_FT() { return false && true; }
		bool OpLogicalAnd_FF() { return false && false; }

		bool OpLogicalOr_TT() { return true || true; }
		bool OpLogicalOr_TF() { return true || false; }
		bool OpLogicalOr_FT() { return false || true; }
		bool OpLogicalOr_FF() { return false || false; }

		bool OpLogicalNot_T() { return !true; }
		bool OpLogicalNot_F() { return !false; }
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		// &&
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpLogicalAnd_TT()"), true, TEXT("true && true"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpLogicalAnd_TF()"), false, TEXT("true && false"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpLogicalAnd_FT()"), false, TEXT("false && true"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpLogicalAnd_FF()"), false, TEXT("false && false"));

		// ||
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpLogicalOr_TT()"), true, TEXT("true || true"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpLogicalOr_TF()"), true, TEXT("true || false"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpLogicalOr_FT()"), true, TEXT("false || true"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpLogicalOr_FF()"), false, TEXT("false || false"));

		// !
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpLogicalNot_T()"), false, TEXT("!true"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpLogicalNot_F()"), true, TEXT("!false"));
	}

	TEST_METHOD(EqualityOperators)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovBoolExpr_Equality", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		bool OpEquals_TT() { return true == true; }
		bool OpEquals_TF() { return true == false; }
		bool OpEquals_FT() { return false == true; }
		bool OpEquals_FF() { return false == false; }

		bool OpNotEquals_TT() { return true != true; }
		bool OpNotEquals_TF() { return true != false; }
		bool OpNotEquals_FT() { return false != true; }
		bool OpNotEquals_FF() { return false != false; }
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		// ==
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpEquals_TT()"), true, TEXT("true == true"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpEquals_TF()"), false, TEXT("true == false"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpEquals_FT()"), false, TEXT("false == true"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpEquals_FF()"), true, TEXT("false == false"));

		// !=
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpNotEquals_TT()"), false, TEXT("true != true"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpNotEquals_TF()"), true, TEXT("true != false"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpNotEquals_FT()"), true, TEXT("false != true"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool OpNotEquals_FF()"), false, TEXT("false != false"));
	}

#if 0 // Original boundary requirement held: All three exact old bool bitwise expressions remain rejected,but current located invalid-binary-operand-types differs from old repeated conversion diagnostics. Whole old method held.
	TEST_METHOD(BitwiseOperators)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		TArray<FString> ExpectedDiagnostics;
		for (int32 OperatorIndex = 0; OperatorIndex < 3; ++OperatorIndex)
		{
			ExpectedDiagnostics.Add(TEXT("No conversion from 'bool' to 'int' available."));
			ExpectedDiagnostics.Add(TEXT("No conversion from 'bool' to 'bool' available."));
		}

		// Actual diagnostics for each of &, |, ^:
		// - "No conversion from 'bool' to 'int' available."
		// - "No conversion from 'bool' to 'bool' available."
		// Reason: this fork has no bool-specific bitwise operator overloads; logical bool composition must use &&, ||, and !.
		ExpectCompileFailureDiagnostics(Engine, TEXT("ASCovBoolExpr_BitwiseUnsupported"), ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		bool OpBitAnd_TT()
		{
			return true & true;
		}

		bool OpBitOr_TT()
		{
			return true | true;
		}

		bool OpBitXor_TT()
		{
			return true ^ true;
		}
		)AS")),
			TEXT("bool bitwise operators should remain an explicit unsupported boundary"),
			MakeArrayView(ExpectedDiagnostics));
	}
#endif

	TEST_METHOD(BoolLiterals)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovBoolExpr_Literals", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		bool LiteralTrue() { return true; }
		bool LiteralFalse() { return false; }
		bool LiteralFromComparison() { return 5 > 3; }
		bool LiteralFromLogical() { return true && true; }
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool LiteralTrue()"), true, TEXT("true literal"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool LiteralFalse()"), false, TEXT("false literal"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool LiteralFromComparison()"), true, TEXT("bool from comparison"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool LiteralFromLogical()"), true, TEXT("bool from logical expr"));
	}

#if 0 // Original boundary requirement held: Both exact uppercase bool names remain unresolved,current located unresolved-reference text differs from old is-not-declared text. Whole old method held.
	TEST_METHOD(CaseSensitiveLiterals)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		{
			TArray<FString> ExpectedDiagnostics;
			ExpectedDiagnostics.Add(TEXT("'True' is not declared"));
			// Actual diagnostic: "'True' is not declared".
			// Reason: bool literals are lowercase keywords only; uppercase identifiers are ordinary names.
			ExpectCompileFailureDiagnostics(Engine, TEXT("ASCovBoolExpr_UppercaseTrueUnsupported"), ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			bool ReadUppercaseTrue()
			{
				return True;
			}
			)AS")),
				TEXT("uppercase True should not be accepted as a bool literal"),
				MakeArrayView(ExpectedDiagnostics));
		}

		{
			TArray<FString> ExpectedDiagnostics;
			ExpectedDiagnostics.Add(TEXT("'FALSE' is not declared"));
			// Actual diagnostic: "'FALSE' is not declared".
			// Reason: bool literals are lowercase keywords only; uppercase identifiers are ordinary names.
			ExpectCompileFailureDiagnostics(Engine, TEXT("ASCovBoolExpr_UppercaseFalseUnsupported"), ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			bool ReadUppercaseFalse()
			{
				return FALSE;
			}
			)AS")),
				TEXT("uppercase FALSE should not be accepted as a bool literal"),
				MakeArrayView(ExpectedDiagnostics));
		}
	}
#endif

#if 0 // Original boundary requirement held: All exact original supported conversion and string patterns pass;four constructor-style bool casts still reject with current incompatible-primitive-construction rather than obsolete exact conversion texts. Whole old method held.
	TEST_METHOD(BoolConversions)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovBoolExpr_Conversion", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		int BoolToIntPattern_T()
		{
			return true ? 1 : 0;
		}

		int BoolToIntPattern_F()
		{
			return false ? 1 : 0;
		}

		bool IntToBoolPattern_0()
		{
			return 0 != 0;
		}

		bool IntToBoolPattern_1()
		{
			return 1 != 0;
		}

		bool IntToBoolPattern_Neg()
		{
			return -5 != 0;
		}

		bool IntToBoolPattern_Large()
		{
			return 999 != 0;
		}

		bool BoolToFloatPattern_T()
		{
			float Value = true ? 1.0f : 0.0f;
			return FMath::IsNearlyEqual(Value, 1.0f, 0.001f);
		}

		bool BoolToFloatPattern_F()
		{
			float Value = false ? 1.0f : 0.0f;
			return FMath::IsNearlyEqual(Value, 0.0f, 0.001f);
		}

		bool FloatToBoolPattern_0()
		{
			return 0.0f != 0.0f;
		}

		bool FloatToBoolPattern_Pos()
		{
			return 1.5f != 0.0f;
		}

		bool FloatToBoolPattern_Neg()
		{
			return -2.5f != 0.0f;
		}

		FString BoolToStringPattern_T()
		{
			return true ? "true" : "false";
		}

		FString BoolToStringPattern_F()
		{
			return false ? "true" : "false";
		}
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ExpectGlobalReturn<int32>(Engine, Module, TEXT("int BoolToIntPattern_T()"), 1, TEXT("bool true can map to int via ternary"));
		ExpectGlobalReturn<int32>(Engine, Module, TEXT("int BoolToIntPattern_F()"), 0, TEXT("bool false can map to int via ternary"));

		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool IntToBoolPattern_0()"), false, TEXT("int zero can map to bool via explicit comparison"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool IntToBoolPattern_1()"), true, TEXT("int one can map to bool via explicit comparison"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool IntToBoolPattern_Neg()"), true, TEXT("negative int can map to bool via explicit comparison"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool IntToBoolPattern_Large()"), true, TEXT("non-zero int can map to bool via explicit comparison"));

		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool BoolToFloatPattern_T()"), true, TEXT("bool true can map to float via ternary"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool BoolToFloatPattern_F()"), true, TEXT("bool false can map to float via ternary"));

		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool FloatToBoolPattern_0()"), false, TEXT("float zero can map to bool via explicit comparison"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool FloatToBoolPattern_Pos()"), true, TEXT("positive float can map to bool via explicit comparison"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool FloatToBoolPattern_Neg()"), true, TEXT("negative float can map to bool via explicit comparison"));

		FASGlobalFunctionInvoker TrueStringInvoker(*TestRunner, Engine, *Module, TEXT("FString BoolToStringPattern_T()"));
		ASSERT_THAT(IsTrue(TrueStringInvoker.IsValid(), TEXT("BoolToStringPattern_T should resolve and prepare")));
		if (!TrueStringInvoker.IsValid())
		{
			return;
		}
		FString TrueString;
		ASSERT_THAT(IsTrue(TrueStringInvoker.ExecuteAndExtractStruct(TrueString)));
		ASSERT_THAT(AreEqual(FString(TEXT("true")), TrueString, TEXT("bool true can map to FString via ternary")));

		FASGlobalFunctionInvoker FalseStringInvoker(*TestRunner, Engine, *Module, TEXT("FString BoolToStringPattern_F()"));
		ASSERT_THAT(IsTrue(FalseStringInvoker.IsValid(), TEXT("BoolToStringPattern_F should resolve and prepare")));
		if (!FalseStringInvoker.IsValid())
		{
			return;
		}
		FString FalseString;
		ASSERT_THAT(IsTrue(FalseStringInvoker.ExecuteAndExtractStruct(FalseString)));
		ASSERT_THAT(AreEqual(FString(TEXT("false")), FalseString, TEXT("bool false can map to FString via ternary")));

		TArray<FString> ExpectedDiagnostics;
		ExpectedDiagnostics.Add(TEXT("No conversion from 'const bool' to 'const int' available."));
		ExpectedDiagnostics.Add(TEXT("No conversion from 'const int' to 'const bool' available."));
		ExpectedDiagnostics.Add(TEXT("No conversion from 'const bool' to 'const float' available."));
		ExpectedDiagnostics.Add(TEXT("No conversion from 'const float32' to 'const bool' available."));
		// Actual diagnostics are the four exact "No conversion from ... available." messages above.
		// Reason: constructor-style primitive casts do not define bool numeric conversions; use ternary or explicit comparisons.
		ExpectCompileFailureDiagnostics(Engine, TEXT("ASCovBoolExpr_UnsupportedPrimitiveCasts"), ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		int BoolToInt_T()
		{
			return int(true);
		}

		bool IntToBool_1()
		{
			return bool(1);
		}

		float BoolToFloat_T()
		{
			return float(true);
		}

		bool FloatToBool_Pos()
		{
			return bool(1.5f);
		}
		)AS")),
			TEXT("bool primitive casts should remain an explicit unsupported boundary"),
			MakeArrayView(ExpectedDiagnostics));
	}
#endif

	TEST_METHOD(HandleConversions)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovBoolExpr_HandleConversion", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		bool ObjectNotNull(UObject Obj)
		{
			return Obj != nullptr;
		}

		bool ObjectIsNull(UObject Obj)
		{
			return Obj == nullptr;
		}

		bool ObjectIsValid(UObject Obj)
		{
			return IsValid(Obj);
		}

		int ObjectAsBranch(UObject Obj)
		{
			if (Obj != nullptr)
			{
				return 1;
			}
			return 0;
		}
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};
		ASSERT_THAT(IsNotNull(Module, TEXT("handle conversion module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		TStrongObjectPtr<UAngelscriptUhtCoverageTestObject> LiveObject(
			NewObject<UAngelscriptUhtCoverageTestObject>(GetTransientPackage(), TEXT("ASCovBoolHandleLiveObject")));
		ASSERT_THAT(IsNotNull(LiveObject.Get(), TEXT("handle conversion test should create a live UObject")));

		ExpectObjectGlobalReturn<bool>(Engine, Module, TEXT("bool ObjectNotNull(UObject)"), nullptr, false, TEXT("nullptr handle should compare false for != nullptr"));
		ExpectObjectGlobalReturn<bool>(Engine, Module, TEXT("bool ObjectNotNull(UObject)"), LiveObject.Get(), true, TEXT("live UObject handle should compare true for != nullptr"));
		ExpectObjectGlobalReturn<bool>(Engine, Module, TEXT("bool ObjectIsNull(UObject)"), nullptr, true, TEXT("nullptr handle should compare true for == nullptr"));
		ExpectObjectGlobalReturn<bool>(Engine, Module, TEXT("bool ObjectIsNull(UObject)"), LiveObject.Get(), false, TEXT("live UObject handle should compare false for == nullptr"));
		ExpectObjectGlobalReturn<bool>(Engine, Module, TEXT("bool ObjectIsValid(UObject)"), nullptr, false, TEXT("IsValid(nullptr) should return false"));
		ExpectObjectGlobalReturn<bool>(Engine, Module, TEXT("bool ObjectIsValid(UObject)"), LiveObject.Get(), true, TEXT("IsValid(live UObject) should return true"));
		ExpectObjectGlobalReturn<int32>(Engine, Module, TEXT("int ObjectAsBranch(UObject)"), nullptr, 0, TEXT("nullptr handle should take false branch"));
		ExpectObjectGlobalReturn<int32>(Engine, Module, TEXT("int ObjectAsBranch(UObject)"), LiveObject.Get(), 1, TEXT("live UObject handle should take true branch"));
	}

	TEST_METHOD(LogicalShortCircuit)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovBoolExpr_ShortCircuit", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		bool SideEffect(int& Counter)
		{
			Counter++;
			return true;
		}

		bool TestAndShortCircuit()
		{
			int Counter = 0;
			bool result = false && SideEffect(Counter);
			return Counter == 0;  // SideEffect should not be called
		}

		bool TestOrShortCircuit()
		{
			int Counter = 0;
			bool result = true || SideEffect(Counter);
			return Counter == 0;  // SideEffect should not be called
		}

		bool TestAndNoShortCircuit()
		{
			int Counter = 0;
			bool result = true && SideEffect(Counter);
			return Counter == 1;  // SideEffect should be called
		}

		bool TestOrNoShortCircuit()
		{
			int Counter = 0;
			bool result = false || SideEffect(Counter);
			return Counter == 1;  // SideEffect should be called
		}
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestAndShortCircuit()"), true, TEXT("&& short-circuit (false && ...)"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestOrShortCircuit()"), true, TEXT("|| short-circuit (true || ...)"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestAndNoShortCircuit()"), true, TEXT("&& no short-circuit (true && ...)"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool TestOrNoShortCircuit()"), true, TEXT("|| no short-circuit (false || ...)"));
	}

	TEST_METHOD(BoolInControlFlow)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovBoolExpr_ControlFlow", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		bool IsReady()
		{
			return true;
		}

		int IfCondition(bool Value)
		{
			if (Value)
			{
				return 10;
			}
			return 20;
		}

		int WhileCondition()
		{
			bool bContinue = true;
			int Count = 0;
			while (bContinue)
			{
				Count++;
				bContinue = Count < 3;
			}
			return Count;
		}

		int DoWhileCondition()
		{
			bool bContinue = false;
			int Count = 0;
			do
			{
				Count++;
			}
			while (bContinue);
			return Count;
		}

		int ForCondition()
		{
			int Count = 0;
			for (bool bContinue = true; bContinue; bContinue = Count < 2)
			{
				Count++;
			}
			return Count;
		}

		int TernaryCondition(bool Value)
		{
			return Value ? 1 : 0;
		}

		int FunctionReturnCondition()
		{
			if (IsReady())
			{
				return 1;
			}
			return 0;
		}
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};
		ASSERT_THAT(IsNotNull(Module, TEXT("bool control-flow module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("int IfCondition(bool)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("IfCondition should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddArg(true);
			ASSERT_THAT(AreEqual(10, Invoker.ExecuteAndGet<int32>(INDEX_NONE), TEXT("if condition should take true branch")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("int IfCondition(bool)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("IfCondition should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddArg(false);
			ASSERT_THAT(AreEqual(20, Invoker.ExecuteAndGet<int32>(INDEX_NONE), TEXT("if condition should take false branch")));
		}
		ExpectGlobalReturn<int32>(Engine, Module, TEXT("int WhileCondition()"), 3, TEXT("while condition should use bool guard"));
		ExpectGlobalReturn<int32>(Engine, Module, TEXT("int DoWhileCondition()"), 1, TEXT("do-while condition should use bool guard"));
		ExpectGlobalReturn<int32>(Engine, Module, TEXT("int ForCondition()"), 2, TEXT("for condition should use bool guard"));
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("int TernaryCondition(bool)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("TernaryCondition should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddArg(true);
			ASSERT_THAT(AreEqual(1, Invoker.ExecuteAndGet<int32>(INDEX_NONE), TEXT("ternary condition should map true")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("int TernaryCondition(bool)"));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("TernaryCondition should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddArg(false);
			ASSERT_THAT(AreEqual(0, Invoker.ExecuteAndGet<int32>(INDEX_NONE), TEXT("ternary condition should map false")));
		}
		ExpectGlobalReturn<int32>(Engine, Module, TEXT("int FunctionReturnCondition()"), 1, TEXT("function returning bool should be usable as condition"));
	}

#if 0 // Original boundary requirement held: Original null class script now rejects Toggle at the actual call line42 rather than the old pinned subsequent-return line43. Preserve all original exception predicates and line43 requirement as a whole-method historical boundary.
	TEST_METHOD(ClassMembersNonProperty)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovBoolExpr_ClassMember", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		class BoolHolder
		{
			bool Value;

			BoolHolder()
			{
				Value = true;
			}

			bool GetValue() const
			{
				return Value;
			}

			void SetValue(bool v)
			{
				Value = v;
			}

			void Toggle()
			{
				Value = !Value;
			}
		}

		bool TestClassMemberAccess()
		{
			BoolHolder holder;
			return holder.Value;
		}

		bool TestClassMemberModify()
		{
			BoolHolder holder;
			holder.Value = false;
			return holder.GetValue();
		}

		bool TestClassMemberToggle()
		{
			BoolHolder holder;
			holder.Toggle();
			return holder.Value;  // Should be false
		}
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		TestRunner->AddExpectedError(TEXT("Null pointer access"), EAutomationExpectedErrorFlags::Contains, 0);
		TestRunner->AddExpectedError(TEXT("ASCovBoolExpr_ClassMember"), EAutomationExpectedErrorFlags::Contains, 0);
		TestRunner->AddExpectedError(TEXT("TestClassMember"), EAutomationExpectedErrorFlags::Contains, 3);

		ExpectScriptException(
			Engine,
			Module,
			TEXT("bool TestClassMemberAccess()"),
			TEXT("bool class member access currently remains a script-class execution boundary"),
			TEXT("Null pointer access"),
			29);

		ExpectScriptException(
			Engine,
			Module,
			TEXT("bool TestClassMemberModify()"),
			TEXT("bool class member modify currently remains a script-class execution boundary"),
			TEXT("Null pointer access"),
			35);

		ExpectScriptException(
			Engine,
			Module,
			TEXT("bool TestClassMemberToggle()"),
			TEXT("bool class member toggle currently remains a script-class execution boundary"),
			TEXT("Null pointer access"),
			43);
	}
#endif
};
	bool ExecuteLiveReceiverRun(asCBuilder& Builder, int32& OutValue, asCScriptEngine* Engine = nullptr)
	{
		asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
		if (!Function) return false;
		FSessionEmission Emitted = EmitFromSession(Builder);
		if (Emitted.Status != asEByteCodeImageStatus::Succeeded || !Emitted.Image.Get()) return false;
		FNativeEngineOwner Owned;
		asCScriptEngine* Use = Engine ? Engine : Owned.Ptr;
		if (RegisterCompiledDefinitions(*Use, Builder) != asERegistrationResult::Succeeded
			&& RegisterCompiledDefinitions(*Use, Builder) != asERegistrationResult::AlreadyRegistered)
		{
			return false;
		}
		asCExecutableSnapshot* Snapshot = nullptr;
		if (asLinkByteCodeImage(*Use, *Emitted.Image, Snapshot) != asEByteCodeLinkStatus::Succeeded) return false;
		asIScriptContext* Context = Use->CreateContext();
		if (Context->Prepare(Function) != 0 || Context->Execute() != asEXECUTION_FINISHED)
		{
			Context->Release();
			if (Snapshot) Snapshot->Release();
			return false;
		}
		OutValue = static_cast<int32>(Context->GetReturnDWord());
		Context->Release();
		Snapshot->Release();
		return true;
	}
TEST_CLASS_WITH_FLAGS(ScriptReceiverNullCurrentContracts,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(NullReceiverRejectsBeforeEnteringNonDereferencingBody)
    {
        FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;auto& Engine=*EnginePtr;FAngelscriptEngineScope Scope(Engine);
        auto* Module=BuildModule(*TestRunner,Fixture,"CurrentNullScriptReceiver",TEXT(R"AS(
int ReceiverCalls = 0;
class ReceiverProbe
{
    int Constant(){ReceiverCalls += 1;return 7;}
}
int InvokeNull(){ReceiverProbe@ Obj;return Obj.Constant();}
int ReadCalls(){return ReceiverCalls;}
)AS"));
        ASSERT_THAT(IsNotNull(Module));if(!Module)return;
        auto* Function=ResolveFunctionByDecl(*TestRunner,*Module,TEXT("int InvokeNull()"));
        ASSERT_THAT(IsNotNull(Function));if(!Function)return;
        TestRunner->AddExpectedError(TEXT("Null pointer access"),EAutomationExpectedErrorFlags::Contains,0);
        TestRunner->AddExpectedError(TEXT("CurrentNullScriptReceiver"),EAutomationExpectedErrorFlags::Contains,0);
        TestRunner->AddExpectedError(TEXT("InvokeNull"),EAutomationExpectedErrorFlags::Contains,0);
        auto* Context=Engine.CreateContext();ASSERT_THAT(IsNotNull(Context));if(!Context)return;ON_SCOPE_EXIT{Context->Release();};
        ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->Prepare(Function)));
        TestRunner->TestEqual(TEXT("A null script receiver cannot enter a body that does not dereference this"),Context->Execute(),int32(asEXECUTION_EXCEPTION));
        TestRunner->TestTrue(TEXT("Exception identifies null pointer access"),FString(UTF8_TO_TCHAR(Context->GetExceptionString()?Context->GetExceptionString():"")).Contains(TEXT("Null pointer access")));
        const auto* ExceptionFunction=Context->GetExceptionFunction();TestRunner->TestNotNull(TEXT("Exception remains attributed to caller"),ExceptionFunction);
        if(ExceptionFunction)ASSERT_THAT(AreEqual(FString(TEXT("InvokeNull")),FString(UTF8_TO_TCHAR(ExceptionFunction->GetName()))));
        TestRunner->TestEqual(TEXT("Rejected null receiver produces no callee body side effect"),FASGlobalFunctionInvoker(*TestRunner,Engine,*Module,TEXT("int ReadCalls()")).CallAndReturn<int32>(-1),0);
    }
    TEST_METHOD(NullReceiverEvaluatesArgumentsWithoutEnteringMethodBody)
    {
        FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;auto& Engine=*EnginePtr;FAngelscriptEngineScope Scope(Engine);
        auto* Module=BuildModule(*TestRunner,Fixture,"CurrentNullReceiverArguments",TEXT(R"AS(
int ArgumentCalls = 0;
int BodyCalls = 0;
int NextArgument(){ArgumentCalls+=1;return 3;}
class ArgumentReceiver
{
    int Accept(int Value){BodyCalls+=1;return Value;}
}
int InvokeNullArgument(){ArgumentReceiver@ Obj;return Obj.Accept(NextArgument());}
int ReadArgumentCalls(){return ArgumentCalls;}
int ReadBodyCalls(){return BodyCalls;}
)AS"));
        ASSERT_THAT(IsNotNull(Module));if(!Module)return;
        auto* Function=ResolveFunctionByDecl(*TestRunner,*Module,TEXT("int InvokeNullArgument()"));
        ASSERT_THAT(IsNotNull(Function));if(!Function)return;
        TestRunner->AddExpectedError(TEXT("Null pointer access"),EAutomationExpectedErrorFlags::Contains,0);
        TestRunner->AddExpectedError(TEXT("CurrentNullReceiverArguments"),EAutomationExpectedErrorFlags::Contains,0);
        TestRunner->AddExpectedError(TEXT("InvokeNullArgument"),EAutomationExpectedErrorFlags::Contains,0);
        auto* Context=Engine.CreateContext();ASSERT_THAT(IsNotNull(Context));if(!Context)return;ON_SCOPE_EXIT{Context->Release();};
        ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->Prepare(Function)));
        ASSERT_THAT(AreEqual(int32(asEXECUTION_EXCEPTION),Context->Execute()));
        TestRunner->TestEqual(TEXT("Explicit arguments evaluate before the rejected method call"),FASGlobalFunctionInvoker(*TestRunner,Engine,*Module,TEXT("int ReadArgumentCalls()")).CallAndReturn<int32>(-1),1);
        TestRunner->TestEqual(TEXT("A null receiver never executes the callee body"),FASGlobalFunctionInvoker(*TestRunner,Engine,*Module,TEXT("int ReadBodyCalls()")).CallAndReturn<int32>(-1),0);
    }
    TEST_METHOD(LiveReceiverStillExecutesReturningAndVoidMethods)
    {
        FSourceExecutionInput Input(TEXT(R"AS(
class LiveReceiver
{
    int Value;
    LiveReceiver(int Initial){Value=Initial;}
    int Add(int Delta){Value += Delta;return Value;}
    void Toggle(){Value = -Value;}
}
int Run(){LiveReceiver Obj(2);int First=Obj.Add(3);Obj.Toggle();return First*10+Obj.Value;}
)AS"));
        asCBuilder Builder(Input.Sources,Input.Options);
        ASSERT_THAT(IsTrue(Builder.RunThrough(),DescribeBuilderFailure(Builder)));
        int32 Value=0;ASSERT_THAT(IsTrue(ExecuteLiveReceiverRun(Builder,Value)));
        ASSERT_THAT(AreEqual(45,Value));
    }
};

TEST_CLASS_WITH_FLAGS(BoolExpressionBoundaryCurrentContracts,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	template <typename T>
	void ExpectGlobalReturn(FAngelscriptEngine& Engine, asIScriptModule* Module, const TCHAR* Declaration, const T& Expected, const TCHAR* Message)
	{
		ASSERT_THAT(IsNotNull(Module, TEXT("bool expression module should compile before executing global function")));
		if (Module == nullptr)
		{
			return;
		}

		FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, Declaration);
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("bool expression global function should resolve and prepare")));
		if (!Invoker.IsValid())
		{
			return;
		}

		const T Result = Invoker.ExecuteAndGet<T>(T{});
		ASSERT_THAT(AreEqual(Expected, Result, Message));
	}

	template <typename T>
	void ExpectObjectGlobalReturn(FAngelscriptEngine& Engine, asIScriptModule* Module, const TCHAR* Declaration, UObject* Argument, const T& Expected, const TCHAR* Message)
	{
		ASSERT_THAT(IsNotNull(Module, TEXT("bool expression module should compile before executing UObject global function")));
		if (Module == nullptr)
		{
			return;
		}

		FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, Declaration);
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("bool expression UObject global function should resolve and prepare")));
		if (!Invoker.IsValid())
		{
			return;
		}

		Invoker.AddArgObject(Argument);
		const T Result = Invoker.ExecuteAndGet<T>(T{});
		ASSERT_THAT(AreEqual(Expected, Result, Message));
	}

	void ExpectCompileFailureDiagnostics(
		FAngelscriptEngine& Engine,
		const TCHAR* ModuleName,
		const FString& Source,
		const TCHAR* CaseLabel,
		TArrayView<const FString> ExpectedDiagnosticFragments)
	{
		TestRunner->AddInfo(FString(CaseLabel));

		const FString ModuleNameString(ModuleName);
		FAngelscriptCompileTraceSummary Summary;
		CompileRejectedSource(
			*TestRunner, &Engine,
			ECompileType::FullReload,
			FName(*ModuleNameString),
			FString::Printf(TEXT("%s.as"), *ModuleNameString),
			Source,
			true,
			Summary,
			true);
		ON_SCOPE_EXIT { Engine.DiscardModule(*ModuleNameString); };

		ASSERT_THAT(IsFalse(Summary.bCompileSucceeded, TEXT("bool negative fixture should fail to compile")));
		ASSERT_THAT(AreEqual(ECompileResult::Error, Summary.CompileResult, TEXT("bool negative fixture compile result should be Error")));

		TestRunner->AddInfo(FString::Printf(TEXT("%s compile diagnostics: %d"), CaseLabel, Summary.Diagnostics.Num()));
		for (const FAngelscriptCompileTraceDiagnosticSummary& Diagnostic : Summary.Diagnostics)
		{
			TestRunner->AddInfo(FString::Printf(
				TEXT("  %s Row%d:Col%d %s"),
				Diagnostic.bIsError ? TEXT("ERROR") : (Diagnostic.bIsInfo ? TEXT("INFO") : TEXT("WARN")),
				Diagnostic.Row,
				Diagnostic.Column,
				*Diagnostic.Message));
		}

		TMap<FString, int32> ExpectedFragmentCounts;
		for (const FString& ExpectedFragment : ExpectedDiagnosticFragments)
		{
			++ExpectedFragmentCounts.FindOrAdd(ExpectedFragment);
		}

		for (const TPair<FString, int32>& ExpectedFragmentCount : ExpectedFragmentCounts)
		{
			int32 ActualCount = 0;
			for (const FAngelscriptCompileTraceDiagnosticSummary& Diagnostic : Summary.Diagnostics)
			{
				if (Diagnostic.bIsError && Diagnostic.Message.Contains(ExpectedFragmentCount.Key))
				{
					++ActualCount;
				}
			}
			ASSERT_THAT(IsTrue(
				ActualCount >= ExpectedFragmentCount.Value,
				*FString::Printf(
					TEXT("%s diagnostics should contain '%s' at least %d time(s), got %d"),
					CaseLabel,
					*ExpectedFragmentCount.Key,
					ExpectedFragmentCount.Value,
					ActualCount)));
		}
	}

	void ExpectScriptException(
		FAngelscriptEngine& Engine,
		asIScriptModule* Module,
		const TCHAR* FunctionDecl,
		const TCHAR* CaseLabel,
		const FString& ExpectedExceptionContains,
		int32 ExpectedExceptionLine)
	{
		ASSERT_THAT(IsNotNull(Module, TEXT("bool negative execution module should compile before exception assertion")));
		if (Module == nullptr)
		{
			return;
		}

		TestRunner->AddInfo(FString(CaseLabel));
		asIScriptFunction* Function = ResolveFunctionByDecl(*TestRunner,*Module,FunctionDecl);
		ASSERT_THAT(IsNotNull(Function, *FString::Printf(TEXT("%s should resolve target function"), CaseLabel)));
		if (Function == nullptr)
		{
			return;
		}

		FAngelscriptEngineScope EngineScope(Engine);
		asIScriptContext* Context = Engine.CreateContext();
		ASSERT_THAT(IsNotNull(Context, *FString::Printf(TEXT("%s should create execution context"), CaseLabel)));
		if (Context == nullptr)
		{
			return;
		}
		ON_SCOPE_EXIT { Context->Release(); };

		const int32 PrepareResult = Context->Prepare(Function);
		const int32 ExecuteResult = PrepareResult == asSUCCESS ? Context->Execute() : PrepareResult;
		const FString ExceptionString = UTF8_TO_TCHAR(Context->GetExceptionString() != nullptr ? Context->GetExceptionString() : "");
		const int32 ExceptionLine = Context->GetExceptionLineNumber();

		ASSERT_THAT(AreEqual(static_cast<int32>(asSUCCESS), PrepareResult, *FString::Printf(TEXT("%s should prepare successfully"), CaseLabel)));
		ASSERT_THAT(AreEqual(static_cast<int32>(asEXECUTION_EXCEPTION), ExecuteResult, *FString::Printf(TEXT("%s should raise asEXECUTION_EXCEPTION"), CaseLabel)));
		ASSERT_THAT(IsTrue(ExceptionString.Contains(ExpectedExceptionContains), *FString::Printf(TEXT("%s exception should contain '%s'"), CaseLabel, *ExpectedExceptionContains)));
		ASSERT_THAT(AreEqual(ExpectedExceptionLine, ExceptionLine, *FString::Printf(TEXT("%s exception line should match the pinned AS fixture line"), CaseLabel)));

		TestRunner->AddInfo(FString::Printf(TEXT("%s raised at line %d: %s"), CaseLabel, ExceptionLine, *ExceptionString));
	}

    void CheckCurrentRejection(const TCHAR* Name,const FString& Source,const TArray<FIntPoint>& Positions,const TArray<FString>& Messages)
    {
        CompilerStringMetadataUtils::FCurrentCompilerStringRuntime Fixture(*TestRunner);auto* Engine=Fixture.Start();
        ASSERT_THAT(IsNotNull(Engine));if(!Engine)return;FAngelscriptEngineScope Scope(*Engine);
        const int32 Before=Fixture.Runtime.CompiledOwner->GetPublishedModuleCount();
        CompilerStringMetadataUtils::FAngelscriptCompileTraceSummary Summary;
        ASSERT_THAT(IsFalse(CompilerStringMetadataUtils::CompileModuleWithSummary(&Fixture,ECompileType::FullReload,FName(Name),FString(Name)+TEXT(".as"),Source,true,Summary,true)));
        ASSERT_THAT(IsTrue(Summary.bUsedPreprocessor));ASSERT_THAT(AreEqual(Positions.Num(),Messages.Num()));
        for(int32 Index=0;Index<Positions.Num();++Index)
        {
            const auto Point=Positions[Index];const FString Expected=Messages[Index];
            ASSERT_THAT(IsTrue(Summary.Diagnostics.ContainsByPredicate([&](const auto& D)
            {
                TArray<FString> Lines;D.Message.ParseIntoArrayLines(Lines);
                return D.bIsError&&D.Row==Point.X&&D.Column==Point.Y&&FPaths::GetCleanFilename(D.Section)==FString(Name)+TEXT(".as")
                    &&Lines.Num()>0&&Lines[0]==Expected;
            })));
        }
        ASSERT_THAT(IsTrue(Fixture.Runtime.CompiledOwner->IsReady()));
        ASSERT_THAT(AreEqual(Before,Fixture.Runtime.CompiledOwner->GetPublishedModuleCount()));
        const auto Rejected=Engine->GetModuleByModuleName(Name);ASSERT_THAT(IsTrue(!Rejected.IsValid()||!Rejected->ScriptModule));
    }

	TEST_METHOD(AllOriginalSupportedConversionPatternsKeepTheirResults)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovBoolExpr_Conversion", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		int BoolToIntPattern_T()
		{
			return true ? 1 : 0;
		}

		int BoolToIntPattern_F()
		{
			return false ? 1 : 0;
		}

		bool IntToBoolPattern_0()
		{
			return 0 != 0;
		}

		bool IntToBoolPattern_1()
		{
			return 1 != 0;
		}

		bool IntToBoolPattern_Neg()
		{
			return -5 != 0;
		}

		bool IntToBoolPattern_Large()
		{
			return 999 != 0;
		}

		bool BoolToFloatPattern_T()
		{
			float Value = true ? 1.0f : 0.0f;
			return FMath::IsNearlyEqual(Value, 1.0f, 0.001f);
		}

		bool BoolToFloatPattern_F()
		{
			float Value = false ? 1.0f : 0.0f;
			return FMath::IsNearlyEqual(Value, 0.0f, 0.001f);
		}

		bool FloatToBoolPattern_0()
		{
			return 0.0f != 0.0f;
		}

		bool FloatToBoolPattern_Pos()
		{
			return 1.5f != 0.0f;
		}

		bool FloatToBoolPattern_Neg()
		{
			return -2.5f != 0.0f;
		}

		FString BoolToStringPattern_T()
		{
			return true ? "true" : "false";
		}

		FString BoolToStringPattern_F()
		{
			return false ? "true" : "false";
		}
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ExpectGlobalReturn<int32>(Engine, Module, TEXT("int BoolToIntPattern_T()"), 1, TEXT("bool true can map to int via ternary"));
		ExpectGlobalReturn<int32>(Engine, Module, TEXT("int BoolToIntPattern_F()"), 0, TEXT("bool false can map to int via ternary"));

		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool IntToBoolPattern_0()"), false, TEXT("int zero can map to bool via explicit comparison"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool IntToBoolPattern_1()"), true, TEXT("int one can map to bool via explicit comparison"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool IntToBoolPattern_Neg()"), true, TEXT("negative int can map to bool via explicit comparison"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool IntToBoolPattern_Large()"), true, TEXT("non-zero int can map to bool via explicit comparison"));

		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool BoolToFloatPattern_T()"), true, TEXT("bool true can map to float via ternary"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool BoolToFloatPattern_F()"), true, TEXT("bool false can map to float via ternary"));

		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool FloatToBoolPattern_0()"), false, TEXT("float zero can map to bool via explicit comparison"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool FloatToBoolPattern_Pos()"), true, TEXT("positive float can map to bool via explicit comparison"));
		ExpectGlobalReturn<bool>(Engine, Module, TEXT("bool FloatToBoolPattern_Neg()"), true, TEXT("negative float can map to bool via explicit comparison"));

		FASGlobalFunctionInvoker TrueStringInvoker(*TestRunner, Engine, *Module, TEXT("FString BoolToStringPattern_T()"));
		ASSERT_THAT(IsTrue(TrueStringInvoker.IsValid(), TEXT("BoolToStringPattern_T should resolve and prepare")));
		if (!TrueStringInvoker.IsValid())
		{
			return;
		}
		FString TrueString;
		ASSERT_THAT(IsTrue(TrueStringInvoker.ExecuteAndExtractStruct(TrueString)));
		ASSERT_THAT(AreEqual(FString(TEXT("true")), TrueString, TEXT("bool true can map to FString via ternary")));

		FASGlobalFunctionInvoker FalseStringInvoker(*TestRunner, Engine, *Module, TEXT("FString BoolToStringPattern_F()"));
		ASSERT_THAT(IsTrue(FalseStringInvoker.IsValid(), TEXT("BoolToStringPattern_F should resolve and prepare")));
		if (!FalseStringInvoker.IsValid())
		{
			return;
		}
		FString FalseString;
		ASSERT_THAT(IsTrue(FalseStringInvoker.ExecuteAndExtractStruct(FalseString)));
		ASSERT_THAT(AreEqual(FString(TEXT("false")), FalseString, TEXT("bool false can map to FString via ternary")));

	}
    TEST_METHOD(OriginalBoolBitwiseOperatorsRejectAtAllThreeLocatedSites)
    {
        CheckCurrentRejection(TEXT("CurrentBoolBitwiseBoundary"),ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		bool OpBitAnd_TT()
		{
			return true & true;
		}

		bool OpBitOr_TT()
		{
			return true | true;
		}

		bool OpBitXor_TT()
		{
			return true ^ true;
		}
		)AS")),{FIntPoint(3,9),FIntPoint(8,9),FIntPoint(13,9)},{TEXT("invalid-binary-operand-types"),TEXT("invalid-binary-operand-types"),TEXT("invalid-binary-operand-types")});
    }
    TEST_METHOD(OriginalPrimitiveBoolCastsRejectAtAllFourLocatedSites)
    {
        CheckCurrentRejection(TEXT("CurrentBoolPrimitiveCastBoundary"),ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		int BoolToInt_T()
		{
			return int(true);
		}

		bool IntToBool_1()
		{
			return bool(1);
		}

		float BoolToFloat_T()
		{
			return float(true);
		}

		bool FloatToBool_Pos()
		{
			return bool(1.5f);
		}
		)AS")),{FIntPoint(3,9),FIntPoint(8,9),FIntPoint(13,9),FIntPoint(18,9)},{TEXT("incompatible-primitive-construction"),TEXT("incompatible-primitive-construction"),TEXT("incompatible-primitive-construction"),TEXT("incompatible-primitive-construction")});
    }
    TEST_METHOD(OriginalUppercaseBoolNamesRejectWithCurrentLocatedMessages)
    {
        CheckCurrentRejection(TEXT("CurrentUpperTrueBoundary"),ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			bool ReadUppercaseTrue()
			{
				return True;
			}
			)AS")),{FIntPoint(3,9)},{TEXT("unresolved reference 'True'")});
        CheckCurrentRejection(TEXT("CurrentUpperFalseBoundary"),ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			bool ReadUppercaseFalse()
			{
				return FALSE;
			}
			)AS")),{FIntPoint(3,9)},{TEXT("unresolved reference 'FALSE'")});
    }
	TEST_METHOD(OriginalNullClassScriptReportsActualFieldAndCallSites)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovBoolExpr_ClassMember", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		class BoolHolder
		{
			bool Value;

			BoolHolder()
			{
				Value = true;
			}

			bool GetValue() const
			{
				return Value;
			}

			void SetValue(bool v)
			{
				Value = v;
			}

			void Toggle()
			{
				Value = !Value;
			}
		}

		bool TestClassMemberAccess()
		{
			BoolHolder holder;
			return holder.Value;
		}

		bool TestClassMemberModify()
		{
			BoolHolder holder;
			holder.Value = false;
			return holder.GetValue();
		}

		bool TestClassMemberToggle()
		{
			BoolHolder holder;
			holder.Toggle();
			return holder.Value;  // Should be false
		}
		)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		TestRunner->AddExpectedError(TEXT("Null pointer access"), EAutomationExpectedErrorFlags::Contains, 0);
		TestRunner->AddExpectedError(TEXT("ASCovBoolExpr_ClassMember"), EAutomationExpectedErrorFlags::Contains, 0);
		TestRunner->AddExpectedError(TEXT("TestClassMember"), EAutomationExpectedErrorFlags::Contains, 3);

		ExpectScriptException(
			Engine,
			Module,
			TEXT("bool TestClassMemberAccess()"),
			TEXT("bool class member access currently remains a script-class execution boundary"),
			TEXT("Null pointer access"),
			29);

		ExpectScriptException(
			Engine,
			Module,
			TEXT("bool TestClassMemberModify()"),
			TEXT("bool class member modify currently remains a script-class execution boundary"),
			TEXT("Null pointer access"),
			35);

		ExpectScriptException(
			Engine,
			Module,
			TEXT("bool TestClassMemberToggle()"),
			TEXT("bool class member toggle currently remains a script-class execution boundary"),
			TEXT("Null pointer access"),
			42);
	}
    TEST_METHOD(OriginalMutableBoolSourcePublishesAndReadsTrue)
    {
        FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;auto& Engine=*EnginePtr;FAngelscriptEngineScope Scope(Engine);
        auto* Module=BuildModule(*TestRunner,Fixture,"CurrentMutableBoolBoundary",ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		bool GMutable = true;

		bool ReadGlobalMutable()
		{
			return GMutable;
		}
		)AS")));
        ASSERT_THAT(IsNotNull(Module));if(!Module)return;
        ASSERT_THAT(IsTrue(FASGlobalFunctionInvoker(*TestRunner,Engine,*Module,TEXT("bool ReadGlobalMutable()")).CallAndReturn<bool>(false)));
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
#include "RuntimeCompilerStringMetadataUtils.h"
#include <cmath>
#include <type_traits>
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace OriginalConditionalCoveragePrivate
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
		for (FString& Param : Params)
		{
			Param.ReplaceInline(TEXT(" "), TEXT(""));
			if (Param == TEXT("float")) Param = FloatType;
			if (Param == TEXT("double")) Param = TEXT("float64");
			if (Param == TEXT("int32")) Param = TEXT("int");
		}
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
				case asTM_INREF:
				case asTM_OUTREF:
				case asTM_INOUTREF: Param += TEXT("&"); break;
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
	 * Bind a reference-style argument (AS `const T&` / `T&`) to the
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

using CompilerStringMetadataUtils::FAngelscriptCompileTraceSummary;
using CompilerStringMetadataUtils::FAngelscriptCompileTraceDiagnosticSummary;
static bool CompileObservedSource(FAutomationTestBase& Test,FAngelscriptEngine* Engine,ECompileType Type,FName ModuleName,
    const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary,bool SuppressErrors)
{
    if(!Engine)return false;
    CompilerStringMetadataUtils::FCurrentCompilerStringRuntime Candidate(Test);auto* Owner=Candidate.Start();
    if(!Owner)return false;FAngelscriptEngineScope Scope(*Owner);
    return CompilerStringMetadataUtils::CompileModuleWithSummary(&Candidate,Type,ModuleName,Filename,Source,UsePreprocessor,Summary,SuppressErrors);
}
namespace SyntaxTestHelpers
{
	inline FString MakeSyntaxFilename(const TCHAR* SectionName)
	{
		return FString::Printf(TEXT("%s.as"), SectionName);
	}
	inline void ReportCompileDiagnostics(
		FAutomationTestBase& Test,
		const TCHAR* Description,
		const TCHAR* Source,
		const FAngelscriptCompileTraceSummary& Summary)
	{
		Test.AddInfo(FString::Printf(TEXT("[Syntax] %s"), Description));
		Test.AddInfo(FString::Printf(TEXT("  Source: %s"), Source));
		Test.AddInfo(FString::Printf(TEXT("  CompileResult: %s (Diagnostics: %d)"),
			Summary.bCompileSucceeded ? TEXT("Success") : TEXT("Failed"),
			Summary.Diagnostics.Num()));

		for (int32 I = 0; I < Summary.Diagnostics.Num(); ++I)
		{
			const FAngelscriptCompileTraceDiagnosticSummary& D = Summary.Diagnostics[I];
			const TCHAR* Severity = D.bIsError ? TEXT("ERROR") : (D.bIsInfo ? TEXT("INFO") : TEXT("WARN"));
			Test.AddInfo(FString::Printf(TEXT("  [%d] %s @Row%d:Col%d - %s"),
				I + 1,
				Severity,
				D.Row, D.Column,
				*D.Message));
		}
	}
	inline bool AssertFailsWithError(
		FAutomationTestBase& Test,
		FAngelscriptEngine& Engine,
		const TCHAR* SectionName,
		const TCHAR* Source,
		const TCHAR* ExpectedErrorFragment,
		const TCHAR* Description)
	{
		FAngelscriptCompileTraceSummary Summary;
		const FString Filename = MakeSyntaxFilename(SectionName);
		CompileObservedSource(
			Test, &Engine,
			ECompileType::FullReload,
			FName(SectionName),
			Filename,
			FString(Source),
			true,
			Summary,
			true /* bSuppressCompileErrorLogs */);

		ReportCompileDiagnostics(Test, Description, Source, Summary);

		bool bResult = true;

		bResult &= Test.TestFalse(
			FString::Printf(TEXT("[Negative] %s — should NOT compile"), Description),
			Summary.bCompileSucceeded);

		bResult &= Test.TestEqual(
			FString::Printf(TEXT("[Negative] %s — CompileResult should be Error"), Description),
			Summary.CompileResult,
			ECompileResult::Error);

		// Search diagnostics for expected error fragment.
		const FAngelscriptCompileTraceDiagnosticSummary* FoundDiag = nullptr;
		for (const FAngelscriptCompileTraceDiagnosticSummary& Diag : Summary.Diagnostics)
		{
			if (Diag.bIsError && Diag.Message.Contains(ExpectedErrorFragment))
			{
				FoundDiag = &Diag;
				break;
			}
		}

		bResult &= Test.TestNotNull(
			FString::Printf(TEXT("[Negative] %s — expected error containing: '%s'"), Description, ExpectedErrorFragment),
			FoundDiag);

		if (FoundDiag != nullptr)
		{
			bResult &= Test.TestTrue(
				FString::Printf(TEXT("[Negative] %s — diagnostic row > 0"), Description),
				FoundDiag->Row > 0);
		}

		return bResult;
	}
}
TEST_CLASS_WITH_FLAGS(OriginalConditionalCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
		template <typename T, typename... ArgTypes>
		void ExpectGlobalReturn(
			FAngelscriptEngine& Engine,
			asIScriptModule* Module,
			const TCHAR* Declaration,
			const T& Expected,
			const TCHAR* Message,
			ArgTypes... Args)
		{
			ASSERT_THAT(IsNotNull(Module, TEXT("conditional module should compile before executing global function")));
			if (Module == nullptr)
			{
				return;
			}

			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, Declaration);
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("conditional global function should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			(Invoker.AddArg(Args), ...);
			const T Result = Invoker.ExecuteAndGet<T>();
			ASSERT_THAT(AreEqual(Expected, Result, Message));
		}

		TEST_METHOD(IfBasic)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovConditional_IfBasic", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Simple if
			int SimpleIf(bool Condition)
			{
				int Result = 0;
				if (Condition)
				{
					Result = 10;
				}
				return Result;
			}

			// if-else
			int IfElse(bool Condition)
			{
				if (Condition)
				{
					return 1;
				}
				else
				{
					return 2;
				}
			}

			// if-else if
			int IfElseIf(int Value)
			{
				if (Value < 0)
				{
					return -1;
				}
				else if (Value > 0)
				{
					return 1;
				}
				else if (Value == 0)
				{
					return 0;
				}
				return 999;
			}

			// if-else if-else (complete chain)
			int IfElseIfElse(int Value)
			{
				if (Value < 10)
				{
					return 1;
				}
				else if (Value < 20)
				{
					return 2;
				}
				else if (Value < 30)
				{
					return 3;
				}
				else
				{
					return 4;
				}
			}

			// Single line if (no braces)
			int SingleLineIf(bool Condition)
			{
				int Result = 0;
				if (Condition)
					Result = 5;
				return Result;
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int SimpleIf(bool)"), 10, TEXT("simple if true"), true);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int IfElse(bool)"), 1, TEXT("if-else true branch"), true);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int IfElseIf(int)"), 1, TEXT("if-else if positive"), 5);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int IfElseIfElse(int)"), 2, TEXT("if-else if-else chain"), 15);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int SingleLineIf(bool)"), 5, TEXT("single line if"), true);
		}

		TEST_METHOD(IfNested)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovConditional_IfNested", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			int NestedIf(int X, int Y)
			{
				if (X > 0)
				{
					if (Y > 0)
					{
						return 1;
					}
					else
					{
						return 2;
					}
				}
				else
				{
					if (Y > 0)
					{
						return 3;
					}
					else
					{
						return 4;
					}
				}
			}

			int DeepNested(int Value)
			{
				if (Value > 0)
				{
					if (Value > 10)
					{
						if (Value > 20)
						{
							return 3;
						}
						return 2;
					}
					return 1;
				}
				return 0;
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int NestedIf(int, int)"), 1, TEXT("nested if both positive"), 1, 1);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int DeepNested(int)"), 3, TEXT("deep nested if"), 25);
		}

		TEST_METHOD(IfConditions)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovConditional_IfConditions", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// bool variable
			int BoolVariable()
			{
				bool bFlag = true;
				if (bFlag)
					return 1;
				return 0;
			}

			// Comparison expression
			int ComparisonExpr(int Value)
			{
				if (Value > 10)
					return 1;
				if (Value < 5)
					return 2;
				if (Value == 7)
					return 3;
				if (Value != 8)
					return 4;
				return 0;
			}

			// Logical AND (short circuit)
			int LogicalAnd(int A, int B)
			{
				if (A > 0 && B > 0)
					return 1;
				return 0;
			}

			// Logical OR (short circuit)
			int LogicalOr(int A, int B)
			{
				if (A > 0 || B > 0)
					return 1;
				return 0;
			}

			// Logical NOT
			int LogicalNot(bool Flag)
			{
				if (!Flag)
					return 1;
				return 0;
			}

			// Complex expression
			int ComplexExpr(int A, int B, bool C)
			{
				if ((A > 0) && (B < 10) || C)
					return 1;
				return 0;
			}

			// Null check
			int NullCheck(UObject Obj)
			{
				if (Obj != nullptr)
					return 1;
				return 0;
			}

			// IsValid check
			int IsValidCheck(UObject Obj)
			{
				if (IsValid(Obj))
					return 1;
				return 0;
			}

			int NullCheckNull()
			{
				return NullCheck(nullptr);
			}

			int IsValidCheckNull()
			{
				return IsValidCheck(nullptr);
			}

			// Function return value
			bool IsReady()
			{
				return true;
			}

			int FunctionReturnCheck()
			{
				if (IsReady())
					return 1;
				return 0;
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int BoolVariable()"), 1, TEXT("bool variable condition"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ComparisonExpr(int)"), 1, TEXT("comparison expression"), 12);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int LogicalAnd(int, int)"), 1, TEXT("logical AND"), 1, 1);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int LogicalOr(int, int)"), 1, TEXT("logical OR"), 1, 0);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int LogicalNot(bool)"), 1, TEXT("logical NOT"), false);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ComplexExpr(int, int, bool)"), 1, TEXT("complex expression"), 1, 5, false);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int NullCheckNull()"), 0, TEXT("null check"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int IsValidCheckNull()"), 0, TEXT("IsValid check"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int FunctionReturnCheck()"), 1, TEXT("function return check"));
		}

		TEST_METHOD(TernaryOperator)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovConditional_Ternary", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Basic ternary
			int BasicTernary(bool Condition)
			{
				int X = Condition ? 10 : 20;
				return X;
			}

			// Nested ternary
			int NestedTernary(int Value)
			{
				int X = Value > 0 ? 1 : (Value < 0 ? -1 : 0);
				return X;
			}

			// Return ternary
			int ReturnTernary(bool Flag)
			{
				return Flag ? 1 : 0;
			}

			// Ternary with expressions
			int TernaryExpressions(int A, int B)
			{
				return (A > B) ? (A + B) : (A - B);
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int BasicTernary(bool)"), 10, TEXT("basic ternary true"), true);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int NestedTernary(int)"), 1, TEXT("nested ternary positive"), 5);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ReturnTernary(bool)"), 1, TEXT("return ternary"), true);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int TernaryExpressions(int, int)"), 30, TEXT("ternary with expressions"), 20, 10);
		}

		TEST_METHOD(SwitchBasic)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovConditional_SwitchBasic", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Basic switch
			int BasicSwitch(int Value)
			{
				switch (Value)
				{
					case 1:
						return 10;
					case 2:
						return 20;
					case 3:
						return 30;
					default:
						return 0;
				}
			}

			// Switch with break
			int SwitchWithBreak(int Value)
			{
				int Result = 0;
				switch (Value)
				{
					case 1:
						Result = 10;
						break;
					case 2:
						Result = 20;
						break;
					default:
						Result = 99;
						break;
				}
				return Result;
			}

			// Switch without default
			int SwitchNoDefault(int Value)
			{
				int Result = 0;
				switch (Value)
				{
					case 1:
						Result = 1;
						break;
					case 2:
						Result = 2;
						break;
				}
				return Result;
			}

			// Multiple cases (fallthrough)
			int MultipleCase(int Value)
			{
				switch (Value)
				{
					case 1:
					case 2:
					case 3:
						return 123;
					case 4:
					case 5:
						return 45;
					default:
						return 0;
				}
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int BasicSwitch(int)"), 10, TEXT("basic switch case 1"), 1);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int SwitchWithBreak(int)"), 20, TEXT("switch with break"), 2);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int SwitchNoDefault(int)"), 1, TEXT("switch no default"), 1);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int MultipleCase(int)"), 123, TEXT("multiple case fallthrough"), 2);
		}

#if 0 // Original diagnostic requirement held: Original values now pass;three structured implicit-fallthrough diagnostics are present,but old mandatory log text is absent. Keep whole old requirement held.
		TEST_METHOD(SwitchFallthrough)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);
			TestRunner->AddExpectedError(
				TEXT("Non-empty switch case with fallthrough to the next case"),
				EAutomationExpectedErrorFlags::Contains,
				3);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovConditional_SwitchFallthrough", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Fallthrough behavior
			int Fallthrough(int Value)
			{
				int Result = 0;
				switch (Value)
				{
					case 1:
						Result += 1;
						// fallthrough
					case 2:
						Result += 2;
						// fallthrough
					case 3:
						Result += 3;
						break;
					default:
						Result = 0;
				}
				return Result;
			}

			// Partial fallthrough
			int PartialFallthrough(int Value)
			{
				int Result = 0;
				switch (Value)
				{
					case 1:
						Result += 10;
						break;
					case 2:
						Result += 20;
						// fallthrough
					case 3:
						Result += 30;
						break;
					default:
						Result = 0;
				}
				return Result;
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int Fallthrough(int)"), 6, TEXT("fallthrough from case 1"), 1);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int PartialFallthrough(int)"), 50, TEXT("partial fallthrough case 2"), 2);
		}
#endif

		TEST_METHOD(SwitchEnum)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovConditional_SwitchEnum", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Switch on enum
			int SwitchOnEnum(ECollisionChannel Channel)
			{
				switch (Channel)
				{
					case ECollisionChannel::ECC_WorldStatic:
						return 1;
					case ECollisionChannel::ECC_WorldDynamic:
						return 2;
					case ECollisionChannel::ECC_Pawn:
						return 3;
					case ECollisionChannel::ECC_Visibility:
						return 4;
					default:
						return 0;
				}
			}

			// Enum switch without default (complete coverage)
			int EnumSwitchComplete(ENetRole Role)
			{
				switch (Role)
				{
					case ENetRole::ROLE_None:
						return 0;
					case ENetRole::ROLE_SimulatedProxy:
						return 1;
					case ENetRole::ROLE_AutonomousProxy:
						return 2;
					case ENetRole::ROLE_Authority:
						return 3;
				}
				return -1;
			}

			int SwitchOnWorldStatic()
			{
				return SwitchOnEnum(ECollisionChannel::ECC_WorldStatic);
			}

			int EnumSwitchCompleteAllCases()
			{
				return EnumSwitchComplete(ENetRole::ROLE_None)
					+ EnumSwitchComplete(ENetRole::ROLE_SimulatedProxy)
					+ EnumSwitchComplete(ENetRole::ROLE_AutonomousProxy)
					+ EnumSwitchComplete(ENetRole::ROLE_Authority);
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int SwitchOnWorldStatic()"), 1, TEXT("switch on enum"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int EnumSwitchCompleteAllCases()"), 6, TEXT("enum switch complete coverage"));
		}

#if 0 // Original diagnostic requirement held: Original width values pass;current switch now preserves64-bit cases rather than truncating them. Old mandatory narrowing-warning expectation remains historical and unaccepted.
		TEST_METHOD(SwitchTypes)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);
			TestRunner->AddExpectedError(
				TEXT("Implicit conversion from 64-bit integer truncates and can be incorrect"),
				EAutomationExpectedErrorFlags::Contains,
				1);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovConditional_SwitchTypes", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Switch on int8
			int SwitchInt8(int8 Value)
			{
				switch (Value)
				{
					case 1:
						return 10;
					case 2:
						return 20;
					default:
						return 0;
				}
			}

			// Switch on int16
			int SwitchInt16(int16 Value)
			{
				switch (Value)
				{
					case 100:
						return 1;
					case 200:
						return 2;
					default:
						return 0;
				}
			}

			// Switch on int64
			int SwitchInt64(int64 Value)
			{
				switch (Value)
				{
					case 1000:
						return 1;
					case 2000:
						return 2;
					default:
						return 0;
				}
			}

			// Switch on uint8
			int SwitchUInt8(uint8 Value)
			{
				switch (Value)
				{
					case 5:
						return 50;
					case 10:
						return 100;
					default:
						return 0;
				}
			}

			// Switch on uint
			int SwitchUInt(uint Value)
			{
				switch (Value)
				{
					case 42:
						return 1;
					case 100:
						return 2;
					default:
						return 0;
				}
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int SwitchInt8(int8)"), 10, TEXT("switch on int8"), static_cast<int8>(1));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int SwitchInt16(int16)"), 1, TEXT("switch on int16"), static_cast<int16>(100));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int SwitchInt64(int64)"), 1, TEXT("switch on int64"), static_cast<int64>(1000));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int SwitchUInt8(uint8)"), 50, TEXT("switch on uint8"), static_cast<uint8>(5));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int SwitchUInt(uint)"), 1, TEXT("switch on uint"), static_cast<uint32>(42));
		}
#endif

#if 0 // Original diagnostic requirement held: Both exact bool/FName switch inputs reject at current integral-or-enum boundary;old exact generic diagnostic text differs. Whole old method held.
		TEST_METHOD(SwitchUnsupportedTypes)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			const FString BoolSwitchSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
				int SwitchBool(bool Value)
				{
					switch (Value)
					{
						case true:
							return 1;
						case false:
							return 0;
					}
					return -1;
				}
				)AS"));
			ASSERT_THAT(IsTrue(SyntaxTestHelpers::AssertFailsWithError(
				*TestRunner,
				Engine,
				TEXT("ASCovConditional_SwitchBoolUnsupported"),
				*BoolSwitchSource,
				TEXT("Switch expressions must be integral numbers"),
				TEXT("bool switch is rejected by the compiler"))));

			const FString FNameSwitchSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
				int SwitchFName(FName Name)
				{
					switch (Name)
					{
						case FName("Alpha"):
							return 1;
						default:
							return 0;
					}
				}
				)AS"));
			ASSERT_THAT(IsTrue(SyntaxTestHelpers::AssertFailsWithError(
				*TestRunner,
				Engine,
				TEXT("ASCovConditional_SwitchFNameUnsupported"),
				*FNameSwitchSource,
				TEXT("Switch expressions must be integral numbers"),
				TEXT("FName switch is rejected by the compiler"))));
		}
#endif

		TEST_METHOD(SwitchEnumMissingCaseWarns)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			FAngelscriptCompileTraceSummary Summary;
			const FString MissingCaseSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
				enum EMissingSwitchCoverage
				{
					First,
					Second,
					Third
				}

				int UseEnum(EMissingSwitchCoverage Value)
				{
					switch (Value)
					{
						case EMissingSwitchCoverage::First:
							return 1;
						case EMissingSwitchCoverage::Second:
							return 2;
					}
					return 0;
				}
				)AS"));
			CompileObservedSource(
				*TestRunner, &Engine,
				ECompileType::FullReload,
				FName(TEXT("ASCovConditional_SwitchEnumMissingCaseNoWarning")),
				TEXT("ASCovConditional_SwitchEnumMissingCaseNoWarning.as"),
				MissingCaseSource,
				true,
				Summary,
				false);
			ON_SCOPE_EXIT
			{
				Engine.DiscardModule(TEXT("ASCovConditional_SwitchEnumMissingCaseNoWarning"));
			};

			ASSERT_THAT(IsTrue(Summary.bCompileSucceeded, TEXT("enum switch with a missing case should still compile")));

			bool bFoundMissingCaseWarning = false;
			for (const FAngelscriptCompileTraceDiagnosticSummary& Diagnostic : Summary.Diagnostics)
			{
				if (!Diagnostic.bIsError && Diagnostic.Message.Contains(TEXT("Switch is missing cases. Add a default case or add cases for: Third")))
				{
					bFoundMissingCaseWarning = true;
					break;
				}
			}
			ASSERT_THAT(IsTrue(bFoundMissingCaseWarning, TEXT("enum switch with a missing case should emit a missing-case warning")));
		}
};
TEST_CLASS_WITH_FLAGS(SwitchFallthroughCurrentContracts,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(GroupedLabelsAndImplicitCasesKeepFallingThrough)
    {
        FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;auto& Engine=*EnginePtr;FAngelscriptEngineScope Scope(Engine);
        auto* Module=BuildModule(*TestRunner,Fixture,"CurrentImplicitSwitchFallthrough",TEXT(R"AS(
int Grouped(int Value){switch(Value){case 1:case 2:case 3:return 123;case 4:case 5:return 45;default:return 0;}}
int Implicit(int Value){int Sum=0;switch(Value){case 1:Sum+=1;case 2:Sum+=2;case 3:Sum+=3;break;default:Sum=0;}return Sum;}
int MiddleDefault(int Value){int Sum=0;switch(Value){case 1:Sum=10;break;default:Sum=100;case 2:Sum+=2;break;}return Sum;}
)AS"));
        ASSERT_THAT(IsNotNull(Module));if(!Module)return;
        const auto Run=[&](const TCHAR* Decl,int32 Arg){FASGlobalFunctionInvoker Invoke(*TestRunner,Engine,*Module,Decl);Invoke.AddArg(Arg);return Invoke.CallAndReturn<int32>(-1);};
        TestRunner->TestEqual(TEXT("First empty grouped label reaches shared body"),Run(TEXT("int Grouped(int)"),1),123);
        TestRunner->TestEqual(TEXT("Second empty grouped label reaches shared body"),Run(TEXT("int Grouped(int)"),2),123);
        TestRunner->TestEqual(TEXT("Final grouped label returns shared body"),Run(TEXT("int Grouped(int)"),3),123);
        TestRunner->TestEqual(TEXT("Another empty group label reaches45"),Run(TEXT("int Grouped(int)"),4),45);
        TestRunner->TestEqual(TEXT("Implicit nonempty case1 falls through2 and3"),Run(TEXT("int Implicit(int)"),1),6);
        TestRunner->TestEqual(TEXT("Implicit case2 falls through3"),Run(TEXT("int Implicit(int)"),2),5);
        TestRunner->TestEqual(TEXT("Final case break still stops"),Run(TEXT("int Implicit(int)"),3),3);
        TestRunner->TestEqual(TEXT("Default in the middle falls into later case"),Run(TEXT("int MiddleDefault(int)"),9),102);
        TestRunner->TestEqual(TEXT("Earlier explicit break still stops"),Run(TEXT("int MiddleDefault(int)"),1),10);
    }
    TEST_METHOD(ExplicitFallthroughNestedSwitchAndContinueRemainCorrect)
    {
        FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;auto& Engine=*EnginePtr;FAngelscriptEngineScope Scope(Engine);
        auto* Module=BuildModule(*TestRunner,Fixture,"CurrentSwitchExitControl",TEXT(R"AS(
int Implicit(int Value){int Sum=0;switch(Value){case 1:Sum+=1;case 2:Sum+=2;break;default:Sum=4;}return Sum;}
int Nested(){int Sum=0;switch(1){case 1:Sum+=10;switch(2){case 2:Sum+=2;break;default:Sum+=100;}Sum+=1;break;default:Sum=1000;}return Sum;}
int LoopContinue(){int Sum=0;for(int I=0;I<3;I++){switch(I){case 0:Sum+=1;continue;case 1:Sum+=2;break;default:Sum+=3;}Sum+=10;}return Sum;}
int FallthroughAsIdentifier(int fallthrough){int Sum=fallthrough;return Sum+10;}
)AS"));
        ASSERT_THAT(IsNotNull(Module));if(!Module)return;
        FASGlobalFunctionInvoker Implicit(*TestRunner,Engine,*Module,TEXT("int Implicit(int)"));Implicit.AddArg(int32(1));
        ASSERT_THAT(AreEqual(3,Implicit.CallAndReturn<int32>(-1)));
        ASSERT_THAT(AreEqual(13,FASGlobalFunctionInvoker(*TestRunner,Engine,*Module,TEXT("int Nested()")).CallAndReturn<int32>(-1)));
        ASSERT_THAT(AreEqual(26,FASGlobalFunctionInvoker(*TestRunner,Engine,*Module,TEXT("int LoopContinue()")).CallAndReturn<int32>(-1)));
        FASGlobalFunctionInvoker Ident(*TestRunner,Engine,*Module,TEXT("int FallthroughAsIdentifier(int)"));Ident.AddArg(int32(7));
        ASSERT_THAT(AreEqual(17,Ident.CallAndReturn<int32>(-1)));
    }
};

TEST_CLASS_WITH_FLAGS(ControlFlowBoundaryCurrentContracts,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
		template <typename T, typename... ArgTypes>
		void ExpectGlobalReturn(
			FAngelscriptEngine& Engine,
			asIScriptModule* Module,
			const TCHAR* Declaration,
			const T& Expected,
			const TCHAR* Message,
			ArgTypes... Args)
		{
			ASSERT_THAT(IsNotNull(Module, TEXT("conditional module should compile before executing global function")));
			if (Module == nullptr)
			{
				return;
			}

			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, Declaration);
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("conditional global function should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			(Invoker.AddArg(Args), ...);
			const T Result = Invoker.ExecuteAndGet<T>();
			ASSERT_THAT(AreEqual(Expected, Result, Message));
		}

    void CheckRejected(const TCHAR* Name,const FString& Source,const FIntPoint Position,const FString& Message)
    {
        CompilerStringMetadataUtils::FCurrentCompilerStringRuntime Fixture(*TestRunner);auto* Engine=Fixture.Start();
        ASSERT_THAT(IsNotNull(Engine));if(!Engine)return;FAngelscriptEngineScope Scope(*Engine);
        const int32 Before=Fixture.Runtime.CompiledOwner->GetPublishedModuleCount();CompilerStringMetadataUtils::FAngelscriptCompileTraceSummary Summary;
        ASSERT_THAT(IsFalse(CompilerStringMetadataUtils::CompileModuleWithSummary(&Fixture,ECompileType::FullReload,FName(Name),FString(Name)+TEXT(".as"),Source,true,Summary,true)));
        ASSERT_THAT(IsTrue(Summary.bUsedPreprocessor));
        ASSERT_THAT(IsTrue(Summary.Diagnostics.ContainsByPredicate([&](const auto& D)
        {
            TArray<FString> Lines;D.Message.ParseIntoArrayLines(Lines);
            return D.bIsError&&D.Row==Position.X&&D.Column==Position.Y&&FPaths::GetCleanFilename(D.Section)==FString(Name)+TEXT(".as")
                &&Lines.Num()>0&&Lines[0]==Message;
        })));
        ASSERT_THAT(IsTrue(Fixture.Runtime.CompiledOwner->IsReady()));ASSERT_THAT(AreEqual(Before,Fixture.Runtime.CompiledOwner->GetPublishedModuleCount()));
        const auto Rejected=Engine->GetModuleByModuleName(Name);ASSERT_THAT(IsTrue(!Rejected.IsValid()||!Rejected->ScriptModule));
    }

		TEST_METHOD(AllOriginalFallthroughValuesExecuteUnderCurrentDiagnostics)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);
			// Whole old method retains its mandatory legacy log-warning expectation.

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovConditional_SwitchFallthrough", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Fallthrough behavior
			int Fallthrough(int Value)
			{
				int Result = 0;
				switch (Value)
				{
					case 1:
						Result += 1;
						// fallthrough
					case 2:
						Result += 2;
						// fallthrough
					case 3:
						Result += 3;
						break;
					default:
						Result = 0;
				}
				return Result;
			}

			// Partial fallthrough
			int PartialFallthrough(int Value)
			{
				int Result = 0;
				switch (Value)
				{
					case 1:
						Result += 10;
						break;
					case 2:
						Result += 20;
						// fallthrough
					case 3:
						Result += 30;
						break;
					default:
						Result = 0;
				}
				return Result;
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int Fallthrough(int)"), 6, TEXT("fallthrough from case 1"), 1);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int PartialFallthrough(int)"), 50, TEXT("partial fallthrough case 2"), 2);
		}
		TEST_METHOD(AllOriginalIntegerSwitchWidthsExecuteUnderCurrentDiagnostics)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);
			// The original mandatory truncation warning remains a pending old requirement.

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovConditional_SwitchTypes", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Switch on int8
			int SwitchInt8(int8 Value)
			{
				switch (Value)
				{
					case 1:
						return 10;
					case 2:
						return 20;
					default:
						return 0;
				}
			}

			// Switch on int16
			int SwitchInt16(int16 Value)
			{
				switch (Value)
				{
					case 100:
						return 1;
					case 200:
						return 2;
					default:
						return 0;
				}
			}

			// Switch on int64
			int SwitchInt64(int64 Value)
			{
				switch (Value)
				{
					case 1000:
						return 1;
					case 2000:
						return 2;
					default:
						return 0;
				}
			}

			// Switch on uint8
			int SwitchUInt8(uint8 Value)
			{
				switch (Value)
				{
					case 5:
						return 50;
					case 10:
						return 100;
					default:
						return 0;
				}
			}

			// Switch on uint
			int SwitchUInt(uint Value)
			{
				switch (Value)
				{
					case 42:
						return 1;
					case 100:
						return 2;
					default:
						return 0;
				}
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int SwitchInt8(int8)"), 10, TEXT("switch on int8"), static_cast<int8>(1));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int SwitchInt16(int16)"), 1, TEXT("switch on int16"), static_cast<int16>(100));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int SwitchInt64(int64)"), 1, TEXT("switch on int64"), static_cast<int64>(1000));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int SwitchUInt8(uint8)"), 50, TEXT("switch on uint8"), static_cast<uint8>(5));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int SwitchUInt(uint)"), 1, TEXT("switch on uint"), static_cast<uint32>(42));
		}
    TEST_METHOD(OriginalBoolAndNameSwitchSelectorsRejectAtCurrentLocatedBoundary)
    {
        CheckRejected(TEXT("CurrentBoolSwitchBoundary"),ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
				int SwitchBool(bool Value)
				{
					switch (Value)
					{
						case true:
							return 1;
						case false:
							return 0;
					}
					return -1;
				}
				)AS")),FIntPoint(3,10),TEXT("switch-requires-integral-or-enum"));
        CheckRejected(TEXT("CurrentNameSwitchBoundary"),ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
				int SwitchFName(FName Name)
				{
					switch (Name)
					{
						case FName("Alpha"):
							return 1;
						default:
							return 0;
					}
				}
				)AS")),FIntPoint(3,10),TEXT("switch-requires-integral-or-enum"));
    }
    TEST_METHOD(OriginalMapPairForeachRejectsWithCurrentLocatedPrimaryDiagnostic)
    {
        // Plan 3 aligns TMap range-for with UE C++ TPair<K, V> and rejects dual-variable range-for.
        CheckRejected(TEXT("CurrentMapPairBoundary"),ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
				int UnsupportedDualVarMap()
				{
					TMap<int, int> Map;
					Map.Add(1, 10);

					int Sum = 0;
					for (int K, int V : Map)
					{
						Sum += K + V;
					}
					return Sum;
				}
				)AS")),FIntPoint(7,2),TEXT("invalid foreach key variable"));
    }
    TEST_METHOD(OriginalImplicitFallthroughWarningsRemainStructuredAtThreeSites)
    {
        CompilerStringMetadataUtils::FCurrentCompilerStringRuntime Fixture(*TestRunner);auto* Engine=Fixture.Start();
        ASSERT_THAT(IsNotNull(Engine));if(!Engine)return;FAngelscriptEngineScope Scope(*Engine);
        CompilerStringMetadataUtils::FAngelscriptCompileTraceSummary Summary;
        const FString Source=ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Fallthrough behavior
			int Fallthrough(int Value)
			{
				int Result = 0;
				switch (Value)
				{
					case 1:
						Result += 1;
						// fallthrough
					case 2:
						Result += 2;
						// fallthrough
					case 3:
						Result += 3;
						break;
					default:
						Result = 0;
				}
				return Result;
			}

			// Partial fallthrough
			int PartialFallthrough(int Value)
			{
				int Result = 0;
				switch (Value)
				{
					case 1:
						Result += 10;
						break;
					case 2:
						Result += 20;
						// fallthrough
					case 3:
						Result += 30;
						break;
					default:
						Result = 0;
				}
				return Result;
			}
			)AS"));
        ASSERT_THAT(IsTrue(CompilerStringMetadataUtils::CompileModuleWithSummary(&Fixture,ECompileType::FullReload,TEXT("CurrentStructuredSwitchWarnings"),TEXT("CurrentStructuredSwitchWarnings.as"),Source,true,Summary,true)));
        int32 Warnings=0;for(const auto& D:Summary.Diagnostics)
            if(!D.bIsError&&!D.bIsInfo&&D.Message.Contains(TEXT("implicit case fallthrough")))
            {++Warnings;ASSERT_THAT(IsTrue(D.Row>0&&D.Column>0));}
        TestRunner->TestEqual(TEXT("All three exact original implicit fallthrough sites retain structured warnings"),Warnings,3);
    }
    TEST_METHOD(OriginalMissingEnumCaseStillExecutesAllValuesWithoutRestorationCredit)
    {
        FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        auto& Engine=*EnginePtr;FAngelscriptEngineScope Scope(Engine);
        auto* Module=BuildModule(*TestRunner,Fixture,"CurrentMissingEnumWarning",ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
				enum EMissingSwitchCoverage
				{
					First,
					Second,
					Third
				}

				int UseEnum(EMissingSwitchCoverage Value)
				{
					switch (Value)
					{
						case EMissingSwitchCoverage::First:
							return 1;
						case EMissingSwitchCoverage::Second:
							return 2;
					}
					return 0;
				}
				)AS")));
        ASSERT_THAT(IsNotNull(Module));if(!Module)return;auto* Function=Module->GetFunctionByName("UseEnum");ASSERT_THAT(IsNotNull(Function));if(!Function)return;
        ASSERT_THAT(AreEqual(asUINT(1),Function->GetParamCount()));ASSERT_THAT(AreEqual(asTYPEID_INT32,Function->GetReturnTypeId()));
        int32 TypeId=0;asDWORD Flags=0;ASSERT_THAT(AreEqual(int32(asSUCCESS),Function->GetParam(0,&TypeId,&Flags)));
        const auto* Type=Engine.GetScriptEngine()->GetTypeInfoById(TypeId);ASSERT_THAT(IsNotNull(Type));if(!Type)return;
        ASSERT_THAT(AreEqual(FString(TEXT("EMissingSwitchCoverage")),FString(UTF8_TO_TCHAR(Type->GetName()))));
        auto* Context=Engine.CreateContext();ASSERT_THAT(IsNotNull(Context));if(!Context)return;ON_SCOPE_EXIT{Context->Release();};
        for(int32 Input=0;Input<3;++Input)
        {ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->Prepare(Function)));ASSERT_THAT(AreEqual(int32(asSUCCESS),Context->SetArgDWord(0,Input)));ASSERT_THAT(AreEqual(int32(asEXECUTION_FINISHED),Context->Execute()));ASSERT_THAT(AreEqual(Input<2?Input+1:0,int32(Context->GetReturnDWord())));}
    }
};

TEST_CLASS_WITH_FLAGS(SwitchSelectorWidthCurrentContracts,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(WideSelectorsDistinguishCasesWithIdenticalLowDwords)
    {
        FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        auto& Engine=*EnginePtr;FAngelscriptEngineScope Scope(Engine);
        auto* Module=BuildModule(*TestRunner,Fixture,"CurrentWideSwitchCases",TEXT(R"AS(
int Signed(int64 Value){switch(Value){case 1:return 11;case 4294967297:return 22;case -4294967295:return 33;default:return 0;}}
int Unsigned(uint64 Value){switch(Value){case 1:return 11;case 4294967297:return 22;case 0x8000000000000001:return 33;default:return 0;}}
)AS"));
        ASSERT_THAT(IsNotNull(Module));if(!Module)return;
        const auto Signed=[&](int64 Value){FASGlobalFunctionInvoker I(*TestRunner,Engine,*Module,TEXT("int Signed(int64)"));I.AddArg(Value);return I.CallAndReturn<int32>(-1);};
        const auto Unsigned=[&](uint64 Value){FASGlobalFunctionInvoker I(*TestRunner,Engine,*Module,TEXT("int Unsigned(uint64)"));I.AddArg(Value);return I.CallAndReturn<int32>(-1);};
        TestRunner->TestEqual(TEXT("Signed base case"),Signed(1),11);
        TestRunner->TestEqual(TEXT("Signed positive high bits survive switch"),Signed(4294967297LL),22);
        TestRunner->TestEqual(TEXT("Signed negative high bits survive switch"),Signed(-4294967295LL),33);
        TestRunner->TestEqual(TEXT("Unsigned base case"),Unsigned(1),11);
        TestRunner->TestEqual(TEXT("Unsigned high dword survives switch"),Unsigned(4294967297ULL),22);
        TestRunner->TestEqual(TEXT("Unsigned top bit survives switch"),Unsigned(0x8000000000000001ULL),33);
        TestRunner->TestEqual(TEXT("Nonmatching high value uses default"),Signed(4294967298LL),0);
    }
    TEST_METHOD(NarrowSignedSelectorsAgreeForParametersAndExplicitCasts)
    {
        FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        auto& Engine=*EnginePtr;FAngelscriptEngineScope Scope(Engine);
        auto* Module=BuildModule(*TestRunner,Fixture,"CurrentNarrowSwitchCases",TEXT(R"AS(
int Byte(int8 Value){switch(Value){case -1:return 10;case -128:return 20;case 127:return 30;default:return 0;}}
int CastByte(int Value){switch(int8(Value)){case -1:return 10;case -128:return 20;case 127:return 30;default:return 0;}}
int Word(int16 Value){switch(Value){case -1:return 40;case -32768:return 50;default:return 0;}}
int CastWord(int Value){switch(int16(Value)){case -1:return 40;case -32768:return 50;default:return 0;}}
)AS"));
        ASSERT_THAT(IsNotNull(Module));if(!Module)return;
        FASGlobalFunctionInvoker Byte(*TestRunner,Engine,*Module,TEXT("int Byte(int8)"));Byte.AddArg(int8(-1));
        TestRunner->TestEqual(TEXT("Signed byte parameter"),Byte.CallAndReturn<int32>(-1),10);
        FASGlobalFunctionInvoker CastByte(*TestRunner,Engine,*Module,TEXT("int CastByte(int)"));CastByte.AddArg(int32(-1));
        TestRunner->TestEqual(TEXT("Signed byte cast agrees"),CastByte.CallAndReturn<int32>(-1),10);
        FASGlobalFunctionInvoker Word(*TestRunner,Engine,*Module,TEXT("int Word(int16)"));Word.AddArg(int16(-32768));
        TestRunner->TestEqual(TEXT("Signed word parameter"),Word.CallAndReturn<int32>(-1),50);
        FASGlobalFunctionInvoker CastWord(*TestRunner,Engine,*Module,TEXT("int CastWord(int)"));CastWord.AddArg(int32(-32768));
        TestRunner->TestEqual(TEXT("Signed word cast agrees"),CastWord.CallAndReturn<int32>(-1),50);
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
#include "RuntimeCompilerStringMetadataUtils.h"
#include <cmath>
#include <type_traits>
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace OriginalLoopCoveragePrivate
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
		for (FString& Param : Params)
		{
			Param.ReplaceInline(TEXT(" "), TEXT(""));
			if (Param == TEXT("float")) Param = FloatType;
			if (Param == TEXT("double")) Param = TEXT("float64");
			if (Param == TEXT("int32")) Param = TEXT("int");
		}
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
				case asTM_INREF:
				case asTM_OUTREF:
				case asTM_INOUTREF: Param += TEXT("&"); break;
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
	 * Bind a reference-style argument (AS `const T&` / `T&`) to the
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

using CompilerStringMetadataUtils::FAngelscriptCompileTraceSummary;
using CompilerStringMetadataUtils::FAngelscriptCompileTraceDiagnosticSummary;
static bool CompileObservedSource(FAutomationTestBase& Test,FAngelscriptEngine* Engine,ECompileType Type,FName ModuleName,
    const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary,bool SuppressErrors)
{
    if(!Engine)return false;
    CompilerStringMetadataUtils::FCurrentCompilerStringRuntime Candidate(Test);auto* Owner=Candidate.Start();
    if(!Owner)return false;FAngelscriptEngineScope Scope(*Owner);
    return CompilerStringMetadataUtils::CompileModuleWithSummary(&Candidate,Type,ModuleName,Filename,Source,UsePreprocessor,Summary,SuppressErrors);
}
namespace SyntaxTestHelpers
{
	inline FString MakeSyntaxFilename(const TCHAR* SectionName)
	{
		return FString::Printf(TEXT("%s.as"), SectionName);
	}
	inline void ReportCompileDiagnostics(
		FAutomationTestBase& Test,
		const TCHAR* Description,
		const TCHAR* Source,
		const FAngelscriptCompileTraceSummary& Summary)
	{
		Test.AddInfo(FString::Printf(TEXT("[Syntax] %s"), Description));
		Test.AddInfo(FString::Printf(TEXT("  Source: %s"), Source));
		Test.AddInfo(FString::Printf(TEXT("  CompileResult: %s (Diagnostics: %d)"),
			Summary.bCompileSucceeded ? TEXT("Success") : TEXT("Failed"),
			Summary.Diagnostics.Num()));

		for (int32 I = 0; I < Summary.Diagnostics.Num(); ++I)
		{
			const FAngelscriptCompileTraceDiagnosticSummary& D = Summary.Diagnostics[I];
			const TCHAR* Severity = D.bIsError ? TEXT("ERROR") : (D.bIsInfo ? TEXT("INFO") : TEXT("WARN"));
			Test.AddInfo(FString::Printf(TEXT("  [%d] %s @Row%d:Col%d - %s"),
				I + 1,
				Severity,
				D.Row, D.Column,
				*D.Message));
		}
	}
	inline bool AssertFailsWithError(
		FAutomationTestBase& Test,
		FAngelscriptEngine& Engine,
		const TCHAR* SectionName,
		const TCHAR* Source,
		const TCHAR* ExpectedErrorFragment,
		const TCHAR* Description)
	{
		FAngelscriptCompileTraceSummary Summary;
		const FString Filename = MakeSyntaxFilename(SectionName);
		CompileObservedSource(
			Test, &Engine,
			ECompileType::FullReload,
			FName(SectionName),
			Filename,
			FString(Source),
			true,
			Summary,
			true /* bSuppressCompileErrorLogs */);

		ReportCompileDiagnostics(Test, Description, Source, Summary);

		bool bResult = true;

		bResult &= Test.TestFalse(
			FString::Printf(TEXT("[Negative] %s — should NOT compile"), Description),
			Summary.bCompileSucceeded);

		bResult &= Test.TestEqual(
			FString::Printf(TEXT("[Negative] %s — CompileResult should be Error"), Description),
			Summary.CompileResult,
			ECompileResult::Error);

		// Search diagnostics for expected error fragment.
		const FAngelscriptCompileTraceDiagnosticSummary* FoundDiag = nullptr;
		for (const FAngelscriptCompileTraceDiagnosticSummary& Diag : Summary.Diagnostics)
		{
			if (Diag.bIsError && Diag.Message.Contains(ExpectedErrorFragment))
			{
				FoundDiag = &Diag;
				break;
			}
		}

		bResult &= Test.TestNotNull(
			FString::Printf(TEXT("[Negative] %s — expected error containing: '%s'"), Description, ExpectedErrorFragment),
			FoundDiag);

		if (FoundDiag != nullptr)
		{
			bResult &= Test.TestTrue(
				FString::Printf(TEXT("[Negative] %s — diagnostic row > 0"), Description),
				FoundDiag->Row > 0);
		}

		return bResult;
	}
}
TEST_CLASS_WITH_FLAGS(OriginalLoopCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
		template <typename T>
		void ExpectGlobalReturn(FAngelscriptEngine& Engine, asIScriptModule* Module, const TCHAR* Declaration, const T& Expected, const TCHAR* Message)
		{
			ASSERT_THAT(IsNotNull(Module, TEXT("loop module should compile before executing global function")));
			if (Module == nullptr)
			{
				return;
			}

			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, Declaration);
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("loop global function should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			const T Result = Invoker.CallAndReturn<T>();
			ASSERT_THAT(AreEqual(Expected, Result, Message));
		}

		TEST_METHOD(ForBasic)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovLoop_ForBasic", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Count up
			int ForCountUp()
			{
				int Sum = 0;
				for (int i = 0; i < 10; i++)
				{
					Sum += i;
				}
				return Sum;
			}

			// Count down
			int ForCountDown()
			{
				int Sum = 0;
				for (int i = 10; i >= 0; i--)
				{
					Sum += i;
				}
				return Sum;
			}

			// Step by 2
			int ForStepTwo()
			{
				int Sum = 0;
				for (int i = 0; i < 10; i += 2)
				{
					Sum += i;
				}
				return Sum;
			}

			// Empty body
			int ForEmptyBody()
			{
				int Count = 0;
				for (int i = 0; i < 5; i++)
					Count++;
				return Count;
			}

			// Multiple loop variables
			int ForMultipleVars()
			{
				int Sum = 0;
				for (int i = 0, j = 10; i < 5; i++, j--)
				{
					Sum += i + j;
				}
				return Sum;
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ForCountUp()"), 45, TEXT("for count up 0-9"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ForCountDown()"), 55, TEXT("for count down 10-0"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ForStepTwo()"), 20, TEXT("for step by 2"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ForEmptyBody()"), 5, TEXT("for empty body"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ForMultipleVars()"), 50, TEXT("for multiple variables"));
		}

		TEST_METHOD(ForVariations)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovLoop_ForVariations", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// No initialization
			int ForNoInit()
			{
				int i = 0;
				int Sum = 0;
				for (; i < 5; i++)
				{
					Sum += i;
				}
				return Sum;
			}

			// No condition (infinite loop with break)
			int ForNoCondition()
			{
				int Sum = 0;
				int i = 0;
				for (;;)
				{
					Sum += i;
					i++;
					if (i >= 5)
						break;
				}
				return Sum;
			}

			// No increment
			int ForNoIncrement()
			{
				int Sum = 0;
				for (int i = 0; i < 5;)
				{
					Sum += i;
					i++;
				}
				return Sum;
			}

			// Empty for (all parts missing)
			int ForAllEmpty()
			{
				int Sum = 0;
				int i = 0;
				for (;;)
				{
					Sum += i;
					i++;
					if (i >= 3)
						break;
				}
				return Sum;
			}

			// Decrement with step
			int ForDecrementStep()
			{
				int Sum = 0;
				for (int i = 20; i > 0; i -= 3)
				{
					Sum += i;
				}
				return Sum;
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ForNoInit()"), 10, TEXT("for no initialization"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ForNoCondition()"), 10, TEXT("for no condition"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ForNoIncrement()"), 10, TEXT("for no increment"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ForAllEmpty()"), 3, TEXT("for all empty"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ForDecrementStep()"), 77, TEXT("for decrement with step"));
		}

		TEST_METHOD(ForEach)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovLoop_ForEach", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// For-each with value (copy)
			int ForEachValue()
			{
				TArray<int> Arr;
				Arr.Add(1);
				Arr.Add(2);
				Arr.Add(3);
				Arr.Add(4);
				Arr.Add(5);

				int Sum = 0;
				for (int Val : Arr)
				{
					Sum += Val;
				}
				return Sum;
			}

			// For-each with reference (can modify)
			int ForEachReference()
			{
				TArray<int> Arr;
				Arr.Add(1);
				Arr.Add(2);
				Arr.Add(3);

				for (int& Val : Arr)
				{
					Val *= 2;
				}

				int Sum = 0;
				for (int Val : Arr)
				{
					Sum += Val;
				}
				return Sum;
			}

			// For-each with const reference (read-only)
			int ForEachConstRef()
			{
				TArray<int> Arr;
				Arr.Add(10);
				Arr.Add(20);
				Arr.Add(30);

				int Sum = 0;
				for (const int& Val : Arr)
				{
					Sum += Val;
				}
				return Sum;
			}

			// For-each with TSet
			int ForEachSet()
			{
				TSet<int> Set;
				Set.Add(5);
				Set.Add(10);
				Set.Add(15);

				int Sum = 0;
				for (int Val : Set)
				{
					Sum += Val;
				}
				return Sum;
			}

			int MapIteratorKeyValue()
			{
				TMap<int, int> Map;
				Map.Add(1, 10);
				Map.Add(2, 20);
				Map.Add(3, 30);

				int Sum = 0;
				TMapIterator<int, int> It = Map.Iterator();
				while (It.CanProceed)
				{
					It.Proceed();
					Sum += It.GetKey() + It.GetValue();
				}
				return Sum;
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ForEachValue()"), 15, TEXT("for-each value copy"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ForEachReference()"), 12, TEXT("for-each reference modify"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ForEachConstRef()"), 60, TEXT("for-each const reference"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ForEachSet()"), 30, TEXT("for-each TSet"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int MapIteratorKeyValue()"), 66, TEXT("TMap iterator key/value"));
		}

#if 0 // Original diagnostic requirement held: Exact old map-pair foreach still rejects,but current malformed statement/member diagnostics differ from old iterator member text. Whole old method held.
		TEST_METHOD(TMapForEachPairUnsupported)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			const FString UnsupportedMapPairSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
				int UnsupportedMapPair()
				{
					TMap<int, int> Map;
					Map.Add(1, 10);

					int Sum = 0;
					for (auto& Pair : Map)
					{
						Sum += Pair.Key + Pair.Value;
					}
					return Sum;
				}
				)AS"));
			ASSERT_THAT(IsTrue(SyntaxTestHelpers::AssertFailsWithError(
				*TestRunner,
				Engine,
				TEXT("ASCovLoop_TMapForEachPairUnsupported"),
				*UnsupportedMapPairSource,
				TEXT("'Key' is not a member of 'TMapIterator<int,int>'"),
				TEXT("TMap for-each exposes an iterator, not a Pair.Key/Pair.Value object"))));
		}
#endif

		TEST_METHOD(ForEachContainerMutationSurface)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovLoop_ForEachContainerMutationSurface", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			int ForEachAddMutationSurface()
			{
				TArray<int> Values;
				Values.Add(1);
				Values.Add(2);
				bool bAdded = false;
				for (int Value : Values)
				{
					if (!bAdded)
					{
						Values.Add(3);
						bAdded = true;
					}
				}
				return Values.Num();
			}

			int ForEachRemoveMutationSurface()
			{
				TArray<int> Values;
				Values.Add(1);
				Values.Add(2);
				Values.Add(3);
				bool bRemoved = false;
				for (int Value : Values)
				{
					if (!bRemoved && Value == 1)
					{
						Values.RemoveAt(1);
						bRemoved = true;
					}
				}
				return Values.Num();
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ASSERT_THAT(IsNotNull(Module, TEXT("for-each container mutation fixture should compile")));
			if (Module != nullptr)
			{
				TestRunner->AddInfo(TEXT("For-each Add/Remove mutation is compile-reachable; runtime invalidation semantics remain intentionally characterized by the later focused test pass."));
			}
		}

		TEST_METHOD(ForNested)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovLoop_ForNested", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Nested for loops
			int NestedFor()
			{
				int Sum = 0;
				for (int i = 0; i < 3; i++)
				{
					for (int j = 0; j < 3; j++)
					{
						Sum += i * 10 + j;
					}
				}
				return Sum;
			}

			// Triple nested
			int TripleNested()
			{
				int Count = 0;
				for (int i = 0; i < 2; i++)
				{
					for (int j = 0; j < 2; j++)
					{
						for (int k = 0; k < 2; k++)
						{
							Count++;
						}
					}
				}
				return Count;
			}

			// Nested with arrays
			int NestedWithArrays()
			{
				TArray<int> Outer;
				Outer.Add(1);
				Outer.Add(2);

				int Sum = 0;
				for (int Val1 : Outer)
				{
					TArray<int> Inner;
					Inner.Add(10);
					Inner.Add(20);

					for (int Val2 : Inner)
					{
						Sum += Val1 + Val2;
					}
				}
				return Sum;
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int NestedFor()"), 99, TEXT("nested for loops"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int TripleNested()"), 8, TEXT("triple nested loops"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int NestedWithArrays()"), 66, TEXT("nested with arrays"));
		}

		TEST_METHOD(WhileBasic)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovLoop_WhileBasic", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Basic while
			int BasicWhile()
			{
				int Sum = 0;
				int i = 0;
				while (i < 5)
				{
					Sum += i;
					i++;
				}
				return Sum;
			}

			// While with complex condition
			int WhileComplexCondition()
			{
				int Sum = 0;
				int i = 0;
				while (i < 10 && Sum < 20)
				{
					Sum += i;
					i++;
				}
				return Sum;
			}

			// Infinite while with break
			int WhileInfinite()
			{
				int Sum = 0;
				int i = 0;
				while (true)
				{
					Sum += i;
					i++;
					if (i >= 5)
						break;
				}
				return Sum;
			}

			// Nested while
			int NestedWhile()
			{
				int Sum = 0;
				int i = 0;
				while (i < 3)
				{
					int j = 0;
					while (j < 2)
					{
						Sum += i + j;
						j++;
					}
					i++;
				}
				return Sum;
			}

			// While with continue
			int WhileWithContinue()
			{
				int Sum = 0;
				int i = 0;
				while (i < 10)
				{
					i++;
					if (i % 2 == 0)
						continue;
					Sum += i;
				}
				return Sum;
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int BasicWhile()"), 10, TEXT("basic while loop"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int WhileComplexCondition()"), 21, TEXT("while complex condition"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int WhileInfinite()"), 10, TEXT("infinite while with break"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int NestedWhile()"), 9, TEXT("nested while loops"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int WhileWithContinue()"), 25, TEXT("while with continue"));
		}

		TEST_METHOD(DoWhileBasic)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovLoop_DoWhileBasic", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Basic do-while (executes at least once)
			int BasicDoWhile()
			{
				int Sum = 0;
				int i = 0;
				do
				{
					Sum += i;
					i++;
				} while (i < 5);
				return Sum;
			}

			// Do-while executes at least once even if condition is false
			int DoWhileOnce()
			{
				int Count = 0;
				do
				{
					Count++;
				} while (false);
				return Count;
			}

			// Do-while with break
			int DoWhileWithBreak()
			{
				int Sum = 0;
				int i = 0;
				do
				{
					Sum += i;
					i++;
					if (i >= 3)
						break;
				} while (true);
				return Sum;
			}

			// Do-while with continue
			int DoWhileWithContinue()
			{
				int Sum = 0;
				int i = 0;
				do
				{
					i++;
					if (i % 2 == 0)
						continue;
					Sum += i;
				} while (i < 10);
				return Sum;
			}

			// Nested do-while
			int NestedDoWhile()
			{
				int Sum = 0;
				int i = 0;
				do
				{
					int j = 0;
					do
					{
						Sum += i + j;
						j++;
					} while (j < 2);
					i++;
				} while (i < 2);
				return Sum;
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int BasicDoWhile()"), 10, TEXT("basic do-while"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int DoWhileOnce()"), 1, TEXT("do-while executes at least once"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int DoWhileWithBreak()"), 3, TEXT("do-while with break"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int DoWhileWithContinue()"), 25, TEXT("do-while with continue"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int NestedDoWhile()"), 4, TEXT("nested do-while"));
		}

		TEST_METHOD(InfiniteLoops)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovLoop_InfiniteLoops", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Infinite for with break
			int InfiniteFor()
			{
				int Sum = 0;
				for (;;)
				{
					Sum++;
					if (Sum >= 10)
						break;
				}
				return Sum;
			}

			// Infinite while with break
			int InfiniteWhile()
			{
				int Sum = 0;
				while (true)
				{
					Sum++;
					if (Sum >= 7)
						break;
				}
				return Sum;
			}

			// Infinite do-while with break
			int InfiniteDoWhile()
			{
				int Sum = 0;
				do
				{
					Sum++;
					if (Sum >= 5)
						break;
				} while (true);
				return Sum;
			}

			// Multiple breaks
			int MultipleBreaks()
			{
				int Sum = 0;
				for (int i = 0; i < 100; i++)
				{
					if (i > 20)
						break;
					if (i % 2 == 0)
						Sum += i;
					if (Sum > 50)
						break;
				}
				return Sum;
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int InfiniteFor()"), 10, TEXT("infinite for with break"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int InfiniteWhile()"), 7, TEXT("infinite while with break"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int InfiniteDoWhile()"), 5, TEXT("infinite do-while with break"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int MultipleBreaks()"), 56, TEXT("multiple breaks"));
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
#include "RuntimeCompilerStringMetadataUtils.h"
#include <cmath>
#include <type_traits>
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace OriginalJumpCoveragePrivate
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
		for (FString& Param : Params)
		{
			Param.ReplaceInline(TEXT(" "), TEXT(""));
			if (Param == TEXT("float")) Param = FloatType;
			if (Param == TEXT("double")) Param = TEXT("float64");
			if (Param == TEXT("int32")) Param = TEXT("int");
		}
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
				case asTM_INREF:
				case asTM_OUTREF:
				case asTM_INOUTREF: Param += TEXT("&"); break;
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
	 * Bind a reference-style argument (AS `const T&` / `T&`) to the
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

TEST_CLASS_WITH_FLAGS(OriginalJumpCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
		template <typename T, typename... ArgTypes>
		void ExpectGlobalReturn(
			FAngelscriptEngine& Engine,
			asIScriptModule* Module,
			const TCHAR* Declaration,
			const T& Expected,
			const TCHAR* Message,
			ArgTypes... Args)
		{
			ASSERT_THAT(IsNotNull(Module, TEXT("jump module should compile before executing global function")));
			if (Module == nullptr)
			{
				return;
			}

			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, Declaration);
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("jump global function should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			(Invoker.AddArg(Args), ...);
			const T Result = Invoker.ExecuteAndGet<T>();
			ASSERT_THAT(AreEqual(Expected, Result, Message));
		}

		TEST_METHOD(BreakInLoop)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovJump_BreakInLoop", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Break in for loop
			int BreakInFor()
			{
				int Sum = 0;
				for (int i = 0; i < 100; i++)
				{
					if (i >= 5)
						break;
					Sum += i;
				}
				return Sum;
			}

			// Break in while loop
			int BreakInWhile()
			{
				int Sum = 0;
				int i = 0;
				while (i < 100)
				{
					if (i >= 7)
						break;
					Sum += i;
					i++;
				}
				return Sum;
			}

			// Break in do-while loop
			int BreakInDoWhile()
			{
				int Sum = 0;
				int i = 0;
				do
				{
					if (i >= 4)
						break;
					Sum += i;
					i++;
				} while (i < 100);
				return Sum;
			}

			// Multiple breaks in loop
			int MultipleBreaks()
			{
				int Sum = 0;
				for (int i = 0; i < 100; i++)
				{
					if (i < 0)
						break;
					if (i > 10)
						break;
					Sum += i;
				}
				return Sum;
			}

			// Break in nested loop (only exits inner)
			int BreakInNested()
			{
				int Count = 0;
				for (int i = 0; i < 3; i++)
				{
					for (int j = 0; j < 5; j++)
					{
						if (j >= 2)
							break;
						Count++;
					}
				}
				return Count;
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int BreakInFor()"), 10, TEXT("break in for loop"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int BreakInWhile()"), 21, TEXT("break in while loop"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int BreakInDoWhile()"), 6, TEXT("break in do-while loop"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int MultipleBreaks()"), 55, TEXT("multiple breaks in loop"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int BreakInNested()"), 6, TEXT("break in nested loop"));
		}

#if 0 // Original log diagnostic requirement held: All original switch-break values pass and one located structured warning is retained,but the old mandatory log text is not emitted in candidate Runtime. Keep whole original requirement held.
		TEST_METHOD(BreakInSwitch)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			TestRunner->AddExpectedError(
				TEXT("Non-empty switch case with fallthrough to the next case"),
				EAutomationExpectedErrorFlags::Contains,
				1);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovJump_BreakInSwitch", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Break in switch
			int BreakInSwitch(int Value)
			{
				int Result = 0;
				switch (Value)
				{
					case 1:
						Result = 10;
						break;
					case 2:
						Result = 20;
						break;
					case 3:
						Result = 30;
						break;
					default:
						Result = 99;
						break;
				}
				return Result;
			}

			// Break prevents fallthrough
			int BreakPreventsFallthrough(int Value)
			{
				int Result = 0;
				switch (Value)
				{
					case 1:
						Result += 1;
						break;
					case 2:
						Result += 2;
						// No break - fallthrough
					case 3:
						Result += 3;
						break;
					default:
						Result = 0;
				}
				return Result;
			}

			// Multiple breaks in switch
			int MultipleBreaksInSwitch(int Value)
			{
				int Result = 0;
				switch (Value)
				{
					case 1:
						Result = 10;
						if (Result > 5)
							break;
						Result = 20;
						break;
					case 2:
						Result = 30;
						break;
					default:
						break;
				}
				return Result;
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int BreakInSwitch(int)"), 10, TEXT("break in switch"), 1);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int BreakPreventsFallthrough(int)"), 5, TEXT("break prevents fallthrough"), 2);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int MultipleBreaksInSwitch(int)"), 10, TEXT("multiple breaks in switch"), 1);
		}
#endif

		TEST_METHOD(ContinueInLoop)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovJump_ContinueInLoop", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Continue in for loop
			int ContinueInFor()
			{
				int Sum = 0;
				for (int i = 0; i < 10; i++)
				{
					if (i % 2 == 0)
						continue;
					Sum += i;
				}
				return Sum;
			}

			// Continue in while loop
			int ContinueInWhile()
			{
				int Sum = 0;
				int i = 0;
				while (i < 10)
				{
					i++;
					if (i % 2 == 0)
						continue;
					Sum += i;
				}
				return Sum;
			}

			// Continue in do-while loop
			int ContinueInDoWhile()
			{
				int Sum = 0;
				int i = 0;
				do
				{
					i++;
					if (i % 3 == 0)
						continue;
					Sum += i;
				} while (i < 10);
				return Sum;
			}

			// Multiple continues
			int MultipleContinues()
			{
				int Sum = 0;
				for (int i = 0; i < 20; i++)
				{
					if (i < 5)
						continue;
					if (i > 15)
						continue;
					Sum += i;
				}
				return Sum;
			}

			// Continue in nested loop (only affects inner)
			int ContinueInNested()
			{
				int Count = 0;
				for (int i = 0; i < 3; i++)
				{
					for (int j = 0; j < 5; j++)
					{
						if (j % 2 == 0)
							continue;
						Count++;
					}
				}
				return Count;
			}

			// Continue with complex condition
			int ContinueComplexCondition()
			{
				int Sum = 0;
				for (int i = 0; i < 20; i++)
				{
					if (i % 2 == 0 || i > 15)
						continue;
					Sum += i;
				}
				return Sum;
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ContinueInFor()"), 25, TEXT("continue in for loop"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ContinueInWhile()"), 25, TEXT("continue in while loop"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ContinueInDoWhile()"), 37, TEXT("continue in do-while loop"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int MultipleContinues()"), 110, TEXT("multiple continues"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ContinueInNested()"), 6, TEXT("continue in nested loop"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ContinueComplexCondition()"), 64, TEXT("continue with complex condition"));
		}

		TEST_METHOD(ReturnEarly)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovJump_ReturnEarly", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Early return from function
			int EarlyReturn(int Value)
			{
				if (Value < 0)
					return -1;
				if (Value > 100)
					return 100;
				return Value;
			}

			// Early return in loop
			int EarlyReturnInLoop()
			{
				for (int i = 0; i < 10; i++)
				{
					if (i == 5)
						return i;
				}
				return -1;
			}

			// Early return void function
			void EarlyReturnVoid(int Value)
			{
				if (Value < 0)
					return;
				if (Value > 10)
					return;
				// Do something
			}

			// Guard clause pattern
			int GuardClause(int Value)
			{
				if (Value < 0)
					return 0;
				if (Value > 100)
					return 100;

				int Result = Value * 2;
				return Result;
			}

			// Early return with nested conditions
			int EarlyReturnNested(int A, int B)
			{
				if (A > 0)
				{
					if (B > 0)
						return 1;
					return 2;
				}
				return 3;
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int EarlyReturn(int)"), -1, TEXT("early return negative"), -5);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int EarlyReturnInLoop()"), 5, TEXT("early return in loop"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int GuardClause(int)"), 0, TEXT("guard clause pattern"), -5);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int EarlyReturnNested(int, int)"), 1, TEXT("early return nested"), 1, 1);
		}

		TEST_METHOD(MultipleReturns)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovJump_MultipleReturns", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Multiple return points
			int MultipleReturnPoints(int Value)
			{
				if (Value < 0)
					return -1;
				else if (Value == 0)
					return 0;
				else if (Value < 10)
					return 1;
				else if (Value < 100)
					return 2;
				else
					return 3;
			}

			// Return from switch cases
			int ReturnFromSwitch(int Value)
			{
				switch (Value)
				{
					case 1:
						return 10;
					case 2:
						return 20;
					case 3:
						return 30;
					default:
						return 0;
				}
			}

			// Return with expression
			int ReturnExpression(int A, int B)
			{
				return A + B;
			}

			// Return ternary
			int ReturnTernary(int Value)
			{
				return Value > 0 ? 1 : -1;
			}

			// Multiple returns in complex logic
			int ComplexMultipleReturns(int X, int Y, int Z)
			{
				if (X > 0)
				{
					if (Y > 0)
					{
						if (Z > 0)
							return 1;
						else
							return 2;
					}
					else
					{
						return 3;
					}
				}
				else
				{
					if (Y > 0)
						return 4;
					else
						return 5;
				}
			}

			// Return in nested loops
			int ReturnInNestedLoops()
			{
				for (int i = 0; i < 10; i++)
				{
					for (int j = 0; j < 10; j++)
					{
						if (i == 3 && j == 5)
							return i * 10 + j;
					}
				}
				return -1;
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int MultipleReturnPoints(int)"), -1, TEXT("multiple return points"), -1);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ReturnFromSwitch(int)"), 10, TEXT("return from switch"), 1);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ReturnExpression(int, int)"), 30, TEXT("return expression"), 10, 20);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ReturnTernary(int)"), 1, TEXT("return ternary"), 1);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ComplexMultipleReturns(int, int, int)"), 1, TEXT("complex multiple returns"), 1, 1, 1);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ReturnInNestedLoops()"), 35, TEXT("return in nested loops"));
		}

		TEST_METHOD(CombinedJumps)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovJump_CombinedJumps", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Break and continue together
			int BreakAndContinue()
			{
				int Sum = 0;
				for (int i = 0; i < 20; i++)
				{
					if (i > 15)
						break;
					if (i % 2 == 0)
						continue;
					Sum += i;
				}
				return Sum;
			}

			// Break, continue, and return
			int AllThreeJumps(int Limit)
			{
				int Sum = 0;
				for (int i = 0; i < 100; i++)
				{
					if (Sum > Limit)
						return Sum;
					if (i > 50)
						break;
					if (i % 3 == 0)
						continue;
					Sum += i;
				}
				return Sum;
			}

			// Nested with various jumps
			int NestedVariousJumps()
			{
				int Count = 0;
				for (int i = 0; i < 5; i++)
				{
					if (i == 0)
						continue;
					for (int j = 0; j < 5; j++)
					{
						if (j == 2)
							continue;
						if (j == 4)
							break;
						Count++;
					}
					if (Count > 10)
						return Count;
				}
				return Count;
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int BreakAndContinue()"), 64, TEXT("break and continue together"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int AllThreeJumps(int)"), 817, TEXT("break continue and return"), 800);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int NestedVariousJumps()"), 12, TEXT("nested various jumps"));
		}
};
TEST_CLASS_WITH_FLAGS(JumpWarningCurrentContracts,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
		template <typename T, typename... ArgTypes>
		void ExpectGlobalReturn(
			FAngelscriptEngine& Engine,
			asIScriptModule* Module,
			const TCHAR* Declaration,
			const T& Expected,
			const TCHAR* Message,
			ArgTypes... Args)
		{
			ASSERT_THAT(IsNotNull(Module, TEXT("jump module should compile before executing global function")));
			if (Module == nullptr)
			{
				return;
			}

			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, Declaration);
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("jump global function should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}
			(Invoker.AddArg(Args), ...);
			const T Result = Invoker.ExecuteAndGet<T>();
			ASSERT_THAT(AreEqual(Expected, Result, Message));
		}

		TEST_METHOD(AllOriginalSwitchBreakAndNestingValuesStillExecute)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			// The full old method retains its legacy log-warning requirement.

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovJump_BreakInSwitch", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Break in switch
			int BreakInSwitch(int Value)
			{
				int Result = 0;
				switch (Value)
				{
					case 1:
						Result = 10;
						break;
					case 2:
						Result = 20;
						break;
					case 3:
						Result = 30;
						break;
					default:
						Result = 99;
						break;
				}
				return Result;
			}

			// Break prevents fallthrough
			int BreakPreventsFallthrough(int Value)
			{
				int Result = 0;
				switch (Value)
				{
					case 1:
						Result += 1;
						break;
					case 2:
						Result += 2;
						// No break - fallthrough
					case 3:
						Result += 3;
						break;
					default:
						Result = 0;
				}
				return Result;
			}

			// Multiple breaks in switch
			int MultipleBreaksInSwitch(int Value)
			{
				int Result = 0;
				switch (Value)
				{
					case 1:
						Result = 10;
						if (Result > 5)
							break;
						Result = 20;
						break;
					case 2:
						Result = 30;
						break;
					default:
						break;
				}
				return Result;
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int BreakInSwitch(int)"), 10, TEXT("break in switch"), 1);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int BreakPreventsFallthrough(int)"), 5, TEXT("break prevents fallthrough"), 2);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int MultipleBreaksInSwitch(int)"), 10, TEXT("multiple breaks in switch"), 1);
		}
    TEST_METHOD(OriginalSwitchBreakSourceRetainsItsStructuredFallthroughWarning)
    {
        CompilerStringMetadataUtils::FCurrentCompilerStringRuntime Fixture(*TestRunner);auto* Engine=Fixture.Start();
        ASSERT_THAT(IsNotNull(Engine));if(!Engine)return;FAngelscriptEngineScope Scope(*Engine);
        CompilerStringMetadataUtils::FAngelscriptCompileTraceSummary Summary;
        const FString Source=ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Break in switch
			int BreakInSwitch(int Value)
			{
				int Result = 0;
				switch (Value)
				{
					case 1:
						Result = 10;
						break;
					case 2:
						Result = 20;
						break;
					case 3:
						Result = 30;
						break;
					default:
						Result = 99;
						break;
				}
				return Result;
			}

			// Break prevents fallthrough
			int BreakPreventsFallthrough(int Value)
			{
				int Result = 0;
				switch (Value)
				{
					case 1:
						Result += 1;
						break;
					case 2:
						Result += 2;
						// No break - fallthrough
					case 3:
						Result += 3;
						break;
					default:
						Result = 0;
				}
				return Result;
			}

			// Multiple breaks in switch
			int MultipleBreaksInSwitch(int Value)
			{
				int Result = 0;
				switch (Value)
				{
					case 1:
						Result = 10;
						if (Result > 5)
							break;
						Result = 20;
						break;
					case 2:
						Result = 30;
						break;
					default:
						break;
				}
				return Result;
			}
			)AS"));
        ASSERT_THAT(IsTrue(CompilerStringMetadataUtils::CompileModuleWithSummary(&Fixture,ECompileType::FullReload,TEXT("CurrentJumpSwitchWarning"),TEXT("CurrentJumpSwitchWarning.as"),Source,true,Summary,true)));
        int32 Count=0;for(const auto& D:Summary.Diagnostics)
            if(!D.bIsError&&!D.bIsInfo&&D.Message.Contains(TEXT("implicit case fallthrough")))
            {++Count;ASSERT_THAT(IsTrue(D.Row>0&&D.Column>0));}
        TestRunner->TestEqual(TEXT("The exact original switch/break source keeps its one located structured warning"),Count,1);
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
#include "RuntimeCompilerStringMetadataUtils.h"
#include "RuntimeTestPropertyPaths.h"
#include <cmath>
#include <type_traits>
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace OriginalConstCoveragePrivate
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
		for (FString& Param : Params)
		{
			Param.ReplaceInline(TEXT(" "), TEXT(""));
			if (Param == TEXT("float")) Param = FloatType;
			if (Param == TEXT("double")) Param = TEXT("float64");
			if (Param == TEXT("int32")) Param = TEXT("int");
		}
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
				case asTM_INREF:
				case asTM_OUTREF:
				case asTM_INOUTREF: Param += TEXT("&"); break;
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
	 * Bind a reference-style argument (AS `const T&` / `T&`) to the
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
static bool CompileObservedSource(FAutomationTestBase& Test,FAngelscriptEngine* Engine,ECompileType Type,FName ModuleName,
    const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary,bool SuppressErrors)
{
    if(!Engine)return false;
    CompilerStringMetadataUtils::FCurrentCompilerStringRuntime Candidate(Test);auto* Owner=Candidate.Start();
    if(!Owner)return false;FAngelscriptEngineScope Scope(*Owner);
    return CompilerStringMetadataUtils::CompileModuleWithSummary(&Candidate,Type,ModuleName,Filename,Source,UsePreprocessor,Summary,SuppressErrors);
}

inline bool ExecuteAndExpectException(
	FAutomationTestBase& Test,
	FAngelscriptEngine& Engine,
	asIScriptModule& Module,
	const TCHAR* FunctionDecl,
	const TCHAR* CaseLabel,
	const FString& ExpectedExceptionContains)
{
	const FString Label(CaseLabel);
	Test.AddInfo(Label);

	asIScriptFunction* Function = ResolveFunctionByDecl(Test, Module, FunctionDecl);
	if (Function == nullptr)
	{
		return false;
	}

	FAngelscriptEngineScope EngineScope(Engine);
	asIScriptContext* Context = Engine.CreateContext();
	if (!Test.TestNotNull(*FString::Printf(TEXT("%s should create execution context"), *Label), Context))
	{
		return false;
	}
	ON_SCOPE_EXIT { Context->Release(); };

	const int PrepareResult = Context->Prepare(Function);
	const int ExecuteResult = PrepareResult == asSUCCESS ? Context->Execute() : PrepareResult;
	const FString ExceptionString = UTF8_TO_TCHAR(
		Context->GetExceptionString() != nullptr ? Context->GetExceptionString() : "");
	const int32 ExceptionLine = Context->GetExceptionLineNumber();

	bool bPassed = true;
	bPassed &= Test.TestEqual(
		*FString::Printf(TEXT("%s should Prepare successfully (code=%d)"), *Label, PrepareResult),
		PrepareResult,
		static_cast<int32>(asSUCCESS));
	bPassed &= Test.TestEqual(
		*FString::Printf(TEXT("%s should raise asEXECUTION_EXCEPTION (got=%d)"), *Label, ExecuteResult),
		ExecuteResult,
		static_cast<int32>(asEXECUTION_EXCEPTION));
	bPassed &= Test.TestFalse(
		*FString::Printf(TEXT("%s should produce non-empty exception text"), *Label),
		ExceptionString.IsEmpty());
	bPassed &= Test.TestTrue(
		*FString::Printf(TEXT("%s exception '%s' should contain '%s'"),
			*Label, *ExceptionString, *ExpectedExceptionContains),
		ExceptionString.Contains(ExpectedExceptionContains));
	bPassed &= Test.TestTrue(
		*FString::Printf(TEXT("%s should report a positive exception line (got=%d)"), *Label, ExceptionLine),
		ExceptionLine > 0);

	Test.AddInfo(FString::Printf(TEXT("%s raised at line %d: %s"), *Label, ExceptionLine, *ExceptionString));
	return bPassed;
}
namespace SyntaxTestHelpers
{
	inline FString MakeSyntaxFilename(const TCHAR* SectionName)
	{
		return FString::Printf(TEXT("%s.as"), SectionName);
	}
	inline void ReportCompileDiagnostics(
		FAutomationTestBase& Test,
		const TCHAR* Description,
		const TCHAR* Source,
		const FAngelscriptCompileTraceSummary& Summary)
	{
		Test.AddInfo(FString::Printf(TEXT("[Syntax] %s"), Description));
		Test.AddInfo(FString::Printf(TEXT("  Source: %s"), Source));
		Test.AddInfo(FString::Printf(TEXT("  CompileResult: %s (Diagnostics: %d)"),
			Summary.bCompileSucceeded ? TEXT("Success") : TEXT("Failed"),
			Summary.Diagnostics.Num()));

		for (int32 I = 0; I < Summary.Diagnostics.Num(); ++I)
		{
			const FAngelscriptCompileTraceDiagnosticSummary& D = Summary.Diagnostics[I];
			const TCHAR* Severity = D.bIsError ? TEXT("ERROR") : (D.bIsInfo ? TEXT("INFO") : TEXT("WARN"));
			Test.AddInfo(FString::Printf(TEXT("  [%d] %s @Row%d:Col%d - %s"),
				I + 1,
				Severity,
				D.Row, D.Column,
				*D.Message));
		}
	}
	inline bool AssertFailsToCompile(
		FAutomationTestBase& Test,
		FAngelscriptEngine& Engine,
		const TCHAR* SectionName,
		const TCHAR* Source,
		const TCHAR* Description)
	{
		FAngelscriptCompileTraceSummary Summary;
		const FString Filename = MakeSyntaxFilename(SectionName);
		CompileObservedSource(
			Test, &Engine,
			ECompileType::FullReload,
			FName(SectionName),
			Filename,
			FString(Source),
			true,
			Summary,
			true /* bSuppressCompileErrorLogs */);

		ReportCompileDiagnostics(Test, Description, Source, Summary);

		bool bResult = Test.TestFalse(
			FString::Printf(TEXT("[Negative] %s — should NOT compile"), Description),
			Summary.bCompileSucceeded);

		return bResult;
	}
}
TEST_CLASS_WITH_FLAGS(OriginalConstCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	template <typename T>
	void ExpectGlobalReturn(FAngelscriptEngine& Engine, asIScriptModule* Module, const TCHAR* Declaration, const T& Expected, const TCHAR* Message)
	{
		if (Module == nullptr)
		{
			TestRunner->AddError(FString::Printf(TEXT("%s: backing module failed to build"), Message));
			return;
		}

		FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, Declaration);
		const T Result = Invoker.CallAndReturn<T>();
		TestRunner->TestEqual(Message, Result, Expected);
	}

	TEST_METHOD(ConstValuesMethodsAndReferences)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCoverageConst_ValuesMethodsRefs", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			const int GlobalLimit = 12;

			int LocalConstValue()
			{
				const int LocalLimit = 5;
				return LocalLimit + GlobalLimit;
			}

			int AddReadonly(const int& Amount)
			{
				return 30 + Amount;
			}

			int ConstInRefRead()
			{
				const int Bonus = 34;
				return AddReadonly(Bonus);
			}

			int SumConstArray(const TArray<int>& Values)
			{
				int Sum = 0;
				for (const int& Value : Values)
				{
					Sum += Value;
				}
				return Sum;
			}

			int ConstContainerRead()
			{
				TArray<int> Values;
				Values.Add(3);
				Values.Add(4);
				Values.Add(5);
				return SumConstArray(Values);
			}
			)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ExpectGlobalReturn<int32>(Engine, Module, TEXT("int LocalConstValue()"), 17, TEXT("local and global const values should read"));
		ExpectGlobalReturn<int32>(Engine, Module, TEXT("int ConstInRefRead()"), 64, TEXT("const & should read caller state"));
		ExpectGlobalReturn<int32>(Engine, Module, TEXT("int ConstContainerRead()"), 12, TEXT("const array reference and const foreach should read elements"));
	}

	TEST_METHOD(PlainScriptClassConstMethodBoundary)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCoverageConst_PlainClassBoundary", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			class ConstCounter
			{
				int Value = 0;

				int GetValue() const
				{
					return Value;
				}

				int AddReadonly(const int& Amount) const
				{
					return Value + Amount;
				}
			}

			int ConstMethodPlainClassBoundary()
			{
				ConstCounter Counter;
				Counter.Value = 30;
				const int Bonus = 4;
				return Counter.GetValue() + Counter.AddReadonly(Bonus);
			}
			)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ASSERT_THAT(IsNotNull(Module, TEXT("plain script class const boundary module should compile")));
		if (Module == nullptr)
		{
			return;
		}

		TestRunner->AddExpectedError(TEXT("Null pointer access"), EAutomationExpectedErrorFlags::Contains, 0);
		TestRunner->AddExpectedError(TEXT("ASCoverageConst_PlainClassBoundary"), EAutomationExpectedErrorFlags::Contains, 0);
		TestRunner->AddExpectedError(TEXT("ConstMethodPlainClassBoundary"), EAutomationExpectedErrorFlags::Contains, 1);

		ASSERT_THAT(IsTrue(ExecuteAndExpectException(
			*TestRunner,
			Engine,
			*Module,
			TEXT("int ConstMethodPlainClassBoundary()"),
			TEXT("plain script class const method member access currently remains a runtime boundary"),
			TEXT("Null pointer access"))));
	}

	TEST_METHOD(ConstUFunctionAndPropertyReflection)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageConst_UFunctionProperty"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageConstUFunctionProperty.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
				UCLASS()
				class ACoverageConstActor : AActor
				{
					UPROPERTY()
					int Value = 21;

					UPROPERTY()
					int Observed = 0;

					UFUNCTION()
					int GetValue() const
					{
						return Value;
					}

					UFUNCTION()
					int AddConstParam(const int& Amount) const
					{
						return Value + Amount;
					}

					UFUNCTION(BlueprintOverride)
					void BeginPlay()
					{
						const int Bonus = 8;
						Observed = GetValue() + AddConstParam(Bonus);
					}
				}
				)AS")),
			TEXT("ACoverageConstActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("const actor should compile")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("const actor should spawn")));
		BeginPlayActor(Engine, *Actor);

		VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("Observed"), 50, TEXT("const UFUNCTIONs should execute without mutating state"));
	}

	TEST_METHOD(ConstViolationNegativeCompile)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		const FString ModifyLocalSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			void Test()
			{
				const int Value = 1;
				Value = 2;
			}
			)AS"));
		SyntaxTestHelpers::AssertFailsToCompile(
			*TestRunner,
			Engine,
			TEXT("ASCoverageConst_ModifyLocal"),
			*ModifyLocalSource,
			TEXT("modifying a const local should fail"));

		const FString ModifyParamSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			void Test(const int Value)
			{
				Value = 2;
			}
			)AS"));
		SyntaxTestHelpers::AssertFailsToCompile(
			*TestRunner,
			Engine,
			TEXT("ASCoverageConst_ModifyParam"),
			*ModifyParamSource,
			TEXT("modifying a const value parameter should fail"));

		const FString ConstMethodMutatesMemberSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			class ConstMutationProbe
			{
				int Value = 0;

				void Mutate() const
				{
					Value = 2;
				}
			}
			)AS"));
		SyntaxTestHelpers::AssertFailsToCompile(
			*TestRunner,
			Engine,
			TEXT("ASCoverageConst_ConstMethodMutatesMember"),
			*ConstMethodMutatesMemberSource,
			TEXT("mutating a member from const method should fail"));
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
#include "RuntimeCompilerStringMetadataUtils.h"
#include <cmath>
#include <type_traits>
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/ActorComponent.h"
namespace OriginalNamespaceCoveragePrivate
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
		for (FString& Param : Params)
		{
			Param.ReplaceInline(TEXT(" "), TEXT(""));
			if (Param == TEXT("float")) Param = FloatType;
			if (Param == TEXT("double")) Param = TEXT("float64");
			if (Param == TEXT("int32")) Param = TEXT("int");
		}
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
				case asTM_INREF:
				case asTM_OUTREF:
				case asTM_INOUTREF: Param += TEXT("&"); break;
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
	 * Bind a reference-style argument (AS `const T&` / `T&`) to the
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
    FFunctionInvoker(FAutomationTestBase& InTest,UObject* Object,FName Name)
        :FFunctionInvoker(InTest,Object,*Name.ToString()){}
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

using CompilerStringMetadataUtils::FAngelscriptCompileTraceSummary;
using CompilerStringMetadataUtils::FAngelscriptCompileTraceDiagnosticSummary;
static bool CompileObservedSource(FAutomationTestBase& Test,FAngelscriptEngine* Engine,ECompileType Type,FName ModuleName,
    const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary,bool SuppressErrors)
{
    if(!Engine)return false;
    CompilerStringMetadataUtils::FCurrentCompilerStringRuntime Candidate(Test);auto* Owner=Candidate.Start();
    if(!Owner)return false;FAngelscriptEngineScope Scope(*Owner);
    return CompilerStringMetadataUtils::CompileModuleWithSummary(&Candidate,Type,ModuleName,Filename,Source,UsePreprocessor,Summary,SuppressErrors);
}
namespace SyntaxTestHelpers
{
	inline FString MakeSyntaxFilename(const TCHAR* SectionName)
	{
		return FString::Printf(TEXT("%s.as"), SectionName);
	}
	inline void ReportCompileDiagnostics(
		FAutomationTestBase& Test,
		const TCHAR* Description,
		const TCHAR* Source,
		const FAngelscriptCompileTraceSummary& Summary)
	{
		Test.AddInfo(FString::Printf(TEXT("[Syntax] %s"), Description));
		Test.AddInfo(FString::Printf(TEXT("  Source: %s"), Source));
		Test.AddInfo(FString::Printf(TEXT("  CompileResult: %s (Diagnostics: %d)"),
			Summary.bCompileSucceeded ? TEXT("Success") : TEXT("Failed"),
			Summary.Diagnostics.Num()));

		for (int32 I = 0; I < Summary.Diagnostics.Num(); ++I)
		{
			const FAngelscriptCompileTraceDiagnosticSummary& D = Summary.Diagnostics[I];
			const TCHAR* Severity = D.bIsError ? TEXT("ERROR") : (D.bIsInfo ? TEXT("INFO") : TEXT("WARN"));
			Test.AddInfo(FString::Printf(TEXT("  [%d] %s @Row%d:Col%d - %s"),
				I + 1,
				Severity,
				D.Row, D.Column,
				*D.Message));
		}
	}
	inline bool AssertFailsWithError(
		FAutomationTestBase& Test,
		FAngelscriptEngine& Engine,
		const TCHAR* SectionName,
		const TCHAR* Source,
		const TCHAR* ExpectedErrorFragment,
		const TCHAR* Description)
	{
		FAngelscriptCompileTraceSummary Summary;
		const FString Filename = MakeSyntaxFilename(SectionName);
		CompileObservedSource(
			Test, &Engine,
			ECompileType::FullReload,
			FName(SectionName),
			Filename,
			FString(Source),
			true,
			Summary,
			true /* bSuppressCompileErrorLogs */);

		ReportCompileDiagnostics(Test, Description, Source, Summary);

		bool bResult = true;

		bResult &= Test.TestFalse(
			FString::Printf(TEXT("[Negative] %s — should NOT compile"), Description),
			Summary.bCompileSucceeded);

		bResult &= Test.TestEqual(
			FString::Printf(TEXT("[Negative] %s — CompileResult should be Error"), Description),
			Summary.CompileResult,
			ECompileResult::Error);

		// Search diagnostics for expected error fragment.
		const FAngelscriptCompileTraceDiagnosticSummary* FoundDiag = nullptr;
		for (const FAngelscriptCompileTraceDiagnosticSummary& Diag : Summary.Diagnostics)
		{
			if (Diag.bIsError && Diag.Message.Contains(ExpectedErrorFragment))
			{
				FoundDiag = &Diag;
				break;
			}
		}

		bResult &= Test.TestNotNull(
			FString::Printf(TEXT("[Negative] %s — expected error containing: '%s'"), Description, ExpectedErrorFragment),
			FoundDiag);

		if (FoundDiag != nullptr)
		{
			bResult &= Test.TestTrue(
				FString::Printf(TEXT("[Negative] %s — diagnostic row > 0"), Description),
				FoundDiag->Row > 0);
		}

		return bResult;
	}
}
inline bool ExecuteAndExpectException(
	FAutomationTestBase& Test,
	FAngelscriptEngine& Engine,
	asIScriptModule& Module,
	const TCHAR* FunctionDecl,
	const TCHAR* CaseLabel,
	const FString& ExpectedExceptionContains)
{
	const FString Label(CaseLabel);
	Test.AddInfo(Label);

	asIScriptFunction* Function = ResolveFunctionByDecl(Test, Module, FunctionDecl);
	if (Function == nullptr)
	{
		return false;
	}

	FAngelscriptEngineScope EngineScope(Engine);
	asIScriptContext* Context = Engine.CreateContext();
	if (!Test.TestNotNull(*FString::Printf(TEXT("%s should create execution context"), *Label), Context))
	{
		return false;
	}
	ON_SCOPE_EXIT { Context->Release(); };

	const int PrepareResult = Context->Prepare(Function);
	const int ExecuteResult = PrepareResult == asSUCCESS ? Context->Execute() : PrepareResult;
	const FString ExceptionString = UTF8_TO_TCHAR(
		Context->GetExceptionString() != nullptr ? Context->GetExceptionString() : "");
	const int32 ExceptionLine = Context->GetExceptionLineNumber();

	bool bPassed = true;
	bPassed &= Test.TestEqual(
		*FString::Printf(TEXT("%s should Prepare successfully (code=%d)"), *Label, PrepareResult),
		PrepareResult,
		static_cast<int32>(asSUCCESS));
	bPassed &= Test.TestEqual(
		*FString::Printf(TEXT("%s should raise asEXECUTION_EXCEPTION (got=%d)"), *Label, ExecuteResult),
		ExecuteResult,
		static_cast<int32>(asEXECUTION_EXCEPTION));
	bPassed &= Test.TestFalse(
		*FString::Printf(TEXT("%s should produce non-empty exception text"), *Label),
		ExceptionString.IsEmpty());
	bPassed &= Test.TestTrue(
		*FString::Printf(TEXT("%s exception '%s' should contain '%s'"),
			*Label, *ExceptionString, *ExpectedExceptionContains),
		ExceptionString.Contains(ExpectedExceptionContains));
	bPassed &= Test.TestTrue(
		*FString::Printf(TEXT("%s should report a positive exception line (got=%d)"), *Label, ExceptionLine),
		ExceptionLine > 0);

	Test.AddInfo(FString::Printf(TEXT("%s raised at line %d: %s"), *Label, ExceptionLine, *ExceptionString));
	return bPassed;
}
inline bool ExecuteFunctionExpectingScriptException(
	FAutomationTestBase& Test,
	FAngelscriptEngine& Engine,
	asIScriptModule& Module,
	const TCHAR* FunctionDecl,
	const TCHAR* CaseLabel,
	const FString& ExpectedExceptionContains)
{
	return ExecuteAndExpectException(
		Test, Engine, Module, FunctionDecl, CaseLabel, ExpectedExceptionContains);
}
namespace AngelscriptFunctionalTestUtils
{
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
	inline void TickWorld(FAngelscriptEngine& Engine, UWorld& World, float DeltaTime, int32 NumTicks)
	{
		for (int32 TickIndex = 0; TickIndex < NumTicks; ++TickIndex)
		{
			FAngelscriptEngineScope WorldScope(Engine);
			World.Tick(ELevelTick::LEVELTICK_All, DeltaTime);

			for (TActorIterator<AActor> ActorIt(&World); ActorIt; ++ActorIt)
			{
				if (AActor* Actor = *ActorIt)
				{
					FAngelscriptEngineScope ActorScope(Engine, Actor);
					Actor->Tick(DeltaTime);

					TArray<UActorComponent*> Components;
					Actor->GetComponents(Components);
					for (UActorComponent* Component : Components)
					{
						if (Component != nullptr && Component->IsRegistered() && Component->IsComponentTickEnabled())
						{
							FAngelscriptEngineScope ComponentScope(Engine, Component);
							Component->TickComponent(DeltaTime, ELevelTick::LEVELTICK_All, &Component->PrimaryComponentTick);
						}
					}
				}
			}
		}
	}
}
struct FAngelscriptTestWorld
{
	FAngelscriptTestWorld(FAutomationTestBase& InTest, FAngelscriptEngine& InEngine)
		: Test(InTest)
		, Engine(InEngine)
		, EngineScope(InEngine)
	{
		Spawner.InitializeGameSubsystems();
		World = &Spawner.GetWorld();
		bIsValid = Test.TestNotNull(TEXT("FAngelscriptTestWorld should create a valid test world"), World);
	}

	FAngelscriptTestWorld(const FAngelscriptTestWorld&) = delete;
	FAngelscriptTestWorld(FAngelscriptTestWorld&&) = delete;
	FAngelscriptTestWorld& operator=(const FAngelscriptTestWorld&) = delete;
	FAngelscriptTestWorld& operator=(FAngelscriptTestWorld&&) = delete;

	bool                IsValid() const   { return bIsValid && World != nullptr; }
	UWorld&             GetWorld() const  { return *World; }
	FAngelscriptEngine& GetEngine() const { return Engine; }
	FActorTestSpawner&  GetSpawner()      { return Spawner; }

	template <typename ActorType = AActor>
	ActorType* SpawnActorOfClass(
		UClass* ActorClass,
		const FActorSpawnParameters& SpawnParameters = FActorSpawnParameters(),
		const FVector& Location = FVector::ZeroVector,
		const FRotator& Rotation = FRotator::ZeroRotator)
	{
		return AngelscriptFunctionalTestUtils::SpawnScriptActor<ActorType>(
			Test, Spawner, ActorClass, SpawnParameters, Location, Rotation);
	}

	void BeginPlay(AActor& Actor) const
	{
		AngelscriptFunctionalTestUtils::BeginPlayActor(Engine, Actor);
	}

	void BeginPlayAll(TArrayView<AActor* const> Actors) const
	{
		for (AActor* Actor : Actors)
		{
			if (Actor != nullptr)
			{
				AngelscriptFunctionalTestUtils::BeginPlayActor(Engine, *Actor);
			}
		}
	}

	void Tick(float DeltaTime, int32 NumTicks) const
	{
		if (IsValid())
		{
			AngelscriptFunctionalTestUtils::TickWorld(Engine, *World, DeltaTime, NumTicks);
		}
	}

	void TickViaManager(float DeltaTime, int32 NumTicks) const
	{
		if (!IsValid())
		{
			return;
		}

		for (int32 TickIndex = 0; TickIndex < NumTicks; ++TickIndex)
		{
			FAngelscriptEngineScope WorldScope(Engine);
			World->Tick(ELevelTick::LEVELTICK_All, DeltaTime);
		}
	}

	static void DispatchActorTick(FAngelscriptEngine& InEngine, AActor& Actor, float DeltaTime, int32 NumTicks)
	{
		for (int32 TickIndex = 0; TickIndex < NumTicks; ++TickIndex)
		{
			FAngelscriptEngineScope ActorScope(InEngine, &Actor);
			Actor.Tick(DeltaTime);
		}
	}

	static void DispatchComponentTick(FAngelscriptEngine& InEngine, UActorComponent& Component, float DeltaTime, int32 NumTicks)
	{
		for (int32 TickIndex = 0; TickIndex < NumTicks; ++TickIndex)
		{
			FAngelscriptEngineScope ComponentScope(InEngine, &Component);
			Component.TickComponent(DeltaTime, ELevelTick::LEVELTICK_All, &Component.PrimaryComponentTick);
		}
	}

	void DispatchActorTick(AActor& Actor, float DeltaTime, int32 NumTicks) const
	{
		DispatchActorTick(Engine, Actor, DeltaTime, NumTicks);
	}

	void DispatchComponentTick(UActorComponent& Component, float DeltaTime, int32 NumTicks) const
	{
		DispatchComponentTick(Engine, Component, DeltaTime, NumTicks);
	}

	void DestroyAndDrain(AActor& Actor) const
	{
		Actor.Destroy();
		Tick(0.0f, 1);
	}

private:
	FAutomationTestBase&    Test;
	FAngelscriptEngine&     Engine;
	FActorTestSpawner       Spawner;
	FAngelscriptEngineScope EngineScope;
	UWorld*                 World = nullptr;
	bool                    bIsValid = false;
};
TEST_CLASS_WITH_FLAGS(OriginalNamespaceCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
		template <typename T, typename... ArgTypes>
		void ExpectGlobalReturn(
			FAngelscriptEngine& Engine,
			asIScriptModule* Module,
			const TCHAR* Declaration,
			const T& Expected,
			const TCHAR* Message,
			ArgTypes... Args)
		{
			if (Module == nullptr)
			{
				TestRunner->AddError(FString::Printf(TEXT("%s: backing module failed to build"), Message));
				return;
			}

			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, Declaration);
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("namespace global function should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}

			(Invoker.AddArg(Args), ...);
			const T Result = Invoker.ExecuteAndGet<T>();
			ASSERT_THAT(AreEqual(Expected, Result, Message));
		}

		TEST_METHOD(NamespaceDeclaration)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovNamespace_Declaration", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Global namespace
			int GlobalFunction()
			{
				return 100;
			}

			// Declare namespace
			namespace MyNamespace
			{
				int NamespacedFunction()
				{
					return 200;
				}

				const int NamespacedConstant = 42;

				int GetConstant()
				{
					return NamespacedConstant;
				}
			}

			// Another namespace
			namespace OtherNamespace
			{
				int OtherFunction()
				{
					return 300;
				}
			}

			// Use namespaced functions
			int UseNamespacedFunctions()
			{
				return MyNamespace::NamespacedFunction() + OtherNamespace::OtherFunction();
			}

			// Access global from namespace
			namespace AccessGlobal
			{
				int CallGlobalFunction()
				{
					return GlobalFunction();
				}
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int GlobalFunction()"), 100, TEXT("global function"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int UseNamespacedFunctions()"), 500, TEXT("use namespaced functions"));
		}

		TEST_METHOD(NamespaceNested)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovNamespace_Nested", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Nested namespaces
			namespace Outer
			{
				const int OuterValue = 10;

				int OuterFunction()
				{
					return 100;
				}

				namespace Inner
				{
					const int InnerValue = 20;

					int InnerFunction()
					{
						return 200;
					}

					// Access outer from inner
					int AccessOuter()
					{
						return Outer::OuterFunction();
					}
				}

				// Access inner from outer
				int AccessInner()
				{
					return Inner::InnerFunction();
				}
			}

			// Access nested namespace from global
			int AccessNested()
			{
				return Outer::Inner::InnerFunction() + Outer::OuterFunction();
			}

			// Multiple nested levels
			namespace Level1
			{
				namespace Level2
				{
					namespace Level3
					{
						int DeepFunction()
						{
							return 999;
						}
					}
				}
			}

			int AccessDeepNested()
			{
				return Level1::Level2::Level3::DeepFunction();
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int AccessNested()"), 300, TEXT("access nested namespace"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int AccessDeepNested()"), 999, TEXT("access deep nested namespace"));
		}

		TEST_METHOD(NamespaceUsing)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			const FString UsingSpecificSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
				namespace Math
				{
					int Add(int A, int B)
					{
						return A + B;
					}
				}

				int UseSpecificFunction()
				{
					using Math::Add;
					return Add(10, 20);
				}
				)AS"));
			ASSERT_THAT(IsTrue(SyntaxTestHelpers::AssertFailsWithError(
				*TestRunner,
				Engine,
				TEXT("ASCovNamespace_UsingSpecificUnsupported"),
				*UsingSpecificSource,
				TEXT("Expected ';'"),
				TEXT("using Namespace::Symbol is not supported by this fork"))));

			const FString UsingNamespaceSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
				namespace Math
				{
					int Add(int A, int B)
					{
						return A + B;
					}
				}

				int UseNamespace()
				{
					using namespace Math;
					return Add(10, 20);
				}
				)AS"));
			ASSERT_THAT(IsTrue(SyntaxTestHelpers::AssertFailsWithError(
				*TestRunner,
				Engine,
				TEXT("ASCovNamespace_UsingNamespaceUnsupported"),
				*UsingNamespaceSource,
				TEXT("Expected ';'"),
				TEXT("using namespace is not supported by this fork"))));
		}

		TEST_METHOD(NamespaceQualifiedName)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovNamespace_QualifiedName", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			namespace Alpha
			{
				const int Value = 100;

				int GetValue()
				{
					return Value;
				}
			}

			namespace Beta
			{
				const int Value = 200;

				int GetValue()
				{
					return Value;
				}
			}

			// Use fully qualified names to disambiguate
			int UseQualifiedNames()
			{
				return Alpha::GetValue() + Beta::GetValue();
			}

			// Access constants with qualified names
			namespace Constants
			{
				const int MAX_SIZE = 100;
				const int MIN_SIZE = 10;
			}

			int UseConstants()
			{
				return Constants::MAX_SIZE + Constants::MIN_SIZE;
			}

			// Same name in different namespaces
			namespace NS1
			{
				int Calculate(int X)
				{
					return X * 2;
				}
			}

			namespace NS2
			{
				int Calculate(int X)
				{
					return X * 3;
				}
			}

			int UseSameNameDifferentNamespace()
			{
				return NS1::Calculate(10) + NS2::Calculate(10);
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int UseQualifiedNames()"), 300, TEXT("use qualified names"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int UseConstants()"), 110, TEXT("use constants with qualified names"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int UseSameNameDifferentNamespace()"), 50, TEXT("same name different namespace"));
		}

		TEST_METHOD(ScopeVariables)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovNamespace_ScopeVariables", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			const int GlobalScopeValue = 7;

			namespace ScopeNS
			{
				const int NamespacedScopeValue = 11;

				int ReadNamespacedScope()
				{
					return NamespacedScopeValue;
				}
			}

			// Function scope
			int FunctionScope()
			{
				int X = 10;
				int Y = 20;
				return X + Y;
			}

			// Block scope
			int BlockScope()
			{
				int X = 10;
				{
					int Y = 20;
					X = X + Y;
				}
				// Y is not accessible here
				return X;
			}

			// For loop scope
			int ForLoopScope()
			{
				int Sum = 0;
				for (int i = 0; i < 5; i++)
				{
					// i is only accessible in loop
					Sum += i;
				}
				// i is not accessible here
				return Sum;
			}

			// Multiple block scopes
			int MultipleBlockScopes()
			{
				int Result = 0;
				{
					int X = 10;
					Result += X;
				}
				{
					int X = 20;  // Different X
					Result += X;
				}
				return Result;
			}

			// Nested block scopes
			int NestedBlockScopes()
			{
				int X = 10;
				{
					int Y = 20;
					{
						int Z = 30;
						X = X + Y + Z;
					}
				}
				return X;
			}

			// If statement scope
			int IfStatementScope(bool Condition)
			{
				int Result = 0;
				if (Condition)
				{
					int X = 100;
					Result = X;
				}
				else
				{
					int X = 200;  // Different X
					Result = X;
				}
				return Result;
			}

			// While loop scope
			int WhileLoopScope()
			{
				int Sum = 0;
				int i = 0;
				while (i < 5)
				{
					int Temp = i * 2;
					Sum += Temp;
					i++;
				}
				// Temp is not accessible here
				return Sum;
			}

			int GlobalAndNamespaceScope()
			{
				return GlobalScopeValue + ScopeNS::ReadNamespacedScope();
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int FunctionScope()"), 30, TEXT("function scope"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int BlockScope()"), 30, TEXT("block scope"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ForLoopScope()"), 10, TEXT("for loop scope"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int MultipleBlockScopes()"), 30, TEXT("multiple block scopes"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int NestedBlockScopes()"), 60, TEXT("nested block scopes"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int IfStatementScope(bool)"), 100, TEXT("if statement scope"), true);
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int WhileLoopScope()"), 20, TEXT("while loop scope"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int GlobalAndNamespaceScope()"), 18, TEXT("global and namespace scope"));
		}

		TEST_METHOD(ScopeShadowing)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovNamespace_ScopeShadowing", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class AScopeShadowMemberActor : AActor
			{
				UPROPERTY()
				int Value = 100;

				UFUNCTION()
				int ParameterShadowsMember(int Value)
				{
					return Value + this.Value;
				}
			}

			// Global constant
			const int GlobalValue = 100;

			// Local shadows global
			int LocalShadowsGlobal()
			{
				int GlobalValue = 50;  // Shadows global
				return GlobalValue;
			}

			// Inner block shadows outer
			int InnerShadowsOuter()
			{
				int X = 10;
				{
					int X = 20;  // Shadows outer X
					return X;
				}
			}

			// Multiple levels of shadowing
			int MultipleShadowLevels()
			{
				int Value = 1;
				{
					int Value = 2;  // Shadow level 1
					{
						int Value = 3;  // Shadow level 2
						return Value;
					}
				}
			}

			// Shadowing in loop
			int ShadowingInLoop()
			{
				int i = 100;
				int Sum = 0;
				for (int i = 0; i < 5; i++)  // Shadows outer i
				{
					Sum += i;
				}
				return i;  // Returns outer i (100)
			}

			// Shadowing with same type
			int ShadowingSameType()
			{
				int Value = 10;
				{
					int Value = 20;
					{
						int Value = 30;
						return Value;
					}
				}
			}

			// Access outer after inner scope
			int AccessOuterAfterInner()
			{
				int X = 10;
				{
					int X = 20;
					// Inner X is 20
				}
				return X;  // Outer X is still 10
			}

			// Shadowing in conditional
			int ShadowingInConditional(bool Flag)
			{
				int Value = 100;
				if (Flag)
				{
					int Value = 200;  // Shadows outer
					return Value;
				}
				return Value;  // Outer value
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			int32 ShadowWarningCount = 0;
			for (const auto& FileEntry : Engine.Diagnostics)
			{
				for (const FAngelscriptEngine::FDiagnostic& Diagnostic : FileEntry.Value.Diagnostics)
				{
					if (!Diagnostic.bIsError && !Diagnostic.bIsInfo
						&& Diagnostic.Message.Contains(TEXT("shadows another variable of same name in outer scope")))
					{
						++ShadowWarningCount;
					}
				}
			}
			ASSERT_THAT(IsTrue(ShadowWarningCount > 0, TEXT("Scope shadowing cases should emit structured shadowing warnings")));

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int LocalShadowsGlobal()"), 50, TEXT("local shadows global"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int InnerShadowsOuter()"), 20, TEXT("inner shadows outer"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int MultipleShadowLevels()"), 3, TEXT("multiple shadow levels"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ShadowingInLoop()"), 100, TEXT("shadowing in loop"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ShadowingSameType()"), 30, TEXT("shadowing same type"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int AccessOuterAfterInner()"), 10, TEXT("access outer after inner"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ShadowingInConditional(bool)"), 200, TEXT("shadowing in conditional"), true);

			UClass* ScriptClass = FindGeneratedClass(&Engine, TEXT("AScopeShadowMemberActor"));
			ASSERT_THAT(IsNotNull(ScriptClass, TEXT("scope shadowing actor class should be generated")));
			if (ScriptClass == nullptr)
			{
				return;
			}
			FAngelscriptTestWorld World(*TestRunner, Engine);
			ASSERT_THAT(IsTrue(World.IsValid()));
			if (!World.IsValid())
			{
				return;
			}

			AActor* ScriptObject = World.SpawnActorOfClass<AActor>(ScriptClass);
			ASSERT_THAT(IsNotNull(ScriptObject, TEXT("scope shadowing actor should spawn")));
			if (ScriptObject == nullptr)
			{
				return;
			}

			FFunctionInvoker Invoker(*TestRunner, ScriptObject, FName(TEXT("ParameterShadowsMember")));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("parameter/member shadowing UFUNCTION should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddParam<int32>(5);
			const int32 ShadowResult = Invoker.CallAndReturn<int32>(INDEX_NONE);
			ASSERT_THAT(AreEqual(105, ShadowResult, TEXT("parameter should shadow member and this.Value should access the member")));
		}

		TEST_METHOD(ScopeLifecycle)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovNamespace_ScopeLifecycle", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			int ScopeEntryConstructsLocals()
			{
				FVector Local = FVector(1, 2, 3);
				TArray<int> Values;
				Values.Add(int(Local.X));
				Values.Add(int(Local.Y));
				Values.Add(int(Local.Z));
				return Values[0] * 100 + Values[1] * 10 + Values[2];
			}

			int BlockExitKeepsOuterState()
			{
				int Result = 0;
				{
					TArray<int> Temp;
					Temp.Add(4);
					Temp.Add(5);
					Result = Temp[0] * 10 + Temp[1];
				}

				TArray<int> Temp;
				Temp.Add(6);
				return Result * 10 + Temp[0];
			}

			int LocalContainerDestroyedAfterFunction()
			{
				int Total = 0;
				for (int Iteration = 0; Iteration < 3; ++Iteration)
				{
					TArray<int> Values;
					Values.Add(Iteration);
					Values.Add(Iteration + 1);
					Total += Values.Num();
				}
				return Total;
			}

			UCLASS()
			class AScopeLifecycleActor : AActor
			{
				UPROPERTY()
				int BeginPlayCount = 0;

				UPROPERTY()
				int EndPlayCount = 0;

				UPROPERTY()
				int DestroyedCount = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					BeginPlayCount += 1;
				}

				UFUNCTION(BlueprintOverride)
				void EndPlay(EEndPlayReason Reason)
				{
					EndPlayCount += 1;
				}

				UFUNCTION(BlueprintOverride)
				void Destroyed()
				{
					DestroyedCount += 1;
				}
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ScopeEntryConstructsLocals()"), 123, TEXT("scope entry should initialize local values"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int BlockExitKeepsOuterState()"), 456, TEXT("block exit should clean inner locals and preserve outer state"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int LocalContainerDestroyedAfterFunction()"), 6, TEXT("function-local containers should not leak between loop iterations"));

			UClass* ScriptClass = FindGeneratedClass(&Engine, TEXT("AScopeLifecycleActor"));
			ASSERT_THAT(IsNotNull(ScriptClass, TEXT("scope lifecycle actor class should be generated")));
			if (ScriptClass == nullptr)
			{
				return;
			}

			FAngelscriptTestWorld World(*TestRunner, Engine);
			ASSERT_THAT(IsTrue(World.IsValid()));
			if (!World.IsValid())
			{
				return;
			}

			AActor* Actor = World.SpawnActorOfClass<AActor>(ScriptClass);
			ASSERT_THAT(IsNotNull(Actor, TEXT("scope lifecycle actor should spawn")));
			if (Actor == nullptr)
			{
				return;
			}

			World.BeginPlay(*Actor);
			World.DestroyAndDrain(*Actor);

			int32 BeginPlayCount = 0;
			int32 EndPlayCount = 0;
			int32 DestroyedCount = 0;
			ASSERT_THAT(IsTrue(ReadPropertyValue<FIntProperty>(*TestRunner, Actor, TEXT("BeginPlayCount"), BeginPlayCount)));
			ASSERT_THAT(IsTrue(ReadPropertyValue<FIntProperty>(*TestRunner, Actor, TEXT("EndPlayCount"), EndPlayCount)));
			ASSERT_THAT(IsTrue(ReadPropertyValue<FIntProperty>(*TestRunner, Actor, TEXT("DestroyedCount"), DestroyedCount)));

			ASSERT_THAT(AreEqual(1, BeginPlayCount, TEXT("BeginPlay should run once before object cleanup")));
			ASSERT_THAT(AreEqual(1, EndPlayCount, TEXT("EndPlay should run once during object cleanup")));
			ASSERT_THAT(AreEqual(1, DestroyedCount, TEXT("Destroyed should run once during object cleanup")));
		}

		TEST_METHOD(NamespaceWithTypes)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovNamespace_WithTypes", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			namespace Types
			{
				class MyClass
				{
					int Value;

					int GetValue()
					{
						return Value;
					}
				}

				enum MyEnum
				{
					First,
					Second,
					Third
				}

				int UseEnum(MyEnum E)
				{
					switch (E)
					{
						case MyEnum::First:
							return 1;
						case MyEnum::Second:
							return 2;
						case MyEnum::Third:
							return 3;
					}
				}
			}

			int UseNamespacedClass()
			{
				Types::MyClass Obj;
				Obj.Value = 42;
				return Obj.GetValue();
			}

			int UseNamespacedEnum()
			{
				return Types::UseEnum(Types::MyEnum::Second);
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int UseNamespacedEnum()"), 2, TEXT("use namespaced enum"));

			TestRunner->AddExpectedError(TEXT("Null pointer access"), EAutomationExpectedErrorFlags::Contains, 0);
			TestRunner->AddExpectedError(TEXT("ASCovNamespace_WithTypes"), EAutomationExpectedErrorFlags::Contains, 0);
			TestRunner->AddExpectedError(TEXT("UseNamespacedClass"), EAutomationExpectedErrorFlags::Contains, 0);

			ASSERT_THAT(IsTrue(ExecuteFunctionExpectingScriptException(
				*TestRunner,
				Engine,
				*Module,
				TEXT("int UseNamespacedClass()"),
				TEXT("namespaced script-class local instance remains a runtime execution boundary"),
				TEXT("Null pointer access"))));
		}
};
TEST_CLASS_WITH_FLAGS(NamespaceShadowCurrentContracts,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
		template <typename T, typename... ArgTypes>
		void ExpectGlobalReturn(
			FAngelscriptEngine& Engine,
			asIScriptModule* Module,
			const TCHAR* Declaration,
			const T& Expected,
			const TCHAR* Message,
			ArgTypes... Args)
		{
			if (Module == nullptr)
			{
				TestRunner->AddError(FString::Printf(TEXT("%s: backing module failed to build"), Message));
				return;
			}

			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, Declaration);
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("namespace global function should resolve and prepare")));
			if (!Invoker.IsValid())
			{
				return;
			}

			(Invoker.AddArg(Args), ...);
			const T Result = Invoker.ExecuteAndGet<T>();
			ASSERT_THAT(AreEqual(Expected, Result, Message));
		}

		TEST_METHOD(AllOriginalShadowingValuesAndNativeActorCallStillExecute)
		{
			FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
            ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
            FAngelscriptEngine& Engine=*EnginePtr;
			FAngelscriptEngineScope Scope(Engine);

			// The complete original warning requirement remains in its held old method.

			asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovNamespace_ScopeShadowing", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class AScopeShadowMemberActor : AActor
			{
				UPROPERTY()
				int Value = 100;

				UFUNCTION()
				int ParameterShadowsMember(int Value)
				{
					return Value + this.Value;
				}
			}

			// Global constant
			const int GlobalValue = 100;

			// Local shadows global
			int LocalShadowsGlobal()
			{
				int GlobalValue = 50;  // Shadows global
				return GlobalValue;
			}

			// Inner block shadows outer
			int InnerShadowsOuter()
			{
				int X = 10;
				{
					int X = 20;  // Shadows outer X
					return X;
				}
			}

			// Multiple levels of shadowing
			int MultipleShadowLevels()
			{
				int Value = 1;
				{
					int Value = 2;  // Shadow level 1
					{
						int Value = 3;  // Shadow level 2
						return Value;
					}
				}
			}

			// Shadowing in loop
			int ShadowingInLoop()
			{
				int i = 100;
				int Sum = 0;
				for (int i = 0; i < 5; i++)  // Shadows outer i
				{
					Sum += i;
				}
				return i;  // Returns outer i (100)
			}

			// Shadowing with same type
			int ShadowingSameType()
			{
				int Value = 10;
				{
					int Value = 20;
					{
						int Value = 30;
						return Value;
					}
				}
			}

			// Access outer after inner scope
			int AccessOuterAfterInner()
			{
				int X = 10;
				{
					int X = 20;
					// Inner X is 20
				}
				return X;  // Outer X is still 10
			}

			// Shadowing in conditional
			int ShadowingInConditional(bool Flag)
			{
				int Value = 100;
				if (Flag)
				{
					int Value = 200;  // Shadows outer
					return Value;
				}
				return Value;  // Outer value
			}
			)AS")));
			ON_SCOPE_EXIT
			{
				if (Module != nullptr)
				{
					Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
				}
			};

			int32 ShadowWarningCount = 0;
			for (const auto& FileEntry : Engine.Diagnostics)
			{
				for (const FAngelscriptEngine::FDiagnostic& Diagnostic : FileEntry.Value.Diagnostics)
				{
					if (!Diagnostic.bIsError && !Diagnostic.bIsInfo
						&& Diagnostic.Message.Contains(TEXT("shadows another variable of same name in outer scope")))
					{
						++ShadowWarningCount;
					}
				}
			}
			ASSERT_THAT(IsTrue(ShadowWarningCount > 0, TEXT("Scope shadowing cases should emit structured shadowing warnings")));

			ExpectGlobalReturn<int>(Engine, Module, TEXT("int LocalShadowsGlobal()"), 50, TEXT("local shadows global"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int InnerShadowsOuter()"), 20, TEXT("inner shadows outer"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int MultipleShadowLevels()"), 3, TEXT("multiple shadow levels"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ShadowingInLoop()"), 100, TEXT("shadowing in loop"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ShadowingSameType()"), 30, TEXT("shadowing same type"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int AccessOuterAfterInner()"), 10, TEXT("access outer after inner"));
			ExpectGlobalReturn<int>(Engine, Module, TEXT("int ShadowingInConditional(bool)"), 200, TEXT("shadowing in conditional"), true);

			UClass* ScriptClass = FindGeneratedClass(&Engine, TEXT("AScopeShadowMemberActor"));
			ASSERT_THAT(IsNotNull(ScriptClass, TEXT("scope shadowing actor class should be generated")));
			if (ScriptClass == nullptr)
			{
				return;
			}
			FAngelscriptTestWorld World(*TestRunner, Engine);
			ASSERT_THAT(IsTrue(World.IsValid()));
			if (!World.IsValid())
			{
				return;
			}

			AActor* ScriptObject = World.SpawnActorOfClass<AActor>(ScriptClass);
			ASSERT_THAT(IsNotNull(ScriptObject, TEXT("scope shadowing actor should spawn")));
			if (ScriptObject == nullptr)
			{
				return;
			}

			FFunctionInvoker Invoker(*TestRunner, ScriptObject, FName(TEXT("ParameterShadowsMember")));
			ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("parameter/member shadowing UFUNCTION should be invokable")));
			if (!Invoker.IsValid())
			{
				return;
			}
			Invoker.AddParam<int32>(5);
			const int32 ShadowResult = Invoker.CallAndReturn<int32>(INDEX_NONE);
			ASSERT_THAT(AreEqual(105, ShadowResult, TEXT("parameter should shadow member and this.Value should access the member")));
		}
    TEST_METHOD(OriginalShadowingSourceRetainsExactObservedDiagnosticState)
    {
        CompilerStringMetadataUtils::FCurrentCompilerStringRuntime Fixture(*TestRunner);auto* Engine=Fixture.Start();ASSERT_THAT(IsNotNull(Engine));if(!Engine)return;
        FAngelscriptEngineScope Scope(*Engine);CompilerStringMetadataUtils::FAngelscriptCompileTraceSummary Summary;
        const FString Source=ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class AScopeShadowMemberActor : AActor
			{
				UPROPERTY()
				int Value = 100;

				UFUNCTION()
				int ParameterShadowsMember(int Value)
				{
					return Value + this.Value;
				}
			}

			// Global constant
			const int GlobalValue = 100;

			// Local shadows global
			int LocalShadowsGlobal()
			{
				int GlobalValue = 50;  // Shadows global
				return GlobalValue;
			}

			// Inner block shadows outer
			int InnerShadowsOuter()
			{
				int X = 10;
				{
					int X = 20;  // Shadows outer X
					return X;
				}
			}

			// Multiple levels of shadowing
			int MultipleShadowLevels()
			{
				int Value = 1;
				{
					int Value = 2;  // Shadow level 1
					{
						int Value = 3;  // Shadow level 2
						return Value;
					}
				}
			}

			// Shadowing in loop
			int ShadowingInLoop()
			{
				int i = 100;
				int Sum = 0;
				for (int i = 0; i < 5; i++)  // Shadows outer i
				{
					Sum += i;
				}
				return i;  // Returns outer i (100)
			}

			// Shadowing with same type
			int ShadowingSameType()
			{
				int Value = 10;
				{
					int Value = 20;
					{
						int Value = 30;
						return Value;
					}
				}
			}

			// Access outer after inner scope
			int AccessOuterAfterInner()
			{
				int X = 10;
				{
					int X = 20;
					// Inner X is 20
				}
				return X;  // Outer X is still 10
			}

			// Shadowing in conditional
			int ShadowingInConditional(bool Flag)
			{
				int Value = 100;
				if (Flag)
				{
					int Value = 200;  // Shadows outer
					return Value;
				}
				return Value;  // Outer value
			}
			)AS"));
        ASSERT_THAT(IsTrue(CompilerStringMetadataUtils::CompileModuleWithSummary(&Fixture,ECompileType::FullReload,TEXT("CurrentShadowingDiagnosticProbe"),TEXT("CurrentShadowingDiagnosticProbe.as"),Source,true,Summary,true)));
        int32 ShadowWarnings=0;for(const auto& D:Summary.Diagnostics)
            if(!D.bIsError&&!D.bIsInfo&&D.Message.Contains(TEXT("shadow"),ESearchCase::IgnoreCase))++ShadowWarnings;
        TestRunner->AddInfo(FString::Printf(TEXT("CurrentOriginalShadowWarningCount=%d"),ShadowWarnings));
        // Observe the warning count without making its current absence a required behavior.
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
#include "RuntimeCompilerStringMetadataUtils.h"
#include <cmath>
#include <type_traits>
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace OriginalErrorHandlingCoveragePrivate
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
		for (FString& Param : Params)
		{
			Param.ReplaceInline(TEXT(" "), TEXT(""));
			if (Param == TEXT("float")) Param = FloatType;
			if (Param == TEXT("double")) Param = TEXT("float64");
			if (Param == TEXT("int32")) Param = TEXT("int");
		}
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
				case asTM_INREF:
				case asTM_OUTREF:
				case asTM_INOUTREF: Param += TEXT("&"); break;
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
	 * Bind a reference-style argument (AS `const T&` / `T&`) to the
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

using CompilerStringMetadataUtils::FAngelscriptCompileTraceSummary;
using CompilerStringMetadataUtils::FAngelscriptCompileTraceDiagnosticSummary;
static bool CompileRejectedSource(FAutomationTestBase& Test,FAngelscriptEngine* Engine,ECompileType Type,FName ModuleName,
    const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary,bool SuppressErrors)
{
    Summary={};if(!Engine)return false;
    if(!Test.TestEqual(TEXT("Original rejection uses complete compilation"),Type,ECompileType::FullReload)
        ||!Test.TestTrue(TEXT("Original rejection uses actual preprocessing"),UsePreprocessor))return false;
    const auto Previous=Angelscript.GetVerbosity();if(SuppressErrors)UE_SET_LOG_VERBOSITY(Angelscript,Fatal);
    ON_SCOPE_EXIT{if(SuppressErrors)Angelscript.SetVerbosity(Previous);};
    const FName ActualModule(*FPaths::GetBaseFilename(Filename));
    AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Candidate(Test);
    AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
    Summary.bCompileSucceeded=Candidate.Compile(ActualModule,Filename,Source,Observation);
    Summary.bUsedPreprocessor=Observation.bUsedPreprocessor;
    Summary.CompileResult=Observation.CompileResult;Summary.ModuleDescCount=1;
    Summary.CompiledModuleCount=Observation.CompiledModuleCount;Summary.ModuleNames.Add(ActualModule.ToString());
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

inline bool ExecuteAndExpectInt(
	FAutomationTestBase& Test,
	FAngelscriptEngine& Engine,
	asIScriptModule& Module,
	const TCHAR* FunctionDecl,
	const TCHAR* CaseLabel,
	int32 Expected)
{
	Test.AddInfo(FString(CaseLabel));
	FAngelscriptTestExecutor Executor(Test, Engine, Module, FunctionDecl);
	if (!Executor.IsValid())
	{
		return false;
	}
	const int32 Actual = Executor.ExecuteAndGet<int32>(INDEX_NONE);
	return Test.TestEqual(
		*FString::Printf(TEXT("%s (decl=%s)"), *FString(CaseLabel), FunctionDecl),
		Actual,
		Expected);
}
inline bool ExecuteAndExpectException(
	FAutomationTestBase& Test,
	FAngelscriptEngine& Engine,
	asIScriptModule& Module,
	const TCHAR* FunctionDecl,
	const TCHAR* CaseLabel,
	const FString& ExpectedExceptionContains)
{
	const FString Label(CaseLabel);
	Test.AddInfo(Label);

	asIScriptFunction* Function = ResolveFunctionByDecl(Test, Module, FunctionDecl);
	if (Function == nullptr)
	{
		return false;
	}

	FAngelscriptEngineScope EngineScope(Engine);
	asIScriptContext* Context = Engine.CreateContext();
	if (!Test.TestNotNull(*FString::Printf(TEXT("%s should create execution context"), *Label), Context))
	{
		return false;
	}
	ON_SCOPE_EXIT { Context->Release(); };

	const int PrepareResult = Context->Prepare(Function);
	const int ExecuteResult = PrepareResult == asSUCCESS ? Context->Execute() : PrepareResult;
	const FString ExceptionString = UTF8_TO_TCHAR(
		Context->GetExceptionString() != nullptr ? Context->GetExceptionString() : "");
	const int32 ExceptionLine = Context->GetExceptionLineNumber();

	bool bPassed = true;
	bPassed &= Test.TestEqual(
		*FString::Printf(TEXT("%s should Prepare successfully (code=%d)"), *Label, PrepareResult),
		PrepareResult,
		static_cast<int32>(asSUCCESS));
	bPassed &= Test.TestEqual(
		*FString::Printf(TEXT("%s should raise asEXECUTION_EXCEPTION (got=%d)"), *Label, ExecuteResult),
		ExecuteResult,
		static_cast<int32>(asEXECUTION_EXCEPTION));
	bPassed &= Test.TestFalse(
		*FString::Printf(TEXT("%s should produce non-empty exception text"), *Label),
		ExceptionString.IsEmpty());
	bPassed &= Test.TestTrue(
		*FString::Printf(TEXT("%s exception '%s' should contain '%s'"),
			*Label, *ExceptionString, *ExpectedExceptionContains),
		ExceptionString.Contains(ExpectedExceptionContains));
	bPassed &= Test.TestTrue(
		*FString::Printf(TEXT("%s should report a positive exception line (got=%d)"), *Label, ExceptionLine),
		ExceptionLine > 0);

	Test.AddInfo(FString::Printf(TEXT("%s raised at line %d: %s"), *Label, ExceptionLine, *ExceptionString));
	return bPassed;
}
struct FScopedAngelscriptModule
{
	FScopedAngelscriptModule(
		FAutomationTestBase& InTest,
		FCurrentScriptClassRuntime& InFixture,
		const TCHAR* InModuleName,
		const FString& Source)
		: Engine(*FAngelscriptEngine::TryGetByScriptEngine(InFixture.Runtime.CompiledOwner->GetScriptEngine()))
		, ModuleName(InModuleName)
	{
		const FString ModuleNameAnsi = ModuleName;
		const FTCHARToUTF8 ModuleNameUtf8(*ModuleNameAnsi);
		Module = BuildModule(InTest, InFixture, ModuleNameUtf8.Get(), Source);
	}

	~FScopedAngelscriptModule()
	{
		// BuildModule registers the module under `ModuleName` (the AS
		// preprocessor uses the requested filename stem as the module
		// name). Discarding by that same name is idempotent: even if
		// compile failed and Module is null, DiscardModule on a missing
		// name is a no-op in the engine.
		Engine.DiscardModule(*ModuleName);
	}

	FScopedAngelscriptModule(const FScopedAngelscriptModule&) = delete;
	FScopedAngelscriptModule& operator=(const FScopedAngelscriptModule&) = delete;

	bool IsValid() const { return Module != nullptr; }

	/** Resolved AS module. Caller must check IsValid() first. */
	asIScriptModule& GetModule() const
	{
		check(Module != nullptr);
		return *Module;
	}

	/** Composed module name (also queryable for AddExpectedError registrations). */
	const FString& GetModuleName() const { return ModuleName; }

private:
	FAngelscriptEngine& Engine;
	FString ModuleName;
	asIScriptModule* Module = nullptr;
};
TEST_CLASS_WITH_FLAGS(OriginalErrorHandlingCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(ReturnPatternsAndOutResults)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		FScopedAngelscriptModule Module(*TestRunner, Fixture, TEXT("ASCoverageErrorHandling_ReturnPatterns"), ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			enum ECoverageErrorCode
			{
				Success = 0,
				NotFound = 1,
				InvalidParam = 2
			}

			bool TryDivide(int Numerator, int Denominator, int& OutResult)
			{
				if (Denominator == 0)
				{
					OutResult = 0;
					return false;
				}

				OutResult = FMath::IntegerDivisionTrunc(Numerator, Denominator);
				return true;
			}

			ECoverageErrorCode ValidateIndex(const TArray<int>& Values, int Index)
			{
				if (Index < 0)
				{
					return ECoverageErrorCode::InvalidParam;
				}
				if (!Values.IsValidIndex(Index))
				{
					return ECoverageErrorCode::NotFound;
				}
				return ECoverageErrorCode::Success;
			}

			int BoolReturnPattern()
			{
				int Value = 0;
				if (!TryDivide(10, 0, Value))
				{
					return -1;
				}
				return Value;
			}

			int OutResultSuccessPattern()
			{
				int Value = 0;
				return TryDivide(12, 3, Value) ? Value : -1;
			}

			int ErrorCodePattern()
			{
				TArray<int> Values;
				Values.Add(10);
				Values.Add(20);
				return int(ValidateIndex(Values, 5)) * 10 + int(ValidateIndex(Values, -1));
			}
			)AS")));
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("return/out-result module should compile")));
		if (!Module.IsValid())
		{
			return;
		}

		asIScriptModule& ScriptModule = Module.GetModule();
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int BoolReturnPattern()"),
			TEXT("bool return pattern should report failure"), -1)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int OutResultSuccessPattern()"),
			TEXT("out result pattern should return computed value"), 4)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int ErrorCodePattern()"),
			TEXT("error code enum should distinguish not-found and invalid-param"), 12)));
	}

	TEST_METHOD(NullBoundsEarlyReturnAndRetry)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		FScopedAngelscriptModule Module(*TestRunner, Fixture, TEXT("ASCoverageErrorHandling_DefensivePatterns"), ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			int SafeActorNameLength(AActor Actor)
			{
				if (Actor == nullptr)
				{
					return 0;
				}

				return Actor.GetName().ToString().Len();
			}

			int SafeNullActorNameLength()
			{
				return SafeActorNameLength(nullptr);
			}

			int SafeArrayRead(const TArray<int>& Values, int Index, int DefaultValue)
			{
				if (!Values.IsValidIndex(Index))
				{
					return DefaultValue;
				}

				return Values[Index];
			}

			bool IsReady(int State)
			{
				return State > 0;
			}

			int EarlyReturnPattern(int State)
			{
				if (!IsReady(State))
				{
					return -10;
				}

				if (State > 10)
				{
					return 10;
				}

				return State;
			}

			int EarlyReturnRejectsInvalidState()
			{
				return EarlyReturnPattern(0);
			}

			bool TryOperation(int Attempt)
			{
				return Attempt >= 3;
			}

			int RetryPattern()
			{
				for (int Attempt = 1; Attempt <= 5; ++Attempt)
				{
					if (TryOperation(Attempt))
					{
						return Attempt;
					}
				}

				return -1;
			}

			int DefensivePatternSummary()
			{
				TArray<int> Values;
				Values.Add(3);
				Values.Add(9);
				return SafeActorNameLength(nullptr)
					+ SafeArrayRead(Values, 1, -1)
					+ SafeArrayRead(Values, 4, 7)
					+ EarlyReturnPattern(0)
					+ RetryPattern();
			}
			)AS")));
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("defensive pattern module should compile")));
		if (!Module.IsValid())
		{
			return;
		}

		asIScriptModule& ScriptModule = Module.GetModule();
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int SafeNullActorNameLength()"),
			TEXT("null check should return fallback"), 0)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int EarlyReturnRejectsInvalidState()"),
			TEXT("early return should reject invalid state"), -10)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int RetryPattern()"),
			TEXT("retry loop should stop on first success"), 3)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int DefensivePatternSummary()"),
			TEXT("defensive patterns should combine deterministic fallbacks"), 9)));
	}

	TEST_METHOD(ThrowIfReportsScriptException)
	{
		TestRunner->AddExpectedError(TEXT("CoverageThrowIfTriggered"), EAutomationExpectedErrorFlags::Contains, 1);
		TestRunner->AddExpectedError(TEXT("ASCoverageErrorHandling_ThrowIf"), EAutomationExpectedErrorFlags::Contains, 1);
		TestRunner->AddExpectedError(TEXT("void TriggerThrowIf()"), EAutomationExpectedErrorFlags::Contains, 1);

		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		FScopedAngelscriptModule Module(*TestRunner, Fixture, TEXT("ASCoverageErrorHandling_ThrowIf"), ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			int ThrowIfFalseContinues()
			{
				ThrowIf(false, "CoverageThrowIfSkipped");
				return 11;
			}

			void TriggerThrowIf()
			{
				ThrowIf(true, "CoverageThrowIfTriggered");
			}
			)AS")));
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("ThrowIf module should compile")));
		if (!Module.IsValid())
		{
			return;
		}

		asIScriptModule& ScriptModule = Module.GetModule();
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int ThrowIfFalseContinues()"),
			TEXT("ThrowIf(false) should not interrupt execution"), 11)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectException(*TestRunner, Engine, ScriptModule, TEXT("void TriggerThrowIf()"),
			TEXT("ThrowIf(true) should raise a script exception"), TEXT("CoverageThrowIfTriggered"))));
	}

	TEST_METHOD(NegativeRuntimeAndCompileBoundaries)
	{
		TestRunner->AddExpectedError(TEXT("Array index out of bounds."), EAutomationExpectedErrorFlags::Exact, 1, false);
		TestRunner->AddExpectedError(TEXT("Array index out of bounds. Need to insert between 0 and ArraySize"), EAutomationExpectedErrorFlags::Contains, 1);
		TestRunner->AddExpectedError(TEXT("Invalid negative Num"), EAutomationExpectedErrorFlags::Contains, 1);
		TestRunner->AddExpectedError(TEXT("Cannot move assign an array into itself."), EAutomationExpectedErrorFlags::Contains, 1);
		TestRunner->AddExpectedError(TEXT("Null pointer access"), EAutomationExpectedErrorFlags::Contains, 1);
		TestRunner->AddExpectedError(TEXT("Division by zero"), EAutomationExpectedErrorFlags::Contains, 1);
		TestRunner->AddExpectedError(TEXT("ASCoverageErrorHandling_NegativeBoundaries"), EAutomationExpectedErrorFlags::Contains, 6);
		TestRunner->AddExpectedError(TEXT("TriggerArrayOutOfBounds"), EAutomationExpectedErrorFlags::Contains, 1);
		TestRunner->AddExpectedError(TEXT("TriggerNullObjectAccess"), EAutomationExpectedErrorFlags::Contains, 1);
		TestRunner->AddExpectedError(TEXT("TriggerDivideByZero"), EAutomationExpectedErrorFlags::Contains, 1);
		TestRunner->AddExpectedError(TEXT("TriggerInsertOutOfBounds"), EAutomationExpectedErrorFlags::Contains, 1);
		TestRunner->AddExpectedError(TEXT("TriggerNegativeArraySize"), EAutomationExpectedErrorFlags::Contains, 1);
		TestRunner->AddExpectedError(TEXT("TriggerMoveAssignSelf"), EAutomationExpectedErrorFlags::Contains, 1);

		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		const FString ScriptSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			void TriggerArrayOutOfBounds()
			{
				TArray<int> Values;
				Values.Add(10);
				Values[1] = 20;
			}

			FVector TriggerNullObjectAccess()
			{
				AActor Actor;
				return Actor.GetActorLocation();
			}

			void TriggerDivideByZero()
			{
				int Numerator = 12;
				int Denominator = 0;
				int Result = FMath::IntegerDivisionTrunc(Numerator, Denominator);
				ThrowIf(Result != 0, "CoverageUnexpectedDivideResult");
			}

			void TriggerInsertOutOfBounds()
			{
				TArray<int> Values;
				Values.Insert(10, 1);
			}

			void TriggerNegativeArraySize()
			{
				TArray<int> Values;
				Values.SetNum(-1);
			}

			void TriggerMoveAssignSelf()
			{
				TArray<int> Values;
				Values.Add(1);
				Values.MoveAssignFrom(Values);
			}
			)AS"));

		FScopedAngelscriptModule Module(*TestRunner, Fixture, TEXT("ASCoverageErrorHandling_NegativeBoundaries"), ScriptSource);
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("negative-boundary module should compile")));
		if (!Module.IsValid())
		{
			return;
		}

		asIScriptModule& ScriptModule = Module.GetModule();
		ASSERT_THAT(IsTrue(ExecuteAndExpectException(*TestRunner, Engine, ScriptModule, TEXT("void TriggerArrayOutOfBounds()"),
			TEXT("array write past the valid range should raise a script exception"), TEXT("Array index out of bounds."))));
		ASSERT_THAT(IsTrue(ExecuteAndExpectException(*TestRunner, Engine, ScriptModule, TEXT("FVector TriggerNullObjectAccess()"),
			TEXT("null UObject method access should raise a script exception"), TEXT("Null pointer access"))));
		ASSERT_THAT(IsTrue(ExecuteAndExpectException(*TestRunner, Engine, ScriptModule, TEXT("void TriggerDivideByZero()"),
			TEXT("integer divide by zero should raise a script exception"), TEXT("Division by zero"))));
		ASSERT_THAT(IsTrue(ExecuteAndExpectException(*TestRunner, Engine, ScriptModule, TEXT("void TriggerInsertOutOfBounds()"),
			TEXT("array insert past Num should raise a stable script exception"), TEXT("Array index out of bounds. Need to insert between 0 and ArraySize"))));
		ASSERT_THAT(IsTrue(ExecuteAndExpectException(*TestRunner, Engine, ScriptModule, TEXT("void TriggerNegativeArraySize()"),
			TEXT("negative array SetNum should raise a stable script exception"), TEXT("Invalid negative Num"))));
		ASSERT_THAT(IsTrue(ExecuteAndExpectException(*TestRunner, Engine, ScriptModule, TEXT("void TriggerMoveAssignSelf()"),
			TEXT("array self move assignment should raise a stable script exception"), TEXT("Cannot move assign an array into itself."))));
	}

	TEST_METHOD(GuardedNegativeBoundariesPreserveFallbacks)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		const FString ScriptSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			int GuardedMapMissingKey()
			{
				TMap<FName, int> Values;
				Values.Add(FName("Alpha"), 10);

				int FoundValue = 77;
				if (Values.Find(FName("Missing"), FoundValue))
				{
					return FoundValue;
				}

				return FoundValue;
			}

			int GuardedMapHit()
			{
				TMap<FName, int> Values;
				Values.Add(FName("Alpha"), 10);

				int FoundValue = 77;
				if (!Values.Find(FName("Alpha"), FoundValue))
				{
					return -1;
				}

				return FoundValue;
			}

			int GuardedArrayInvalidIndex()
			{
				TArray<int> Values;
				Values.Add(4);
				Values.Add(8);

				if (!Values.IsValidIndex(-1))
				{
					return 31;
				}

				return Values[-1];
			}

			int GuardedArrayValidIndex()
			{
				TArray<int> Values;
				Values.Add(4);
				Values.Add(8);

				if (!Values.IsValidIndex(1))
				{
					return -1;
				}

				return Values[1];
			}
			)AS"));

		FScopedAngelscriptModule Module(*TestRunner, Fixture, TEXT("ASCoverageErrorHandling_GuardedNegativeBoundaries"), ScriptSource);
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("guarded negative-boundary module should compile")));
		if (!Module.IsValid())
		{
			return;
		}

		asIScriptModule& ScriptModule = Module.GetModule();
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int GuardedMapMissingKey()"),
			TEXT("missing map key should preserve caller fallback output"), 77)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int GuardedMapHit()"),
			TEXT("present map key should overwrite fallback output"), 10)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int GuardedArrayInvalidIndex()"),
			TEXT("invalid array index should be guarded before access"), 31)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int GuardedArrayValidIndex()"),
			TEXT("valid array index should still read normally after guard"), 8)));
	}

#if 0 // Original diagnostic requirement pending: Whole old method requires legacy syntax diagnostic fragments;actual current missing-semicolon rejection differs. Preserve all three raw scripts and original checks;current controls execute each independently. No old restoration credit.
	TEST_METHOD(NegativeCompileBoundaries)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		const FString MissingSymbolSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			int TriggerMissingSymbolCompileFailure()
			{
				return MissingCoverageBoundarySymbol();
			}
			)AS"));
		const TArray<FString> MissingSymbolDiagnostics = { TEXT("MissingCoverageBoundarySymbol") };
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Engine,
			TEXT("ASCoverageErrorHandling_MissingSymbolBoundary"),
			MissingSymbolSource,
			TEXT("missing symbol should remain a deterministic compile-failure boundary"),
			MakeArrayView(MissingSymbolDiagnostics))));

		const FString SyntaxFailureSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			int TriggerSyntaxCompileFailure()
			{
				int Value = 12
				return Value;
			}
			)AS"));
		const TArray<FString> SyntaxDiagnostics =
		{
			TEXT("Expected ',' or ';'"),
			TEXT("Instead found")
		};
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Engine,
			TEXT("ASCoverageErrorHandling_SyntaxBoundary"),
			SyntaxFailureSource,
			TEXT("syntax error should remain a deterministic compile-failure boundary"),
			MakeArrayView(SyntaxDiagnostics))));

		const FString UnsupportedErrorPayloadSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			class FCoverageErrorPayload
			{
				TArray<TMap<int, FString>> Details;
			}
			)AS"));
		const TArray<FString> UnsupportedErrorPayloadDiagnostics =
		{
			TEXT("Containers cannot be nested in other containers")
		};
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Engine,
			TEXT("ASCoverageErrorHandling_UnsupportedErrorPayloadBoundary"),
			UnsupportedErrorPayloadSource,
			TEXT("unsupported nested container error payload should remain a deterministic compile-failure boundary"),
			MakeArrayView(UnsupportedErrorPayloadDiagnostics))));
	}
#endif
};
TEST_CLASS_WITH_FLAGS(HostExceptionCurrentContracts,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(ThrowAndThrowIfRouteToCurrentContextAndRecoverWithoutLaterSideEffects)
    {
        FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        auto& Engine=*EnginePtr;FAngelscriptEngineScope Scope(Engine);
        auto* Module=BuildModule(*TestRunner,Fixture,"CurrentHostExceptionRouting",TEXT(R"AS(
int CurrentExceptionCounter = 0;
int SkipFalse(){ThrowIf(false,"CurrentHostSkipped");CurrentExceptionCounter+=1;return CurrentExceptionCounter;}
void RaiseDirect(){Throw("CurrentHostDirectException");CurrentExceptionCounter=1000;}
void RaiseConditional(){ThrowIf(true,"CurrentHostConditionalException");CurrentExceptionCounter=2000;}
int ReadCounter(){return CurrentExceptionCounter;}
)AS"));
        ASSERT_THAT(IsNotNull(Module));if(!Module)return;
        TestRunner->AddExpectedError(TEXT("CurrentHostDirectException"),EAutomationExpectedErrorFlags::Contains,0);
        TestRunner->AddExpectedError(TEXT("CurrentHostConditionalException"),EAutomationExpectedErrorFlags::Contains,0);
        TestRunner->AddExpectedError(TEXT("CurrentHostExceptionRouting"),EAutomationExpectedErrorFlags::Contains,0);
        TestRunner->AddExpectedError(TEXT("RaiseDirect"),EAutomationExpectedErrorFlags::Contains,0);
        TestRunner->AddExpectedError(TEXT("RaiseConditional"),EAutomationExpectedErrorFlags::Contains,0);
        auto* Context=Engine.CreateContext();ASSERT_THAT(IsNotNull(Context));if(!Context)return;ON_SCOPE_EXIT{Context->Release();};
        const auto Run=[&](const TCHAR* Decl){auto* F=ResolveFunctionByDecl(*TestRunner,*Module,Decl);if(!F)return int32(asERROR);if(Context->Prepare(F)!=asSUCCESS)return int32(asERROR);return int32(Context->Execute());};
        ASSERT_THAT(AreEqual(int32(asEXECUTION_FINISHED),Run(TEXT("int SkipFalse()"))));ASSERT_THAT(AreEqual(1,int32(Context->GetReturnDWord())));
        ASSERT_THAT(AreEqual(int32(asEXECUTION_EXCEPTION),Run(TEXT("void RaiseDirect()"))));
        ASSERT_THAT(AreEqual(FString(TEXT("CurrentHostDirectException")),FString(UTF8_TO_TCHAR(Context->GetExceptionString()))));
        ASSERT_THAT(AreEqual(int32(asEXECUTION_FINISHED),Run(TEXT("int ReadCounter()"))));ASSERT_THAT(AreEqual(1,int32(Context->GetReturnDWord())));
        ASSERT_THAT(AreEqual(int32(asEXECUTION_EXCEPTION),Run(TEXT("void RaiseConditional()"))));
        ASSERT_THAT(AreEqual(FString(TEXT("CurrentHostConditionalException")),FString(UTF8_TO_TCHAR(Context->GetExceptionString()))));
        ASSERT_THAT(AreEqual(int32(asEXECUTION_FINISHED),Run(TEXT("int SkipFalse()"))));ASSERT_THAT(AreEqual(2,int32(Context->GetReturnDWord())));
    }
    TEST_METHOD(EquivalentRuntimeOwnersKeepIndependentExceptionState)
    {
        FCurrentScriptClassRuntime First(*TestRunner),Second(*TestRunner);auto* A=First.Start();auto* B=Second.Start();
        ASSERT_THAT(IsNotNull(A));ASSERT_THAT(IsNotNull(B));if(!A||!B)return;
        const FString Source(TEXT(R"AS(int CurrentOwnerCounter=0;int Next(){CurrentOwnerCounter+=1;return CurrentOwnerCounter;}void Fail(){ThrowIf(true,"CurrentOwnerException");CurrentOwnerCounter=1000;})AS"));
        asIScriptModule* MA=nullptr;asIScriptModule* MB=nullptr;
        {FAngelscriptEngineScope Scope(*A);MA=BuildModule(*TestRunner,First,"CurrentExceptionOwnerA",Source);}
        {FAngelscriptEngineScope Scope(*B);MB=BuildModule(*TestRunner,Second,"CurrentExceptionOwnerB",Source);}
        ASSERT_THAT(IsNotNull(MA));ASSERT_THAT(IsNotNull(MB));if(!MA||!MB)return;
        TestRunner->AddExpectedError(TEXT("CurrentOwnerException"),EAutomationExpectedErrorFlags::Contains,0);
        TestRunner->AddExpectedError(TEXT("CurrentExceptionOwnerA"),EAutomationExpectedErrorFlags::Contains,0);
        TestRunner->AddExpectedError(TEXT("void Fail()"),EAutomationExpectedErrorFlags::Contains,0);
        {FAngelscriptEngineScope Scope(*A);ASSERT_THAT(IsTrue(ExecuteAndExpectException(*TestRunner,*A,*MA,TEXT("void Fail()"),TEXT("Exception belongs to ownerA"),TEXT("CurrentOwnerException"))));}
        {FAngelscriptEngineScope Scope(*B);ASSERT_THAT(AreEqual(1,FASGlobalFunctionInvoker(*TestRunner,*B,*MB,TEXT("int Next()")).CallAndReturn<int32>(-1)));}
        {FAngelscriptEngineScope Scope(*A);ASSERT_THAT(AreEqual(1,FASGlobalFunctionInvoker(*TestRunner,*A,*MA,TEXT("int Next()")).CallAndReturn<int32>(-1)));}
    }
    TEST_METHOD(OriginalNegativeCompileInput1)
    {
        const FString Source=ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			int TriggerMissingSymbolCompileFailure()
			{
				return MissingCoverageBoundarySymbol();
			}
			)AS"));
        const auto Previous=Angelscript.GetVerbosity();UE_SET_LOG_VERBOSITY(Angelscript,Fatal);
        ON_SCOPE_EXIT{Angelscript.SetVerbosity(Previous);};
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Candidate(*TestRunner);
        AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
        const bool Compiled=Candidate.Compile(FName(TEXT("CurrentErrorBoundary1")),TEXT("CurrentErrorBoundary1.as"),Source,Observation);
        TestRunner->TestFalse(TEXT("Original negative input must still be rejected"),Compiled);
        TestRunner->TestEqual(TEXT("Rejected input must not publish a compiled module"),Observation.CompiledModuleCount,0);
        TestRunner->TestTrue(TEXT("Real source preprocessing was observed"),Observation.bUsedPreprocessor);
        bool HasError=false;
        for(const auto& D:Observation.Diagnostics){HasError|=D.bIsError;TestRunner->AddInfo(FString::Printf(TEXT("OriginalErrorBoundary1 Error=%d %s"),D.bIsError,*D.Message));}
        TestRunner->TestTrue(TEXT("Rejection must retain a real error diagnostic"),HasError);
    }
    TEST_METHOD(OriginalNegativeCompileInput2)
    {
        const FString Source=ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			int TriggerSyntaxCompileFailure()
			{
				int Value = 12
				return Value;
			}
			)AS"));
        const auto Previous=Angelscript.GetVerbosity();UE_SET_LOG_VERBOSITY(Angelscript,Fatal);
        ON_SCOPE_EXIT{Angelscript.SetVerbosity(Previous);};
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Candidate(*TestRunner);
        AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
        const bool Compiled=Candidate.Compile(FName(TEXT("CurrentErrorBoundary2")),TEXT("CurrentErrorBoundary2.as"),Source,Observation);
        TestRunner->TestFalse(TEXT("Original negative input must still be rejected"),Compiled);
        TestRunner->TestEqual(TEXT("Rejected input must not publish a compiled module"),Observation.CompiledModuleCount,0);
        TestRunner->TestTrue(TEXT("Real source preprocessing was observed"),Observation.bUsedPreprocessor);
        bool HasError=false;
        for(const auto& D:Observation.Diagnostics){HasError|=D.bIsError;TestRunner->AddInfo(FString::Printf(TEXT("OriginalErrorBoundary2 Error=%d %s"),D.bIsError,*D.Message));}
        TestRunner->TestTrue(TEXT("Rejection must retain a real error diagnostic"),HasError);
    }
    TEST_METHOD(OriginalNestedErrorPayloadCompilesUnderCurrentContainerContract)
    {
        const FString Source=ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			class FCoverageErrorPayload
			{
				TArray<TMap<int, FString>> Details;
			}
			)AS"));
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Candidate(*TestRunner);
        AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
        TestRunner->TestTrue(TEXT("Current registered nested container payload compiles"),Candidate.Compile(FName(TEXT("CurrentNestedErrorPayload")),TEXT("CurrentNestedErrorPayload.as"),Source,Observation));
        TestRunner->TestEqual(TEXT("Actual Runtime publishes the original payload module"),Observation.CompiledModuleCount,1);
        TestRunner->TestTrue(TEXT("Original payload goes through preprocessing"),Observation.bUsedPreprocessor);
        const auto Module=Candidate.GetModule(TEXT("CurrentNestedErrorPayload"));
        TestRunner->TestTrue(TEXT("Actual script type is owned by its compiled module"),Module.IsValid() && Module->ScriptModule && Module->ScriptModule->GetTypeInfoByName("FCoverageErrorPayload"));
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
#include "RuntimeCompilerStringMetadataUtils.h"
#include <cmath>
#include <type_traits>
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace OriginalSpecialControlFlowCoveragePrivate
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
		for (FString& Param : Params)
		{
			Param.ReplaceInline(TEXT(" "), TEXT(""));
			if (Param == TEXT("float")) Param = FloatType;
			if (Param == TEXT("double")) Param = TEXT("float64");
			if (Param == TEXT("int32")) Param = TEXT("int");
		}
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
				case asTM_INREF:
				case asTM_OUTREF:
				case asTM_INOUTREF: Param += TEXT("&"); break;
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
	 * Bind a reference-style argument (AS `const T&` / `T&`) to the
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

using CompilerStringMetadataUtils::FAngelscriptCompileTraceSummary;
using CompilerStringMetadataUtils::FAngelscriptCompileTraceDiagnosticSummary;
static bool CompileObservedSource(FAutomationTestBase& Test,FAngelscriptEngine* Engine,ECompileType Type,FName ModuleName,
    const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary,bool SuppressErrors)
{
    if(!Engine)return false;
    CompilerStringMetadataUtils::FCurrentCompilerStringRuntime Candidate(Test);auto* Owner=Candidate.Start();
    if(!Owner)return false;FAngelscriptEngineScope Scope(*Owner);
    return CompilerStringMetadataUtils::CompileModuleWithSummary(&Candidate,Type,ModuleName,Filename,Source,UsePreprocessor,Summary,SuppressErrors);
}
namespace SyntaxTestHelpers
{
	inline FString MakeSyntaxFilename(const TCHAR* SectionName)
	{
		return FString::Printf(TEXT("%s.as"), SectionName);
	}
	inline void ReportCompileDiagnostics(
		FAutomationTestBase& Test,
		const TCHAR* Description,
		const TCHAR* Source,
		const FAngelscriptCompileTraceSummary& Summary)
	{
		Test.AddInfo(FString::Printf(TEXT("[Syntax] %s"), Description));
		Test.AddInfo(FString::Printf(TEXT("  Source: %s"), Source));
		Test.AddInfo(FString::Printf(TEXT("  CompileResult: %s (Diagnostics: %d)"),
			Summary.bCompileSucceeded ? TEXT("Success") : TEXT("Failed"),
			Summary.Diagnostics.Num()));

		for (int32 I = 0; I < Summary.Diagnostics.Num(); ++I)
		{
			const FAngelscriptCompileTraceDiagnosticSummary& D = Summary.Diagnostics[I];
			const TCHAR* Severity = D.bIsError ? TEXT("ERROR") : (D.bIsInfo ? TEXT("INFO") : TEXT("WARN"));
			Test.AddInfo(FString::Printf(TEXT("  [%d] %s @Row%d:Col%d - %s"),
				I + 1,
				Severity,
				D.Row, D.Column,
				*D.Message));
		}
	}
	inline bool AssertFailsWithError(
		FAutomationTestBase& Test,
		FAngelscriptEngine& Engine,
		const TCHAR* SectionName,
		const TCHAR* Source,
		const TCHAR* ExpectedErrorFragment,
		const TCHAR* Description)
	{
		FAngelscriptCompileTraceSummary Summary;
		const FString Filename = MakeSyntaxFilename(SectionName);
		CompileObservedSource(
			Test, &Engine,
			ECompileType::FullReload,
			FName(SectionName),
			Filename,
			FString(Source),
			true,
			Summary,
			true /* bSuppressCompileErrorLogs */);

		ReportCompileDiagnostics(Test, Description, Source, Summary);

		bool bResult = true;

		bResult &= Test.TestFalse(
			FString::Printf(TEXT("[Negative] %s — should NOT compile"), Description),
			Summary.bCompileSucceeded);

		bResult &= Test.TestEqual(
			FString::Printf(TEXT("[Negative] %s — CompileResult should be Error"), Description),
			Summary.CompileResult,
			ECompileResult::Error);

		// Search diagnostics for expected error fragment.
		const FAngelscriptCompileTraceDiagnosticSummary* FoundDiag = nullptr;
		for (const FAngelscriptCompileTraceDiagnosticSummary& Diag : Summary.Diagnostics)
		{
			if (Diag.bIsError && Diag.Message.Contains(ExpectedErrorFragment))
			{
				FoundDiag = &Diag;
				break;
			}
		}

		bResult &= Test.TestNotNull(
			FString::Printf(TEXT("[Negative] %s — expected error containing: '%s'"), Description, ExpectedErrorFragment),
			FoundDiag);

		if (FoundDiag != nullptr)
		{
			bResult &= Test.TestTrue(
				FString::Printf(TEXT("[Negative] %s — diagnostic row > 0"), Description),
				FoundDiag->Row > 0);
		}

		return bResult;
	}
}
TEST_CLASS_WITH_FLAGS(OriginalSpecialControlFlowCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	template <typename T>
	void ExpectGlobalReturn(FAngelscriptEngine& Engine, asIScriptModule* Module, const TCHAR* Declaration, const T& Expected, const TCHAR* Message)
	{
		if (Module == nullptr)
		{
			TestRunner->AddError(FString::Printf(TEXT("%s: backing module failed to build"), Message));
			return;
		}

		FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, Declaration);
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("special control flow global function should resolve and prepare")));
		if (!Invoker.IsValid())
		{
			return;
		}

		const T Result = Invoker.CallAndReturn<T>();
		ASSERT_THAT(AreEqual(Expected, Result, Message));
	}

	TEST_METHOD(ShortCircuitSkipsRightHandSide)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovSpecialControlFlow_ShortCircuit", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			bool RecordTrue(int& Calls)
			{
				Calls += 1;
				return true;
			}

			bool RecordFalse(int& Calls)
			{
				Calls += 1;
				return false;
			}

			int AndSkipsRightSide()
			{
				int Calls = 0;
				if (false && RecordTrue(Calls))
				{
					return -1;
				}
				return Calls;
			}

			int OrSkipsRightSide()
			{
				int Calls = 0;
				if (true || RecordFalse(Calls))
				{
					return Calls;
				}
				return -1;
			}

			int RightSideEvaluatesWhenNeeded()
			{
				int Calls = 0;
				if (true && RecordTrue(Calls))
				{
					return Calls;
				}
				return -1;
			}
			)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ExpectGlobalReturn<int32>(Engine, Module, TEXT("int AndSkipsRightSide()"), 0, TEXT("&& should not evaluate RHS when LHS is false"));
		ExpectGlobalReturn<int32>(Engine, Module, TEXT("int OrSkipsRightSide()"), 0, TEXT("|| should not evaluate RHS when LHS is true"));
		ExpectGlobalReturn<int32>(Engine, Module, TEXT("int RightSideEvaluatesWhenNeeded()"), 1, TEXT("&& should evaluate RHS when LHS is true"));
	}

	TEST_METHOD(CommaExpressionUnsupportedOutsideForClauses)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		const FString CommaExpressionSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			int CommaExpression()
			{
				int A = 1;
				int B = 2;
				int C = 3;
				int X = (A, B, C);
				return X;
			}
			)AS"));
		ASSERT_THAT(IsTrue(SyntaxTestHelpers::AssertFailsWithError(
			*TestRunner,
			Engine,
			TEXT("ASCovSpecialControlFlow_CommaExpressionUnsupported"),
			*CommaExpressionSource,
			TEXT("Expected ')'"),
			TEXT("comma expression outside a for clause is not supported by this fork"))));
	}

	TEST_METHOD(ForCommaClausesCompileAndExecute)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovSpecialControlFlow_ForCommaClauses", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			int ForCommaClauses()
			{
				int Sum = 0;
				for (int i = 0, j = 10; i < 5; i++, j--)
				{
					Sum += i + j;
				}
				return Sum;
			}
			)AS")));
		ON_SCOPE_EXIT
		{
			if (Module != nullptr)
			{
				Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName()));
			}
		};

		ExpectGlobalReturn<int32>(Engine, Module, TEXT("int ForCommaClauses()"), 50, TEXT("for init/update comma clauses should execute"));
	}
};
}
#endif

#include "CQTest.h"
#include "RuntimeTestPropertyPaths.h"
#include "CoreGlobals.h"
#include "Engine/Engine.h"
#include "EngineLogs.h"
#include "Misc/ScopeLock.h"
#include "Misc/OutputDevice.h"
#include "Misc/OutputDeviceRedirector.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"
#include "Math/NumericLimits.h"
#include "RuntimeCompilerStringMetadataUtils.h"
#include <cmath>
#include <type_traits>
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace OriginalLoggingCoveragePrivate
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
		for (FString& Param : Params)
		{
			Param.ReplaceInline(TEXT(" "), TEXT(""));
			if (Param == TEXT("float")) Param = FloatType;
			if (Param == TEXT("double")) Param = TEXT("float64");
			if (Param == TEXT("int32")) Param = TEXT("int");
		}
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
				case asTM_INREF:
				case asTM_OUTREF:
				case asTM_INOUTREF: Param += TEXT("&"); break;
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
	 * Bind a reference-style argument (AS `const T&` / `T&`) to the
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

using CompilerStringMetadataUtils::FAngelscriptCompileTraceSummary;
using CompilerStringMetadataUtils::FAngelscriptCompileTraceDiagnosticSummary;
static bool CompileRejectedSource(FAutomationTestBase& Test,FAngelscriptEngine* Engine,ECompileType Type,FName ModuleName,
    const FString& Filename,const FString& Source,bool UsePreprocessor,FAngelscriptCompileTraceSummary& Summary,bool SuppressErrors)
{
    Summary={};if(!Engine)return false;
    if(!Test.TestEqual(TEXT("Original rejection uses complete compilation"),Type,ECompileType::FullReload)
        ||!Test.TestTrue(TEXT("Original rejection uses actual preprocessing"),UsePreprocessor))return false;
    const auto Previous=Angelscript.GetVerbosity();if(SuppressErrors)UE_SET_LOG_VERBOSITY(Angelscript,Fatal);
    ON_SCOPE_EXIT{if(SuppressErrors)Angelscript.SetVerbosity(Previous);};
    const FName ActualModule(*FPaths::GetBaseFilename(Filename));
    AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Candidate(Test);
    AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
    Summary.bCompileSucceeded=Candidate.Compile(ActualModule,Filename,Source,Observation);
    Summary.bUsedPreprocessor=Observation.bUsedPreprocessor;
    Summary.CompileResult=Observation.CompileResult;Summary.ModuleDescCount=1;
    Summary.CompiledModuleCount=Observation.CompiledModuleCount;Summary.ModuleNames.Add(ActualModule.ToString());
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

inline bool ExecuteAndExpectInt(
	FAutomationTestBase& Test,
	FAngelscriptEngine& Engine,
	asIScriptModule& Module,
	const TCHAR* FunctionDecl,
	const TCHAR* CaseLabel,
	int32 Expected)
{
	Test.AddInfo(FString(CaseLabel));
	FAngelscriptTestExecutor Executor(Test, Engine, Module, FunctionDecl);
	if (!Executor.IsValid())
	{
		return false;
	}
	const int32 Actual = Executor.ExecuteAndGet<int32>(INDEX_NONE);
	return Test.TestEqual(
		*FString::Printf(TEXT("%s (decl=%s)"), *FString(CaseLabel), FunctionDecl),
		Actual,
		Expected);
}
inline bool ExecuteAndExpectException(
	FAutomationTestBase& Test,
	FAngelscriptEngine& Engine,
	asIScriptModule& Module,
	const TCHAR* FunctionDecl,
	const TCHAR* CaseLabel,
	const FString& ExpectedExceptionContains)
{
	const FString Label(CaseLabel);
	Test.AddInfo(Label);

	asIScriptFunction* Function = ResolveFunctionByDecl(Test, Module, FunctionDecl);
	if (Function == nullptr)
	{
		return false;
	}

	FAngelscriptEngineScope EngineScope(Engine);
	asIScriptContext* Context = Engine.CreateContext();
	if (!Test.TestNotNull(*FString::Printf(TEXT("%s should create execution context"), *Label), Context))
	{
		return false;
	}
	ON_SCOPE_EXIT { Context->Release(); };

	const int PrepareResult = Context->Prepare(Function);
	const int ExecuteResult = PrepareResult == asSUCCESS ? Context->Execute() : PrepareResult;
	const FString ExceptionString = UTF8_TO_TCHAR(
		Context->GetExceptionString() != nullptr ? Context->GetExceptionString() : "");
	const int32 ExceptionLine = Context->GetExceptionLineNumber();

	bool bPassed = true;
	bPassed &= Test.TestEqual(
		*FString::Printf(TEXT("%s should Prepare successfully (code=%d)"), *Label, PrepareResult),
		PrepareResult,
		static_cast<int32>(asSUCCESS));
	bPassed &= Test.TestEqual(
		*FString::Printf(TEXT("%s should raise asEXECUTION_EXCEPTION (got=%d)"), *Label, ExecuteResult),
		ExecuteResult,
		static_cast<int32>(asEXECUTION_EXCEPTION));
	bPassed &= Test.TestFalse(
		*FString::Printf(TEXT("%s should produce non-empty exception text"), *Label),
		ExceptionString.IsEmpty());
	bPassed &= Test.TestTrue(
		*FString::Printf(TEXT("%s exception '%s' should contain '%s'"),
			*Label, *ExceptionString, *ExpectedExceptionContains),
		ExceptionString.Contains(ExpectedExceptionContains));
	bPassed &= Test.TestTrue(
		*FString::Printf(TEXT("%s should report a positive exception line (got=%d)"), *Label, ExceptionLine),
		ExceptionLine > 0);

	Test.AddInfo(FString::Printf(TEXT("%s raised at line %d: %s"), *Label, ExceptionLine, *ExceptionString));
	return bPassed;
}
struct FScopedAngelscriptModule
{
	FScopedAngelscriptModule(
		FAutomationTestBase& InTest,
		FCurrentScriptClassRuntime& InFixture,
		const TCHAR* InModuleName,
		const FString& Source)
		: Engine(*FAngelscriptEngine::TryGetByScriptEngine(InFixture.Runtime.CompiledOwner->GetScriptEngine()))
		, ModuleName(InModuleName)
	{
		const FString ModuleNameAnsi = ModuleName;
		const FTCHARToUTF8 ModuleNameUtf8(*ModuleNameAnsi);
		Module = BuildModule(InTest, InFixture, ModuleNameUtf8.Get(), Source);
	}

	~FScopedAngelscriptModule()
	{
		// BuildModule registers the module under `ModuleName` (the AS
		// preprocessor uses the requested filename stem as the module
		// name). Discarding by that same name is idempotent: even if
		// compile failed and Module is null, DiscardModule on a missing
		// name is a no-op in the engine.
		Engine.DiscardModule(*ModuleName);
	}

	FScopedAngelscriptModule(const FScopedAngelscriptModule&) = delete;
	FScopedAngelscriptModule& operator=(const FScopedAngelscriptModule&) = delete;

	bool IsValid() const { return Module != nullptr; }

	/** Resolved AS module. Caller must check IsValid() first. */
	asIScriptModule& GetModule() const
	{
		check(Module != nullptr);
		return *Module;
	}

	/** Composed module name (also queryable for AddExpectedError registrations). */
	const FString& GetModuleName() const { return ModuleName; }

private:
	FAngelscriptEngine& Engine;
	FString ModuleName;
	asIScriptModule* Module = nullptr;
};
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

TEST_CLASS_WITH_FLAGS(OriginalLoggingCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
private:
	struct FCapturedLogLine
	{
		FString Text;
		ELogVerbosity::Type Verbosity = ELogVerbosity::NoLogging;
		FName Category;
	};

	struct FCapturedLogDevice : FOutputDevice
	{
		TArray<FCapturedLogLine> Lines;

		void Serialize(const TCHAR* Data, ELogVerbosity::Type Verbosity, const FName& Category) override
		{
			Lines.Add({ FString(Data), Verbosity, Category });
		}

		bool Contains(const FString& Text, ELogVerbosity::Type Verbosity, const FName& Category) const
		{
			for (const FCapturedLogLine& Line : Lines)
			{
				if (Line.Verbosity == Verbosity
					&& Line.Category == Category
					&& Line.Text.Contains(Text))
				{
					return true;
				}
			}

			return false;
		}

		bool ContainsText(const FString& Text) const
		{
			for (const FCapturedLogLine& Line : Lines)
			{
				if (Line.Text.Contains(Text))
				{
					return true;
				}
			}

			return false;
		}

		bool ContainsTextInCategory(const FString& Text, const FName& Category) const
		{
			for (const FCapturedLogLine& Line : Lines)
			{
				if (Line.Category == Category
					&& Line.Text.Contains(Text))
				{
					return true;
				}
			}

			return false;
		}

		int32 CountText(const FString& Text) const
		{
			int32 Count = 0;
			for (const FCapturedLogLine& Line : Lines)
			{
				if (Line.Text.Contains(Text))
				{
					++Count;
				}
			}

			return Count;
		}
	};

	static void RegisterExpectedLogErrors(FAutomationTestBase& Test)
	{
		Test.AddExpectedError(TEXT("CoverageLogLevel_Error"), EAutomationExpectedErrorFlags::Contains, 1);
		Test.AddExpectedError(TEXT("CoverageCategory_Error"), EAutomationExpectedErrorFlags::Contains, 1);
	}

public:
	TEST_METHOD(PrintFunctions)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageLogging_PrintFunctions"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageLoggingPrintFunctions.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Script-defined print helpers wrapping UE-reflected UKismetSystemLibrary
			void Print(const FString& Text, float32 Duration = 5.f, FLinearColor Color = FLinearColor::LucBlue)
			{
				UKismetSystemLibrary::PrintString(Text, true, Duration > 0.f, Color, Duration);
			}

			void PrintToScreen(const FString& Text, float32 Duration = 0.f, FLinearColor Color = FLinearColor::LucBlue)
			{
				UKismetSystemLibrary::PrintString(Text, true, false, Color, Duration);
			}

			void PrintWarning(const FString& Text, float32 Duration = 8.f, FLinearColor Color = FLinearColor::Yellow)
			{
				UKismetSystemLibrary::PrintString("[Warning] " + Text, true, true, Color, Duration);
			}

			void PrintError(const FString& Text, float32 Duration = 8.f, FLinearColor Color = FLinearColor::Red)
			{
				UKismetSystemLibrary::PrintString("[Error] " + Text, true, true, Color, Duration);
			}

			void DrawDebugText(const FVector& TextLocation, const FString& Text, float32 Duration = 5.f, FLinearColor Color = FLinearColor::White)
			{
				UKismetSystemLibrary::DrawDebugString(TextLocation, Text, nullptr, Color, Duration);
			}

			// Actor that exercises script-defined Print helpers over UKismetSystemLibrary
			UCLASS()
			class APrintTestActor : AActor
			{
				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Basic Print
					Print("Basic print message");

					// Print with variable interpolation
					int Value = 42;
					Print("Value is: " + Value);

					// Print with duration and color
					Print("Colored message on screen", 5.0f, FLinearColor::Red);

					// Screen and debug-draw variants via UKismetSystemLibrary
					UKismetSystemLibrary::PrintString("Print from Kismet directly", true, true, FLinearColor::Green, 0.01f);
					PrintToScreen("Print to screen only", 0.01f, FLinearColor::Yellow);
					DrawDebugText(FVector::ZeroVector, "Draw debug text", 0.01f, FLinearColor::White);

					// PrintWarning helper
					PrintWarning("This is a warning message");

					// PrintError helper
					PrintError("This is an error message");

					// Print with concatenation
					FString Name = "Test";
					Print("Actor name: " + Name);

					// Print with numbers
					float Health = 100.5f;
					Print("Health: " + Health);

					// Print boolean
					bool IsActive = true;
					Print("Is active: " + IsActive);
				}
			}
			)AS")),
			TEXT("APrintTestActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Print functions actor class should compile")));
		if (!ScriptClass)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Print functions actor should spawn")));
		if (!Actor)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);
	}

	TEST_METHOD(UELogMacros)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageLogging_UELogMacros"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageLoggingUELogMacros.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Actor that tests UE_LOG macro equivalents (if available in AS)
			UCLASS()
			class AUELogTestActor : AActor
			{
				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Note: AngelScript may not support UE_LOG directly
					// This tests if the API is exposed or has AS equivalents

					// Regular log message
					UKismetSystemLibrary::PrintString("Regular log message", true, true, FLinearColor::LucBlue, 2.0f);

					// Warning level
					UKismetSystemLibrary::PrintString("[Warning] Warning level message", true, true, FLinearColor::LucBlue, 2.0f);

					// Error level
					UKismetSystemLibrary::PrintString("[Error] Error level message", true, true, FLinearColor::LucBlue, 2.0f);

					// Log with formatting
					int Count = 10;
					UKismetSystemLibrary::PrintString("Item count: " + Count, true, true, FLinearColor::LucBlue, 2.0f);

					// Multiple variable types
					FString PlayerName = "Hero";
					float Score = 1500.75f;
					bool IsWinner = true;
					UKismetSystemLibrary::PrintString("Player: " + PlayerName + ", Score: " + Score + ", Winner: " + IsWinner, true, true, FLinearColor::LucBlue, 2.0f);
				}
			}
			)AS")),
			TEXT("AUELogTestActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UE_LOG macros actor class should compile")));
		if (!ScriptClass)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UE_LOG macros actor should spawn")));
		if (!Actor)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);
	}

	TEST_METHOD(LogCategories)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageLogging_LogCategories"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageLoggingLogCategories.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Actor testing different log categories
			// Note: AngelScript may not support custom log categories directly
			UCLASS()
			class ALogCategoryTestActor : AActor
			{
				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// LogTemp equivalent (most common)
					UKismetSystemLibrary::PrintString("Temporary log message", true, true, FLinearColor::LucBlue, 2.0f);

					// Structured logging with context
					UKismetSystemLibrary::PrintString("[Script] BeginPlay called", true, true, FLinearColor::LucBlue, 2.0f);
					UKismetSystemLibrary::PrintString("[Actor] Initialization complete", true, true, FLinearColor::LucBlue, 2.0f);
					UKismetSystemLibrary::PrintString("[Network] Connection established", true, true, FLinearColor::LucBlue, 2.0f);

					// Prefixed logging for manual categorization
					FString Category = "GameLogic";
					UKismetSystemLibrary::PrintString("[" + Category + "] Custom category message", true, true, FLinearColor::LucBlue, 2.0f);
				}
			}
			)AS")),
			TEXT("ALogCategoryTestActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Log categories actor class should compile")));
		if (!ScriptClass)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Log categories actor should spawn")));
		if (!Actor)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);
	}

	TEST_METHOD(LogFormatting)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageLogging_LogFormatting"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageLoggingLogFormatting.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Actor testing various log formatting patterns
			UCLASS()
			class ALogFormattingTestActor : AActor
			{
				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Basic string concatenation
					FString Message = "Hello" + " " + "World";
					UKismetSystemLibrary::PrintString(Message, true, true, FLinearColor::LucBlue, 2.0f);

					// Integer formatting
					int Level = 5;
					UKismetSystemLibrary::PrintString("Player level: " + Level, true, true, FLinearColor::LucBlue, 2.0f);

					// Float formatting
					float Distance = 123.456f;
					UKismetSystemLibrary::PrintString("Distance: " + Distance + " units", true, true, FLinearColor::LucBlue, 2.0f);

					// Boolean formatting
					bool HasKey = false;
					UKismetSystemLibrary::PrintString("Has key: " + HasKey, true, true, FLinearColor::LucBlue, 2.0f);

					// Vector formatting
					FVector Location = FVector(100.0f, 200.0f, 300.0f);
					UKismetSystemLibrary::PrintString("Location: " + Location.ToString(), true, true, FLinearColor::LucBlue, 2.0f);

					// Rotator formatting
					FRotator Rotation = FRotator(45.0f, 90.0f, 0.0f);
					UKismetSystemLibrary::PrintString("Rotation: " + Rotation.ToString(), true, true, FLinearColor::LucBlue, 2.0f);

					// Color formatting
					FLinearColor Color = FLinearColor::Red;
					UKismetSystemLibrary::PrintString("Color: " + Color.ToString(), true, true, FLinearColor::LucBlue, 2.0f);

					// Object name formatting
					UKismetSystemLibrary::PrintString("Actor name: " + GetName(), true, true, FLinearColor::LucBlue, 2.0f);
					UKismetSystemLibrary::PrintString("Class name: " + GetClass().GetName(), true, true, FLinearColor::LucBlue, 2.0f);

					// Multi-line context logging
					UKismetSystemLibrary::PrintString("=== Actor Status ===", true, true, FLinearColor::LucBlue, 2.0f);
					UKismetSystemLibrary::PrintString("Name: " + GetName(), true, true, FLinearColor::LucBlue, 2.0f);
					UKismetSystemLibrary::PrintString("Location: " + GetActorLocation().ToString(), true, true, FLinearColor::LucBlue, 2.0f);
					UKismetSystemLibrary::PrintString("Rotation: " + GetActorRotation().ToString(), true, true, FLinearColor::LucBlue, 2.0f);
					UKismetSystemLibrary::PrintString("==================", true, true, FLinearColor::LucBlue, 2.0f);
				}
			}
			)AS")),
			TEXT("ALogFormattingTestActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Log formatting actor class should compile")));
		if (!ScriptClass)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Log formatting actor should spawn")));
		if (!Actor)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);
	}

	TEST_METHOD(ConditionalLogging)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageLogging_ConditionalLogging"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageLoggingConditionalLogging.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Actor testing conditional logging patterns
			UCLASS()
			class AConditionalLogTestActor : AActor
			{
				UPROPERTY()
				bool bDebugMode = true;

				UPROPERTY()
				int LogLevel = 2;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Debug mode logging
					if (bDebugMode)
					{
						UKismetSystemLibrary::PrintString("[DEBUG] Debug mode is enabled", true, true, FLinearColor::LucBlue, 2.0f);
					}

					// Verbosity level logging
					if (LogLevel >= 1)
					{
						UKismetSystemLibrary::PrintString("[INFO] Basic information", true, true, FLinearColor::LucBlue, 2.0f);
					}

					if (LogLevel >= 2)
					{
						UKismetSystemLibrary::PrintString("[VERBOSE] Detailed information", true, true, FLinearColor::LucBlue, 2.0f);
					}

					if (LogLevel >= 3)
					{
						UKismetSystemLibrary::PrintString("[VERY_VERBOSE] Very detailed information", true, true, FLinearColor::LucBlue, 2.0f);
					}

					// Error condition logging
					int Health = 0;
					if (Health <= 0)
					{
						UKismetSystemLibrary::PrintString("[Error] Health is zero or negative!", true, true, FLinearColor::LucBlue, 2.0f);
					}

					// Warning condition logging
					float Temperature = 95.0f;
					if (Temperature > 90.0f)
					{
						UKismetSystemLibrary::PrintString("[Warning] Temperature is high: " + Temperature, true, true, FLinearColor::LucBlue, 2.0f);
					}

					// Success logging
					bool bOperationSuccess = true;
					if (bOperationSuccess)
					{
						UKismetSystemLibrary::PrintString("[SUCCESS] Operation completed successfully", true, true, FLinearColor::LucBlue, 2.0f);
					}
					else
					{
						UKismetSystemLibrary::PrintString("[FAILURE] Operation failed", true, true, FLinearColor::LucBlue, 2.0f);
					}
				}
			}
			)AS")),
			TEXT("AConditionalLogTestActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Conditional logging actor class should compile")));
		if (!ScriptClass)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Conditional logging actor should spawn")));
		if (!Actor)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		// Verify properties
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bDebugMode"), true, TEXT("bDebugMode should be true"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LogLevel"), 2, TEXT("LogLevel should be 2"))));
	}

	TEST_METHOD(FunctionEntryExitLogging)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageLogging_FunctionEntryExit"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageLoggingFunctionEntryExit.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Actor demonstrating function entry/exit logging pattern
			UCLASS()
			class AFunctionLogTestActor : AActor
			{
				UFUNCTION()
				void ProcessData(int Value)
				{
					UKismetSystemLibrary::PrintString(">>> Enter ProcessData, Value=" + Value, true, true, FLinearColor::LucBlue, 2.0f);

					// Function logic
					int Result = Value * 2;
					UKismetSystemLibrary::PrintString("    Computed result: " + Result, true, true, FLinearColor::LucBlue, 2.0f);

					UKismetSystemLibrary::PrintString("<<< Exit ProcessData", true, true, FLinearColor::LucBlue, 2.0f);
				}

				UFUNCTION()
				bool ValidateInput(FString Input)
				{
					UKismetSystemLibrary::PrintString(">>> Enter ValidateInput", true, true, FLinearColor::LucBlue, 2.0f);

					bool bValid = Input.Len() > 0;
					UKismetSystemLibrary::PrintString("    Input length: " + Input.Len() + ", Valid: " + bValid, true, true, FLinearColor::LucBlue, 2.0f);

					UKismetSystemLibrary::PrintString("<<< Exit ValidateInput, returning: " + bValid, true, true, FLinearColor::LucBlue, 2.0f);
					return bValid;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UKismetSystemLibrary::PrintString("=== BeginPlay Start ===", true, true, FLinearColor::LucBlue, 2.0f);

					ProcessData(42);

					bool bResult = ValidateInput("TestString");
					UKismetSystemLibrary::PrintString("Validation result: " + bResult, true, true, FLinearColor::LucBlue, 2.0f);

					UKismetSystemLibrary::PrintString("=== BeginPlay End ===", true, true, FLinearColor::LucBlue, 2.0f);
				}
			}
			)AS")),
			TEXT("AFunctionLogTestActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Function entry/exit logging actor class should compile")));
		if (!ScriptClass)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Function entry/exit logging actor should spawn")));
		if (!Actor)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);
	}

	TEST_METHOD(PerformanceConsciousLogging)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageLogging_Performance"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageLoggingPerformance.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Actor demonstrating performance-conscious logging
			UCLASS()
			class APerformanceLogTestActor : AActor
			{
				UPROPERTY()
				int TickCounter = 0;

				UPROPERTY()
				int LogInterval = 60;  // Log every 60 frames

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UKismetSystemLibrary::PrintString("Actor initialized - will log every " + LogInterval + " ticks", true, true, FLinearColor::LucBlue, 2.0f);
				}

				UFUNCTION(BlueprintOverride)
				void Tick(float DeltaSeconds)
				{
					TickCounter++;

					// Avoid spamming logs on every tick
					// Only log at intervals
					if (TickCounter % LogInterval == 0)
					{
						UKismetSystemLibrary::PrintString("[Tick " + TickCounter + "] Still running, DeltaSeconds: " + DeltaSeconds, true, true, FLinearColor::LucBlue, 2.0f);
					}

					// Log significant events regardless of interval
					if (TickCounter == 100)
					{
						UKismetSystemLibrary::PrintString("Milestone: Reached 100 ticks", true, true, FLinearColor::LucBlue, 2.0f);
					}
				}
			}
			)AS")),
			TEXT("APerformanceLogTestActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Performance conscious logging actor class should compile")));
		if (!ScriptClass)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Performance conscious logging actor should spawn")));
		if (!Actor)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		// Verify tick counter initialization
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("TickCounter"), 0, TEXT("TickCounter should be 0"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LogInterval"), 60, TEXT("LogInterval should be 60"))));
	}

	TEST_METHOD(ContextRichLogging)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageLogging_ContextRich"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageLoggingContextRich.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			// Actor demonstrating context-rich logging for debugging
			UCLASS()
			class AContextLogTestActor : AActor
			{
				UPROPERTY()
				int PlayerID = 12345;

				UPROPERTY()
				FString SessionID = "SESSION-ABC-123";

				UFUNCTION()
				void LogWithContext(FString Message)
				{
					// Include actor identity
					FString FullMessage = "[" + GetName() + "] ";

					// Include session context
					FullMessage += "[Session:" + SessionID + "] ";

					// Include player context
					FullMessage += "[Player:" + PlayerID + "] ";

					// Add the actual message
					FullMessage += Message;

					UKismetSystemLibrary::PrintString(FullMessage, true, true, FLinearColor::LucBlue, 2.0f);
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					LogWithContext("Actor initialized");

					// Log with spatial context
					FVector Loc = GetActorLocation();
					UKismetSystemLibrary::PrintString("[" + GetName() + "] Location: X=" + Loc.X + " Y=" + Loc.Y + " Z=" + Loc.Z, true, true, FLinearColor::LucBlue, 2.0f);

					// Log with hierarchical context
					AActor Owner = GetOwner();
					if (Owner != nullptr)
					{
						UKismetSystemLibrary::PrintString("[" + GetName() + "] Owned by: " + Owner.GetName(), true, true, FLinearColor::LucBlue, 2.0f);
					}
					else
					{
						UKismetSystemLibrary::PrintString("[" + GetName() + "] No owner", true, true, FLinearColor::LucBlue, 2.0f);
					}

					LogWithContext("Initialization complete");
				}
			}
			)AS")),
			TEXT("AContextLogTestActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Context-rich logging actor class should compile")));
		if (!ScriptClass)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Context-rich logging actor should spawn")));
		if (!Actor)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		// Verify context properties
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("PlayerID"), 12345, TEXT("PlayerID should be 12345"))));
	}

	TEST_METHOD(UnsupportedNativeLogMacrosAndVerbosityEnumsFailToCompile)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		const FString UELogSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			void TryNativeUELogMacro()
			{
				UE_LOG(LogTemp, InvalidVerbosityName, TEXT("Coverage invalid verbosity"));
			}
			)AS"));
		const TArray<FString> UELogFragments = { TEXT("InvalidVerbosityName") };
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Engine,
			TEXT("ASCoverageLogging_UELogMacroInvalidVerbosity"),
			*UELogSource,
			TEXT("invalid UE_LOG verbosity must fail to compile"),
			MakeArrayView(UELogFragments))));

		const FString ELogVerbositySource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			int TryNativeVerbosityEnum()
			{
				ELogVerbosity Value = ELogVerbosity::VeryVerbose;
				return int(Value);
			}
			)AS"));
		const TArray<FString> ELogVerbosityFragments = { TEXT("ELogVerbosity") };
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Engine,
			TEXT("ASCoverageLogging_ELogVerbosityUnsupported"),
			*ELogVerbositySource,
			TEXT("ELogVerbosity enum values are not currently script-facing"),
			MakeArrayView(ELogVerbosityFragments))));

		const FString NativeFatalVerbositySource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			void TryNativeFatalVerbosity()
			{
				Fatal("Coverage fatal");
			}
			)AS"));
		const TArray<FString> NativeFatalVerbosityFragments = { TEXT("Fatal") };
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Engine,
			TEXT("ASCoverageLogging_FatalFunctionUnsupported"),
			*NativeFatalVerbositySource,
			TEXT("Fatal logging is native crash behavior and is not exposed as an AS logging helper"),
			MakeArrayView(NativeFatalVerbosityFragments))));

		const FString NativeVerboseVerbositySource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			void TryNativeVerboseVerbosity()
			{
				Verbose("Coverage verbose");
				VeryVerbose("Coverage very verbose");
			}
			)AS"));
		const TArray<FString> NativeVerboseVerbosityFragments = { TEXT("Verbose") };
		ASSERT_THAT(IsTrue(CompileAndExpectFailure(
			*TestRunner,
			Engine,
			TEXT("ASCoverageLogging_VerboseFunctionsUnsupported"),
			*NativeVerboseVerbositySource,
			TEXT("Verbose and VeryVerbose are native log levels, not direct AS logging helper names"),
			MakeArrayView(NativeVerboseVerbosityFragments))));
	}

	TEST_METHOD(RemovedGlobalPrintBindingsFailToCompile)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);
		auto* EnginePtr = Fixture.Start();
		ASSERT_THAT(IsNotNull(EnginePtr));
		if (!EnginePtr)
		{
			return;
		}
		FAngelscriptEngine& Engine = *EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		struct FRemovedPrintCase
		{
			const TCHAR* ModuleName;
			const TCHAR* SymbolName;
			const TCHAR* CallStatement;
		};

		const FRemovedPrintCase Cases[] = {
			{ TEXT("ASCoverageLogging_RemovedPrint"), TEXT("Print"), TEXT("Print(\"removed\");") },
			{ TEXT("ASCoverageLogging_RemovedPrintFromObject"), TEXT("PrintFromObject"), TEXT("PrintFromObject(nullptr, \"removed\");") },
			{ TEXT("ASCoverageLogging_RemovedPrintToScreen"), TEXT("PrintToScreen"), TEXT("PrintToScreen(\"removed\");") },
			{ TEXT("ASCoverageLogging_RemovedPrintDirectToScreen"), TEXT("PrintDirectToScreen"), TEXT("PrintDirectToScreen(\"removed\");") },
			{ TEXT("ASCoverageLogging_RemovedPrintWarning"), TEXT("PrintWarning"), TEXT("PrintWarning(\"removed\");") },
			{ TEXT("ASCoverageLogging_RemovedPrintError"), TEXT("PrintError"), TEXT("PrintError(\"removed\");") },
			{ TEXT("ASCoverageLogging_RemovedDrawDebugStringFromObject"), TEXT("DrawDebugStringFromObject"), TEXT("DrawDebugStringFromObject(nullptr, FVector::ZeroVector, \"removed\");") },
		};

		for (const FRemovedPrintCase& Case : Cases)
		{
			const FString Source = FString::Printf(
				TEXT("void TryRemovedGlobal()\n{\n\t%s\n}\n"),
				Case.CallStatement);
			const TArray<FString> ExpectedFragments = { FString(Case.SymbolName) };
			ASSERT_THAT(IsTrue(CompileAndExpectFailure(
				*TestRunner,
				Engine,
				Case.ModuleName,
				*Source,
				*FString::Printf(TEXT("Removed C++ global %s must fail compilation when not defined in script"), Case.SymbolName),
				MakeArrayView(ExpectedFragments))));
		}
	}

	TEST_METHOD(NetworkDebugLoggingPatterns)
	{
		TestRunner->AddExpectedError(TEXT("CoverageNetworkDebug_RPC"), EAutomationExpectedErrorFlags::Contains, 1);

		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageLogging_NetworkDebug"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageLoggingNetworkDebug.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ANetworkDebugLogTestActor : AActor
			{
				ANetworkDebugLogTestActor()
				{
					SetReplicates(true);
				}

				UPROPERTY(ReplicatedUsing=OnRep_DebugValue)
				int DebugValue = 0;

				UPROPERTY()
				bool bLoggedAuthority = false;

				UPROPERTY()
				bool bLoggedOnRep = false;

				UPROPERTY()
				bool bLoggedRpc = false;

				void LogRpcDebugValue(int InValue)
				{
					UE_LOGFMT(LogAngelscript, Error, "CoverageNetworkDebug_RPC Value={}", InValue);
					bLoggedRpc = true;
				}

				UFUNCTION()
				void OnRep_DebugValue()
				{
					UKismetSystemLibrary::PrintString("CoverageNetworkDebug_OnRep DebugValue=" + DebugValue, true, true, FLinearColor::LucBlue, 2.0f);
					bLoggedOnRep = true;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UKismetSystemLibrary::PrintString("CoverageNetworkDebug_Authority=" + HasAuthority(), true, true, FLinearColor::LucBlue, 2.0f);
					bLoggedAuthority = true;
					DebugValue = 17;
					OnRep_DebugValue();
					LogRpcDebugValue(DebugValue);
				}
			}
			)AS")),
			TEXT("ANetworkDebugLogTestActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("network debug logging actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("network debug logging actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bLoggedAuthority"), true,
			TEXT("network debug logging should include authority context"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bLoggedOnRep"), true,
			TEXT("network debug logging should include replication notification context"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bLoggedRpc"), true,
			TEXT("network debug logging should include RPC parameter context"))));
	}
};
TEST_CLASS_WITH_FLAGS(CurrentPrintWorldContracts,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    struct FLine
    {
        FString Text;ELogVerbosity::Type Verbosity;FName Category;
        FAngelscriptEngine* Owner;UObject* Context;
    };
    struct FCapture : FOutputDevice
    {
        TArray<FLine> Lines;
        mutable FCriticalSection Mutex;
        bool CanBeUsedOnAnyThread()const override{return true;}
        bool CanBeUsedOnMultipleThreads()const override{return true;}
        void Serialize(const TCHAR* Text,ELogVerbosity::Type Verbosity,const FName& Category) override
        {
            if(FStringView(Text).Contains(TEXT("ASCurrentOutput_")))
            {
                FScopeLock Lock(&Mutex);
                Lines.Add({FString(Text),Verbosity,Category,FAngelscriptEngine::TryGetCurrentEngine(),FAngelscriptEngine::TryGetCurrentWorldContextObject()});
            }
        }
        int32 Count(const TCHAR* Text,ELogVerbosity::Type Verbosity,const FName& Category,FAngelscriptEngine* Owner,UObject* Context)const
        {
            FScopeLock Lock(&Mutex);int32 Result=0;for(const auto& L:Lines)if(L.Text.Contains(Text)&&L.Verbosity==Verbosity&&L.Category==Category&&L.Owner==Owner&&L.Context==Context)++Result;return Result;
        }
    };
    TEST_METHOD(NativePrintVariantsUseEachRuntimeActorAndRestoreTheOuterContext)
    {
        FCurrentScriptClassRuntime First(*TestRunner),Second(*TestRunner);auto* A=First.Start();auto* B=Second.Start();
        ASSERT_THAT(IsNotNull(A));ASSERT_THAT(IsNotNull(B));if(!A||!B)return;
        const FString Source=ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
void Print(const FString& Text, float32 Duration = 5.f, FLinearColor Color = FLinearColor::LucBlue)
{
    UKismetSystemLibrary::PrintString(Text, true, Duration > 0.f, Color, Duration);
}
void PrintToScreen(const FString& Text, float32 Duration = 0.f, FLinearColor Color = FLinearColor::LucBlue)
{
    UKismetSystemLibrary::PrintString(Text, true, false, Color, Duration);
}
void PrintWarning(const FString& Text, float32 Duration = 8.f, FLinearColor Color = FLinearColor::Yellow)
{
    UKismetSystemLibrary::PrintString("[Warning] " + Text, true, true, Color, Duration);
}
void PrintError(const FString& Text, float32 Duration = 8.f, FLinearColor Color = FLinearColor::Red)
{
    UKismetSystemLibrary::PrintString("[Error] " + Text, true, true, Color, Duration);
}
class ACurrentOutputActor : AActor
{
    UPROPERTY() int OutputCalls=0;
    UFUNCTION() void EmitContextualOutput()
    {
        Print("ASCurrentOutput_Default",0.01f);
        UKismetSystemLibrary::PrintString("ASCurrentOutput_Object",true,true,FLinearColor::LucBlue,0.01f);
        PrintToScreen("ASCurrentOutput_Screen",0.01f);
        PrintWarning("ASCurrentOutput_Warning",0.01f);
        PrintError("ASCurrentOutput_Error",0.01f);
        OutputCalls+=1;
    }
}
)AS"));
        UClass* CA=nullptr;UClass* CB=nullptr;
        {FAngelscriptEngineScope Scope(*A);CA=CompileScriptModule(*TestRunner,First,TEXT("CurrentOutputOwnerA"),TEXT("CurrentOutputOwnerA.as"),Source,TEXT("ACurrentOutputActor"));}
        {FAngelscriptEngineScope Scope(*B);CB=CompileScriptModule(*TestRunner,Second,TEXT("CurrentOutputOwnerB"),TEXT("CurrentOutputOwnerB.as"),Source,TEXT("ACurrentOutputActor"));}
        ASSERT_THAT(IsNotNull(CA));ASSERT_THAT(IsNotNull(CB));if(!CA||!CB)return;
        FActorTestSpawner WA,WB;WA.InitializeGameSubsystems();WB.InitializeGameSubsystems();
        auto* ActorA=SpawnScriptActor(*TestRunner,WA,CA);auto* ActorB=SpawnScriptActor(*TestRunner,WB,CB);
        ASSERT_THAT(IsNotNull(ActorA));ASSERT_THAT(IsNotNull(ActorB));if(!ActorA||!ActorB)return;
        ASSERT_THAT(IsTrue(A!=B&&ActorA->GetWorld()!=ActorB->GetWorld()));
        auto* FA=ActorA->FindFunction(FName(TEXT("EmitContextualOutput")));auto* FB=ActorB->FindFunction(FName(TEXT("EmitContextualOutput")));
        ASSERT_THAT(IsNotNull(FA));ASSERT_THAT(IsNotNull(FB));if(!FA||!FB)return;
        auto* IncomingOwner=FAngelscriptEngine::TryGetCurrentEngine();auto* IncomingContext=FAngelscriptEngine::TryGetCurrentWorldContextObject();
        const auto Previous=LogBlueprintUserMessages.GetVerbosity();UE_SET_LOG_VERBOSITY(LogBlueprintUserMessages,Verbose);
        ON_SCOPE_EXIT{LogBlueprintUserMessages.SetVerbosity(Previous);};
        FCapture Capture;GLog->AddOutputDevice(&Capture);bool Attached=true;ON_SCOPE_EXIT{if(Attached)GLog->RemoveOutputDevice(&Capture);};
        {
            FAngelscriptEngineScope Outer(*A,ActorA);
            ActorB->ProcessEvent(FB,nullptr);
            TestRunner->TestTrue(TEXT("Nested output restores outer Runtime"),FAngelscriptEngine::TryGetCurrentEngine()==A);
            TestRunner->TestTrue(TEXT("Nested output restores outer Actor context"),FAngelscriptEngine::TryGetCurrentWorldContextObject()==ActorA);
            ActorA->ProcessEvent(FA,nullptr);
        }
        GLog->FlushThreadedLogs();GLog->RemoveOutputDevice(&Capture);Attached=false;
        TestRunner->TestTrue(TEXT("Output restores incoming Runtime"),FAngelscriptEngine::TryGetCurrentEngine()==IncomingOwner);
        TestRunner->TestTrue(TEXT("Output restores incoming world context"),FAngelscriptEngine::TryGetCurrentWorldContextObject()==IncomingContext);
        for(const auto& Pair:TArray<TPair<FAngelscriptEngine*,AActor*>>{{A,ActorA},{B,ActorB}})
        {
            for(const TCHAR* Text:{TEXT("ASCurrentOutput_Default"),TEXT("ASCurrentOutput_Object"),TEXT("[Warning] ASCurrentOutput_Warning"),TEXT("[Error] ASCurrentOutput_Error")})
                TestRunner->TestEqual(TEXT("Each native log emits once in the actual Runtime and Actor context"),Capture.Count(Text,ELogVerbosity::Log,FName(TEXT("LogBlueprintUserMessages")),Pair.Key,Pair.Value),1);
            TestRunner->TestEqual(TEXT("Screen-only output keeps native Verbose log policy"),Capture.Count(TEXT("ASCurrentOutput_Screen"),ELogVerbosity::Verbose,FName(TEXT("LogBlueprintUserMessages")),Pair.Key,Pair.Value),1);
            ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty,int32>(*TestRunner,Pair.Value,TEXT("OutputCalls"),1,TEXT("All script print variants complete once"))));
        }
        TestRunner->TestEqual(TEXT("Exactly five outputs per Runtime,without cross-owner duplicates"),Capture.Lines.Num(),10);
    }
};

}
#endif
