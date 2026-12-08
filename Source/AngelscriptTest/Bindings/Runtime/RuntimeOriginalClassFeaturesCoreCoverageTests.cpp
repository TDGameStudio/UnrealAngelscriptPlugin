#include "CQTest.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "RuntimeTestPropertyPaths.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"
#include "UObject/UnrealType.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace OriginalClassFeaturesCoreCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
using AngelscriptTestPropertyPaths::VerifyByPath;
template<typename P,typename T>
static bool VerifyByPath(FAutomationTestBase& Test,const UObject* Object,FStringView Path,const T& Expected,const TCHAR* Label)
{
    const FString OwnedPath(Path);
    return AngelscriptTestPropertyPaths::VerifyByPath<P,T>(Test,Object,*OwnedPath,Expected,Label);
}
static bool GetObjectByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,UObject*& OutValue)
{
    OutValue=nullptr;const FProperty* Field=nullptr;const void* Value=nullptr;const FString OwnedPath(Path);
    if(!Test.TestNotNull(TEXT("Original object path has a native object"),Object)
        ||!Test.TestTrue(TEXT("Resolve actual original object property path"),AngelscriptTestPropertyPaths::ResolvePropertyPath(Object,*OwnedPath,Field,Value)))return false;
    const auto* Property=CastField<FObjectPropertyBase>(Field);
    if(!Test.TestNotNull(TEXT("Original object path resolves a native object property"),Property))return false;
    OutValue=Property->GetObjectPropertyValue(Value);return true;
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
TEST_CLASS_WITH_FLAGS(OriginalClassFeaturesCoreCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	static bool ExpectBoolByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, bool Expected, const TCHAR* Message)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(VerifyByPath<FBoolProperty, bool>(Test, Object, Path, Expected, Message), Message);
	}

	static bool ExpectIntByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, int32 Expected, const TCHAR* Message)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(VerifyByPath<FIntProperty, int32>(Test, Object, Path, Expected, Message), Message);
	}

	static bool ExpectObjectByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, UObject*& OutValue, const TCHAR* Message)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(GetObjectByPath(Test, Object, Path, OutValue), Message);
	}

	static UClass* FindGeneratedClassChecked(FAutomationTestBase& Test, FAngelscriptEngine& Engine, FName ClassName)
	{
		UClass* GeneratedClass = FindGeneratedClass(&Engine, ClassName);
		FNoDiscardAsserter LocalAssert(Test);
		const bool bFoundGeneratedClass = LocalAssert.IsNotNull(
			GeneratedClass,
			*FString::Printf(TEXT("Generated class '%s' should exist"), *ClassName.ToString()));
		if (!bFoundGeneratedClass)
		{
			return nullptr;
		}
		return GeneratedClass;
	}

public:
	TEST_METHOD(UClassSpecifiersAndMetadata)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFeatures_UClassSpecifiers"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFeaturesUClassSpecifiers.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS(DefaultToInstanced, EditInlineNew, HideDropdown, Config=Game, DefaultConfig, ClassGroup="Coverage", HideCategories="Rendering", ComponentWrapperClass, meta=(DisplayName="Coverage Specifier Object", ShortTooltip="Short coverage tooltip", ToolTip="Full coverage tooltip", IsBlueprintBase="true", ChildCanTick, IgnoreCategoryKeywordsInSubclasses))
			class UCoverageSpecifierObject : UObject
			{
				UPROPERTY(Config)
				int ConfigValue = 7;
			}
			)AS")),
			TEXT("UCoverageSpecifierObject"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UCLASS specifier object should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ScriptClass->HasAnyClassFlags(CLASS_DefaultToInstanced), TEXT("DefaultToInstanced should set CLASS_DefaultToInstanced")));
		ASSERT_THAT(IsTrue(ScriptClass->HasAnyClassFlags(CLASS_EditInlineNew), TEXT("EditInlineNew should set CLASS_EditInlineNew")));
		ASSERT_THAT(IsTrue(ScriptClass->HasAnyClassFlags(CLASS_HideDropDown), TEXT("HideDropdown should set CLASS_HideDropDown")));
		ASSERT_THAT(IsTrue(ScriptClass->HasAnyClassFlags(CLASS_Config), TEXT("Config=Game should set CLASS_Config")));
		ASSERT_THAT(IsTrue(ScriptClass->HasAnyClassFlags(CLASS_DefaultConfig), TEXT("DefaultConfig should set CLASS_DefaultConfig for config classes")));
		ASSERT_THAT(AreEqual(FName(TEXT("Game")), ScriptClass->ClassConfigName, TEXT("Config=Game should set ClassConfigName")));

		FProperty* ConfigProperty = ScriptClass->FindPropertyByName(TEXT("ConfigValue"));
		ASSERT_THAT(IsNotNull(ConfigProperty, TEXT("Config UPROPERTY should be generated")));
		if (ConfigProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ConfigProperty->HasAnyPropertyFlags(CPF_Config), TEXT("UPROPERTY(Config) should set CPF_Config")));

		ASSERT_THAT(AreEqual(FString(TEXT("Coverage")), ScriptClass->GetMetaData(TEXT("ClassGroupNames")), TEXT("ClassGroup should emit ClassGroupNames metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("Rendering")), ScriptClass->GetMetaData(TEXT("HideCategories")), TEXT("HideCategories should emit metadata")));
		ASSERT_THAT(IsTrue(ScriptClass->HasMetaData(TEXT("ComponentWrapperClass")), TEXT("ComponentWrapperClass should emit metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("Coverage Specifier Object")), ScriptClass->GetMetaData(TEXT("DisplayName")), TEXT("DisplayName metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Short coverage tooltip")), ScriptClass->GetMetaData(TEXT("ShortTooltip")), TEXT("ShortTooltip metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Full coverage tooltip")), ScriptClass->GetMetaData(TEXT("ToolTip")), TEXT("ToolTip metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("true")), ScriptClass->GetMetaData(TEXT("IsBlueprintBase")), TEXT("IsBlueprintBase metadata should round-trip")));
		ASSERT_THAT(IsTrue(ScriptClass->HasMetaData(TEXT("ChildCanTick")), TEXT("ChildCanTick metadata should exist")));
		ASSERT_THAT(IsTrue(ScriptClass->HasMetaData(TEXT("IgnoreCategoryKeywordsInSubclasses")), TEXT("IgnoreCategoryKeywordsInSubclasses metadata should exist")));
	}

	TEST_METHOD(UClassSpecifierCombinations)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFeatures_UClassSpecifierCombinations"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFeaturesUClassSpecifierCombinations.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS(Blueprintable, Abstract)
			class ACoverageAbstractBlueprintableActor : AActor
			{
			}

			UCLASS(NotBlueprintable, BlueprintType)
			class UCoverageVariableOnlyObject : UObject
			{
			}

			UCLASS(HideCategories="Rendering")
			class UCoverageHiddenCategoryBaseObject : UObject
			{
			}

			UCLASS(HideCategories="Rendering", meta=(ShowCategories="Rendering"))
			class UCoverageShownCategoryDerivedObject : UCoverageHiddenCategoryBaseObject
			{
			}

			UCLASS()
			class ACoverageSpecifierCombinationHarnessActor : AActor
			{
			}
			)AS")),
			TEXT("ACoverageSpecifierCombinationHarnessActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UCLASS specifier combination harness should compile")));

		UClass* AbstractClass = FindGeneratedClassChecked(*TestRunner, Engine, TEXT("ACoverageAbstractBlueprintableActor"));
		UClass* VariableOnlyClass = FindGeneratedClassChecked(*TestRunner, Engine, TEXT("UCoverageVariableOnlyObject"));
		UClass* HiddenBaseClass = FindGeneratedClassChecked(*TestRunner, Engine, TEXT("UCoverageHiddenCategoryBaseObject"));
		UClass* ShownDerivedClass = FindGeneratedClassChecked(*TestRunner, Engine, TEXT("UCoverageShownCategoryDerivedObject"));
		ASSERT_THAT(IsNotNull(AbstractClass, TEXT("Abstract Blueprintable class should be generated")));
		ASSERT_THAT(IsNotNull(VariableOnlyClass, TEXT("NotBlueprintable BlueprintType class should be generated")));
		ASSERT_THAT(IsNotNull(HiddenBaseClass, TEXT("HideCategories base class should be generated")));
		ASSERT_THAT(IsNotNull(ShownDerivedClass, TEXT("ShowCategories derived class should be generated")));
		if (AbstractClass == nullptr || VariableOnlyClass == nullptr || HiddenBaseClass == nullptr || ShownDerivedClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(AbstractClass->HasAnyClassFlags(CLASS_Abstract), TEXT("Blueprintable + Abstract should set CLASS_Abstract")));
		ASSERT_THAT(AreEqual(FString(TEXT("true")), AbstractClass->GetMetaData(TEXT("IsBlueprintBase")), TEXT("Blueprintable + Abstract should remain a Blueprint base")));
		ASSERT_THAT(AreEqual(FString(TEXT("true")), VariableOnlyClass->GetMetaData(TEXT("BlueprintType")), TEXT("NotBlueprintable + BlueprintType should keep BlueprintType metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("false")), VariableOnlyClass->GetMetaData(TEXT("IsBlueprintBase")), TEXT("NotBlueprintable + BlueprintType should not be a Blueprint base")));
		ASSERT_THAT(AreEqual(FString(TEXT("Rendering")), HiddenBaseClass->GetMetaData(TEXT("HideCategories")), TEXT("HideCategories base metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Rendering")), ShownDerivedClass->GetMetaData(TEXT("ShowCategories")), TEXT("ShowCategories override metadata should round-trip")));
	}

#if 0 // Whole historical zero-initializer contract retained under the selected unified Runtime order.
	TEST_METHOD(InheritanceChain)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFeatures_Inheritance"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFeaturesInheritance.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageClassFeaturesInheritanceBase : AActor
			{
				UPROPERTY()
				int BaseValue = 1;

				UPROPERTY()
				int CallChain = 0;

				void RunChain()
				{
					CallChain = CallChain * 10 + 1;
				}
			}

			UCLASS()
			class ACoverageClassFeaturesInheritanceMid : ACoverageClassFeaturesInheritanceBase
			{
				UPROPERTY()
				int MidValue = 2;

				void RunChain()
				{
					Super::RunChain();
					CallChain = CallChain * 10 + 2;
				}
			}

			UCLASS()
			class ACoverageClassFeaturesInheritanceDerived : ACoverageClassFeaturesInheritanceMid
			{
				UPROPERTY()
				int DerivedValue = 3;

				void RunChain()
				{
					Super::RunChain();
					CallChain = CallChain * 10 + 3;
				}

				UFUNCTION()
				void ExecuteChain()
				{
					RunChain();
				}
			}

			UCLASS()
			class ACoverageClassFeaturesInheritanceDeep : ACoverageClassFeaturesInheritanceDerived
			{
				UPROPERTY()
				int DeepValue = 4;

				void RunChain()
				{
					Super::RunChain();
					CallChain = CallChain * 10 + 4;
				}

				UFUNCTION()
				void ExecuteDeepChain()
				{
					RunChain();
				}
			}
			)AS")),
			TEXT("ACoverageClassFeaturesInheritanceDeep"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Deep inheritance class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UClass* BaseClass = FindGeneratedClass(&Engine, TEXT("ACoverageClassFeaturesInheritanceBase"));
		UClass* MidClass = FindGeneratedClass(&Engine, TEXT("ACoverageClassFeaturesInheritanceMid"));
		UClass* DerivedClass = FindGeneratedClass(&Engine, TEXT("ACoverageClassFeaturesInheritanceDerived"));

		ASSERT_THAT(IsNotNull(BaseClass, TEXT("Base class should compile")));
		ASSERT_THAT(IsNotNull(MidClass, TEXT("Mid class should compile")));
		ASSERT_THAT(IsNotNull(DerivedClass, TEXT("Derived class should compile")));
		if (BaseClass == nullptr || MidClass == nullptr || DerivedClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(MidClass->IsChildOf(BaseClass), TEXT("Mid should inherit from Base")));
		ASSERT_THAT(IsTrue(DerivedClass->IsChildOf(MidClass), TEXT("Derived should inherit from Mid")));
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(DerivedClass), TEXT("Deep should inherit from Derived")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Deep inheritance actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FFunctionInvoker ChainInvoker(*TestRunner, Actor, TEXT("ExecuteDeepChain"));
		ASSERT_THAT(IsTrue(ChainInvoker.IsValid(), TEXT("ExecuteDeepChain should be invokable through reflection")));
		if (!ChainInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ChainInvoker.Call(), TEXT("ExecuteDeepChain should run the inherited super-call chain")));

		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Actor, TEXT("CallChain"), 1234, TEXT("Super calls should follow inheritance chain"))));
		// Current boundary: inherited property declarations remain reflected, but inline
		// initializers from intermediate script classes do not populate the deep instance.
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Actor, TEXT("BaseValue"), 1, TEXT("base initializer should remain visible on the deep instance"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Actor, TEXT("MidValue"), 0, TEXT("mid initializer remains a documented deep-inheritance boundary"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Actor, TEXT("DerivedValue"), 0, TEXT("derived initializer remains a documented deep-inheritance boundary"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Actor, TEXT("DeepValue"), 0, TEXT("deep initializer remains a documented deep-inheritance boundary"))));
	}
#endif

	TEST_METHOD(ClassCasting)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFeatures_Casting"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFeaturesCasting.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACastBase : AActor
			{
				UPROPERTY()
				int BaseValue = 100;
			}

			UCLASS()
			class ACastDerived : ACastBase
			{
				UPROPERTY()
				int DerivedValue = 200;
			}

			UCLASS()
			class ACastTester : AActor
			{
				UPROPERTY()
				int UpcastSuccess = 0;

				UPROPERTY()
				int DowncastSuccess = 0;

				UPROPERTY()
				int InvalidCastFailed = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Create derived instance
					ACastDerived Derived = Cast<ACastDerived>(SpawnActor(ACastDerived::StaticClass()));
					if (Derived != nullptr)
					{
						Derived.DerivedValue = 300;

						// Upcast (implicit)
						ACastBase Base = Derived;
						if (Base != nullptr && Base.BaseValue == 100)
						{
							UpcastSuccess = 1;
						}

						// Downcast (explicit)
						ACastDerived DownCasted = Cast<ACastDerived>(Base);
						if (DownCasted != nullptr && DownCasted.DerivedValue == 300)
						{
							DowncastSuccess = 1;
						}

						// Invalid cast should fail
						ACastTester InvalidCast = Cast<ACastTester>(Base);
						if (InvalidCast == nullptr)
						{
							InvalidCastFailed = 1;
						}
					}
				}
			}
			)AS")),
			TEXT("ACastTester"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Casting test class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Cast tester actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("UpcastSuccess"), 1, TEXT("Upcast should succeed"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("DowncastSuccess"), 1, TEXT("Downcast should succeed"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("InvalidCastFailed"), 1, TEXT("Invalid cast should return nullptr"))));
	}

	TEST_METHOD(CompositionReferences)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFeatures_CompositionReferences"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFeaturesCompositionReferences.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UCoverageMemberObject : UObject
			{
				UPROPERTY()
				int Value = 31;
			}

			UCLASS()
			class UCoverageMemberComponent : UActorComponent
			{
				UPROPERTY()
				int ComponentValue = 41;
			}

			UCLASS()
			class ACoverageCompositionReferenceActor : AActor
			{
				UPROPERTY()
				UCoverageMemberObject MemberObject;

				UPROPERTY()
				AActor OtherActor;

				UPROPERTY(DefaultComponent)
				UCoverageMemberComponent MemberComponent;

				UPROPERTY()
				TSubclassOf<AActor> ActorClass;

				UPROPERTY()
				bool MemberObjectAssigned = false;

				UPROPERTY()
				bool ActorReferenceAssigned = false;

				UPROPERTY()
				bool ComponentReferenceAssigned = false;

				UPROPERTY()
				bool SubclassAssigned = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					MemberObject = Cast<UCoverageMemberObject>(NewObject(this, UCoverageMemberObject::StaticClass()));
					OtherActor = this;
					ActorClass = ACoverageCompositionReferenceActor::StaticClass();

					MemberObjectAssigned = MemberObject != nullptr && MemberObject.Value == 31;
					ActorReferenceAssigned = OtherActor == this;
					ComponentReferenceAssigned = MemberComponent != nullptr && MemberComponent.ComponentValue == 41;
					SubclassAssigned = ActorClass.Get() == ACoverageCompositionReferenceActor::StaticClass();
				}
			}
			)AS")),
			TEXT("ACoverageCompositionReferenceActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Composition reference actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Composition reference actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		UObject* MemberObject = nullptr;
		UObject* MemberComponent = nullptr;
		ASSERT_THAT(IsTrue(ExpectObjectByPath(*TestRunner, Actor, TEXT("MemberObject"), MemberObject, TEXT("MemberObject reference should be readable"))));
		ASSERT_THAT(IsTrue(ExpectObjectByPath(*TestRunner, Actor, TEXT("MemberComponent"), MemberComponent, TEXT("MemberComponent reference should be readable"))));
		ASSERT_THAT(IsNotNull(MemberObject, TEXT("Member object should be assigned at runtime")));
		ASSERT_THAT(IsNotNull(MemberComponent, TEXT("Member component should be assigned at construction")));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("MemberObjectAssigned"), true, TEXT("UObject member reference should be assignable"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("ActorReferenceAssigned"), true, TEXT("Actor member reference should be assignable"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("ComponentReferenceAssigned"), true, TEXT("Component member reference should be assignable"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("SubclassAssigned"), true, TEXT("TSubclassOf member reference should be assignable"))));
	}
};
TEST_CLASS_WITH_FLAGS(ClassFeaturesCurrentConstructionContracts,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	static bool ExpectBoolByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, bool Expected, const TCHAR* Message)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(VerifyByPath<FBoolProperty, bool>(Test, Object, Path, Expected, Message), Message);
	}

	static bool ExpectIntByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, int32 Expected, const TCHAR* Message)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(VerifyByPath<FIntProperty, int32>(Test, Object, Path, Expected, Message), Message);
	}

	static bool ExpectObjectByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, UObject*& OutValue, const TCHAR* Message)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(GetObjectByPath(Test, Object, Path, OutValue), Message);
	}

	static UClass* FindGeneratedClassChecked(FAutomationTestBase& Test, FAngelscriptEngine& Engine, FName ClassName)
	{
		UClass* GeneratedClass = FindGeneratedClass(&Engine, ClassName);
		FNoDiscardAsserter LocalAssert(Test);
		const bool bFoundGeneratedClass = LocalAssert.IsNotNull(
			GeneratedClass,
			*FString::Printf(TEXT("Generated class '%s' should exist"), *ClassName.ToString()));
		if (!bFoundGeneratedClass)
		{
			return nullptr;
		}
		return GeneratedClass;
	}

public:
	TEST_METHOD(FourLevelInitializersCDOAndInstancesMatchUnifiedOrder)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFeatures_Inheritance"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFeaturesInheritance.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageClassFeaturesInheritanceBase : AActor
			{
				UPROPERTY()
				int BaseValue = 1;

				UPROPERTY()
				int CallChain = 0;

				void RunChain()
				{
					CallChain = CallChain * 10 + 1;
				}
			}

			UCLASS()
			class ACoverageClassFeaturesInheritanceMid : ACoverageClassFeaturesInheritanceBase
			{
				UPROPERTY()
				int MidValue = 2;

				void RunChain()
				{
					Super::RunChain();
					CallChain = CallChain * 10 + 2;
				}
			}

			UCLASS()
			class ACoverageClassFeaturesInheritanceDerived : ACoverageClassFeaturesInheritanceMid
			{
				UPROPERTY()
				int DerivedValue = 3;

				void RunChain()
				{
					Super::RunChain();
					CallChain = CallChain * 10 + 3;
				}

				UFUNCTION()
				void ExecuteChain()
				{
					RunChain();
				}
			}

			UCLASS()
			class ACoverageClassFeaturesInheritanceDeep : ACoverageClassFeaturesInheritanceDerived
			{
				UPROPERTY()
				int DeepValue = 4;

				void RunChain()
				{
					Super::RunChain();
					CallChain = CallChain * 10 + 4;
				}

				UFUNCTION()
				void ExecuteDeepChain()
				{
					RunChain();
				}
			}
			)AS")),
			TEXT("ACoverageClassFeaturesInheritanceDeep"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Deep inheritance class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UClass* BaseClass = FindGeneratedClass(&Engine, TEXT("ACoverageClassFeaturesInheritanceBase"));
		UClass* MidClass = FindGeneratedClass(&Engine, TEXT("ACoverageClassFeaturesInheritanceMid"));
		UClass* DerivedClass = FindGeneratedClass(&Engine, TEXT("ACoverageClassFeaturesInheritanceDerived"));

		ASSERT_THAT(IsNotNull(BaseClass, TEXT("Base class should compile")));
		ASSERT_THAT(IsNotNull(MidClass, TEXT("Mid class should compile")));
		ASSERT_THAT(IsNotNull(DerivedClass, TEXT("Derived class should compile")));
		if (BaseClass == nullptr || MidClass == nullptr || DerivedClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(MidClass->IsChildOf(BaseClass), TEXT("Mid should inherit from Base")));
		ASSERT_THAT(IsTrue(DerivedClass->IsChildOf(MidClass), TEXT("Derived should inherit from Mid")));
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(DerivedClass), TEXT("Deep should inherit from Derived")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Deep inheritance actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FFunctionInvoker ChainInvoker(*TestRunner, Actor, TEXT("ExecuteDeepChain"));
		ASSERT_THAT(IsTrue(ChainInvoker.IsValid(), TEXT("ExecuteDeepChain should be invokable through reflection")));
		if (!ChainInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ChainInvoker.Call(), TEXT("ExecuteDeepChain should run the inherited super-call chain")));

		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Actor, TEXT("CallChain"), 1234, TEXT("Super calls should follow inheritance chain"))));
		// Current unified order applies each script level after native property initialization.
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Actor, TEXT("BaseValue"), 1, TEXT("base initializer should remain visible on the deep instance"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Actor, TEXT("MidValue"), 2, TEXT("Current mid initializer applies through the unified construction order"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Actor, TEXT("DerivedValue"), 3, TEXT("Current derived initializer applies through the unified construction order"))));
		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Actor, TEXT("DeepValue"), 4, TEXT("Current deep initializer applies through the unified construction order"))));
        AActor* CDO=Cast<AActor>(ScriptClass->GetDefaultObject());
        ASSERT_THAT(IsNotNull(CDO));if(!CDO)return;
        ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner,CDO,TEXT("BaseValue"),1,TEXT("Current base CDO value"))));
        ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner,CDO,TEXT("MidValue"),2,TEXT("Current mid CDO value"))));
        ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner,CDO,TEXT("DerivedValue"),3,TEXT("Current derived CDO value"))));
        ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner,CDO,TEXT("DeepValue"),4,TEXT("Current deep CDO value"))));
        auto* MidProperty=FindFProperty<FIntProperty>(ScriptClass,TEXT("MidValue"));
        ASSERT_THAT(IsNotNull(MidProperty));if(!MidProperty)return;
        MidProperty->SetPropertyValue_InContainer(Actor,99);
        AActor* Other=SpawnScriptActor(*TestRunner,Spawner,ScriptClass);
        ASSERT_THAT(IsNotNull(Other));if(!Other)return;
        ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner,Other,TEXT("BaseValue"),1,TEXT("Fresh instance base initializer"))));
        ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner,Other,TEXT("MidValue"),2,TEXT("Fresh instance mid initializer"))));
        ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner,Other,TEXT("DerivedValue"),3,TEXT("Fresh instance derived initializer"))));
        ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner,Other,TEXT("DeepValue"),4,TEXT("Fresh instance deep initializer"))));
        ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner,Actor,TEXT("MidValue"),99,TEXT("Existing instance retains its mutation"))));
        ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner,CDO,TEXT("MidValue"),2,TEXT("Instance mutation preserves the CDO"))));
        FFunctionInvoker OtherChain(*TestRunner,Other,TEXT("ExecuteDeepChain"));
        ASSERT_THAT(IsTrue(OtherChain.IsValid()));ASSERT_THAT(IsTrue(OtherChain.Call()));
        ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner,Other,TEXT("CallChain"),1234,TEXT("Fresh instance executes the actual four-level Super chain"))));

	}
};

}
#endif

#include "CQTest.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "RuntimeTestPropertyPaths.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/UnrealType.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace OriginalClassDefaultComponentCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
using AngelscriptTestPropertyPaths::VerifyByPath;
template<typename P,typename T>
static bool VerifyByPath(FAutomationTestBase& Test,const UObject* Object,FStringView Path,const T& Expected,const TCHAR* Label)
{
    const FString OwnedPath(Path);
    return AngelscriptTestPropertyPaths::VerifyByPath<P,T>(Test,Object,*OwnedPath,Expected,Label);
}
static bool GetObjectByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,UObject*& OutValue)
{
    OutValue=nullptr;const FProperty* Field=nullptr;const void* Value=nullptr;const FString OwnedPath(Path);
    if(!Test.TestNotNull(TEXT("Original object path has a native object"),Object)
        ||!Test.TestTrue(TEXT("Resolve actual original object property path"),AngelscriptTestPropertyPaths::ResolvePropertyPath(Object,*OwnedPath,Field,Value)))return false;
    const auto* Property=CastField<FObjectPropertyBase>(Field);
    if(!Test.TestNotNull(TEXT("Original object path resolves a native object property"),Property))return false;
    OutValue=Property->GetObjectPropertyValue(Value);return true;
}
template<typename P,typename T>
static bool GetByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,T& OutValue)
{
    const FProperty* Field=nullptr;const void* Value=nullptr;const FString OwnedPath(Path);
    if(!Test.TestNotNull(TEXT("Original scalar path has a native object"),Object)
        ||!Test.TestTrue(TEXT("Resolve actual original scalar property path"),AngelscriptTestPropertyPaths::ResolvePropertyPath(Object,*OwnedPath,Field,Value)))return false;
    const auto* Property=CastField<P>(Field);
    if(!Test.TestNotNull(TEXT("Original scalar path matches reflected property type"),Property))return false;
    OutValue=Property->GetPropertyValue(Value);return true;
}
template<typename T>
static bool GetStructByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,T& OutValue)
{
    const FProperty* Field=nullptr;const void* Value=nullptr;const FString OwnedPath(Path);
    if(!Test.TestNotNull(TEXT("Original struct path has a native object"),Object)
        ||!Test.TestTrue(TEXT("Resolve actual original struct property path"),AngelscriptTestPropertyPaths::ResolvePropertyPath(Object,*OwnedPath,Field,Value)))return false;
    const auto* Property=AngelscriptBoundValueTest::FindTypedBoundProperty<T>(Field);
    if(!Test.TestNotNull(TEXT("Original struct path matches native struct type"),Property))return false;
    Property->CopyCompleteValue(&OutValue,Value);return true;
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
TEST_CLASS_WITH_FLAGS(OriginalClassDefaultComponentCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	static bool ExpectBoolByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, bool Expected, const TCHAR* Message)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(VerifyByPath<FBoolProperty, bool>(Test, Object, Path, Expected, Message), Message);
	}

	static bool ExpectIntByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, int32 Expected, const TCHAR* Message)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(VerifyByPath<FIntProperty, int32>(Test, Object, Path, Expected, Message), Message);
	}

	static bool ExpectObjectByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, UObject*& OutValue, const TCHAR* Message)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(GetObjectByPath(Test, Object, Path, OutValue), Message);
	}

	static UClass* FindGeneratedClassChecked(FAutomationTestBase& Test, FAngelscriptEngine& Engine, FName ClassName)
	{
		UClass* GeneratedClass = FindGeneratedClass(&Engine, ClassName);
		FNoDiscardAsserter LocalAssert(Test);
		const bool bFoundGeneratedClass = LocalAssert.IsNotNull(
			GeneratedClass,
			*FString::Printf(TEXT("Generated class '%s' should exist"), *ClassName.ToString()));
		if (!bFoundGeneratedClass)
		{
			return nullptr;
		}
		return GeneratedClass;
	}

public:
#if 0 // Whole historical CDO boundary retained under the selected unified Runtime order.
	TEST_METHOD(DefaultKeywordOverride)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFeatures_DefaultOverride"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFeaturesDefaultOverride.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageClassFeaturesSingleDefaultActor : AActor
			{
				UPROPERTY()
				int Health = 100;

				UPROPERTY()
				float Speed = 500.0f;

				UPROPERTY()
				FString Name = "Base";

				ACoverageClassFeaturesSingleDefaultActor()
				{
					Health = 200;
					Speed = 600.0f;
					Name = "Single";
				}
			}

			UCLASS()
			class ACoverageClassFeaturesInheritedDefaultBaseActor : AActor
			{
				UPROPERTY()
				int InheritedHealth = 100;
			}

			UCLASS()
			class ACoverageClassFeaturesInheritedDefaultLeafActor : ACoverageClassFeaturesInheritedDefaultBaseActor
			{
				ACoverageClassFeaturesInheritedDefaultLeafActor()
				{
					InheritedHealth = 300;
				}

				UPROPERTY()
				int Armor = 50;
			}
			)AS")),
			TEXT("ACoverageClassFeaturesSingleDefaultActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Single class with default overrides should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* DefaultCDO = Cast<AActor>(ScriptClass->GetDefaultObject());
		ASSERT_THAT(IsNotNull(DefaultCDO, TEXT("Single default actor CDO should be available")));
		if (DefaultCDO == nullptr)
		{
			return;
		}

		FIntProperty* HealthProperty = FindFProperty<FIntProperty>(ScriptClass, TEXT("Health"));
		FDoubleProperty* SpeedProperty = FindFProperty<FDoubleProperty>(ScriptClass, TEXT("Speed"));
		FStrProperty* NameProperty = FindFProperty<FStrProperty>(ScriptClass, TEXT("Name"));
		ASSERT_THAT(IsNotNull(HealthProperty, TEXT("Health property should remain reflected")));
		ASSERT_THAT(IsNotNull(SpeedProperty, TEXT("Speed property should remain reflected")));
		ASSERT_THAT(IsNotNull(NameProperty, TEXT("Name property should remain reflected")));
		if (HealthProperty == nullptr || SpeedProperty == nullptr || NameProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(200, HealthProperty->GetPropertyValue_InContainer(DefaultCDO), TEXT("single-class default should override Health initializer")));
		ASSERT_THAT(IsNear(600.0, SpeedProperty->GetPropertyValue_InContainer(DefaultCDO), 0.001, TEXT("single-class default should override Speed initializer")));
		ASSERT_THAT(AreEqual(FString(TEXT("Single")), NameProperty->GetPropertyValue_InContainer(DefaultCDO), TEXT("single-class default should override Name initializer")));

		UClass* LeafClass = FindGeneratedClass(&Engine, TEXT("ACoverageClassFeaturesInheritedDefaultLeafActor"));
		ASSERT_THAT(IsNotNull(LeafClass, TEXT("Inherited default leaf class should compile")));
		if (LeafClass == nullptr)
		{
			return;
		}

		AActor* LeafCDO = Cast<AActor>(LeafClass->GetDefaultObject());
		ASSERT_THAT(IsNotNull(LeafCDO, TEXT("Inherited default leaf CDO should be available")));
		if (LeafCDO == nullptr)
		{
			return;
		}

		FIntProperty* InheritedHealthProperty = FindFProperty<FIntProperty>(LeafClass, TEXT("InheritedHealth"));
		FIntProperty* ArmorProperty = FindFProperty<FIntProperty>(LeafClass, TEXT("Armor"));
		ASSERT_THAT(IsNotNull(InheritedHealthProperty, TEXT("InheritedHealth property should remain reflected on the leaf class")));
		ASSERT_THAT(IsNotNull(ArmorProperty, TEXT("leaf Armor property should remain reflected")));
		if (InheritedHealthProperty == nullptr || ArmorProperty == nullptr)
		{
			return;
		}

		// Current boundary: leaf default statements targeting inherited properties compile and reflect,
		// but do not yet update the inherited property value on the leaf CDO.
		ASSERT_THAT(AreEqual(100, InheritedHealthProperty->GetPropertyValue_InContainer(LeafCDO), TEXT("inherited property default override remains a documented CDO boundary")));
	}
#endif

	TEST_METHOD(DefaultKeywordMethods)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFeatures_DefaultMethods"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFeaturesDefaultMethods.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageClassFeaturesDefaultMethodActor : AActor
			{
				UPROPERTY(Replicated)
				int ReplicatedValue = 1;

				ACoverageClassFeaturesDefaultMethodActor()
				{
					SetReplicates(true);
					SetReplicateMovement(true);
				}
			}
			)AS")),
			TEXT("ACoverageClassFeaturesDefaultMethodActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Default method class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FProperty* ReplicatedValueProperty = FindFProperty<FProperty>(ScriptClass, TEXT("ReplicatedValue"));
		ASSERT_THAT(IsNotNull(ReplicatedValueProperty, TEXT("ReplicatedValue property should remain reflected")));
		ASSERT_THAT(IsTrue(ReplicatedValueProperty != nullptr && ReplicatedValueProperty->HasAnyPropertyFlags(CPF_Net), TEXT("ReplicatedValue should carry CPF_Net")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Default method actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(Actor->GetIsReplicated(), TEXT("default SetReplicates(true) should take effect on spawned actors")));
		ASSERT_THAT(IsTrue(Actor->IsReplicatingMovement(), TEXT("default SetReplicateMovement(true) should take effect on spawned actors")));
	}

#if 0 // Whole historical CDO boundary retained under the selected unified Runtime order.
	TEST_METHOD(DefaultKeywordContainersAndComponents)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFeatures_DefaultContainersComponents"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFeaturesDefaultContainersComponents.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageClassFeaturesDefaultContainerComponentActor : AActor
			{
				UPROPERTY()
				TArray<FName> DefaultNames;

				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root)
				UStaticMeshComponent Mesh;

				ACoverageClassFeaturesDefaultContainerComponentActor()
				{
					Tags.Add(FName("Base"));
					Tags.Add(FName("Shared"));
					Tags.Add(FName("Leaf"));
					DefaultNames.Add(FName("Base"));
					DefaultNames.Add(FName("Shared"));
					DefaultNames.Add(FName("Leaf"));
					Mesh.SetCastShadow(false);
					Mesh.SetRelativeLocation(FVector(12.0f, 34.0f, 56.0f));
					Mesh.SetVisibility(false);
				}

				UPROPERTY()
				int NameCount = 0;

				UPROPERTY()
				bool HasBaseName = false;

				UPROPERTY()
				bool HasDerivedName = false;

				UPROPERTY()
				bool MeshCastShadow = true;

				UPROPERTY()
				bool MeshVisible = true;

				UPROPERTY()
				FVector MeshRelativeLocation;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					NameCount = Tags.Num();
					HasBaseName = Tags.Contains(FName("Base"));
					HasDerivedName = Tags.Contains(FName("Leaf"));
					MeshVisible = Mesh.IsVisible();
					MeshRelativeLocation = Mesh.RelativeLocation;
				}
			}
			)AS")),
			TEXT("ACoverageClassFeaturesDefaultContainerComponentActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Default container/component class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* DefaultActor = Cast<AActor>(ScriptClass->GetDefaultObject());
		ASSERT_THAT(IsNotNull(DefaultActor, TEXT("Default container/component CDO should be available")));
		if (DefaultActor == nullptr)
		{
			return;
		}

		FArrayProperty* DefaultNamesProperty = FindFProperty<FArrayProperty>(ScriptClass, TEXT("DefaultNames"));
		ASSERT_THAT(IsNotNull(DefaultNamesProperty, TEXT("DefaultNames array property should remain reflected")));
		if (DefaultNamesProperty == nullptr)
		{
			return;
		}
		FScriptArrayHelper DefaultNamesHelper(DefaultNamesProperty, DefaultNamesProperty->ContainerPtrToValuePtr<void>(DefaultActor));
		// Current boundary: default method calls into custom TArray properties compile and reflect,
		// but do not populate the custom array CDO in this actor/component fixture.
		ASSERT_THAT(AreEqual(0, DefaultNamesHelper.Num(), TEXT("custom TArray default additions remain a documented CDO boundary")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Default container/component actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Actor, TEXT("NameCount"), 3, TEXT("custom TArray default additions should be visible at runtime"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("HasBaseName"), true, TEXT("custom TArray base default entry should be present at runtime"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("HasDerivedName"), true, TEXT("custom TArray leaf default entry should be present at runtime"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("MeshVisible"), false, TEXT("default component method should configure visibility"))));

		UObject* MeshObject = nullptr;
		ASSERT_THAT(IsTrue(ExpectObjectByPath(*TestRunner, Actor, TEXT("Mesh"), MeshObject, TEXT("default mesh component should be readable"))));
		UStaticMeshComponent* MeshComponent = Cast<UStaticMeshComponent>(MeshObject);
		ASSERT_THAT(IsNotNull(MeshComponent, TEXT("default Mesh property should be a UStaticMeshComponent")));
		if (MeshComponent == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsFalse(MeshComponent->CastShadow, TEXT("default component method should configure CastShadow")));

		FVector MeshRelativeLocation;
		ASSERT_THAT(IsTrue(GetStructByPath<FVector>(*TestRunner, Actor, TEXT("MeshRelativeLocation"), MeshRelativeLocation), TEXT("Mesh relative location should be readable")));
		ASSERT_THAT(IsTrue(MeshRelativeLocation.Equals(FVector(12.0f, 34.0f, 56.0f), 0.01f), TEXT("default component relative location should persist")));
	}
#endif

	TEST_METHOD(AbstractClass)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFeatures_Abstract"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFeaturesAbstract.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS(Abstract, Blueprintable)
			class ACoverageClassFeaturesAbstractGameplayBase : AActor
			{
				UPROPERTY()
				int BaseHealth = 100;

				UPROPERTY()
				int BaseArmor = 50;

				UFUNCTION()
				int GetBaseHealth()
				{
					return BaseHealth;
				}
			}

			UCLASS()
			class ACoverageClassFeaturesConcreteGameplayActor : ACoverageClassFeaturesAbstractGameplayBase
			{
				UPROPERTY()
				int Shield = 25;

				UPROPERTY()
				int DamageApplied = 0;

				UFUNCTION()
				void ApplyShieldDamage(int Damage)
				{
					if (Shield > 0)
					{
						Shield -= Damage;
					}
					DamageApplied = Damage;
				}
			}
			)AS")),
			TEXT("ACoverageClassFeaturesAbstractGameplayBase"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Abstract base class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ScriptClass->HasAnyClassFlags(CLASS_Abstract), TEXT("Class should be marked as abstract")));

		// Concrete class should be instantiable
		UClass* ConcreteClass = FindGeneratedClass(&Engine, TEXT("ACoverageClassFeaturesConcreteGameplayActor"));
		ASSERT_THAT(IsNotNull(ConcreteClass, TEXT("Concrete class should compile")));
		if (ConcreteClass == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsFalse(ConcreteClass->HasAnyClassFlags(CLASS_Abstract), TEXT("Concrete class should not be abstract")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* ConcreteActor = SpawnScriptActor(*TestRunner, Spawner, ConcreteClass);
		ASSERT_THAT(IsNotNull(ConcreteActor, TEXT("Concrete actor should spawn")));
		if (ConcreteActor == nullptr)
		{
			return;
		}

		FIntProperty* ShieldProperty = FindFProperty<FIntProperty>(ConcreteClass, TEXT("Shield"));
		FIntProperty* DamageAppliedProperty = FindFProperty<FIntProperty>(ConcreteClass, TEXT("DamageApplied"));
		ASSERT_THAT(IsNotNull(ShieldProperty, TEXT("Shield property should remain reflected")));
		ASSERT_THAT(IsNotNull(DamageAppliedProperty, TEXT("DamageApplied property should remain reflected")));
		if (ShieldProperty == nullptr || DamageAppliedProperty == nullptr)
		{
			return;
		}

		ShieldProperty->SetPropertyValue_InContainer(ConcreteActor, 25);
		DamageAppliedProperty->SetPropertyValue_InContainer(ConcreteActor, 0);

		FFunctionInvoker DamageInvoker(*TestRunner, ConcreteActor, TEXT("ApplyShieldDamage"));
		ASSERT_THAT(IsTrue(DamageInvoker.IsValid(), TEXT("ApplyShieldDamage should be invokable through reflection")));
		if (!DamageInvoker.IsValid())
		{
			return;
		}
		DamageInvoker.AddParam<int32>(10);
		ASSERT_THAT(IsTrue(DamageInvoker.Call(), TEXT("ApplyShieldDamage should execute through reflection")));

		ASSERT_THAT(AreEqual(15, ShieldProperty->GetPropertyValue_InContainer(ConcreteActor), TEXT("Shield should be reduced by damage")));
		ASSERT_THAT(AreEqual(10, DamageAppliedProperty->GetPropertyValue_InContainer(ConcreteActor), TEXT("Damage should be applied")));
	}

	TEST_METHOD(ComponentDeclaration)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFeatures_Components"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFeaturesComponents.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class AComponentActor : AActor
			{
				// Root component
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				// Attached to root
				UPROPERTY(DefaultComponent, Attach=Root)
				USceneComponent ChildComponent;

				// Static mesh component
				UPROPERTY(DefaultComponent, Attach=Root)
				UStaticMeshComponent MeshComponent;

				UPROPERTY()
				int ComponentCount = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Count initialized components
					if (Root != nullptr)
						ComponentCount++;
					if (ChildComponent != nullptr)
						ComponentCount++;
					if (MeshComponent != nullptr)
						ComponentCount++;

					// Verify attachment
					if (ChildComponent != nullptr && ChildComponent.GetAttachParent() == Root)
						ComponentCount += 10;
					if (MeshComponent != nullptr && MeshComponent.GetAttachParent() == Root)
						ComponentCount += 10;
				}
			}
			)AS")),
			TEXT("AComponentActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Component declaration class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Component actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);
		// Should be 3 components + 20 for attachments = 23
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ComponentCount"), 23, TEXT("All components should be created and attached"))));
	}

	TEST_METHOD(ComponentSpecifierMetadata)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFeatures_ComponentSpecifierMetadata"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFeaturesComponentSpecifierMetadata.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class AComponentSpecifierMetadataActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root, AttachSocket="CoverageSocket", ShowOnActor, EditAnywhere, BlueprintReadOnly)
				USceneComponent Child;

				UPROPERTY()
				bool ChildAttachedToRoot = false;

				UPROPERTY()
				FName ChildAttachSocket;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					ChildAttachedToRoot = Child.GetAttachParent() == Root;
					ChildAttachSocket = Child.GetAttachSocketName();
				}
			}
			)AS")),
			TEXT("AComponentSpecifierMetadataActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Component specifier metadata actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FProperty* ChildProperty = ScriptClass->FindPropertyByName(TEXT("Child"));
		ASSERT_THAT(IsNotNull(ChildProperty, TEXT("Default component property should be generated")));
		if (ChildProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ChildProperty->HasAnyPropertyFlags(CPF_Edit), TEXT("DefaultComponent + ShowOnActor/EditAnywhere should be editable")));
		ASSERT_THAT(IsTrue(ChildProperty->HasAnyPropertyFlags(CPF_BlueprintVisible), TEXT("BlueprintReadOnly default component should be Blueprint visible")));
		ASSERT_THAT(IsTrue(ChildProperty->HasAnyPropertyFlags(CPF_BlueprintReadOnly), TEXT("BlueprintReadOnly default component should set CPF_BlueprintReadOnly")));
		ASSERT_THAT(IsTrue(ChildProperty->HasAnyPropertyFlags(CPF_InstancedReference | CPF_ExportObject), TEXT("DefaultComponent should be instanced/exported")));
		ASSERT_THAT(AreEqual(FString(TEXT("CoverageSocket")), ChildProperty->GetMetaData(TEXT("AttachSocket")), TEXT("AttachSocket metadata should round-trip")));
		ASSERT_THAT(IsTrue(ChildProperty->HasMetaData(TEXT("EditInline")), TEXT("ShowOnActor should add EditInline metadata")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Component specifier metadata actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("ChildAttachedToRoot"), true, TEXT("Attach specifier should attach child to root"))));

		FName ChildAttachSocket = NAME_None;
		ASSERT_THAT(IsTrue(GetByPath<FNameProperty, FName>(*TestRunner, Actor, TEXT("ChildAttachSocket"), ChildAttachSocket), TEXT("ChildAttachSocket should be readable")));
		ASSERT_THAT(AreEqual(FName(TEXT("CoverageSocket")), ChildAttachSocket, TEXT("AttachSocket should persist to runtime attachment")));
	}

	TEST_METHOD(ComponentTypes)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFeatures_ComponentTypes"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFeaturesComponentTypes.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UCoverageComponentTypesLogicComponent : UActorComponent
			{
			}

			UCLASS()
			class AComponentTypesActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent SceneRoot;

				UPROPERTY(DefaultComponent, Attach=SceneRoot)
				UStaticMeshComponent StaticMesh;

				UPROPERTY(DefaultComponent, Attach=SceneRoot)
				USceneComponent ChildScene;

				UPROPERTY(DefaultComponent)
				UCoverageComponentTypesLogicComponent ActorComp;

				UPROPERTY()
				int ComponentTypeCount = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					if (SceneRoot != nullptr)
						ComponentTypeCount++;
					if (StaticMesh != nullptr)
						ComponentTypeCount++;
					if (ChildScene != nullptr)
						ComponentTypeCount++;
					if (ActorComp != nullptr)
						ComponentTypeCount++;
				}
			}
			)AS")),
			TEXT("AComponentTypesActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Component types class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Component types actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ComponentTypeCount"), 4, TEXT("All component types should be created"))));
	}
};
TEST_CLASS_WITH_FLAGS(ClassDefaultCurrentConstructionContracts,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	static bool ExpectBoolByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, bool Expected, const TCHAR* Message)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(VerifyByPath<FBoolProperty, bool>(Test, Object, Path, Expected, Message), Message);
	}

	static bool ExpectIntByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, int32 Expected, const TCHAR* Message)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(VerifyByPath<FIntProperty, int32>(Test, Object, Path, Expected, Message), Message);
	}

	static bool ExpectObjectByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, UObject*& OutValue, const TCHAR* Message)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(GetObjectByPath(Test, Object, Path, OutValue), Message);
	}

	static UClass* FindGeneratedClassChecked(FAutomationTestBase& Test, FAngelscriptEngine& Engine, FName ClassName)
	{
		UClass* GeneratedClass = FindGeneratedClass(&Engine, ClassName);
		FNoDiscardAsserter LocalAssert(Test);
		const bool bFoundGeneratedClass = LocalAssert.IsNotNull(
			GeneratedClass,
			*FString::Printf(TEXT("Generated class '%s' should exist"), *ClassName.ToString()));
		if (!bFoundGeneratedClass)
		{
			return nullptr;
		}
		return GeneratedClass;
	}

public:
	TEST_METHOD(InheritedDefaultsApplyToCDOAndFreshInstances)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFeatures_DefaultOverride"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFeaturesDefaultOverride.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageClassFeaturesSingleDefaultActor : AActor
			{
				UPROPERTY()
				int Health = 100;

				UPROPERTY()
				float Speed = 500.0f;

				UPROPERTY()
				FString Name = "Base";

				ACoverageClassFeaturesSingleDefaultActor()
				{
					Health = 200;
					Speed = 600.0f;
					Name = "Single";
				}
			}

			UCLASS()
			class ACoverageClassFeaturesInheritedDefaultBaseActor : AActor
			{
				UPROPERTY()
				int InheritedHealth = 100;
			}

			UCLASS()
			class ACoverageClassFeaturesInheritedDefaultLeafActor : ACoverageClassFeaturesInheritedDefaultBaseActor
			{
				ACoverageClassFeaturesInheritedDefaultLeafActor()
				{
					InheritedHealth = 300;
				}

				UPROPERTY()
				int Armor = 50;
			}
			)AS")),
			TEXT("ACoverageClassFeaturesSingleDefaultActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Single class with default overrides should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* DefaultCDO = Cast<AActor>(ScriptClass->GetDefaultObject());
		ASSERT_THAT(IsNotNull(DefaultCDO, TEXT("Single default actor CDO should be available")));
		if (DefaultCDO == nullptr)
		{
			return;
		}

		FIntProperty* HealthProperty = FindFProperty<FIntProperty>(ScriptClass, TEXT("Health"));
		FDoubleProperty* SpeedProperty = FindFProperty<FDoubleProperty>(ScriptClass, TEXT("Speed"));
		FStrProperty* NameProperty = FindFProperty<FStrProperty>(ScriptClass, TEXT("Name"));
		ASSERT_THAT(IsNotNull(HealthProperty, TEXT("Health property should remain reflected")));
		ASSERT_THAT(IsNotNull(SpeedProperty, TEXT("Speed property should remain reflected")));
		ASSERT_THAT(IsNotNull(NameProperty, TEXT("Name property should remain reflected")));
		if (HealthProperty == nullptr || SpeedProperty == nullptr || NameProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(200, HealthProperty->GetPropertyValue_InContainer(DefaultCDO), TEXT("single-class default should override Health initializer")));
		ASSERT_THAT(IsNear(600.0, SpeedProperty->GetPropertyValue_InContainer(DefaultCDO), 0.001, TEXT("single-class default should override Speed initializer")));
		ASSERT_THAT(AreEqual(FString(TEXT("Single")), NameProperty->GetPropertyValue_InContainer(DefaultCDO), TEXT("single-class default should override Name initializer")));

		UClass* LeafClass = FindGeneratedClass(&Engine, TEXT("ACoverageClassFeaturesInheritedDefaultLeafActor"));
		ASSERT_THAT(IsNotNull(LeafClass, TEXT("Inherited default leaf class should compile")));
		if (LeafClass == nullptr)
		{
			return;
		}

		AActor* LeafCDO = Cast<AActor>(LeafClass->GetDefaultObject());
		ASSERT_THAT(IsNotNull(LeafCDO, TEXT("Inherited default leaf CDO should be available")));
		if (LeafCDO == nullptr)
		{
			return;
		}

		FIntProperty* InheritedHealthProperty = FindFProperty<FIntProperty>(LeafClass, TEXT("InheritedHealth"));
		FIntProperty* ArmorProperty = FindFProperty<FIntProperty>(LeafClass, TEXT("Armor"));
		ASSERT_THAT(IsNotNull(InheritedHealthProperty, TEXT("InheritedHealth property should remain reflected on the leaf class")));
		ASSERT_THAT(IsNotNull(ArmorProperty, TEXT("leaf Armor property should remain reflected")));
		if (InheritedHealthProperty == nullptr || ArmorProperty == nullptr)
		{
			return;
		}

		// Current unified construction applies the inherited-property default to CDO and instances.
		ASSERT_THAT(AreEqual(300, InheritedHealthProperty->GetPropertyValue_InContainer(LeafCDO), TEXT("Current inherited default applies to the leaf CDO")));
        ASSERT_THAT(AreEqual(50,ArmorProperty->GetPropertyValue_InContainer(LeafCDO),TEXT("Current leaf CDO initializer")));
        FActorTestSpawner Spawner;Spawner.InitializeGameSubsystems();
        AActor* Single=SpawnScriptActor(*TestRunner,Spawner,ScriptClass);
        AActor* Leaf=SpawnScriptActor(*TestRunner,Spawner,LeafClass);
        ASSERT_THAT(IsNotNull(Single));ASSERT_THAT(IsNotNull(Leaf));if(!Single||!Leaf)return;
        ASSERT_THAT(AreEqual(200,HealthProperty->GetPropertyValue_InContainer(Single)));
        ASSERT_THAT(IsNear(600.0,SpeedProperty->GetPropertyValue_InContainer(Single),0.001));
        ASSERT_THAT(AreEqual(FString(TEXT("Single")),NameProperty->GetPropertyValue_InContainer(Single)));
        ASSERT_THAT(AreEqual(300,InheritedHealthProperty->GetPropertyValue_InContainer(Leaf)));
        ASSERT_THAT(AreEqual(50,ArmorProperty->GetPropertyValue_InContainer(Leaf)));
        InheritedHealthProperty->SetPropertyValue_InContainer(Leaf,999);
        AActor* Other=SpawnScriptActor(*TestRunner,Spawner,LeafClass);
        ASSERT_THAT(IsNotNull(Other));if(!Other)return;
        ASSERT_THAT(AreEqual(300,InheritedHealthProperty->GetPropertyValue_InContainer(Other)));
        ASSERT_THAT(AreEqual(300,InheritedHealthProperty->GetPropertyValue_InContainer(LeafCDO)));
        ASSERT_THAT(AreEqual(999,InheritedHealthProperty->GetPropertyValue_InContainer(Leaf)));

	}

	TEST_METHOD(ContainersAndComponentsApplyOnceAndRemainInstanceLocal)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFeatures_DefaultContainersComponents"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFeaturesDefaultContainersComponents.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageClassFeaturesDefaultContainerComponentActor : AActor
			{
				UPROPERTY()
				TArray<FName> DefaultNames;

				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root)
				UStaticMeshComponent Mesh;

				ACoverageClassFeaturesDefaultContainerComponentActor()
				{
					Tags.Add(FName("Base"));
					Tags.Add(FName("Shared"));
					Tags.Add(FName("Leaf"));
					DefaultNames.Add(FName("Base"));
					DefaultNames.Add(FName("Shared"));
					DefaultNames.Add(FName("Leaf"));
					Mesh.SetCastShadow(false);
					Mesh.SetRelativeLocation(FVector(12.0f, 34.0f, 56.0f));
					Mesh.SetVisibility(false);
				}

				UPROPERTY()
				int NameCount = 0;

				UPROPERTY()
				bool HasBaseName = false;

				UPROPERTY()
				bool HasDerivedName = false;

				UPROPERTY()
				bool MeshCastShadow = true;

				UPROPERTY()
				bool MeshVisible = true;

				UPROPERTY()
				FVector MeshRelativeLocation;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					NameCount = Tags.Num();
					HasBaseName = Tags.Contains(FName("Base"));
					HasDerivedName = Tags.Contains(FName("Leaf"));
					MeshVisible = Mesh.IsVisible();
					MeshRelativeLocation = Mesh.RelativeLocation;
				}
			}
			)AS")),
			TEXT("ACoverageClassFeaturesDefaultContainerComponentActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Default container/component class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* DefaultActor = Cast<AActor>(ScriptClass->GetDefaultObject());
		ASSERT_THAT(IsNotNull(DefaultActor, TEXT("Default container/component CDO should be available")));
		if (DefaultActor == nullptr)
		{
			return;
		}

		FArrayProperty* DefaultNamesProperty = FindFProperty<FArrayProperty>(ScriptClass, TEXT("DefaultNames"));
		ASSERT_THAT(IsNotNull(DefaultNamesProperty, TEXT("DefaultNames array property should remain reflected")));
		if (DefaultNamesProperty == nullptr)
		{
			return;
		}
		FScriptArrayHelper DefaultNamesHelper(DefaultNamesProperty, DefaultNamesProperty->ContainerPtrToValuePtr<void>(DefaultActor));
		// Current unified construction applies authored array defaults to CDO and instances.
		ASSERT_THAT(AreEqual(3, DefaultNamesHelper.Num(), TEXT("Current CDO contains all authored array defaults")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Default container/component actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		ASSERT_THAT(IsTrue(ExpectIntByPath(*TestRunner, Actor, TEXT("NameCount"), 3, TEXT("custom TArray default additions should be visible at runtime"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("HasBaseName"), true, TEXT("custom TArray base default entry should be present at runtime"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("HasDerivedName"), true, TEXT("custom TArray leaf default entry should be present at runtime"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("MeshVisible"), false, TEXT("default component method should configure visibility"))));

		UObject* MeshObject = nullptr;
		ASSERT_THAT(IsTrue(ExpectObjectByPath(*TestRunner, Actor, TEXT("Mesh"), MeshObject, TEXT("default mesh component should be readable"))));
		UStaticMeshComponent* MeshComponent = Cast<UStaticMeshComponent>(MeshObject);
		ASSERT_THAT(IsNotNull(MeshComponent, TEXT("default Mesh property should be a UStaticMeshComponent")));
		if (MeshComponent == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsFalse(MeshComponent->CastShadow, TEXT("default component method should configure CastShadow")));

		FVector MeshRelativeLocation;
		ASSERT_THAT(IsTrue(GetStructByPath<FVector>(*TestRunner, Actor, TEXT("MeshRelativeLocation"), MeshRelativeLocation), TEXT("Mesh relative location should be readable")));
		ASSERT_THAT(IsTrue(MeshRelativeLocation.Equals(FVector(12.0f, 34.0f, 56.0f), 0.01f), TEXT("default component relative location should persist")));
        auto* NameElement=CastField<FNameProperty>(DefaultNamesProperty->Inner);
        ASSERT_THAT(IsNotNull(NameElement));if(!NameElement)return;
        const FName ExpectedNames[]={TEXT("Base"),TEXT("Shared"),TEXT("Leaf")};
        for(int32 Index=0;Index<3;++Index)
            ASSERT_THAT(AreEqual(ExpectedNames[Index],NameElement->GetPropertyValue(DefaultNamesHelper.GetRawPtr(Index))));
        ASSERT_THAT(AreEqual(3,DefaultActor->Tags.Num()));
        FScriptArrayHelper InstanceNames(DefaultNamesProperty,DefaultNamesProperty->ContainerPtrToValuePtr<void>(Actor));
        ASSERT_THAT(AreEqual(3,InstanceNames.Num()));
        for(int32 Index=0;Index<3;++Index)
            ASSERT_THAT(AreEqual(ExpectedNames[Index],NameElement->GetPropertyValue(InstanceNames.GetRawPtr(Index))));
        UObject* CDOMeshObject=nullptr;
        ASSERT_THAT(IsTrue(ExpectObjectByPath(*TestRunner,DefaultActor,TEXT("Mesh"),CDOMeshObject,TEXT("Current CDO mesh exists"))));
        auto* CDOMesh=Cast<UStaticMeshComponent>(CDOMeshObject);ASSERT_THAT(IsNotNull(CDOMesh));if(!CDOMesh)return;
        ASSERT_THAT(IsTrue(CDOMesh!=MeshComponent));
        ASSERT_THAT(IsFalse(CDOMesh->IsVisible()));ASSERT_THAT(IsFalse(CDOMesh->CastShadow));
        ASSERT_THAT(IsTrue(CDOMesh->GetRelativeLocation().Equals(FVector(12,34,56),0.01)));
        const int32 Added=InstanceNames.AddValue();NameElement->SetPropertyValue(InstanceNames.GetRawPtr(Added),FName(TEXT("InstanceOnly")));
        Actor->Tags.Add(TEXT("InstanceOnly"));MeshComponent->SetVisibility(true);MeshComponent->SetRelativeLocation(FVector(9,8,7));
        AActor* Other=SpawnScriptActor(*TestRunner,Spawner,ScriptClass);
        ASSERT_THAT(IsNotNull(Other));if(!Other)return;
        BeginPlayActor(Engine,*Other);
        FScriptArrayHelper OtherNames(DefaultNamesProperty,DefaultNamesProperty->ContainerPtrToValuePtr<void>(Other));
        ASSERT_THAT(AreEqual(3,OtherNames.Num()));ASSERT_THAT(AreEqual(3,DefaultNamesHelper.Num()));
        ASSERT_THAT(AreEqual(3,Other->Tags.Num()));ASSERT_THAT(AreEqual(3,DefaultActor->Tags.Num()));
        ASSERT_THAT(AreEqual(4,InstanceNames.Num()));ASSERT_THAT(AreEqual(4,Actor->Tags.Num()));
        UObject* OtherMeshObject=nullptr;
        ASSERT_THAT(IsTrue(ExpectObjectByPath(*TestRunner,Other,TEXT("Mesh"),OtherMeshObject,TEXT("Fresh instance mesh exists"))));
        auto* OtherMesh=Cast<UStaticMeshComponent>(OtherMeshObject);ASSERT_THAT(IsNotNull(OtherMesh));if(!OtherMesh)return;
        ASSERT_THAT(IsTrue(OtherMesh!=CDOMesh&&OtherMesh!=MeshComponent));
        ASSERT_THAT(IsFalse(OtherMesh->IsVisible()));ASSERT_THAT(IsFalse(OtherMesh->CastShadow));
        ASSERT_THAT(IsTrue(OtherMesh->GetRelativeLocation().Equals(FVector(12,34,56),0.01)));
        ASSERT_THAT(IsFalse(CDOMesh->IsVisible()));ASSERT_THAT(IsTrue(MeshComponent->IsVisible()));

	}
};

}
#endif

#include "CQTest.h"
#include "RuntimeCompilerStringMetadataUtils.h"
#include "StartAngelscriptHeaders.h"
#include "as_objecttype.h"
#include "EndAngelscriptHeaders.h"
#include "Core/AngelscriptType.h"
#include "RuntimeReloadNativeInterfaceTestTypes.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "RuntimeTestPropertyPaths.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"
#include "UObject/UnrealType.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace OriginalClassAccessInterfaceCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
using AngelscriptTestPropertyPaths::VerifyByPath;
template<typename P,typename T>
static bool VerifyByPath(FAutomationTestBase& Test,const UObject* Object,FStringView Path,const T& Expected,const TCHAR* Label)
{
    const FString OwnedPath(Path);
    return AngelscriptTestPropertyPaths::VerifyByPath<P,T>(Test,Object,*OwnedPath,Expected,Label);
}
static bool GetObjectByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,UObject*& OutValue)
{
    OutValue=nullptr;const FProperty* Field=nullptr;const void* Value=nullptr;const FString OwnedPath(Path);
    if(!Test.TestNotNull(TEXT("Original object path has a native object"),Object)
        ||!Test.TestTrue(TEXT("Resolve actual original object property path"),AngelscriptTestPropertyPaths::ResolvePropertyPath(Object,*OwnedPath,Field,Value)))return false;
    const auto* Property=CastField<FObjectPropertyBase>(Field);
    if(!Test.TestNotNull(TEXT("Original object path resolves a native object property"),Property))return false;
    OutValue=Property->GetObjectPropertyValue(Value);return true;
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
namespace AngelscriptNativeInterfaceTestHelpers
{
static void EnsureNativeInterfaceBound(FAutomationTestBase& Test,FAngelscriptEngine& Engine,UClass* InterfaceClass)
{
    if(!Test.TestNotNull(TEXT("Original native interface has its retained UE declaration"),InterfaceClass))return;
    Test.TestTrue(TEXT("Original native declaration retains native interface flags"),InterfaceClass->HasAnyClassFlags(CLASS_Interface|CLASS_Native));
    const FString Name=FAngelscriptType::GetBoundClassName(InterfaceClass);
    auto* Type=Engine.GetScriptEngine()->GetTypeInfoByName(TCHAR_TO_UTF8(*Name));
    if(!Test.TestNotNull(TEXT("Frozen current Host already contains the original native interface"),Type))return;
    for(const char* Method:{"GetNativeValue","SetNativeMarker","AdjustNativeValue"})
        Test.TestNotNull(TEXT("Frozen original interface method exists without per-engine binding replay"),Type->GetMethodByName(Method));
}
}
TEST_CLASS_WITH_FLAGS(OriginalClassAccessInterfaceCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	static bool ExpectBoolByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, bool Expected, const TCHAR* Message)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(VerifyByPath<FBoolProperty, bool>(Test, Object, Path, Expected, Message), Message);
	}

	static bool ExpectIntByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, int32 Expected, const TCHAR* Message)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(VerifyByPath<FIntProperty, int32>(Test, Object, Path, Expected, Message), Message);
	}

	static bool ExpectObjectByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, UObject*& OutValue, const TCHAR* Message)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(GetObjectByPath(Test, Object, Path, OutValue), Message);
	}

	static UClass* FindGeneratedClassChecked(FAutomationTestBase& Test, FAngelscriptEngine& Engine, FName ClassName)
	{
		UClass* GeneratedClass = FindGeneratedClass(&Engine, ClassName);
		FNoDiscardAsserter LocalAssert(Test);
		const bool bFoundGeneratedClass = LocalAssert.IsNotNull(
			GeneratedClass,
			*FString::Printf(TEXT("Generated class '%s' should exist"), *ClassName.ToString()));
		if (!bFoundGeneratedClass)
		{
			return nullptr;
		}
		return GeneratedClass;
	}

	static bool ExpectCompileBoundaryRejected(
		FAutomationTestBase& Test,
		FAngelscriptEngine& Engine,
		const TCHAR* ModuleName,
		const FString& Source,
		const TCHAR* Label,
		TArrayView<const FString> ExpectedDiagnostics)
	{
		return CompileAndExpectFailure(
			Test,
			Engine,
			ModuleName,
			Source,
			Label,
			ExpectedDiagnostics);
	}

public:
#if 0 // Whole old access/interface negative contract retained; current behavior is verified independently.
	TEST_METHOD(AccessModifiers)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFeatures_AccessModifiers"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFeaturesAccessModifiers.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class AAccessModifierBase : AActor
			{
				private int PrivateValue = 100;

				protected int ProtectedValue = 200;

				int PublicValue = 300;

				UPROPERTY()
				int TestResult = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Test access within same class
					PrivateValue = 111;
					ProtectedValue = 222;
					PublicValue = 333;

					if (PrivateValue == 111 && ProtectedValue == 222 && PublicValue == 333)
					{
						TestResult = 1;
					}
				}
			}

			UCLASS()
			class AAccessModifierDerived : AAccessModifierBase
			{
				UPROPERTY()
				int DerivedTestResult = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Super::BeginPlay();

					// Derived class can access protected members
					ProtectedValue = 444;

					// Derived class can access default-public members
					PublicValue = 555;

					if (ProtectedValue == 444 && PublicValue == 555)
					{
						DerivedTestResult = 1;
					}
				}
			}
			)AS")),
			TEXT("AAccessModifierBase"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Access modifier base class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Access modifier actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("TestResult"), 1, TEXT("Base class should access all modifiers"))));

		// Test derived class access
		UClass* DerivedClass = FindGeneratedClass(&Engine, TEXT("AAccessModifierDerived"));
		ASSERT_THAT(IsNotNull(DerivedClass, TEXT("Derived class should compile")));
		if (DerivedClass == nullptr)
		{
			return;
		}

		AActor* DerivedActor = SpawnScriptActor(*TestRunner, Spawner, DerivedClass);
		ASSERT_THAT(IsNotNull(DerivedActor, TEXT("Derived actor should spawn")));
		if (DerivedActor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *DerivedActor);
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, DerivedActor, TEXT("DerivedTestResult"), 1, TEXT("Derived class should access protected and public"))));

		TArray<FString> PublicKeywordDiagnostics;
		PublicKeywordDiagnostics.Add(TEXT("Expected method or property"));
		PublicKeywordDiagnostics.Add(TEXT("Instead found identifier 'public'"));

		const FString PublicKeywordSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class AAccessModifierPublicKeywordBoundary : AActor
			{
				public int UnsupportedPublicKeyword = 1;
			}
			)AS"));

		ASSERT_THAT(IsTrue(ExpectCompileBoundaryRejected(
			*TestRunner,
			Engine,
			TEXT("ASCoverageFeatures_AccessModifiers_PublicKeywordBoundary"),
			PublicKeywordSource,
			TEXT("public member keyword remains an unsupported AngelScript UCLASS boundary"),
			MakeArrayView(PublicKeywordDiagnostics))));
	}
#endif

#if 0 // Whole old access/interface negative contract retained; current behavior is verified independently.
	TEST_METHOD(InterfaceImplementation)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		TArray<FString> ScriptInterfaceDiagnostics;
		ScriptInterfaceDiagnostics.Add(TEXT("Virtual property syntax has been removed"));

		const FString ScriptInterfaceSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			interface IClassFeaturesScriptInterface
			{
				void Interact();
			}
			)AS"));

		ASSERT_THAT(IsTrue(ExpectCompileBoundaryRejected(
			*TestRunner,
			Engine,
			TEXT("ASCoverageFeatures_ScriptInterfaceBoundary"),
			ScriptInterfaceSource,
			TEXT("script-level interface declarations remain unsupported in this fork"),
			MakeArrayView(ScriptInterfaceDiagnostics))));

		AngelscriptNativeInterfaceTestHelpers::EnsureNativeInterfaceBound(*TestRunner,Engine,UAngelscriptNativeParentInterface::StaticClass());

		static const FName ModuleName(TEXT("ASCoverageFeatures_Interface"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFeaturesInterface.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ANativeInterfaceFeatureActor : AActor, UAngelscriptNativeParentInterface
			{
				UPROPERTY()
				int NativeValue = 100;

				UPROPERTY()
				FName NativeMarker = NAME_None;

				UPROPERTY()
				int AdjustedValue = 0;

				UPROPERTY()
				bool InterfaceCastWorked = false;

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
					UObject Self = this;
					UAngelscriptNativeParentInterface InterfaceRef = Cast<UAngelscriptNativeParentInterface>(Self);
					if (InterfaceRef != nullptr)
					{
						InterfaceCastWorked = true;
						NativeValue = InterfaceRef.GetNativeValue();
						InterfaceRef.SetNativeMarker(FName("FromClassFeatures"));

						int Value = 5;
						InterfaceRef.AdjustNativeValue(7, Value);
						AdjustedValue = Value;
					}
				}
			}
			)AS")),
			TEXT("ANativeInterfaceFeatureActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Native interface class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Native interface actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("InterfaceCastWorked"), true, TEXT("Native interface cast should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("NativeValue"), 100, TEXT("Native interface getter should dispatch"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FNameProperty, FName>(*TestRunner, Actor, TEXT("NativeMarker"), FName(TEXT("FromClassFeatures")), TEXT("Native interface setter should dispatch"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("AdjustedValue"), 12, TEXT("Native interface ref parameter should dispatch"))));
	}
#endif
};
TEST_CLASS_WITH_FLAGS(ClassAccessInterfaceCurrentContracts,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	static bool ExpectBoolByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, bool Expected, const TCHAR* Message)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(VerifyByPath<FBoolProperty, bool>(Test, Object, Path, Expected, Message), Message);
	}

	static bool ExpectIntByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, int32 Expected, const TCHAR* Message)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(VerifyByPath<FIntProperty, int32>(Test, Object, Path, Expected, Message), Message);
	}

	static bool ExpectObjectByPath(FAutomationTestBase& Test, UObject* Object, FStringView Path, UObject*& OutValue, const TCHAR* Message)
	{
		FNoDiscardAsserter LocalAssert(Test);
		return LocalAssert.IsTrue(GetObjectByPath(Test, Object, Path, OutValue), Message);
	}

	static UClass* FindGeneratedClassChecked(FAutomationTestBase& Test, FAngelscriptEngine& Engine, FName ClassName)
	{
		UClass* GeneratedClass = FindGeneratedClass(&Engine, ClassName);
		FNoDiscardAsserter LocalAssert(Test);
		const bool bFoundGeneratedClass = LocalAssert.IsNotNull(
			GeneratedClass,
			*FString::Printf(TEXT("Generated class '%s' should exist"), *ClassName.ToString()));
		if (!bFoundGeneratedClass)
		{
			return nullptr;
		}
		return GeneratedClass;
	}

	static bool ExpectCompileBoundaryRejected(
		FAutomationTestBase& Test,
		FAngelscriptEngine& Engine,
		const TCHAR* ModuleName,
		const FString& Source,
		const TCHAR* Label,
		TArrayView<const FString> ExpectedDiagnostics)
	{
		return CompileAndExpectFailure(
			Test,
			Engine,
			ModuleName,
			Source,
			Label,
			ExpectedDiagnostics);
	}

public:
	TEST_METHOD(PrivateProtectedAndDefaultPublicFieldsExecuteAcrossInheritance)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageFeatures_AccessModifiers"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFeaturesAccessModifiers.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class AAccessModifierBase : AActor
			{
				private int PrivateValue = 100;

				protected int ProtectedValue = 200;

				int PublicValue = 300;

				UPROPERTY()
				int TestResult = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Test access within same class
					PrivateValue = 111;
					ProtectedValue = 222;
					PublicValue = 333;

					if (PrivateValue == 111 && ProtectedValue == 222 && PublicValue == 333)
					{
						TestResult = 1;
					}
				}
			}

			UCLASS()
			class AAccessModifierDerived : AAccessModifierBase
			{
				UPROPERTY()
				int DerivedTestResult = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Super::BeginPlay();

					// Derived class can access protected members
					ProtectedValue = 444;

					// Derived class can access default-public members
					PublicValue = 555;

					if (ProtectedValue == 444 && PublicValue == 555)
					{
						DerivedTestResult = 1;
					}
				}
			}
			)AS")),
			TEXT("AAccessModifierBase"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Access modifier base class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Access modifier actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("TestResult"), 1, TEXT("Base class should access all modifiers"))));

		// Test derived class access
		UClass* DerivedClass = FindGeneratedClass(&Engine, TEXT("AAccessModifierDerived"));
		ASSERT_THAT(IsNotNull(DerivedClass, TEXT("Derived class should compile")));
		if (DerivedClass == nullptr)
		{
			return;
		}

		AActor* DerivedActor = SpawnScriptActor(*TestRunner, Spawner, DerivedClass);
		ASSERT_THAT(IsNotNull(DerivedActor, TEXT("Derived actor should spawn")));
		if (DerivedActor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *DerivedActor);
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, DerivedActor, TEXT("DerivedTestResult"), 1, TEXT("Derived class should access protected and public"))));

	}
    TEST_METHOD(PublicKeywordBoundaryReportsCurrentLocatedDiagnosticWithoutPublishing)
    {
        CompilerStringMetadataUtils::FCurrentCompilerStringRuntime Fixture(*TestRunner);auto* Engine=Fixture.Start();
        ASSERT_THAT(IsNotNull(Engine));if(!Engine)return;FAngelscriptEngineScope Scope(*Engine);
        const int32 Before=Fixture.Runtime.CompiledOwner->GetPublishedModuleCount();
        const FString Source=ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class AAccessModifierPublicKeywordBoundary : AActor
			{
				public int UnsupportedPublicKeyword = 1;
			}
			)AS"));
        CompilerStringMetadataUtils::FAngelscriptCompileTraceSummary Summary;
        ASSERT_THAT(IsFalse(CompilerStringMetadataUtils::CompileModuleWithSummary(&Fixture,ECompileType::FullReload,TEXT("CurrentPublicBoundary"),TEXT("CurrentPublicBoundary.as"),Source,true,Summary,true)));
        ASSERT_THAT(IsTrue(Summary.bUsedPreprocessor));
        ASSERT_THAT(IsTrue(Summary.Diagnostics.ContainsByPredicate([](const auto& D)
        {
            TArray<FString> Lines;D.Message.ParseIntoArrayLines(Lines);
            return D.bIsError&&D.Row==4&&D.Column==2&&FPaths::GetCleanFilename(D.Section)==TEXT("CurrentPublicBoundary.as")
                &&Lines.Num()>0&&Lines[0]==TEXT("malformed declaration");
        })));
        ASSERT_THAT(IsTrue(Fixture.Runtime.CompiledOwner->IsReady()));
        ASSERT_THAT(AreEqual(Before,Fixture.Runtime.CompiledOwner->GetPublishedModuleCount()));
        const auto Rejected=Engine->GetModuleByModuleName(TEXT("CurrentPublicBoundary"));
        ASSERT_THAT(IsTrue(!Rejected.IsValid()||!Rejected->ScriptModule));
    }

    TEST_METHOD(OriginalScriptInterfacePublishesOwnedTypeAndMethodMetadata)
    {
        CompilerStringMetadataUtils::FCurrentCompilerStringRuntime Fixture(*TestRunner);auto* Engine=Fixture.Start();
        ASSERT_THAT(IsNotNull(Engine));if(!Engine)return;FAngelscriptEngineScope Scope(*Engine);
        const FString Source=ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			interface IClassFeaturesScriptInterface
			{
				void Interact();
			}
			)AS"));
        CompilerStringMetadataUtils::FAngelscriptCompileTraceSummary Summary;
        ASSERT_THAT(IsTrue(CompilerStringMetadataUtils::CompileModuleWithSummary(&Fixture,ECompileType::FullReload,TEXT("CurrentClassScriptInterface"),TEXT("CurrentClassScriptInterface.as"),Source,true,Summary,true)));
        ASSERT_THAT(IsTrue(Summary.bUsedPreprocessor));ASSERT_THAT(AreEqual(1,Summary.CompiledModuleCount));
        auto* Module=Engine->GetScriptEngine()->GetModule("CurrentClassScriptInterface");
        ASSERT_THAT(IsNotNull(Module));if(!Module)return;
        auto* Type=Module->GetTypeInfoByName("IClassFeaturesScriptInterface");
        ASSERT_THAT(IsNotNull(Type));if(!Type)return;
        ASSERT_THAT(IsTrue((Type->GetFlags()&asOBJ_SCRIPT_OBJECT)!=0));
        ASSERT_THAT(IsTrue(static_cast<asCObjectType*>(Type)->IsInterface()));
        ASSERT_THAT(IsTrue(static_cast<asCTypeInfo*>(Type)->module==Module));
        ASSERT_THAT(AreEqual(asUINT(1),Type->GetMethodCount()));
        auto* Method=Type->GetMethodByIndex(0);ASSERT_THAT(IsNotNull(Method));if(!Method)return;
        ASSERT_THAT(AreEqual(FString(TEXT("Interact")),FString(UTF8_TO_TCHAR(Method->GetName()))));
        ASSERT_THAT(AreEqual(asTYPEID_VOID,Method->GetReturnTypeId()));ASSERT_THAT(AreEqual(asUINT(0),Method->GetParamCount()));
    }

	TEST_METHOD(NativeInterfaceWorldDispatchMatchesRetainedDeclaration)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		AngelscriptNativeInterfaceTestHelpers::EnsureNativeInterfaceBound(*TestRunner,Engine,UAngelscriptNativeParentInterface::StaticClass());

		static const FName ModuleName(TEXT("ASCoverageFeatures_Interface"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageFeaturesInterface.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ANativeInterfaceFeatureActor : AActor, UAngelscriptNativeParentInterface
			{
				UPROPERTY()
				int NativeValue = 100;

				UPROPERTY()
				FName NativeMarker = NAME_None;

				UPROPERTY()
				int AdjustedValue = 0;

				UPROPERTY()
				bool InterfaceCastWorked = false;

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
					UObject Self = this;
					UAngelscriptNativeParentInterface InterfaceRef = Cast<UAngelscriptNativeParentInterface>(Self);
					if (InterfaceRef != nullptr)
					{
						InterfaceCastWorked = true;
						NativeValue = InterfaceRef.GetNativeValue();
						InterfaceRef.SetNativeMarker(FName("FromClassFeatures"));

						int Value = 5;
						InterfaceRef.AdjustNativeValue(7, Value);
						AdjustedValue = Value;
					}
				}
			}
			)AS")),
			TEXT("ANativeInterfaceFeatureActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Native interface class should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Native interface actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, *Actor);
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("InterfaceCastWorked"), true, TEXT("Native interface cast should work"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("NativeValue"), 100, TEXT("Native interface getter should dispatch"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FNameProperty, FName>(*TestRunner, Actor, TEXT("NativeMarker"), FName(TEXT("FromClassFeatures")), TEXT("Native interface setter should dispatch"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("AdjustedValue"), 12, TEXT("Native interface ref parameter should dispatch"))));
        ASSERT_THAT(IsTrue(ScriptClass->ImplementsInterface(UAngelscriptNativeParentInterface::StaticClass())));
        ASSERT_THAT(AreEqual(100,IAngelscriptNativeParentInterface::Execute_GetNativeValue(Actor)));
        IAngelscriptNativeParentInterface::Execute_SetNativeMarker(Actor,FName(TEXT("FromNativeCaller")));
        ASSERT_THAT(IsTrue(VerifyByPath<FNameProperty,FName>(*TestRunner,Actor,TEXT("NativeMarker"),FName(TEXT("FromNativeCaller")),TEXT("Native caller reaches script setter"))));
        int32 RefValue=10;IAngelscriptNativeParentInterface::Execute_AdjustNativeValue(Actor,7,RefValue);
        ASSERT_THAT(AreEqual(17,RefValue,TEXT("Native caller writes back the actual reference parameter")));

	}
};

}
#endif
