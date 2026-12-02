#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "ClassGenerator/ASFunction.h"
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
#include <type_traits>
#include <type_traits>

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptUFunctionDispatchTests
{
    struct FUFunctionDispatchFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-ufunction-dispatch")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName,bool bActorWorld)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write UFunction dispatch script"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASUFunctionDispatch_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing UFunction dispatch Actor class"); return false; }
            if(!bActorWorld)return true;
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASUFunctionDispatch_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing UFunction dispatch World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set UFunction dispatch GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FUFunctionDispatchFixture()
        {
            if(!World) return;
            if(World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown) World->BeginTearingDown();
            if(Instance) Instance->Shutdown();
            GEngine->ShutdownWorldNetDriver(World); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };


    struct FReflectedDispatchCall
    {
        FAutomationTestBase& Test;
        UObject* Target=nullptr;
        UFunction* Function=nullptr;
        TUniquePtr<FStructOnScope> Parameters;
        TArray<FProperty*> Inputs;
        int32 NextInput=0;
        bool Valid=false;
        FReflectedDispatchCall(FAutomationTestBase& InTest,UObject* InTarget,FName Name):Test(InTest),Target(InTarget)
        {
            if(!Test.TestNotNull(TEXT("Reflected dispatch target must exist"),Target))return;
            Function=Target->FindFunction(Name);
            if(!Test.TestNotNull(*FString::Printf(TEXT("Reflected function %s must exist"),*Name.ToString()),Function))return;
            if(Function->ParmsSize>0)
            {
                Parameters=MakeUnique<FStructOnScope>(Function);
                if(!Test.TestNotNull(TEXT("Native parameter storage must exist"),Parameters->GetStructMemory()))return;
            }
            for(TFieldIterator<FProperty> It(Function);It;++It)
                if(It->HasAnyPropertyFlags(CPF_Parm)&&!It->HasAnyPropertyFlags(CPF_ReturnParm))Inputs.Add(*It);
            Inputs.Sort([](const FProperty& A,const FProperty& B){return A.GetOffset_ForUFunction()<B.GetOffset_ForUFunction();});
            Valid=true;
        }
        bool IsValid()const{return Valid;}
        void* GetParamsMemory()const{return Parameters?Parameters->GetStructMemory():nullptr;}
        bool AddParamSlot(FProperty*& Property,void*& Slot)
        {
            Property=nullptr;Slot=nullptr;
            if(!Valid||!Test.TestTrue(TEXT("Reflected input/output slot must exist"),Inputs.IsValidIndex(NextInput))){Valid=false;return false;}
            Property=Inputs[NextInput++];Slot=Property->ContainerPtrToValuePtr<void>(GetParamsMemory());
            if(!Test.TestNotNull(TEXT("Reflected slot storage must exist"),Slot)){Valid=false;return false;}
            return true;
        }
        template<typename ValueType> void AddParam(const ValueType& Value)
        {
            FProperty* Property=nullptr;void* Slot=nullptr;if(!AddParamSlot(Property,Slot))return;
            if constexpr(std::is_same_v<ValueType,int32>)
            {
                const auto* Typed=CastField<FIntProperty>(Property);
                if(!Test.TestNotNull(TEXT("int32 input requires FIntProperty"),Typed)){Valid=false;return;}
                Typed->SetPropertyValue(Slot,Value);
            }
            else if constexpr(std::is_same_v<ValueType,uint8>)
            {
                const auto* Typed=CastField<FByteProperty>(Property);
                if(!Test.TestNotNull(TEXT("uint8 input requires FByteProperty"),Typed)){Valid=false;return;}
                Typed->SetPropertyValue(Slot,Value);
            }
            else
            {
                static_assert(std::is_same_v<ValueType,double>,"This fixture accepts int32, uint8 and double inputs");
                const auto* Typed=CastField<FDoubleProperty>(Property);
                if(!Test.TestNotNull(TEXT("double input requires FDoubleProperty"),Typed)){Valid=false;return;}
                Typed->SetPropertyValue(Slot,Value);
            }
        }
        bool Call()
        {
            if(!Valid||!Test.TestEqual(TEXT("Every reflected parameter requires native storage"),NextInput,Inputs.Num()))return false;
            Target->ProcessEvent(Function,GetParamsMemory());return true;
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
            else if constexpr(std::is_same_v<ReturnType,uint8>)
            {
                const auto* Typed=CastField<FByteProperty>(Property);
                return Test.TestNotNull(TEXT("uint8 return requires FByteProperty"),Typed)?Typed->GetPropertyValue_InContainer(GetParamsMemory()):Fallback;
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
            else
            {
                static_assert(std::is_same_v<ReturnType,AActor*>,"This fixture supports AActor object returns");
                const auto* Typed=CastField<FObjectPropertyBase>(Property);
                return Test.TestNotNull(TEXT("AActor return requires an object property"),Typed)?static_cast<AActor*>(Typed->GetObjectPropertyValue_InContainer(GetParamsMemory())):Fallback;
            }
        }
    };
    UFunction* FindFunctionForTest(UClass* Class,FName Name){return Class?Class->FindFunctionByName(Name):nullptr;}
    bool IsFunctionClassOneOf(const UFunction* Function,const UClass* ExpectedClass,const UClass* ExpectedJitClass=nullptr)
    {
        if(!Function)return false;
        const UClass* ActualClass=Function->GetClass();
        return ActualClass==ExpectedClass||(ExpectedJitClass!=nullptr&&ActualClass==ExpectedJitClass);
    }
    template<typename PropertyType,typename ValueType>
    bool VerifyByPath(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name,ValueType Expected,const TCHAR* Message)
    {
        const auto* Property=Object?FindFProperty<PropertyType>(Object->GetClass(),Name):nullptr;
        return Test.TestNotNull(Name,Property)&&Test.TestEqual(Message,Property->GetPropertyValue_InContainer(Object),Expected);
    }

TEST_CLASS_WITH_FLAGS(UFunctionDispatch,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::ThreadSafeDispatchSubclassMatrix.
    TEST_METHOD(ThreadSafeDispatchSubclassMatrix)
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class UCoverageUFunctionThreadSafeObject : UObject
			{
				UFUNCTION()
				int FastReturn()
				{
					return 10;
				}

				UFUNCTION(meta=(BlueprintThreadSafe))
				int FunctionThreadSafeReturn()
				{
					return 20;
				}
			}

			UCLASS(meta=(BlueprintThreadSafe))
			class UCoverageUFunctionThreadSafeClassObject : UObject
			{
				UFUNCTION()
				int ClassThreadSafeReturn()
				{
					return 30;
				}

				UFUNCTION(meta=(NotBlueprintThreadSafe))
				int ClassThreadSafeOptOutReturn()
				{
					return 40;
				}
			}
			)AS");
        FUFunctionDispatchFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionThreadSafeDispatch.as"),TEXT("UCoverageUFunctionThreadSafeObject"),false);
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("UCoverageUFunctionThreadSafeObject")):nullptr;

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("thread-safe dispatch object should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UClass* ThreadSafeClass = Fixture.Runtime.FindScriptClass(TEXT("UCoverageUFunctionThreadSafeClassObject"));
		ASSERT_THAT(IsNotNull(ThreadSafeClass, TEXT("class-level thread-safe object should be generated")));
		if (ThreadSafeClass == nullptr)
		{
			return;
		}

		UASFunction* FastReturn = Cast<UASFunction>(FindFunctionForTest(ScriptClass, TEXT("FastReturn")));
		UASFunction* FunctionThreadSafeReturn = Cast<UASFunction>(FindFunctionForTest(ScriptClass, TEXT("FunctionThreadSafeReturn")));
		UASFunction* ClassThreadSafeReturn = Cast<UASFunction>(FindFunctionForTest(ThreadSafeClass, TEXT("ClassThreadSafeReturn")));
		UASFunction* ClassThreadSafeOptOutReturn = Cast<UASFunction>(FindFunctionForTest(ThreadSafeClass, TEXT("ClassThreadSafeOptOutReturn")));
		ASSERT_THAT(IsNotNull(FastReturn, TEXT("ordinary UFUNCTION should generate UASFunction subclass")));
		ASSERT_THAT(IsNotNull(FunctionThreadSafeReturn, TEXT("function-level thread-safe UFUNCTION should generate UASFunction")));
		ASSERT_THAT(IsNotNull(ClassThreadSafeReturn, TEXT("class-level thread-safe UFUNCTION should generate UASFunction")));
		ASSERT_THAT(IsNotNull(ClassThreadSafeOptOutReturn, TEXT("NotBlueprintThreadSafe UFUNCTION should generate UASFunction subclass")));
		if (FastReturn == nullptr || FunctionThreadSafeReturn == nullptr || ClassThreadSafeReturn == nullptr || ClassThreadSafeOptOutReturn == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(IsFunctionClassOneOf(FastReturn, UASFunction_DWordReturn::StaticClass(), UASFunction_DWordReturn_JIT::StaticClass()),
			TEXT("ordinary primitive return should use the optimized non-thread-safe return wrapper")));
		ASSERT_THAT(IsTrue(IsFunctionClassOneOf(FunctionThreadSafeReturn, UASFunction::StaticClass(), UASFunction_JIT::StaticClass()),
			TEXT("function-level BlueprintThreadSafe should force the generic thread-safe UASFunction wrapper")));
		ASSERT_THAT(IsTrue(IsFunctionClassOneOf(ClassThreadSafeReturn, UASFunction::StaticClass(), UASFunction_JIT::StaticClass()),
			TEXT("class-level BlueprintThreadSafe should force the generic thread-safe UASFunction wrapper")));
		ASSERT_THAT(IsTrue(IsFunctionClassOneOf(ClassThreadSafeOptOutReturn, UASFunction_DWordReturn::StaticClass(), UASFunction_DWordReturn_JIT::StaticClass()),
			TEXT("NotBlueprintThreadSafe should opt back into the optimized non-thread-safe return wrapper")));
		ASSERT_THAT(IsTrue(FunctionThreadSafeReturn->HasMetaData(TEXT("BlueprintThreadSafe")),
			TEXT("function-level BlueprintThreadSafe metadata should round-trip")));
		ASSERT_THAT(IsTrue(ThreadSafeClass->HasMetaData(TEXT("BlueprintThreadSafe")),
			TEXT("class-level BlueprintThreadSafe metadata should round-trip")));
		ASSERT_THAT(IsTrue(ClassThreadSafeOptOutReturn->HasMetaData(TEXT("NotBlueprintThreadSafe")),
			TEXT("NotBlueprintThreadSafe metadata should round-trip")));

		UObject* Instance = NewObject<UObject>(GetTransientPackage(), ScriptClass);
		UObject* ThreadSafeInstance = NewObject<UObject>(GetTransientPackage(), ThreadSafeClass);
        TStrongObjectPtr<UObject> InstanceRoot(Instance);
        TStrongObjectPtr<UObject> ThreadSafeRoot(ThreadSafeInstance);
		ASSERT_THAT(IsNotNull(Instance, TEXT("thread-safe dispatch object should instantiate")));
		ASSERT_THAT(IsNotNull(ThreadSafeInstance, TEXT("class-level thread-safe object should instantiate")));
		if (Instance == nullptr || ThreadSafeInstance == nullptr)
		{
			return;
		}

		FReflectedDispatchCall FastInvoker(*TestRunner, Instance, TEXT("FastReturn"));
		ASSERT_THAT(IsTrue(FastInvoker.IsValid(), TEXT("ordinary UFUNCTION dispatch should be invokable")));
		if (!FastInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(10, FastInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("ordinary optimized dispatch should preserve return value")));

		FReflectedDispatchCall FunctionThreadSafeInvoker(*TestRunner, Instance, TEXT("FunctionThreadSafeReturn"));
		ASSERT_THAT(IsTrue(FunctionThreadSafeInvoker.IsValid(), TEXT("function-level thread-safe UFUNCTION should be invokable")));
		if (!FunctionThreadSafeInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(20, FunctionThreadSafeInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("function-level thread-safe dispatch should preserve return value")));

		FReflectedDispatchCall ClassThreadSafeInvoker(*TestRunner, ThreadSafeInstance, TEXT("ClassThreadSafeReturn"));
		ASSERT_THAT(IsTrue(ClassThreadSafeInvoker.IsValid(), TEXT("class-level thread-safe UFUNCTION should be invokable")));
		if (!ClassThreadSafeInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(30, ClassThreadSafeInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("class-level thread-safe dispatch should preserve return value")));

		FReflectedDispatchCall OptOutInvoker(*TestRunner, ThreadSafeInstance, TEXT("ClassThreadSafeOptOutReturn"));
		ASSERT_THAT(IsTrue(OptOutInvoker.IsValid(), TEXT("NotBlueprintThreadSafe UFUNCTION should be invokable")));
		if (!OptOutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(40, OptOutInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("NotBlueprintThreadSafe dispatch should preserve return value")));
	}

    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::FunctionDispatchSubclassShapeMatrix.
    TEST_METHOD(FunctionDispatchSubclassShapeMatrix)
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionDispatchShapeActor : AActor
			{
				UPROPERTY()
				int StoredValue = 0;

				UFUNCTION()
				void ReturnVoid()
				{
					StoredValue = 1;
				}

				UFUNCTION()
				bool ReturnBool()
				{
					return true;
				}

				UFUNCTION()
				uint8 ReturnByte()
				{
					return 42;
				}

				UFUNCTION()
				int ReturnInt()
				{
					return 42;
				}

				UFUNCTION()
				float ReturnFloat()
				{
					return 42.0f;
				}

				UFUNCTION()
				double ReturnDouble()
				{
					return 42.0;
				}

				UFUNCTION()
				AActor ReturnObject()
				{
					return this;
				}

				UFUNCTION()
				FString ReturnString()
				{
					return "shape";
				}

				UFUNCTION()
				void AcceptInt(int Value)
				{
					StoredValue = Value;
				}

				UFUNCTION()
				void AcceptDouble(double Value)
				{
					StoredValue = int(Value);
				}

				UFUNCTION()
				void AcceptByte(uint8 Value)
				{
					StoredValue = int(Value);
				}

				UFUNCTION()
				void AcceptRef(int&out Value)
				{
					Value = 42;
					StoredValue = Value;
				}
			}
			)AS");
        FUFunctionDispatchFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionDispatchSubclassShapes.as"),TEXT("ACoverageUFunctionDispatchShapeActor"),true);
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionDispatchShapeActor")):nullptr;

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("dispatch subclass shape actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		struct FExpectedFunctionClass
		{
			const TCHAR* FunctionName;
			const UClass* ExpectedClass;
			const UClass* ExpectedJitClass;
		};

		const FExpectedFunctionClass ExpectedClasses[] = {
			{ TEXT("ReturnVoid"), UASFunction_NoParams::StaticClass(), UASFunction_NoParams_JIT::StaticClass() },
			{ TEXT("ReturnBool"), UASFunction_ByteReturn::StaticClass(), UASFunction_ByteReturn_JIT::StaticClass() },
			{ TEXT("ReturnByte"), UASFunction_ByteReturn::StaticClass(), UASFunction_ByteReturn_JIT::StaticClass() },
			{ TEXT("ReturnInt"), UASFunction_DWordReturn::StaticClass(), UASFunction_DWordReturn_JIT::StaticClass() },
			{ TEXT("ReturnFloat"), UASFunction_DoubleReturn::StaticClass(), UASFunction_DoubleReturn_JIT::StaticClass() },
			{ TEXT("ReturnDouble"), UASFunction_DoubleReturn::StaticClass(), UASFunction_DoubleReturn_JIT::StaticClass() },
			{ TEXT("ReturnObject"), UASFunction_ObjectReturn::StaticClass(), UASFunction_ObjectReturn_JIT::StaticClass() },
			{ TEXT("ReturnString"), UASFunction_NotThreadSafe::StaticClass(), UASFunction_NotThreadSafe_JIT::StaticClass() },
			{ TEXT("AcceptInt"), UASFunction_DWordArg::StaticClass(), UASFunction_DWordArg_JIT::StaticClass() },
			{ TEXT("AcceptDouble"), UASFunction_DoubleArg::StaticClass(), UASFunction_DoubleArg_JIT::StaticClass() },
			{ TEXT("AcceptByte"), UASFunction_ByteArg::StaticClass(), UASFunction_ByteArg_JIT::StaticClass() },
			{ TEXT("AcceptRef"), UASFunction_ReferenceArg::StaticClass(), UASFunction_ReferenceArg_JIT::StaticClass() },
		};

		for (const FExpectedFunctionClass& ExpectedClass : ExpectedClasses)
		{
			UFunction* Function = FindFunctionForTest(ScriptClass, ExpectedClass.FunctionName);
			const FString GeneratedMessage = FString::Printf(TEXT("%s should be generated"), ExpectedClass.FunctionName);
			ASSERT_THAT(IsNotNull(Function, *GeneratedMessage));
			if (Function == nullptr)
			{
				return;
			}

			const FString ClassMessage = FString::Printf(TEXT("%s should select the expected UASFunction subclass"), ExpectedClass.FunctionName);
			ASSERT_THAT(IsTrue(IsFunctionClassOneOf(Function, ExpectedClass.ExpectedClass, ExpectedClass.ExpectedJitClass),
				*ClassMessage));
		}

		AActor* Actor = Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("dispatch subclass shape actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedDispatchCall VoidInvoker(*TestRunner, Actor, TEXT("ReturnVoid"));
		ASSERT_THAT(IsTrue(VoidInvoker.IsValid(), TEXT("ReturnVoid should be invokable")));
		if (!VoidInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(VoidInvoker.Call(), TEXT("ReturnVoid should execute through no-params void path")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StoredValue"), 1,
			TEXT("ReturnVoid should update state through its body"))));

		FReflectedDispatchCall BoolInvoker(*TestRunner, Actor, TEXT("ReturnBool"));
		ASSERT_THAT(IsTrue(BoolInvoker.IsValid(), TEXT("ReturnBool should be invokable")));
		if (!BoolInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(BoolInvoker.CallAndReturn<bool>(false),
			TEXT("bool return should execute through byte-return optimized subclass")));

		FReflectedDispatchCall ByteInvoker(*TestRunner, Actor, TEXT("ReturnByte"));
		ASSERT_THAT(IsTrue(ByteInvoker.IsValid(), TEXT("ReturnByte should be invokable")));
		if (!ByteInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(static_cast<uint8>(42), ByteInvoker.CallAndReturn<uint8>(0),
			TEXT("uint8 return should execute through byte-return optimized subclass")));

		FReflectedDispatchCall IntInvoker(*TestRunner, Actor, TEXT("ReturnInt"));
		ASSERT_THAT(IsTrue(IntInvoker.IsValid(), TEXT("ReturnInt should be invokable")));
		if (!IntInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(42, IntInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("int return should execute through dword-return optimized subclass")));

		FReflectedDispatchCall FloatInvoker(*TestRunner, Actor, TEXT("ReturnFloat"));
		ASSERT_THAT(IsTrue(FloatInvoker.IsValid(), TEXT("ReturnFloat should be invokable")));
		if (!FloatInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(42.0, FloatInvoker.CallAndReturn<double>(0.0)),
			TEXT("double-backed script float return should execute through double-return optimized subclass")));

		FReflectedDispatchCall DoubleInvoker(*TestRunner, Actor, TEXT("ReturnDouble"));
		ASSERT_THAT(IsTrue(DoubleInvoker.IsValid(), TEXT("ReturnDouble should be invokable")));
		if (!DoubleInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(42.0, DoubleInvoker.CallAndReturn<double>(0.0)),
			TEXT("double return should execute through double-return optimized subclass")));

		FReflectedDispatchCall ObjectInvoker(*TestRunner, Actor, TEXT("ReturnObject"));
		ASSERT_THAT(IsTrue(ObjectInvoker.IsValid(), TEXT("ReturnObject should be invokable")));
		if (!ObjectInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(Actor, ObjectInvoker.CallAndReturn<AActor*>(nullptr),
			TEXT("object return should execute through object-return optimized subclass")));

		FReflectedDispatchCall StringInvoker(*TestRunner, Actor, TEXT("ReturnString"));
		ASSERT_THAT(IsTrue(StringInvoker.IsValid(), TEXT("ReturnString should be invokable")));
		if (!StringInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(FString(TEXT("shape")), StringInvoker.CallAndReturn<FString>(FString()),
			TEXT("FString return should execute through generic fallback subclass")));

		FReflectedDispatchCall IntArgInvoker(*TestRunner, Actor, TEXT("AcceptInt"));
		ASSERT_THAT(IsTrue(IntArgInvoker.IsValid(), TEXT("AcceptInt should be invokable")));
		if (!IntArgInvoker.IsValid())
		{
			return;
		}
		IntArgInvoker.AddParam<int32>(39);
		ASSERT_THAT(IsTrue(IntArgInvoker.Call(), TEXT("AcceptInt should execute through dword-arg optimized subclass")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StoredValue"), 39,
			TEXT("AcceptInt should update StoredValue"))));

		FReflectedDispatchCall DoubleArgInvoker(*TestRunner, Actor, TEXT("AcceptDouble"));
		ASSERT_THAT(IsTrue(DoubleArgInvoker.IsValid(), TEXT("AcceptDouble should be invokable")));
		if (!DoubleArgInvoker.IsValid())
		{
			return;
		}
		DoubleArgInvoker.AddParam<double>(40.0);
		ASSERT_THAT(IsTrue(DoubleArgInvoker.Call(), TEXT("AcceptDouble should execute through double-arg optimized subclass")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StoredValue"), 40,
			TEXT("AcceptDouble should update StoredValue"))));

		FReflectedDispatchCall ByteArgInvoker(*TestRunner, Actor, TEXT("AcceptByte"));
		ASSERT_THAT(IsTrue(ByteArgInvoker.IsValid(), TEXT("AcceptByte should be invokable")));
		if (!ByteArgInvoker.IsValid())
		{
			return;
		}
		ByteArgInvoker.AddParam<uint8>(41);
		ASSERT_THAT(IsTrue(ByteArgInvoker.Call(), TEXT("AcceptByte should execute through byte-arg optimized subclass")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StoredValue"), 41,
			TEXT("AcceptByte should update StoredValue"))));

		FReflectedDispatchCall RefArgInvoker(*TestRunner, Actor, TEXT("AcceptRef"));
		ASSERT_THAT(IsTrue(RefArgInvoker.IsValid(), TEXT("AcceptRef should be invokable")));
		if (!RefArgInvoker.IsValid())
		{
			return;
		}
		FProperty* RefSlotProperty = nullptr;
		void* RefSlot = nullptr;
		ASSERT_THAT(IsTrue(RefArgInvoker.AddParamSlot(RefSlotProperty, RefSlot),
			TEXT("AcceptRef should expose an out-ref parameter slot")));
		FIntProperty* RefIntProperty = CastField<FIntProperty>(RefSlotProperty);
		ASSERT_THAT(IsNotNull(RefIntProperty, TEXT("AcceptRef out-ref slot should be FIntProperty")));
		if (RefSlot == nullptr || RefIntProperty == nullptr)
		{
			return;
		}
		RefIntProperty->SetPropertyValue(RefSlot, 0);
		ASSERT_THAT(IsTrue(RefArgInvoker.Call(), TEXT("AcceptRef should execute through reference-arg optimized subclass")));
		ASSERT_THAT(AreEqual(42, RefIntProperty->GetPropertyValue(RefSlot),
			TEXT("AcceptRef should write the out-ref caller buffer")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StoredValue"), 42,
			TEXT("AcceptRef should update StoredValue"))));
	}
};
}
#endif
