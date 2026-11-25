#include "CQTest.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "RuntimeTestPropertyPaths.h"
#include "RuntimeCompilerStringMetadataUtils.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"
#include "Math/NumericLimits.h"
#include "UObject/UnrealType.h"
#include "ClassGenerator/ASClass.h"
#include "UObject/CoreNet.h"
#include "UObject/FieldIterator.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace OriginalBoolPropertyCoveragePrivate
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
TEST_CLASS_WITH_FLAGS(OriginalBoolPropertyCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	static const FProperty* RequireProperty(UClass* ScriptClass, const TCHAR* PropertyName)
	{
		return ScriptClass != nullptr ? ScriptClass->FindPropertyByName(FName(PropertyName)) : nullptr;
	}

	static bool CompileFailureDiagnosticsContain(
		FAutomationTestBase& Test,
		const FAngelscriptCompileTraceSummary& Summary,
		const FString& ExpectedDiagnosticFragment,
		const TCHAR* CaseLabel)
	{
		bool bFoundFragment = false;
		for (const FAngelscriptCompileTraceDiagnosticSummary& Diagnostic : Summary.Diagnostics)
		{
			Test.AddInfo(FString::Printf(
				TEXT("%s diagnostic: %s Row%d:Col%d %s"),
				CaseLabel,
				Diagnostic.bIsError ? TEXT("ERROR") : (Diagnostic.bIsInfo ? TEXT("INFO") : TEXT("WARN")),
				Diagnostic.Row,
				Diagnostic.Column,
				*Diagnostic.Message));
			if (Diagnostic.bIsError && Diagnostic.Message.Contains(ExpectedDiagnosticFragment))
			{
				bFoundFragment = true;
			}
		}

		return bFoundFragment;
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

	TEST_METHOD(BoolDeclarationDefaults)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageBoolProperty_Defaults"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageBoolPropertyDefaults.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageBoolDefaultsActor : AActor
			{
				UPROPERTY()
				bool TrueValue = true;

				UPROPERTY()
				bool FalseValue = false;

				UPROPERTY()
				bool NoDefaultValue;
			}
			)AS")),
			TEXT("ACoverageBoolDefaultsActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Bool-defaults actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Bool-defaults actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		// true default
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("TrueValue"), true, TEXT("bool UPROPERTY with true default"))));

		// false default
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("FalseValue"), false, TEXT("bool UPROPERTY with false default"))));

		// no default (should be false)
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("NoDefaultValue"), false, TEXT("bool UPROPERTY without default should be false"))));
	}

	TEST_METHOD(BoolWriteRoundTrip)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageBoolProperty_WriteRoundTrip"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageBoolPropertyWriteRoundTrip.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageBoolWriteActor : AActor
			{
				UPROPERTY()
				bool BoolValue;
			}
			)AS")),
			TEXT("ACoverageBoolWriteActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Bool-write actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Bool-write actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		// Write true
		ASSERT_THAT(IsTrue(SetByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BoolValue"), true)));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BoolValue"), true, TEXT("bool write true round-trip"))));

		// Write false
		ASSERT_THAT(IsTrue(SetByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BoolValue"), false)));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BoolValue"), false, TEXT("bool write false round-trip"))));

		// Toggle multiple times
		ASSERT_THAT(IsTrue(SetByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BoolValue"), true)));
		ASSERT_THAT(IsTrue(SetByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BoolValue"), false)));
		ASSERT_THAT(IsTrue(SetByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BoolValue"), true)));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BoolValue"), true, TEXT("bool multiple toggle"))));
	}

	TEST_METHOD(BoolContainerProperties)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageBoolProperty_Container"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageBoolPropertyContainer.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageBoolContainerActor : AActor
			{
				UPROPERTY()
				TArray<bool> BoolArray;

				UPROPERTY()
				TMap<int, bool> IntToBoolMap;

				UPROPERTY()
				TMap<bool, int> BoolToIntMap;

				UPROPERTY()
				TMap<FString, bool> StringToBoolMap;

				UPROPERTY()
				TSet<bool> BoolSet;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					BoolArray.Add(true);
					BoolArray.Add(false);
					BoolArray.Add(true);

					IntToBoolMap.Add(1, true);
					IntToBoolMap.Add(2, false);

					BoolToIntMap.Add(true, 100);
					BoolToIntMap.Add(false, 200);

					StringToBoolMap.Add("Enabled", true);
					StringToBoolMap.Add("Hidden", false);

					BoolSet.Add(true);
					BoolSet.Add(false);
					BoolSet.Add(true);  // Duplicate
				}
			}
			)AS")),
			TEXT("ACoverageBoolContainerActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Bool-container actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Bool-container actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		// TArray<bool>
		{
			int32 Length = 0;
			ASSERT_THAT(IsTrue(GetArrayNumByPath(*TestRunner, Actor, TEXT("BoolArray"), Length)));
			ASSERT_THAT(AreEqual(3, Length, TEXT("TArray<bool> should have 3 elements")));

			ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BoolArray[0]"), true, TEXT("TArray<bool>[0]"))));
			ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BoolArray[1]"), false, TEXT("TArray<bool>[1]"))));
			ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("BoolArray[2]"), true, TEXT("TArray<bool>[2]"))));
		}

		// TMap<int, bool>
		{
			int32 Count = 0;
			ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("IntToBoolMap"), Count)));
			ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<int,bool> should have 2 entries")));

			bool Value = false;
			ASSERT_THAT(IsTrue(GetMapValueByPath<int32, FBoolProperty, bool>(*TestRunner, Actor, TEXT("IntToBoolMap"), 1, Value)));
			ASSERT_THAT(AreEqual(true, Value, TEXT("TMap<int,bool>[1] should be true")));
		}

		// TMap<bool, int> (only 2 possible keys)
		{
			int32 Count = 0;
			ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("BoolToIntMap"), Count)));
			ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<bool,int> should have 2 entries (max possible)")));

			int32 Value = 0;
			ASSERT_THAT(IsTrue(GetMapValueByPath<bool, FIntProperty, int32>(*TestRunner, Actor, TEXT("BoolToIntMap"), true, Value)));
			ASSERT_THAT(AreEqual(100, Value, TEXT("TMap<bool,int>[true] should be 100")));

			ASSERT_THAT(IsTrue(GetMapValueByPath<bool, FIntProperty, int32>(*TestRunner, Actor, TEXT("BoolToIntMap"), false, Value)));
			ASSERT_THAT(AreEqual(200, Value, TEXT("TMap<bool,int>[false] should be 200")));
		}

		// TMap<FString, bool>
		{
			int32 Count = 0;
			ASSERT_THAT(IsTrue(GetMapNumByPath(*TestRunner, Actor, TEXT("StringToBoolMap"), Count)));
			ASSERT_THAT(AreEqual(2, Count, TEXT("TMap<FString,bool> should have 2 entries")));

			bool Value = false;
			ASSERT_THAT(IsTrue(GetMapValueByPath<FString, FBoolProperty, bool>(*TestRunner, Actor, TEXT("StringToBoolMap"), FString(TEXT("Enabled")), Value)));
			ASSERT_THAT(AreEqual(true, Value, TEXT("TMap<FString,bool>[Enabled] should be true")));

			Value = true;
			ASSERT_THAT(IsTrue(GetMapValueByPath<FString, FBoolProperty, bool>(*TestRunner, Actor, TEXT("StringToBoolMap"), FString(TEXT("Hidden")), Value)));
			ASSERT_THAT(AreEqual(false, Value, TEXT("TMap<FString,bool>[Hidden] should be false")));
		}

		// TSet<bool> (only 2 possible elements)
		{
			int32 Count = 0;
			ASSERT_THAT(IsTrue(GetSetNumByPath(*TestRunner, Actor, TEXT("BoolSet"), Count)));
			ASSERT_THAT(AreEqual(2, Count, TEXT("TSet<bool> should have 2 elements (max possible, deduplicated)")));

			bool bContainsTrue = SetContainsByPath<bool>(*TestRunner, Actor, TEXT("BoolSet"), true);
			bool bContainsFalse = SetContainsByPath<bool>(*TestRunner, Actor, TEXT("BoolSet"), false);
			ASSERT_THAT(IsTrue(bContainsTrue, TEXT("TSet<bool> should contain true")));
			ASSERT_THAT(IsTrue(bContainsFalse, TEXT("TSet<bool> should contain false")));
		}
	}

#if 0 // Original contract hold: Original obsolete template-instantiation diagnostic differs from actual current located reflected-property publication rejection;keep entire original method unchanged and held.
	TEST_METHOD(BoolNestedArrayProperties)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageBoolProperty_NestedArrayUnsupported"));
		static const TCHAR* CaseLabel = TEXT("TArray<TArray<bool>> should remain an explicit unsupported boundary");
		const FString ExpectedDiagnostic(TEXT("Attempting to instantiate invalid template type 'TArray<bool[]>': Containers cannot be nested in other containers"));

		FAngelscriptCompileTraceSummary Summary;
		CompileRejectedSource(
			*TestRunner, &Engine,
			ECompileType::FullReload,
			ModuleName,
			TEXT("ASCoverageBoolPropertyNestedArrayUnsupported.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageBoolNestedArrayActor : AActor
			{
				UPROPERTY()
				TArray<TArray<bool>> Matrix;
			}
			)AS")),
			true,
			Summary,
			true);
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		// Actual diagnostic: "Attempting to instantiate invalid template type 'TArray<bool[]>': Containers cannot be nested in other containers".
		// Reason: this fork keeps reflected container properties one level deep; model nested bool data through a struct or separate property.
		ASSERT_THAT(IsFalse(Summary.bCompileSucceeded, CaseLabel));
		ASSERT_THAT(AreEqual(ECompileResult::Error, Summary.CompileResult, TEXT("nested bool container compile result should be Error")));
		ASSERT_THAT(IsTrue(CompileFailureDiagnosticsContain(*TestRunner, Summary, ExpectedDiagnostic, CaseLabel), TEXT("nested bool container diagnostics should contain the pinned rejection message")));
	}
#endif

	TEST_METHOD(BoolReplicatedProperties)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageBoolProperty_Replication"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageBoolPropertyReplication.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageBoolReplicationActor : AActor
			{
				default SetReplicates(true);

				UPROPERTY(Replicated)
				bool bReplicatedFlag = true;

				UPROPERTY(ReplicatedUsing=OnRep_Ready)
				bool bReady = false;

				UFUNCTION()
				void OnRep_Ready()
				{
				}
			}
			)AS")),
			TEXT("ACoverageBoolReplicationActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Bool-replication actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		const FBoolProperty* ReplicatedFlagProperty = CastField<FBoolProperty>(RequireProperty(ScriptClass, TEXT("bReplicatedFlag")));
		const FBoolProperty* ReadyProperty = CastField<FBoolProperty>(RequireProperty(ScriptClass, TEXT("bReady")));
		ASSERT_THAT(IsNotNull(ReplicatedFlagProperty, TEXT("Replicated bool property should be generated as FBoolProperty")));
		ASSERT_THAT(IsNotNull(ReadyProperty, TEXT("RepNotify bool property should be generated as FBoolProperty")));
		if (ReplicatedFlagProperty == nullptr || ReadyProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ReplicatedFlagProperty->HasAnyPropertyFlags(CPF_Net),
			TEXT("Replicated bool should carry CPF_Net")));
		ASSERT_THAT(IsFalse(ReplicatedFlagProperty->HasAnyPropertyFlags(CPF_RepNotify),
			TEXT("plain Replicated bool should not carry CPF_RepNotify")));
		ASSERT_THAT(IsTrue(ReadyProperty->HasAnyPropertyFlags(CPF_Net),
			TEXT("ReplicatedUsing bool should carry CPF_Net")));
		ASSERT_THAT(IsTrue(ReadyProperty->HasAnyPropertyFlags(CPF_RepNotify),
			TEXT("ReplicatedUsing bool should carry CPF_RepNotify")));
		ASSERT_THAT(AreEqual(FName(TEXT("OnRep_Ready")),
			ReadyProperty->RepNotifyFunc,
			TEXT("ReplicatedUsing bool should preserve the RepNotify function name")));

		UFunction* OnRepFunction = FindGeneratedFunction(ScriptClass, TEXT("OnRep_Ready"));
		ASSERT_THAT(IsNotNull(OnRepFunction, TEXT("bool RepNotify callback should be generated")));

		UASClass* ScriptASClass = Cast<UASClass>(ScriptClass);
		ASSERT_THAT(IsNotNull(ScriptASClass, TEXT("Bool-replication actor should be backed by UASClass")));
		if (ScriptASClass == nullptr)
		{
			return;
		}

		TArray<FLifetimeProperty> LifetimeProperties;
		ScriptASClass->GetLifetimeScriptReplicationList(LifetimeProperties);
		const TSet<FName> LifetimePropertyNames = CollectReplicatedPropertyNames(ScriptClass, LifetimeProperties);

		ASSERT_THAT(AreEqual(2, LifetimeProperties.Num(),
			TEXT("bool lifetime replication list should contain both script replicated bool properties")));
		ASSERT_THAT(AreEqual(2, LifetimePropertyNames.Num(),
			TEXT("bool lifetime replication entries should resolve to unique property names")));
		ASSERT_THAT(IsTrue(LifetimePropertyNames.Contains(FName(TEXT("bReplicatedFlag"))),
			TEXT("bool lifetime replication list should include bReplicatedFlag")));
		ASSERT_THAT(IsTrue(LifetimePropertyNames.Contains(FName(TEXT("bReady"))),
			TEXT("bool lifetime replication list should include bReady")));
	}

	TEST_METHOD(BoolPropertySpecifierFlags)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageBoolProperty_Specifiers"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageBoolPropertySpecifiers.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageBoolSpecifierActor : AActor
			{
				UPROPERTY(EditAnywhere)
				bool EditAnywhereBool = true;

				UPROPERTY(EditDefaultsOnly)
				bool EditDefaultsOnlyBool = true;

				UPROPERTY(EditInstanceOnly)
				bool EditInstanceOnlyBool = true;

				UPROPERTY(NotEditable)
				bool NotEditableBool = true;

				UPROPERTY(EditConst)
				bool EditConstBool = true;

				UPROPERTY(VisibleAnywhere)
				bool VisibleAnywhereBool = true;

				UPROPERTY(BlueprintReadWrite)
				bool BlueprintReadWriteBool = true;

				UPROPERTY(BlueprintReadOnly)
				bool BlueprintReadOnlyBool = true;

				UPROPERTY(Transient)
				bool TransientBool = true;

				UPROPERTY(Config)
				bool ConfigBool = true;

				UPROPERTY(SaveGame)
				bool SaveGameBool = true;

				UPROPERTY(EditAnywhere, meta = (InlineEditConditionToggle))
				bool bOtherBool = true;

				UPROPERTY(EditAnywhere, meta = (EditCondition = "bOtherBool"))
				bool bFeatureValue = true;

				UPROPERTY(meta = (DisplayName = "Enable Feature"))
				bool bDisplayNamed = true;

				UPROPERTY(Category = "BoolCoverage")
				bool CategorizedBool = true;

				UPROPERTY(EditAnywhere, BlueprintReadOnly)
				bool EditableReadOnlyBool = true;
			}
			)AS")),
			TEXT("ACoverageBoolSpecifierActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Bool-specifier actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		auto CheckFlag = [&](const TCHAR* Name, EPropertyFlags Flag, bool bExpected, const TCHAR* Label)
		{
			const FProperty* Found = RequireProperty(ScriptClass, Name);
			ASSERT_THAT(IsNotNull(Found, *FString::Printf(TEXT("Bool specifier property '%s' should exist"), Name)));
			if (Found == nullptr)
			{
				return;
			}

			if (bExpected)
			{
				ASSERT_THAT(IsTrue(Found->HasAnyPropertyFlags(Flag), Label));
			}
			else
			{
				ASSERT_THAT(IsFalse(Found->HasAnyPropertyFlags(Flag), Label));
			}
		};

		CheckFlag(TEXT("EditAnywhereBool"), CPF_Edit, true, TEXT("EditAnywhere bool -> CPF_Edit"));
		CheckFlag(TEXT("EditAnywhereBool"), CPF_DisableEditOnInstance, false, TEXT("EditAnywhere bool -> editable on instance"));
		CheckFlag(TEXT("EditAnywhereBool"), CPF_DisableEditOnTemplate, false, TEXT("EditAnywhere bool -> editable on defaults"));

		CheckFlag(TEXT("EditDefaultsOnlyBool"), CPF_Edit, true, TEXT("EditDefaultsOnly bool -> CPF_Edit"));
		CheckFlag(TEXT("EditDefaultsOnlyBool"), CPF_DisableEditOnInstance, true, TEXT("EditDefaultsOnly bool -> disabled on instance"));
		CheckFlag(TEXT("EditDefaultsOnlyBool"), CPF_DisableEditOnTemplate, false, TEXT("EditDefaultsOnly bool -> editable on defaults"));

		CheckFlag(TEXT("EditInstanceOnlyBool"), CPF_Edit, true, TEXT("EditInstanceOnly bool -> CPF_Edit"));
		CheckFlag(TEXT("EditInstanceOnlyBool"), CPF_DisableEditOnTemplate, true, TEXT("EditInstanceOnly bool -> disabled on defaults"));
		CheckFlag(TEXT("EditInstanceOnlyBool"), CPF_DisableEditOnInstance, false, TEXT("EditInstanceOnly bool -> editable on instance"));

		CheckFlag(TEXT("NotEditableBool"), CPF_Edit, false, TEXT("NotEditable bool -> clears CPF_Edit"));

		CheckFlag(TEXT("EditConstBool"), CPF_Edit, true, TEXT("EditConst bool keeps default CPF_Edit"));
		CheckFlag(TEXT("EditConstBool"), CPF_EditConst, true, TEXT("EditConst bool -> CPF_EditConst"));

		CheckFlag(TEXT("VisibleAnywhereBool"), CPF_Edit, true, TEXT("VisibleAnywhere bool -> CPF_Edit"));
		CheckFlag(TEXT("VisibleAnywhereBool"), CPF_EditConst, true, TEXT("VisibleAnywhere bool -> CPF_EditConst"));
		CheckFlag(TEXT("VisibleAnywhereBool"), CPF_DisableEditOnInstance, false, TEXT("VisibleAnywhere bool -> visible on instance"));
		CheckFlag(TEXT("VisibleAnywhereBool"), CPF_DisableEditOnTemplate, false, TEXT("VisibleAnywhere bool -> visible on defaults"));

		CheckFlag(TEXT("BlueprintReadWriteBool"), CPF_BlueprintVisible, true, TEXT("BlueprintReadWrite bool -> CPF_BlueprintVisible"));
		CheckFlag(TEXT("BlueprintReadWriteBool"), CPF_BlueprintReadOnly, false, TEXT("BlueprintReadWrite bool -> not read-only"));

		CheckFlag(TEXT("BlueprintReadOnlyBool"), CPF_BlueprintVisible, true, TEXT("BlueprintReadOnly bool -> CPF_BlueprintVisible"));
		CheckFlag(TEXT("BlueprintReadOnlyBool"), CPF_BlueprintReadOnly, true, TEXT("BlueprintReadOnly bool -> CPF_BlueprintReadOnly"));

		CheckFlag(TEXT("TransientBool"), CPF_Transient, true, TEXT("Transient bool -> CPF_Transient"));
		CheckFlag(TEXT("ConfigBool"), CPF_Config, true, TEXT("Config bool -> CPF_Config"));
		CheckFlag(TEXT("SaveGameBool"), CPF_SaveGame, true, TEXT("SaveGame bool -> CPF_SaveGame"));

		CheckFlag(TEXT("EditableReadOnlyBool"), CPF_Edit, true, TEXT("EditAnywhere+BlueprintReadOnly bool -> CPF_Edit"));
		CheckFlag(TEXT("EditableReadOnlyBool"), CPF_BlueprintVisible, true, TEXT("EditAnywhere+BlueprintReadOnly bool -> CPF_BlueprintVisible"));
		CheckFlag(TEXT("EditableReadOnlyBool"), CPF_BlueprintReadOnly, true, TEXT("EditAnywhere+BlueprintReadOnly bool -> CPF_BlueprintReadOnly"));

#if WITH_EDITOR
		const FProperty* InlineToggle = RequireProperty(ScriptClass, TEXT("bOtherBool"));
		ASSERT_THAT(IsNotNull(InlineToggle, TEXT("bOtherBool property should exist")));
		if (InlineToggle == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(
			InlineToggle->HasMetaData(TEXT("InlineEditConditionToggle")),
			TEXT("InlineEditConditionToggle bool meta should be present")));
		ASSERT_THAT(IsTrue(
			InlineToggle->IsA<FBoolProperty>(),
			TEXT("InlineEditConditionToggle should be attached to a bool property")));

		const FProperty* EditCondition = RequireProperty(ScriptClass, TEXT("bFeatureValue"));
		ASSERT_THAT(IsNotNull(EditCondition, TEXT("bFeatureValue property should exist")));
		if (EditCondition == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(
			FString(TEXT("bOtherBool")),
			EditCondition->GetMetaData(TEXT("EditCondition")),
			TEXT("EditCondition bool meta should round-trip")));
		ASSERT_THAT(IsTrue(
			EditCondition->IsA<FBoolProperty>(),
			TEXT("EditCondition=\"bOtherBool\" coverage target should be a bool property")));

		const FProperty* DisplayNamed = RequireProperty(ScriptClass, TEXT("bDisplayNamed"));
		ASSERT_THAT(IsNotNull(DisplayNamed, TEXT("bDisplayNamed property should exist")));
		if (DisplayNamed == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(
			FString(TEXT("Enable Feature")),
			DisplayNamed->GetMetaData(TEXT("DisplayName")),
			TEXT("DisplayName bool meta should round-trip")));
		ASSERT_THAT(IsTrue(
			DisplayNamed->IsA<FBoolProperty>(),
			TEXT("DisplayName=\"Enable Feature\" coverage target should be a bool property")));

		const FProperty* Categorized = RequireProperty(ScriptClass, TEXT("CategorizedBool"));
		ASSERT_THAT(IsNotNull(Categorized, TEXT("CategorizedBool property should exist")));
		if (Categorized == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(
			FString(TEXT("BoolCoverage")),
			Categorized->GetMetaData(TEXT("Category")),
			TEXT("Category bool meta should round-trip")));
#endif
	}
};
TEST_CLASS_WITH_FLAGS(BoolReflectedContainerCurrentContracts,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(OriginalNestedBoolPropertyRejectsAtCurrentPublicationBoundary)
    {
        CompilerStringMetadataUtils::FCurrentCompilerStringRuntime Fixture(*TestRunner);auto* Engine=Fixture.Start();
        ASSERT_THAT(IsNotNull(Engine));if(!Engine)return;FAngelscriptEngineScope Scope(*Engine);
        const int32 Before=Fixture.Runtime.CompiledOwner->GetPublishedModuleCount();
        const FString Source=ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageBoolNestedArrayActor : AActor
			{
				UPROPERTY()
				TArray<TArray<bool>> Matrix;
			}
			)AS"));
        CompilerStringMetadataUtils::FAngelscriptCompileTraceSummary Summary;
        ASSERT_THAT(IsFalse(CompilerStringMetadataUtils::CompileModuleWithSummary(&Fixture,ECompileType::FullReload,TEXT("CurrentNestedBoolBoundary"),TEXT("CurrentNestedBoolBoundary.as"),Source,true,Summary,true)));
        ASSERT_THAT(IsTrue(Summary.bUsedPreprocessor));
        const FString Expected(TEXT("Containers cannot be nested in other containers: property Matrix in class ACoverageBoolNestedArrayActor has reflected type TArray<TArray<bool>>."));
        bool Located=false;
        for(const auto& D:Summary.Diagnostics)
        {
            if(!D.bIsError)continue;
            if(D.Row==4&&D.Column==1&&FPaths::GetCleanFilename(D.Section)==TEXT("CurrentNestedBoolBoundary.as")&&D.Message==Expected)Located=true;
            TArray<FString> Lines;D.Message.ParseIntoArrayLines(Lines);
            Located|=Lines.Contains(TEXT("(4:1) ")+Expected);
        }
        ASSERT_THAT(IsTrue(Located,TEXT("Exact original nested bool property reports the current located publication diagnostic")));
        ASSERT_THAT(IsTrue(Fixture.Runtime.CompiledOwner->IsReady()));
        ASSERT_THAT(AreEqual(Before,Fixture.Runtime.CompiledOwner->GetPublishedModuleCount()));
        const auto Rejected=Engine->GetModuleByModuleName(TEXT("CurrentNestedBoolBoundary"));
        ASSERT_THAT(IsTrue(!Rejected.IsValid()||!Rejected->ScriptModule));
        ASSERT_THAT(IsNull(Fixture.Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageBoolNestedArrayActor"))));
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
namespace OriginalBoolFunctionCoveragePrivate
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
template<>struct TIntegerProperty<bool>{using Type=FBoolProperty;};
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
using OriginalBoolPropertyCoveragePrivate::VerifyByPath;
TEST_CLASS_WITH_FLAGS(OriginalBoolFunctionCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	static bool EnsureModuleBuilt(FAutomationTestBase& Test, asIScriptModule* Module, const TCHAR* Message)
	{
		FNoDiscardAsserter Assert(Test);
		return Assert.IsNotNull(Module, Message);
	}

	static bool EnsureInvokerValid(FAutomationTestBase& Test, FASGlobalFunctionInvoker& Invoker, const TCHAR* Message)
	{
		FNoDiscardAsserter Assert(Test);
		return Assert.IsTrue(Invoker.IsValid(), Message);
	}

	static bool EnsureInvokerValid(FAutomationTestBase& Test, FFunctionInvoker& Invoker, const TCHAR* Message)
	{
		FNoDiscardAsserter Assert(Test);
		return Assert.IsTrue(Invoker.IsValid(), Message);
	}

	TEST_METHOD(FunctionParametersValue)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovBoolFunc_ParamValue", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		bool Negate(bool b)
		{
			return !b;
		}
		)AS")));
		ON_SCOPE_EXIT { if (Module) Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName())); };
		if (!EnsureModuleBuilt(*TestRunner, Module, TEXT("bool value parameter module should compile")))
		{
			return;
		}

		FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("bool Negate(bool)"));
		if (!EnsureInvokerValid(*TestRunner, Invoker, TEXT("Negate(bool) should resolve and prepare")))
		{
			return;
		}
		Invoker.AddArg(true);
		const bool Result = Invoker.CallAndReturn<bool>(false);
		ASSERT_THAT(IsFalse(Result, TEXT("bool value parameter")));
	}

	TEST_METHOD(FunctionParametersIn)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovBoolFunc_ParamIn", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		bool PassThrough(bool&in b)
		{
			return b;
		}
		)AS")));
		ON_SCOPE_EXIT { if (Module) Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName())); };
		if (!EnsureModuleBuilt(*TestRunner, Module, TEXT("bool &in parameter module should compile")))
		{
			return;
		}

		FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("bool PassThrough(bool&in)"));
		if (!EnsureInvokerValid(*TestRunner, Invoker, TEXT("PassThrough(bool&in) should resolve and prepare")))
		{
			return;
		}
		bool Value = true;
		Invoker.AddArgRef(Value);
		const bool Result = Invoker.CallAndReturn<bool>(false);
		ASSERT_THAT(IsTrue(Result, TEXT("bool &in parameter")));
	}

	TEST_METHOD(FunctionParametersOut)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovBoolFunc_ParamOut", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		void SetTrue(bool&out b)
		{
			b = true;
		}
		)AS")));
		ON_SCOPE_EXIT { if (Module) Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName())); };
		if (!EnsureModuleBuilt(*TestRunner, Module, TEXT("bool &out parameter module should compile")))
		{
			return;
		}

		FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("void SetTrue(bool&out)"));
		if (!EnsureInvokerValid(*TestRunner, Invoker, TEXT("SetTrue(bool&out) should resolve and prepare")))
		{
			return;
		}
		bool OutValue = false;
		Invoker.AddArgRef(OutValue);
		Invoker.Call();
		ASSERT_THAT(IsTrue(OutValue, TEXT("bool &out parameter")));
	}

	TEST_METHOD(FunctionParametersMultipleOut)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovBoolFunc_ParamMultipleOut", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		void SetPair(bool&out First, bool&out Second)
		{
			First = true;
			Second = false;
		}
		)AS")));
		ON_SCOPE_EXIT { if (Module) Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName())); };
		if (!EnsureModuleBuilt(*TestRunner, Module, TEXT("bool multiple &out parameter module should compile")))
		{
			return;
		}

		FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("void SetPair(bool&out, bool&out)"));
		if (!EnsureInvokerValid(*TestRunner, Invoker, TEXT("SetPair(bool&out, bool&out) should resolve and prepare")))
		{
			return;
		}
		bool First = false;
		bool Second = true;
		Invoker.AddArgRef(First);
		Invoker.AddArgRef(Second);
		Invoker.Call();
		ASSERT_THAT(IsTrue(First, TEXT("first bool &out parameter")));
		ASSERT_THAT(IsFalse(Second, TEXT("second bool &out parameter")));
	}

	TEST_METHOD(FunctionParametersInOut)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovBoolFunc_ParamInOut", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		void Toggle(bool&inout b)
		{
			b = !b;
		}
		)AS")));
		ON_SCOPE_EXIT { if (Module) Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName())); };
		if (!EnsureModuleBuilt(*TestRunner, Module, TEXT("bool &inout parameter module should compile")))
		{
			return;
		}

		FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("void Toggle(bool&inout)"));
		if (!EnsureInvokerValid(*TestRunner, Invoker, TEXT("Toggle(bool&inout) should resolve and prepare")))
		{
			return;
		}
		bool Value = true;
		Invoker.AddArgRef(Value);
		Invoker.Call();
		ASSERT_THAT(IsFalse(Value, TEXT("bool &inout parameter")));
	}

	TEST_METHOD(FunctionReturnValues)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovBoolFunc_Return", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		bool ReturnTrue()
		{
			return true;
		}

		bool ReturnFalse()
		{
			return false;
		}
		)AS")));
		ON_SCOPE_EXIT { if (Module) Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName())); };
		if (!EnsureModuleBuilt(*TestRunner, Module, TEXT("bool return module should compile")))
		{
			return;
		}

		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("bool ReturnTrue()"));
			if (!EnsureInvokerValid(*TestRunner, Invoker, TEXT("ReturnTrue should resolve and prepare")))
			{
				return;
			}
			ASSERT_THAT(IsTrue(Invoker.CallAndReturn<bool>(false), TEXT("bool true return value")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("bool ReturnFalse()"));
			if (!EnsureInvokerValid(*TestRunner, Invoker, TEXT("ReturnFalse should resolve and prepare")))
			{
				return;
			}
			ASSERT_THAT(IsFalse(Invoker.CallAndReturn<bool>(true), TEXT("bool false return value")));
		}
	}

	TEST_METHOD(FunctionDefaultParameters)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovBoolFunc_DefaultParam", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		bool EchoDefaultTrue(bool b = true)
		{
			return b;
		}

		bool EchoDefaultFalse(bool b = false)
		{
			return b;
		}

		bool CallDefaultTrue()
		{
			return EchoDefaultTrue();
		}

		bool CallDefaultFalse()
		{
			return EchoDefaultFalse();
		}
		)AS")));
		ON_SCOPE_EXIT { if (Module) Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName())); };
		if (!EnsureModuleBuilt(*TestRunner, Module, TEXT("bool default parameter module should compile")))
		{
			return;
		}

		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("bool CallDefaultTrue()"));
			if (!EnsureInvokerValid(*TestRunner, Invoker, TEXT("CallDefaultTrue should resolve and prepare")))
			{
				return;
			}
			ASSERT_THAT(IsTrue(Invoker.CallAndReturn<bool>(false), TEXT("bool default true parameter")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("bool CallDefaultFalse()"));
			if (!EnsureInvokerValid(*TestRunner, Invoker, TEXT("CallDefaultFalse should resolve and prepare")))
			{
				return;
			}
			ASSERT_THAT(IsFalse(Invoker.CallAndReturn<bool>(true), TEXT("bool default false parameter")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("bool EchoDefaultTrue(bool)"));
			if (!EnsureInvokerValid(*TestRunner, Invoker, TEXT("EchoDefaultTrue(bool) should resolve and prepare")))
			{
				return;
			}
			Invoker.AddArg(false);
			ASSERT_THAT(IsFalse(Invoker.CallAndReturn<bool>(true), TEXT("explicit bool argument should override default true")));
		}
	}

	TEST_METHOD(FunctionOverloading)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		asIScriptModule* Module = BuildModule(*TestRunner, Fixture, "ASCovBoolFunc_Overload", ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
		int Pick(bool b)
		{
			return b ? 10 : 20;
		}

		int Pick(int Value)
		{
			return Value + 100;
		}

		int CallBoolOverload()
		{
			return Pick(true);
		}

		int CallIntOverload()
		{
			return Pick(5);
		}
		)AS")));
		ON_SCOPE_EXIT { if (Module) Engine.DiscardModule(UTF8_TO_TCHAR(Module->GetName())); };
		if (!EnsureModuleBuilt(*TestRunner, Module, TEXT("bool overload module should compile")))
		{
			return;
		}

		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("int CallBoolOverload()"));
			if (!EnsureInvokerValid(*TestRunner, Invoker, TEXT("CallBoolOverload should resolve and prepare")))
			{
				return;
			}
			ASSERT_THAT(AreEqual(10, Invoker.CallAndReturn<int32>(INDEX_NONE), TEXT("bool overload should resolve bool signature")));
		}
		{
			FASGlobalFunctionInvoker Invoker(*TestRunner, Engine, *Module, TEXT("int CallIntOverload()"));
			if (!EnsureInvokerValid(*TestRunner, Invoker, TEXT("CallIntOverload should resolve and prepare")))
			{
				return;
			}
			ASSERT_THAT(AreEqual(105, Invoker.CallAndReturn<int32>(INDEX_NONE), TEXT("int overload should resolve int signature")));
		}
	}

	TEST_METHOD(UFunctionParametersAndReturn)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageBoolFunction_UFUNCTION"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageBoolFunctionUFUNCTION.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageBoolFunctionActor : AActor
			{
				UPROPERTY()
				bool LastInput = false;

				UPROPERTY()
				bool LastOutput = false;

				UFUNCTION()
				bool EchoBool(bool b)
				{
					LastInput = b;
					return b;
				}

				UFUNCTION()
				bool ToggleBool(bool b)
				{
					LastInput = b;
					LastOutput = !b;
					return LastOutput;
				}
			}
			)AS")),
			TEXT("ACoverageBoolFunctionActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Bool-function UFUNCTION actor class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Bool-function UFUNCTION actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		{
			FFunctionInvoker Invoker(*TestRunner, Actor, TEXT("EchoBool"));
			if (!EnsureInvokerValid(*TestRunner, Invoker, TEXT("EchoBool should resolve and prepare")))
			{
				return;
			}
			Invoker.AddParam<bool>(true);
			const bool Result = Invoker.CallAndReturn<bool>(false);
			ASSERT_THAT(IsTrue(Result, TEXT("UFUNCTION bool parameter and true return")));
			ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("LastInput"), true, TEXT("UFUNCTION should receive true bool parameter"))));
		}

		{
			FFunctionInvoker Invoker(*TestRunner, Actor, TEXT("ToggleBool"));
			if (!EnsureInvokerValid(*TestRunner, Invoker, TEXT("ToggleBool should resolve and prepare")))
			{
				return;
			}
			Invoker.AddParam<bool>(true);
			const bool Result = Invoker.CallAndReturn<bool>(true);
			ASSERT_THAT(IsFalse(Result, TEXT("UFUNCTION bool parameter and false return")));
			ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("LastOutput"), false, TEXT("UFUNCTION should return toggled bool value"))));
		}
	}
};
}
#endif
