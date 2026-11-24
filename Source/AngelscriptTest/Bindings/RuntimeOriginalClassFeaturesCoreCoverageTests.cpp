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
