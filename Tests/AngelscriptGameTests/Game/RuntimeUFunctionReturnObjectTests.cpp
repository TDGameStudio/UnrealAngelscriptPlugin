#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "UObject/StructOnScope.h"
#include "UObject/NoExportTypes.h"
#include "Templates/SubclassOf.h"
#include <type_traits>

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptUFunctionReturnObjectTests
{
    struct FUFunctionReturnObjectFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-ufunction-return-object")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write UFunction return/object script"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASUFunctionReturnObject_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing UFunction return/object Actor class"); return false; }
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASUFunctionReturnObject_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing UFunction return/object World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set UFunction return/object GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FUFunctionReturnObjectFixture()
        {
            if(!World) return;
            if(World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown) World->BeginTearingDown();
            if(Instance) AngelscriptBindTests::ShutdownHeadlessGameInstance(Instance);
            GEngine->ShutdownWorldNetDriver(World); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };

    // Own initialized UE parameter storage for both value inputs and output slots.
    struct FReflectedReturnObjectCall
    {
        FAutomationTestBase& Test;
        UObject* Target=nullptr;
        UFunction* Function=nullptr;
        TUniquePtr<FStructOnScope> Parameters;
        TArray<FProperty*> Inputs;
        int32 NextInput=0;
        bool Valid=false;
        FReflectedReturnObjectCall(FAutomationTestBase& InTest,UObject* InTarget,FName Name):Test(InTest),Target(InTarget)
        {
            if(!Test.TestNotNull(TEXT("Reflected call requires a UObject"),Target)) return;
            Function=Target->FindFunction(Name);
            if(!Test.TestNotNull(*FString::Printf(TEXT("Missing reflected function %s"),*Name.ToString()),Function)) return;
            if(Function->ParmsSize>0)
            {
                Parameters=MakeUnique<FStructOnScope>(Function);
                if(!Test.TestNotNull(TEXT("Reflected call requires initialized storage"),Parameters->GetStructMemory())) return;
            }
            for(TFieldIterator<FProperty> It(Function);It;++It)
                if(It->HasAnyPropertyFlags(CPF_Parm)&&!It->HasAnyPropertyFlags(CPF_ReturnParm)) Inputs.Add(*It);
            Inputs.Sort([](const FProperty& A,const FProperty& B){return A.GetOffset_ForUFunction()<B.GetOffset_ForUFunction();});
            Valid=true;
        }
        bool IsValid() const {return Valid;}
        void* GetParamsMemory() const {return Parameters?Parameters->GetStructMemory():nullptr;}
        bool AddParamSlot(FProperty*& Property,void*& Slot)
        {
            Property=nullptr; Slot=nullptr;
            if(!Valid||!Test.TestTrue(TEXT("Reflected parameter slot must exist"),Inputs.IsValidIndex(NextInput))) {Valid=false; return false;}
            Property=Inputs[NextInput++]; Slot=Property->ContainerPtrToValuePtr<void>(GetParamsMemory());
            if(!Test.TestNotNull(TEXT("Reflected parameter storage must exist"),Slot)) {Valid=false; return false;}
            return true;
        }
        template<typename ValueType> void AddParam(const ValueType& Value)
        {
            FProperty* Property=nullptr;void* Slot=nullptr;if(!AddParamSlot(Property,Slot))return;
            if constexpr(std::is_pointer_v<ValueType>)
            {
                static_assert(std::is_base_of_v<UObject,std::remove_pointer_t<ValueType>>,"Only UObject pointer inputs are supported");
                const auto* Typed=CastField<FObjectPropertyBase>(Property);
                if(!Test.TestNotNull(TEXT("Object input requires object property storage"),Typed)){Valid=false;return;}
                Typed->SetObjectPropertyValue(Slot,Value);
            }
            else
            {
                static_assert(std::is_same_v<ValueType,TSubclassOf<AActor>>,"This fixture accepts UObject pointers and TSubclassOf<AActor> inputs");
                const auto* Typed=CastField<FClassProperty>(Property);
                if(!Test.TestNotNull(TEXT("Subclass input requires FClassProperty"),Typed)){Valid=false;return;}
                Typed->SetObjectPropertyValue(Slot,Value.Get());
            }
        }
        bool Call()
        {
            if(!Valid||!Test.TestEqual(TEXT("Every reflected parameter needs a slot"),NextInput,Inputs.Num())) return false;
            Target->ProcessEvent(Function,GetParamsMemory()); return true;
        }
        template<typename ReturnType> ReturnType CallAndReturn(ReturnType Fallback=ReturnType{})
        {
            if(!Call())return Fallback;
            FProperty* Property=Function->GetReturnProperty();
            if constexpr(std::is_same_v<ReturnType,bool>)
            {
                const auto* Typed=CastField<FBoolProperty>(Property);
                return Test.TestNotNull(TEXT("bool return requires FBoolProperty"),Typed)?Typed->GetPropertyValue_InContainer(GetParamsMemory()):Fallback;
            }
            else if constexpr(std::is_same_v<ReturnType,int32>)
            {
                const auto* Typed=CastField<FIntProperty>(Property);
                return Test.TestNotNull(TEXT("int32 return requires FIntProperty"),Typed)?Typed->GetPropertyValue_InContainer(GetParamsMemory()):Fallback;
            }
            else if constexpr(std::is_same_v<ReturnType,double>)
            {
                const auto* Typed=CastField<FDoubleProperty>(Property);
                return Test.TestNotNull(TEXT("double return requires FDoubleProperty"),Typed)?Typed->GetPropertyValue_InContainer(GetParamsMemory()):Fallback;
            }
            else if constexpr(std::is_same_v<ReturnType,FString>)
            {
                const auto* Typed=CastField<FStrProperty>(Property);
                return Test.TestNotNull(TEXT("FString return requires FStrProperty"),Typed)?Typed->GetPropertyValue_InContainer(GetParamsMemory()):Fallback;
            }
            else if constexpr(std::is_same_v<ReturnType,FVector>)
            {
                const auto* Typed=CastField<FStructProperty>(Property);
                if(!Test.TestNotNull(TEXT("FVector return requires FStructProperty"),Typed)||!Test.TestEqual(TEXT("FVector return must have the exact struct type"),Typed->Struct.Get(),TBaseStructure<FVector>::Get()))return Fallback;
                return *Typed->ContainerPtrToValuePtr<FVector>(GetParamsMemory());
            }
            else if constexpr(std::is_pointer_v<ReturnType>)
            {
                static_assert(std::is_base_of_v<UObject,std::remove_pointer_t<ReturnType>>,"Only UObject pointer returns are supported");
                const auto* Typed=CastField<FObjectPropertyBase>(Property);
                return Test.TestNotNull(TEXT("Object return requires object property storage"),Typed)?static_cast<ReturnType>(Typed->GetObjectPropertyValue_InContainer(GetParamsMemory())):Fallback;
            }
            else
            {
                static_assert(std::is_same_v<ReturnType,TSubclassOf<AActor>>,"This fixture accepts TSubclassOf<AActor> returns");
                const auto* Typed=CastField<FClassProperty>(Property);
                return Test.TestNotNull(TEXT("Subclass return requires FClassProperty"),Typed)?TSubclassOf<AActor>(static_cast<UClass*>(Typed->GetObjectPropertyValue_InContainer(GetParamsMemory()))):Fallback;
            }
        }
    };
    UFunction* FindFunctionForTest(UClass* Class,FName Name){return Class?Class->FindFunctionByName(Name):nullptr;}
    FProperty* FindParameterForTest(UFunction* Function,FName Name){return Function?FindFProperty<FProperty>(Function,Name):nullptr;}
    bool GetObjectByPath(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name,UObject*& Out)
    {
        const auto* Property=Object?FindFProperty<FObjectPropertyBase>(Object->GetClass(),Name):nullptr;
        if(!Test.TestNotNull(Name,Property))return false;
        Out=Property->GetObjectPropertyValue_InContainer(Object);return true;
    }
    bool GetClassByPath(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name,UClass*& Out)
    {
        const auto* Property=Object?FindFProperty<FClassProperty>(Object->GetClass(),Name):nullptr;
        if(!Test.TestNotNull(Name,Property))return false;
        Out=static_cast<UClass*>(Property->GetObjectPropertyValue_InContainer(Object));return true;
    }
struct FBindFixture_RuntimeUFunctionReturnObjectTests_UFunctionReturnObject_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using UFunctionReturnObject = FBindFixture_RuntimeUFunctionReturnObjectTests_UFunctionReturnObject_0;

    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::ReturnTypeReflectionMatrix.
    void ReturnTypeReflectionMatrix()
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionReturnMatrixActor : AActor
			{
				UFUNCTION()
				bool ReturnBool()
				{
					return true;
				}

				UFUNCTION()
				double ReturnNumber()
				{
					return 12.5;
				}

				UFUNCTION()
				FString ReturnString()
				{
					return "coverage";
				}

				UFUNCTION()
				FVector ReturnVector()
				{
					return FVector(1.0, 2.0, 3.0);
				}

				UFUNCTION()
				AActor ReturnSelfActor()
				{
					return this;
				}
			}
			)AS");
        FUFunctionReturnObjectFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionReturnTypeMatrix.as"),TEXT("ACoverageUFunctionReturnMatrixActor"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionReturnMatrixActor")):nullptr;

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UFUNCTION return matrix actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* ReturnBool = FindFunctionForTest(ScriptClass, TEXT("ReturnBool"));
		UFunction* ReturnNumber = FindFunctionForTest(ScriptClass, TEXT("ReturnNumber"));
		UFunction* ReturnString = FindFunctionForTest(ScriptClass, TEXT("ReturnString"));
		UFunction* ReturnVector = FindFunctionForTest(ScriptClass, TEXT("ReturnVector"));
		UFunction* ReturnSelfActor = FindFunctionForTest(ScriptClass, TEXT("ReturnSelfActor"));
		ASSERT_THAT(IsNotNull(ReturnBool, TEXT("bool return UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ReturnNumber, TEXT("double return UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ReturnString, TEXT("FString return UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ReturnVector, TEXT("FVector return UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ReturnSelfActor, TEXT("AActor return UFUNCTION should be generated")));
		if (ReturnBool == nullptr || ReturnNumber == nullptr || ReturnString == nullptr || ReturnVector == nullptr || ReturnSelfActor == nullptr)
		{
			return;
		}

		FProperty* BoolReturn = FindParameterForTest(ReturnBool, TEXT("ReturnValue"));
		FProperty* NumberReturn = FindParameterForTest(ReturnNumber, TEXT("ReturnValue"));
		FProperty* StringReturn = FindParameterForTest(ReturnString, TEXT("ReturnValue"));
		FProperty* VectorReturn = FindParameterForTest(ReturnVector, TEXT("ReturnValue"));
		FProperty* ActorReturn = FindParameterForTest(ReturnSelfActor, TEXT("ReturnValue"));
		ASSERT_THAT(IsNotNull(BoolReturn, TEXT("bool return parameter should be reflected")));
		ASSERT_THAT(IsNotNull(NumberReturn, TEXT("double return parameter should be reflected")));
		ASSERT_THAT(IsNotNull(StringReturn, TEXT("FString return parameter should be reflected")));
		ASSERT_THAT(IsNotNull(VectorReturn, TEXT("FVector return parameter should be reflected")));
		ASSERT_THAT(IsNotNull(ActorReturn, TEXT("AActor return parameter should be reflected")));
		if (BoolReturn == nullptr || NumberReturn == nullptr || StringReturn == nullptr || VectorReturn == nullptr || ActorReturn == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(BoolReturn->HasAnyPropertyFlags(CPF_ReturnParm), TEXT("bool return should carry CPF_ReturnParm")));
		ASSERT_THAT(IsTrue(NumberReturn->HasAnyPropertyFlags(CPF_ReturnParm), TEXT("double return should carry CPF_ReturnParm")));
		ASSERT_THAT(IsTrue(StringReturn->HasAnyPropertyFlags(CPF_ReturnParm), TEXT("FString return should carry CPF_ReturnParm")));
		ASSERT_THAT(IsTrue(VectorReturn->HasAnyPropertyFlags(CPF_ReturnParm), TEXT("FVector return should carry CPF_ReturnParm")));
		ASSERT_THAT(IsTrue(ActorReturn->HasAnyPropertyFlags(CPF_ReturnParm), TEXT("AActor return should carry CPF_ReturnParm")));
		ASSERT_THAT(IsNotNull(CastField<FBoolProperty>(BoolReturn), TEXT("bool return should reflect as FBoolProperty")));
		ASSERT_THAT(IsNotNull(CastField<FDoubleProperty>(NumberReturn), TEXT("double return should reflect as FDoubleProperty")));
		ASSERT_THAT(IsNotNull(CastField<FStrProperty>(StringReturn), TEXT("FString return should reflect as FStrProperty")));

		FStructProperty* VectorReturnProperty = CastField<FStructProperty>(VectorReturn);
		ASSERT_THAT(IsNotNull(VectorReturnProperty, TEXT("FVector return should reflect as FStructProperty")));
		if (VectorReturnProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(TBaseStructure<FVector>::Get(), VectorReturnProperty->Struct.Get(),
			TEXT("FVector return should preserve the FVector struct type")));

		FObjectProperty* ActorReturnProperty = CastField<FObjectProperty>(ActorReturn);
		ASSERT_THAT(IsNotNull(ActorReturnProperty, TEXT("AActor return should reflect as FObjectProperty")));
		if (ActorReturnProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(AActor::StaticClass(), ActorReturnProperty->PropertyClass.Get(),
			TEXT("AActor return should preserve the reflected object class")));

		AActor* Actor = Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("UFUNCTION return matrix actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedReturnObjectCall BoolInvoker(*TestRunner, Actor, TEXT("ReturnBool"));
		ASSERT_THAT(IsTrue(BoolInvoker.IsValid(), TEXT("ReturnBool should be invokable through reflection")));
		if (!BoolInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(BoolInvoker.CallAndReturn<bool>(false), TEXT("bool reflected return should round-trip")));

		FReflectedReturnObjectCall NumberInvoker(*TestRunner, Actor, TEXT("ReturnNumber"));
		ASSERT_THAT(IsTrue(NumberInvoker.IsValid(), TEXT("ReturnNumber should be invokable through reflection")));
		if (!NumberInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(12.5, NumberInvoker.CallAndReturn<double>(0.0)),
			TEXT("double reflected return should round-trip")));

		FReflectedReturnObjectCall StringInvoker(*TestRunner, Actor, TEXT("ReturnString"));
		ASSERT_THAT(IsTrue(StringInvoker.IsValid(), TEXT("ReturnString should be invokable through reflection")));
		if (!StringInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(FString(TEXT("coverage")), StringInvoker.CallAndReturn<FString>(FString()),
			TEXT("FString reflected return should round-trip")));

		FReflectedReturnObjectCall VectorInvoker(*TestRunner, Actor, TEXT("ReturnVector"));
		ASSERT_THAT(IsTrue(VectorInvoker.IsValid(), TEXT("ReturnVector should be invokable through reflection")));
		if (!VectorInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(FVector(1.0, 2.0, 3.0), VectorInvoker.CallAndReturn<FVector>(FVector::ZeroVector),
			TEXT("FVector reflected return should round-trip")));

		FReflectedReturnObjectCall ActorInvoker(*TestRunner, Actor, TEXT("ReturnSelfActor"));
		ASSERT_THAT(IsTrue(ActorInvoker.IsValid(), TEXT("ReturnSelfActor should be invokable through reflection")));
		if (!ActorInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(Actor, ActorInvoker.CallAndReturn<AActor*>(nullptr),
			TEXT("AActor reflected return should round-trip")));
	}

    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::ObjectAndClassParameterReflectionMatrix.
    void ObjectAndClassParameterReflectionMatrix()
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionObjectBaseActor : AActor
			{
			}

			UCLASS()
			class ACoverageUFunctionObjectClassActor : ACoverageUFunctionObjectBaseActor
			{
				UPROPERTY()
				UObject LastObject;

				UPROPERTY()
				AActor LastActor;

				UPROPERTY()
				UClass LastClass;

				UPROPERTY()
				TSubclassOf<AActor> LastActorClass;

				UFUNCTION(BlueprintCallable, Category="Coverage|ObjectClass")
				int AcceptObjectClassMatrix(UObject ObjectValue, AActor ActorValue, UClass ClassValue, TSubclassOf<AActor> ActorClassValue)
				{
					LastObject = ObjectValue;
					LastActor = ActorValue;
					LastClass = ClassValue;
					LastActorClass = ActorClassValue;

					int Score = 0;
					if (LastObject == this)
					{
						Score += 1;
					}
					if (LastActor == this)
					{
						Score += 2;
					}
					if (LastClass == ACoverageUFunctionObjectClassActor::StaticClass())
					{
						Score += 4;
					}
					if (LastActorClass != nullptr && LastActorClass.IsChildOf(ACoverageUFunctionObjectBaseActor::StaticClass()))
					{
						Score += 8;
					}
					return Score;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|ObjectClass")
				UObject ReturnSelfAsObject()
				{
					return this;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|ObjectClass")
				UClass ReturnSelfClass()
				{
					return ACoverageUFunctionObjectClassActor::StaticClass();
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|ObjectClass")
				TSubclassOf<AActor> ReturnActorSubclass()
				{
					return ACoverageUFunctionObjectClassActor::StaticClass();
				}
			}
			)AS");
        FUFunctionReturnObjectFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionObjectClassParameters.as"),TEXT("ACoverageUFunctionObjectClassActor"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionObjectClassActor")):nullptr;

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("object/class UFUNCTION actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UClass* BaseClass = Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionObjectBaseActor"));
		ASSERT_THAT(IsNotNull(BaseClass, TEXT("object/class base actor should be generated")));
		if (BaseClass == nullptr)
		{
			return;
		}

		UFunction* AcceptObjectClassMatrix = FindFunctionForTest(ScriptClass, TEXT("AcceptObjectClassMatrix"));
		UFunction* ReturnSelfAsObject = FindFunctionForTest(ScriptClass, TEXT("ReturnSelfAsObject"));
		UFunction* ReturnSelfClass = FindFunctionForTest(ScriptClass, TEXT("ReturnSelfClass"));
		UFunction* ReturnActorSubclass = FindFunctionForTest(ScriptClass, TEXT("ReturnActorSubclass"));
		ASSERT_THAT(IsNotNull(AcceptObjectClassMatrix, TEXT("object/class matrix UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ReturnSelfAsObject, TEXT("object return UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ReturnSelfClass, TEXT("UClass return UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ReturnActorSubclass, TEXT("TSubclassOf return UFUNCTION should be generated")));
		if (AcceptObjectClassMatrix == nullptr || ReturnSelfAsObject == nullptr || ReturnSelfClass == nullptr || ReturnActorSubclass == nullptr)
		{
			return;
		}

		FObjectProperty* ObjectParam = CastField<FObjectProperty>(FindParameterForTest(AcceptObjectClassMatrix, TEXT("ObjectValue")));
		FObjectProperty* ActorParam = CastField<FObjectProperty>(FindParameterForTest(AcceptObjectClassMatrix, TEXT("ActorValue")));
		FClassProperty* ClassParam = CastField<FClassProperty>(FindParameterForTest(AcceptObjectClassMatrix, TEXT("ClassValue")));
		FClassProperty* ActorClassParam = CastField<FClassProperty>(FindParameterForTest(AcceptObjectClassMatrix, TEXT("ActorClassValue")));
		FIntProperty* ReturnScore = CastField<FIntProperty>(FindParameterForTest(AcceptObjectClassMatrix, TEXT("ReturnValue")));
		ASSERT_THAT(IsNotNull(ObjectParam, TEXT("UObject parameter should reflect as FObjectProperty")));
		ASSERT_THAT(IsNotNull(ActorParam, TEXT("AActor parameter should reflect as FObjectProperty")));
		ASSERT_THAT(IsNotNull(ClassParam, TEXT("UClass parameter should reflect as FClassProperty")));
		ASSERT_THAT(IsNotNull(ActorClassParam, TEXT("TSubclassOf<AActor> parameter should reflect as FClassProperty")));
		ASSERT_THAT(IsNotNull(ReturnScore, TEXT("object/class matrix return should reflect as FIntProperty")));
		if (ObjectParam == nullptr || ActorParam == nullptr || ClassParam == nullptr || ActorClassParam == nullptr || ReturnScore == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(UObject::StaticClass(), ObjectParam->PropertyClass.Get(),
			TEXT("UObject parameter should preserve UObject class")));
		ASSERT_THAT(AreEqual(AActor::StaticClass(), ActorParam->PropertyClass.Get(),
			TEXT("AActor parameter should preserve AActor class")));
		ASSERT_THAT(AreEqual(UObject::StaticClass(), ClassParam->MetaClass.Get(),
			TEXT("plain UClass parameter should allow UObject classes")));
		ASSERT_THAT(AreEqual(AActor::StaticClass(), ActorClassParam->MetaClass.Get(),
			TEXT("TSubclassOf<AActor> parameter should constrain MetaClass to AActor")));
		ASSERT_THAT(IsTrue(ReturnScore->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("object/class matrix return should carry CPF_ReturnParm")));

		FObjectProperty* ObjectReturn = CastField<FObjectProperty>(FindParameterForTest(ReturnSelfAsObject, TEXT("ReturnValue")));
		FClassProperty* ClassReturn = CastField<FClassProperty>(FindParameterForTest(ReturnSelfClass, TEXT("ReturnValue")));
		FClassProperty* SubclassReturn = CastField<FClassProperty>(FindParameterForTest(ReturnActorSubclass, TEXT("ReturnValue")));
		ASSERT_THAT(IsNotNull(ObjectReturn, TEXT("UObject return should reflect as FObjectProperty")));
		ASSERT_THAT(IsNotNull(ClassReturn, TEXT("UClass return should reflect as FClassProperty")));
		ASSERT_THAT(IsNotNull(SubclassReturn, TEXT("TSubclassOf<AActor> return should reflect as FClassProperty")));
		if (ObjectReturn == nullptr || ClassReturn == nullptr || SubclassReturn == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(UObject::StaticClass(), ObjectReturn->PropertyClass.Get(),
			TEXT("UObject return should preserve UObject class")));
		ASSERT_THAT(AreEqual(UObject::StaticClass(), ClassReturn->MetaClass.Get(),
			TEXT("UClass return should allow UObject classes")));
		ASSERT_THAT(AreEqual(AActor::StaticClass(), SubclassReturn->MetaClass.Get(),
			TEXT("TSubclassOf<AActor> return should constrain MetaClass to AActor")));

		AActor* Actor = Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("object/class UFUNCTION actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedReturnObjectCall AcceptInvoker(*TestRunner, Actor, TEXT("AcceptObjectClassMatrix"));
		ASSERT_THAT(IsTrue(AcceptInvoker.IsValid(), TEXT("AcceptObjectClassMatrix should be invokable through reflection")));
		if (!AcceptInvoker.IsValid())
		{
			return;
		}
		AcceptInvoker.AddParam<UObject*>(Actor);
		AcceptInvoker.AddParam<AActor*>(Actor);
		AcceptInvoker.AddParam<UClass*>(ScriptClass);
		AcceptInvoker.AddParam<TSubclassOf<AActor>>(TSubclassOf<AActor>(ScriptClass));
		ASSERT_THAT(AreEqual(15, AcceptInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("object/class matrix reflected invocation should consume all object and class-shaped inputs")));

		UObject* LastObject = nullptr;
		UObject* LastActor = nullptr;
		UClass* LastClass = nullptr;
		UClass* LastActorClass = nullptr;
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("LastObject"), LastObject),
			TEXT("LastObject should be readable after object/class call")));
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("LastActor"), LastActor),
			TEXT("LastActor should be readable after object/class call")));
		ASSERT_THAT(IsTrue(GetClassByPath(*TestRunner, Actor, TEXT("LastClass"), LastClass),
			TEXT("LastClass should be readable after object/class call")));
		ASSERT_THAT(IsTrue(GetClassByPath(*TestRunner, Actor, TEXT("LastActorClass"), LastActorClass),
			TEXT("LastActorClass should be readable after object/class call")));
		ASSERT_THAT(AreEqual(static_cast<UObject*>(Actor), LastObject,
			TEXT("UObject parameter should round-trip into script state")));
		ASSERT_THAT(AreEqual(static_cast<UObject*>(Actor), LastActor,
			TEXT("AActor parameter should round-trip into script state")));
		ASSERT_THAT(AreEqual(ScriptClass, LastClass,
			TEXT("UClass parameter should round-trip into script state")));
		ASSERT_THAT(AreEqual(ScriptClass, LastActorClass,
			TEXT("TSubclassOf<AActor> parameter should round-trip into script state")));

		FReflectedReturnObjectCall ObjectReturnInvoker(*TestRunner, Actor, TEXT("ReturnSelfAsObject"));
		ASSERT_THAT(IsTrue(ObjectReturnInvoker.IsValid(), TEXT("ReturnSelfAsObject should be invokable")));
		if (!ObjectReturnInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(static_cast<UObject*>(Actor), ObjectReturnInvoker.CallAndReturn<UObject*>(nullptr),
			TEXT("UObject return should round-trip through reflection")));

		FReflectedReturnObjectCall ClassReturnInvoker(*TestRunner, Actor, TEXT("ReturnSelfClass"));
		ASSERT_THAT(IsTrue(ClassReturnInvoker.IsValid(), TEXT("ReturnSelfClass should be invokable")));
		if (!ClassReturnInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(ScriptClass, ClassReturnInvoker.CallAndReturn<UClass*>(nullptr),
			TEXT("UClass return should round-trip through reflection")));

		FReflectedReturnObjectCall SubclassReturnInvoker(*TestRunner, Actor, TEXT("ReturnActorSubclass"));
		ASSERT_THAT(IsTrue(SubclassReturnInvoker.IsValid(), TEXT("ReturnActorSubclass should be invokable")));
		if (!SubclassReturnInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(ScriptClass, SubclassReturnInvoker.CallAndReturn<TSubclassOf<AActor>>(TSubclassOf<AActor>()).Get(),
			TEXT("TSubclassOf<AActor> return should round-trip through reflection")));
	}
};

TEST_CASE("AngelscriptBind.Game.UFunctionReturnObject.ReturnTypeReflectionMatrix", "[Game][UFunctionReturnObject]")
{
	FBindFixture_RuntimeUFunctionReturnObjectTests_UFunctionReturnObject_0 FixtureInstance;
	FixtureInstance.ReturnTypeReflectionMatrix();
}
TEST_CASE("AngelscriptBind.Game.UFunctionReturnObject.ObjectAndClassParameterReflectionMatrix", "[Game][UFunctionReturnObject]")
{
	FBindFixture_RuntimeUFunctionReturnObjectTests_UFunctionReturnObject_0 FixtureInstance;
	FixtureInstance.ObjectAndClassParameterReflectionMatrix();
}

}
#endif
