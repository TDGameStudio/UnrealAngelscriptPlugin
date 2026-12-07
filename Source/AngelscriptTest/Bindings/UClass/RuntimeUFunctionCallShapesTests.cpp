#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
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
#include "UObject/PropertyOptional.h"
#include "Internationalization/Text.h"
#include "UObject/StructOnScope.h"
#include "UObject/NoExportTypes.h"
#include "Templates/SubclassOf.h"
#include <type_traits>

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptUFunctionCallShapesTests
{
    struct FUFunctionCallShapesFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-ufunction-call-shapes")/Id);
        FAngelscriptEngine Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write UFunction call-shapes script"); return false; }
            FAngelscriptEngineStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASUFunctionCallShapes_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing UFunction call-shapes Actor class"); return false; }
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASUFunctionCallShapes_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing UFunction call-shapes World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set UFunction call-shapes GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FUFunctionCallShapesFixture()
        {
            if(!World) return;
            if(World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown) World->BeginTearingDown();
            if(Instance) Instance->Shutdown();
            GEngine->ShutdownWorldNetDriver(World); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };

    // Own initialized UE parameter storage for both value inputs and output slots.
    struct FReflectedCallShapesCall
    {
        FAutomationTestBase& Test;
        UObject* Target=nullptr;
        UFunction* Function=nullptr;
        TUniquePtr<FStructOnScope> Parameters;
        TArray<FProperty*> Inputs;
        int32 NextInput=0;
        bool Valid=false;
        FReflectedCallShapesCall(FAutomationTestBase& InTest,UObject* InTarget,FName Name):Test(InTest),Target(InTarget)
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
            if constexpr(std::is_same_v<ValueType,bool>)
            {
                const auto* Typed=CastField<FBoolProperty>(Property);
                if(!Test.TestNotNull(TEXT("bool input requires FBoolProperty"),Typed)){Valid=false;return;}
                Typed->SetPropertyValue(Slot,Value);
            }
            else if constexpr(std::is_same_v<ValueType,uint8>)
            {
                const auto* Typed=CastField<FByteProperty>(Property);
                if(!Test.TestNotNull(TEXT("uint8 input requires FByteProperty"),Typed)){Valid=false;return;}
                Typed->SetPropertyValue(Slot,Value);
            }
            else if constexpr(std::is_same_v<ValueType,int32>)
            {
                const auto* Typed=CastField<FIntProperty>(Property);
                if(!Test.TestNotNull(TEXT("int32 input requires FIntProperty"),Typed)){Valid=false;return;}
                Typed->SetPropertyValue(Slot,Value);
            }
            else if constexpr(std::is_same_v<ValueType,double>)
            {
                const auto* Typed=CastField<FDoubleProperty>(Property);
                if(!Test.TestNotNull(TEXT("double input requires FDoubleProperty"),Typed)){Valid=false;return;}
                Typed->SetPropertyValue(Slot,Value);
            }
            else if constexpr(std::is_same_v<ValueType,FName>)
            {
                const auto* Typed=CastField<FNameProperty>(Property);
                if(!Test.TestNotNull(TEXT("FName input requires FNameProperty"),Typed)){Valid=false;return;}
                Typed->SetPropertyValue(Slot,Value);
            }
            else if constexpr(std::is_same_v<ValueType,FString>)
            {
                const auto* Typed=CastField<FStrProperty>(Property);
                if(!Test.TestNotNull(TEXT("FString input requires FStrProperty"),Typed)){Valid=false;return;}
                Typed->SetPropertyValue(Slot,Value);
            }
            else if constexpr(std::is_same_v<ValueType,FText>)
            {
                const auto* Typed=CastField<FTextProperty>(Property);
                if(!Test.TestNotNull(TEXT("FText input requires FTextProperty"),Typed)){Valid=false;return;}
                Typed->SetPropertyValue(Slot,Value);
            }
            else if constexpr(std::is_same_v<ValueType,FVector>||std::is_same_v<ValueType,FLinearColor>)
            {
                const auto* Typed=CastField<FStructProperty>(Property);
                if(!Test.TestNotNull(TEXT("Native struct input requires FStructProperty"),Typed)
                    ||!Test.TestEqual(TEXT("Native input must retain its exact struct type"),Typed->Struct.Get(),TBaseStructure<ValueType>::Get())){Valid=false;return;}
                Typed->CopyCompleteValue(Slot,&Value);
            }
            else if constexpr(std::is_pointer_v<ValueType>)
            {
                static_assert(std::is_base_of_v<UObject,std::remove_pointer_t<ValueType>>,"Only UObject pointers are supported");
                const auto* Typed=CastField<FObjectPropertyBase>(Property);
                if(!Test.TestNotNull(TEXT("Object input requires FObjectPropertyBase"),Typed)){Valid=false;return;}
                Typed->SetObjectPropertyValue(Slot,Value);
            }
            else
            {
                static_assert(std::is_same_v<ValueType,TSubclassOf<AActor>>,"This fixture accepts TSubclassOf<AActor>");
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
            if(!Call()) return Fallback;
            const auto* Return=CastField<FIntProperty>(Function->GetReturnProperty());
            if(!Test.TestNotNull(TEXT("Reflected int return property must exist"),Return)) return Fallback;
            return ReturnType(Return->GetPropertyValue_InContainer(GetParamsMemory()));
        }
    };
    UFunction* FindFunctionForTest(UClass* Class,FName Name){return Class?Class->FindFunctionByName(Name):nullptr;}
    FProperty* FindParameterForTest(UFunction* Function,FName Name){return Function?FindFProperty<FProperty>(Function,Name):nullptr;}
    template<typename PropertyType,typename ValueType>
    bool VerifyByPath(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name,ValueType Expected,const TCHAR* Message)
    {
        const auto* Property=Object?FindFProperty<PropertyType>(Object->GetClass(),Name):nullptr;
        return Test.TestNotNull(Name,Property)&&Test.TestEqual(Message,Property->GetPropertyValue_InContainer(Object),Expected);
    }
    template<typename ValueType>
    bool GetStructByPath(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name,ValueType& Out)
    {
        const auto* Property=Object?FindFProperty<FStructProperty>(Object->GetClass(),Name):nullptr;
        if(!Test.TestNotNull(Name,Property)||!Test.TestEqual(TEXT("Reflected field must retain native struct type"),Property->Struct.Get(),TBaseStructure<ValueType>::Get()))return false;
        Out=*Property->ContainerPtrToValuePtr<ValueType>(Object);return true;
    }
    bool HasAllFunctionFlags(const UFunction* Function,EFunctionFlags Flags){return Function&&Function->HasAllFunctionFlags(Flags);}
    bool VerifyPayloadStructValue(FAutomationTestBase& Test,const FStructProperty& Property,const void* Address,int32 Count,const FString& Label,const TCHAR* Prefix)
    {
        const auto* CountProperty=FindFProperty<FIntProperty>(Property.Struct,TEXT("Count"));
        const auto* LabelProperty=FindFProperty<FStrProperty>(Property.Struct,TEXT("Label"));
        if(!Test.TestNotNull(TEXT("payload struct should expose Count"),CountProperty)||!Test.TestNotNull(TEXT("payload struct should expose Label"),LabelProperty))return false;
        return Test.TestEqual(*FString::Printf(TEXT("%s Count should match"),Prefix),CountProperty->GetPropertyValue_InContainer(Address),Count)
            &&Test.TestEqual(*FString::Printf(TEXT("%s Label should match"),Prefix),LabelProperty->GetPropertyValue_InContainer(Address),Label);
    }
    bool WritePayloadStructValue(FAutomationTestBase& Test,const FStructProperty& Property,void* Address,int32 Count,const FString& Label)
    {
        const auto* CountProperty=FindFProperty<FIntProperty>(Property.Struct,TEXT("Count"));
        const auto* LabelProperty=FindFProperty<FStrProperty>(Property.Struct,TEXT("Label"));
        if(!Test.TestNotNull(TEXT("payload struct should expose Count"),CountProperty)||!Test.TestNotNull(TEXT("payload struct should expose Label"),LabelProperty))return false;
        CountProperty->SetPropertyValue_InContainer(Address,Count);LabelProperty->SetPropertyValue_InContainer(Address,Label);return true;
    }
    bool GetObjectByPath(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name,UObject*& Out)
    {
        const auto* Property=Object?FindFProperty<FObjectPropertyBase>(Object->GetClass(),Name):nullptr;
        if(!Test.TestNotNull(Name,Property))return false;
        Out=Property->GetObjectPropertyValue_InContainer(Object);return true;
    }
TEST_CLASS_WITH_FLAGS(UFunctionCallShapes,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::DelegateParameterReflectionAndRuntimeMatrix.
	TEST_METHOD(DelegateParameterReflectionAndRuntimeMatrix)
	{

        const FString ScriptSource=TEXT(R"AS(
			DECLARE_DYNAMIC_DELEGATE_RetVal_TwoParams(int, FCoverageUFunctionComputeDelegate, int, Value, const FString&, Label);

			UCLASS()
			class ACoverageUFunctionDelegateActor : AActor
			{
				UPROPERTY()
				int LastDelegateResult = 0;

				UPROPERTY()
				FString LastDelegateLabel;

				UFUNCTION(BlueprintCallable, Category="Coverage|Delegate")
				int AcceptDelegate(FCoverageUFunctionComputeDelegate Callback)
				{
					if (!Callback.IsBound())
					{
						LastDelegateResult = -1;
						return -1;
					}

					LastDelegateResult = Callback.Execute(20, "DelegateLabel");
					return LastDelegateResult;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Delegate")
				int ComputeFromDelegate(int Value, FString Label)
				{
					LastDelegateLabel = Label;
					return Value + Label.Len() + 9;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Delegate")
				int ExerciseDelegateParameter()
				{
					FCoverageUFunctionComputeDelegate Callback;
					Callback.BindUFunction(this, n"ComputeFromDelegate");
					return AcceptDelegate(Callback);
				}
			}
			)AS");
        FUFunctionCallShapesFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionDelegateParameter.as"),TEXT("ACoverageUFunctionDelegateActor"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionDelegateActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("delegate-parameter UFUNCTION actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* AcceptDelegate = FindFunctionForTest(ScriptClass, TEXT("AcceptDelegate"));
		UFunction* ComputeFromDelegate = FindFunctionForTest(ScriptClass, TEXT("ComputeFromDelegate"));
		UFunction* ExerciseDelegateParameter = FindFunctionForTest(ScriptClass, TEXT("ExerciseDelegateParameter"));
		ASSERT_THAT(IsNotNull(AcceptDelegate, TEXT("delegate consumer UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ComputeFromDelegate, TEXT("delegate target UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ExerciseDelegateParameter, TEXT("delegate exercise UFUNCTION should be generated")));
		if (AcceptDelegate == nullptr || ComputeFromDelegate == nullptr || ExerciseDelegateParameter == nullptr)
		{
			return;
		}

		FDelegateProperty* CallbackParam = CastField<FDelegateProperty>(FindParameterForTest(AcceptDelegate, TEXT("Callback")));
		FIntProperty* AcceptReturn = CastField<FIntProperty>(FindParameterForTest(AcceptDelegate, TEXT("ReturnValue")));
		ASSERT_THAT(IsNotNull(CallbackParam, TEXT("delegate UFUNCTION parameter should reflect as FDelegateProperty")));
		ASSERT_THAT(IsNotNull(AcceptReturn, TEXT("delegate consumer return should reflect as FIntProperty")));
		if (CallbackParam == nullptr || AcceptReturn == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsNotNull(CallbackParam->SignatureFunction,
			TEXT("delegate UFUNCTION parameter should keep its generated signature function")));
		if (CallbackParam->SignatureFunction == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsNotNull(FindFProperty<FIntProperty>(CallbackParam->SignatureFunction, TEXT("Value")),
			TEXT("delegate parameter signature should expose int input")));
		ASSERT_THAT(IsNotNull(FindFProperty<FStrProperty>(CallbackParam->SignatureFunction, TEXT("Label")),
			TEXT("delegate parameter signature should expose FString input")));
		ASSERT_THAT(IsNotNull(FindFProperty<FIntProperty>(CallbackParam->SignatureFunction, TEXT("ReturnValue")),
			TEXT("delegate parameter signature should expose int return")));

		FStrProperty* ComputeLabelParam = CastField<FStrProperty>(FindParameterForTest(ComputeFromDelegate, TEXT("Label")));
		ASSERT_THAT(IsNotNull(ComputeLabelParam,
			TEXT("delegate target FString parameter should reflect as FStrProperty")));
		if (ComputeLabelParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsFalse(ComputeLabelParam->HasAnyPropertyFlags(CPF_ConstParm | CPF_OutParm | CPF_ReferenceParm),
			TEXT("by-value FString delegate target parameter should match the delegate signature without reference flags")));

		AActor* Actor=Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("delegate-parameter UFUNCTION actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedCallShapesCall ExerciseInvoker(*TestRunner, Actor, TEXT("ExerciseDelegateParameter"));
		ASSERT_THAT(IsTrue(ExerciseInvoker.IsValid(), TEXT("ExerciseDelegateParameter should be invokable")));
		if (!ExerciseInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(42, ExerciseInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("delegate UFUNCTION parameter should execute a bound script callback")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastDelegateResult"), 42,
			TEXT("delegate UFUNCTION parameter should update result state"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("LastDelegateLabel"), FString(TEXT("DelegateLabel")),
			TEXT("delegate UFUNCTION parameter should pass FString payload to callback"))));
	}

    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::AdvancedFunctionMetadataAndRuntimeMatrix.
	TEST_METHOD(AdvancedFunctionMetadataAndRuntimeMatrix)
	{

        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionAdvancedMetadataActor : AActor
			{
				UPROPERTY()
				int LastScore = 0;

				UFUNCTION(BlueprintCallable, BlueprintProtected, Category="Coverage|AdvancedMeta", meta=(ScriptName="CoverageRenamedAction", DeprecatedFunction, DeprecationMessage="Use ReplacementAction", DevelopmentOnly, BlueprintInternalUseOnly, DefaultToSelf="Target", HidePin="Target", AutoCreateRefTerm="Label", DeterminesOutputType="RequestedClass", ExpandEnumAsExecs="ExecResult", CustomCoverageKey="CustomValue"))
				int MetadataRichAction(UObject Target, UClass RequestedClass, FString Label, int RequiredValue, int OptionalValue = 5)
				{
					LastScore = (Target != nullptr ? 1 : 0)
						+ (RequestedClass != nullptr ? 2 : 0)
						+ Label.Len()
						+ RequiredValue
						+ OptionalValue;
					return LastScore;
				}

				UFUNCTION(BlueprintCallable, meta=(EditorOnly))
				void EditorOnlyMetaAction()
				{
				}
			}
			)AS");
        FUFunctionCallShapesFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionAdvancedMetadataRuntime.as"),TEXT("ACoverageUFunctionAdvancedMetadataActor"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionAdvancedMetadataActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("advanced metadata UFUNCTION actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* MetadataRichAction = FindFunctionForTest(ScriptClass, TEXT("MetadataRichAction"));
		UFunction* EditorOnlyMetaAction = FindFunctionForTest(ScriptClass, TEXT("EditorOnlyMetaAction"));
		ASSERT_THAT(IsNotNull(MetadataRichAction, TEXT("metadata-rich UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(EditorOnlyMetaAction, TEXT("EditorOnly metadata UFUNCTION should be generated")));
		if (MetadataRichAction == nullptr || EditorOnlyMetaAction == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(MetadataRichAction->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("metadata-rich UFUNCTION should remain BlueprintCallable")));
		ASSERT_THAT(IsTrue(MetadataRichAction->HasMetaData(TEXT("BlueprintProtected")),
			TEXT("BlueprintProtected should round-trip as UFunction metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("Coverage|AdvancedMeta")), MetadataRichAction->GetMetaData(TEXT("Category")),
			TEXT("advanced UFUNCTION Category metadata should be preserved")));
		ASSERT_THAT(AreEqual(FString(TEXT("CoverageRenamedAction")), MetadataRichAction->GetMetaData(TEXT("ScriptName")),
			TEXT("ScriptName metadata should be preserved as opaque metadata without renaming the generated UFunction")));
		ASSERT_THAT(IsNull(FindFunctionForTest(ScriptClass, TEXT("CoverageRenamedAction")),
			TEXT("ScriptName metadata must be ignored for binding and must not create a renamed UFunction alias")));
		ASSERT_THAT(IsTrue(MetadataRichAction->HasMetaData(TEXT("DeprecatedFunction")),
			TEXT("DeprecatedFunction metadata should be preserved")));
		ASSERT_THAT(AreEqual(FString(TEXT("Use ReplacementAction")), MetadataRichAction->GetMetaData(TEXT("DeprecationMessage")),
			TEXT("DeprecationMessage metadata should be preserved")));
		ASSERT_THAT(IsTrue(MetadataRichAction->HasMetaData(TEXT("DevelopmentOnly")),
			TEXT("DevelopmentOnly metadata should round-trip through meta")));
		ASSERT_THAT(IsTrue(MetadataRichAction->HasMetaData(TEXT("BlueprintInternalUseOnly")),
			TEXT("BlueprintInternalUseOnly metadata should round-trip through meta")));
		ASSERT_THAT(AreEqual(FString(TEXT("Target")), MetadataRichAction->GetMetaData(TEXT("DefaultToSelf")),
			TEXT("DefaultToSelf metadata should be preserved")));
		ASSERT_THAT(AreEqual(FString(TEXT("Target")), MetadataRichAction->GetMetaData(TEXT("HidePin")),
			TEXT("HidePin metadata should be preserved")));
		ASSERT_THAT(AreEqual(FString(TEXT("Label")), MetadataRichAction->GetMetaData(TEXT("AutoCreateRefTerm")),
			TEXT("AutoCreateRefTerm metadata should be preserved")));
		ASSERT_THAT(AreEqual(FString(TEXT("RequestedClass")), MetadataRichAction->GetMetaData(TEXT("DeterminesOutputType")),
			TEXT("DeterminesOutputType metadata should be preserved")));
		ASSERT_THAT(AreEqual(FString(TEXT("ExecResult")), MetadataRichAction->GetMetaData(TEXT("ExpandEnumAsExecs")),
			TEXT("ExpandEnumAsExecs metadata should be preserved")));
		ASSERT_THAT(AreEqual(FString(TEXT("CustomValue")), MetadataRichAction->GetMetaData(TEXT("CustomCoverageKey")),
			TEXT("custom UFUNCTION metadata should be preserved")));
		ASSERT_THAT(IsTrue(EditorOnlyMetaAction->HasAnyFunctionFlags(FUNC_EditorOnly),
			TEXT("meta=(EditorOnly) should set FUNC_EditorOnly on UFunctions")));

		FObjectProperty* TargetParam = CastField<FObjectProperty>(FindParameterForTest(MetadataRichAction, TEXT("Target")));
		FClassProperty* RequestedClassParam = CastField<FClassProperty>(FindParameterForTest(MetadataRichAction, TEXT("RequestedClass")));
		FStrProperty* LabelParam = CastField<FStrProperty>(FindParameterForTest(MetadataRichAction, TEXT("Label")));
		FIntProperty* RequiredParam = CastField<FIntProperty>(FindParameterForTest(MetadataRichAction, TEXT("RequiredValue")));
		FIntProperty* OptionalParam = CastField<FIntProperty>(FindParameterForTest(MetadataRichAction, TEXT("OptionalValue")));
		FIntProperty* ReturnParam = CastField<FIntProperty>(FindParameterForTest(MetadataRichAction, TEXT("ReturnValue")));
		ASSERT_THAT(IsNotNull(TargetParam, TEXT("DefaultToSelf target parameter should reflect as FObjectProperty")));
		ASSERT_THAT(IsNotNull(RequestedClassParam, TEXT("DeterminesOutputType parameter should reflect as FClassProperty")));
		ASSERT_THAT(IsNotNull(LabelParam, TEXT("AutoCreateRefTerm FString parameter should reflect as FStrProperty")));
		ASSERT_THAT(IsNotNull(RequiredParam, TEXT("required int parameter should reflect as FIntProperty")));
		ASSERT_THAT(IsNotNull(OptionalParam, TEXT("defaulted int parameter should reflect as FIntProperty")));
		ASSERT_THAT(IsNotNull(ReturnParam, TEXT("metadata-rich return should reflect as FIntProperty")));
		if (TargetParam == nullptr || RequestedClassParam == nullptr || LabelParam == nullptr
			|| RequiredParam == nullptr || OptionalParam == nullptr || ReturnParam == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(UObject::StaticClass(), TargetParam->PropertyClass.Get(),
			TEXT("DefaultToSelf target parameter should preserve UObject class")));
		ASSERT_THAT(AreEqual(UObject::StaticClass(), RequestedClassParam->MetaClass.Get(),
			TEXT("DeterminesOutputType UClass parameter should allow UObject classes")));
		ASSERT_THAT(AreEqual(FString(TEXT("5")), MetadataRichAction->GetMetaData(TEXT("CPP_Default_OptionalValue")),
			TEXT("metadata-rich UFUNCTION default parameter should round-trip")));
		ASSERT_THAT(IsTrue(ReturnParam->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("metadata-rich return should carry CPF_ReturnParm")));

		AActor* Actor=Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("advanced metadata UFUNCTION actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedCallShapesCall Invoker(*TestRunner, Actor, TEXT("MetadataRichAction"));
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("MetadataRichAction should be invokable")));
		if (!Invoker.IsValid())
		{
			return;
		}
		Invoker.AddParam<UObject*>(Actor);
		Invoker.AddParam<UClass*>(ScriptClass);
		Invoker.AddParam<FString>(FString(TEXT("Meta")));
		Invoker.AddParam<int32>(30);
		Invoker.AddParam<int32>(5);
		ASSERT_THAT(AreEqual(42, Invoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("metadata-rich UFUNCTION should execute through reflection")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastScore"), 42,
			TEXT("metadata-rich UFUNCTION should update reflected state"))));
	}

    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::ScriptStructParameterDirectionAndReturnMatrix.
	TEST_METHOD(ScriptStructParameterDirectionAndReturnMatrix)
	{

        const FString ScriptSource=TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FUFunctionDirectionPayload
			{
				UPROPERTY()
				int Count = 0;

				UPROPERTY()
				FString Label;
			}

			UCLASS()
			class ACoverageUFunctionStructDirectionActor : AActor
			{
				UPROPERTY()
				FUFunctionDirectionPayload LastValue;

				UPROPERTY()
				FUFunctionDirectionPayload LastConstRef;

				UPROPERTY()
				bool bInoutSawOriginal = false;

				UFUNCTION(BlueprintCallable, Category="Coverage|StructDirections")
				int AcceptValue(FUFunctionDirectionPayload Payload)
				{
					LastValue = Payload;
					return Payload.Count + Payload.Label.Len();
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|StructDirections")
				int AcceptConstRef(const FUFunctionDirectionPayload&in Payload)
				{
					LastConstRef = Payload;
					return Payload.Count + Payload.Label.Len();
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|StructDirections")
				void FillOut(FUFunctionDirectionPayload&out Payload)
				{
					Payload.Count = 42;
					Payload.Label = "OutPayload";
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|StructDirections")
				int MutateInout(FUFunctionDirectionPayload&inout Payload)
				{
					bInoutSawOriginal = Payload.Count == 10 && Payload.Label == "Input";
					Payload.Count += 19;
					Payload.Label += "|Mutated";
					return Payload.Count + Payload.Label.Len();
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|StructDirections")
				FUFunctionDirectionPayload ReturnPayload()
				{
					FUFunctionDirectionPayload Payload;
					Payload.Count = 42;
					Payload.Label = "ReturnPayload";
					return Payload;
				}
			}
			)AS");
        FUFunctionCallShapesFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionStructParameterDirections.as"),TEXT("ACoverageUFunctionStructDirectionActor"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionStructDirectionActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("struct-direction UFUNCTION actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* AcceptValue = FindFunctionForTest(ScriptClass, TEXT("AcceptValue"));
		UFunction* AcceptConstRef = FindFunctionForTest(ScriptClass, TEXT("AcceptConstRef"));
		UFunction* FillOut = FindFunctionForTest(ScriptClass, TEXT("FillOut"));
		UFunction* MutateInout = FindFunctionForTest(ScriptClass, TEXT("MutateInout"));
		UFunction* ReturnPayload = FindFunctionForTest(ScriptClass, TEXT("ReturnPayload"));
		ASSERT_THAT(IsNotNull(AcceptValue, TEXT("struct value UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(AcceptConstRef, TEXT("struct const-ref UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(FillOut, TEXT("struct out UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(MutateInout, TEXT("struct inout UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ReturnPayload, TEXT("struct return UFUNCTION should be generated")));
		if (AcceptValue == nullptr || AcceptConstRef == nullptr || FillOut == nullptr || MutateInout == nullptr || ReturnPayload == nullptr)
		{
			return;
		}

		FStructProperty* ValueParam = CastField<FStructProperty>(FindParameterForTest(AcceptValue, TEXT("Payload")));
		FStructProperty* ConstRefParam = CastField<FStructProperty>(FindParameterForTest(AcceptConstRef, TEXT("Payload")));
		FStructProperty* OutParam = CastField<FStructProperty>(FindParameterForTest(FillOut, TEXT("Payload")));
		FStructProperty* InoutParam = CastField<FStructProperty>(FindParameterForTest(MutateInout, TEXT("Payload")));
		FStructProperty* ReturnParam = CastField<FStructProperty>(FindParameterForTest(ReturnPayload, TEXT("ReturnValue")));
		ASSERT_THAT(IsNotNull(ValueParam, TEXT("AS USTRUCT value parameter should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(ConstRefParam, TEXT("AS USTRUCT const-ref parameter should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(OutParam, TEXT("AS USTRUCT out parameter should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(InoutParam, TEXT("AS USTRUCT inout parameter should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(ReturnParam, TEXT("AS USTRUCT return should reflect as FStructProperty")));
		if (ValueParam == nullptr || ConstRefParam == nullptr || OutParam == nullptr || InoutParam == nullptr || ReturnParam == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(ValueParam->Struct.Get(), ConstRefParam->Struct.Get(),
			TEXT("value and const-ref struct parameters should use the same generated UScriptStruct")));
		ASSERT_THAT(AreEqual(ValueParam->Struct.Get(), OutParam->Struct.Get(),
			TEXT("value and out struct parameters should use the same generated UScriptStruct")));
		ASSERT_THAT(AreEqual(ValueParam->Struct.Get(), InoutParam->Struct.Get(),
			TEXT("value and inout struct parameters should use the same generated UScriptStruct")));
		ASSERT_THAT(AreEqual(ValueParam->Struct.Get(), ReturnParam->Struct.Get(),
			TEXT("value parameter and return should use the same generated UScriptStruct")));
		ASSERT_THAT(IsFalse(ValueParam->HasAnyPropertyFlags(CPF_OutParm | CPF_ConstParm | CPF_ReturnParm),
			TEXT("AS USTRUCT value parameter should remain a plain input")));
		ASSERT_THAT(IsTrue(ConstRefParam->HasAllPropertyFlags(CPF_ConstParm | CPF_OutParm | CPF_ReferenceParm),
			TEXT("AS USTRUCT const-ref parameter should carry const/out/reference flags")));
		ASSERT_THAT(IsTrue(OutParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("AS USTRUCT out parameter should carry CPF_OutParm")));
		ASSERT_THAT(IsFalse(OutParam->HasAnyPropertyFlags(CPF_ConstParm | CPF_ReturnParm),
			TEXT("AS USTRUCT out parameter should not carry const or return flags")));
		ASSERT_THAT(IsTrue(InoutParam->HasAllPropertyFlags(CPF_OutParm | CPF_ReferenceParm),
			TEXT("AS USTRUCT inout parameter should carry out/reference flags")));
		ASSERT_THAT(IsTrue(ReturnParam->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("AS USTRUCT return should carry CPF_ReturnParm")));

		AActor* Actor=Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("struct-direction UFUNCTION actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedCallShapesCall ValueInvoker(*TestRunner, Actor, TEXT("AcceptValue"));
		ASSERT_THAT(IsTrue(ValueInvoker.IsValid(), TEXT("AcceptValue should be invokable")));
		if (!ValueInvoker.IsValid())
		{
			return;
		}
		FProperty* ParamProperty = nullptr;
		void* ParamSlot = nullptr;
		ASSERT_THAT(IsTrue(ValueInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("AcceptValue should expose a struct value parameter slot")));
		FStructProperty* RuntimeValueParam = CastField<FStructProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(RuntimeValueParam, TEXT("AcceptValue runtime slot should be FStructProperty")));
		if (ParamSlot == nullptr || RuntimeValueParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(WritePayloadStructValue(*TestRunner, *RuntimeValueParam, ParamSlot, 37, FString(TEXT("Value")))));
		ASSERT_THAT(AreEqual(42, ValueInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("AS USTRUCT value parameter should execute through reflection")));

		FReflectedCallShapesCall ConstRefInvoker(*TestRunner, Actor, TEXT("AcceptConstRef"));
		ASSERT_THAT(IsTrue(ConstRefInvoker.IsValid(), TEXT("AcceptConstRef should be invokable")));
		if (!ConstRefInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ConstRefInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("AcceptConstRef should expose a struct const-ref parameter slot")));
		FStructProperty* RuntimeConstRefParam = CastField<FStructProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(RuntimeConstRefParam, TEXT("AcceptConstRef runtime slot should be FStructProperty")));
		if (ParamSlot == nullptr || RuntimeConstRefParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(WritePayloadStructValue(*TestRunner, *RuntimeConstRefParam, ParamSlot, 34, FString(TEXT("ConstRef")))));
		ASSERT_THAT(AreEqual(42, ConstRefInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("AS USTRUCT const-ref parameter should execute through reflection")));

		FReflectedCallShapesCall OutInvoker(*TestRunner, Actor, TEXT("FillOut"));
		ASSERT_THAT(IsTrue(OutInvoker.IsValid(), TEXT("FillOut should be invokable")));
		if (!OutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(OutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("FillOut should expose a struct out parameter slot")));
		FStructProperty* RuntimeOutParam = CastField<FStructProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(RuntimeOutParam, TEXT("FillOut runtime slot should be FStructProperty")));
		if (ParamSlot == nullptr || RuntimeOutParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(OutInvoker.Call(), TEXT("AS USTRUCT out parameter should execute through reflection")));
		ASSERT_THAT(IsTrue(VerifyPayloadStructValue(*TestRunner, *RuntimeOutParam, ParamSlot, 42, FString(TEXT("OutPayload")),
			TEXT("AS USTRUCT out parameter"))));

		FReflectedCallShapesCall InoutInvoker(*TestRunner, Actor, TEXT("MutateInout"));
		ASSERT_THAT(IsTrue(InoutInvoker.IsValid(), TEXT("MutateInout should be invokable")));
		if (!InoutInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(InoutInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("MutateInout should expose a struct inout parameter slot")));
		FStructProperty* RuntimeInoutParam = CastField<FStructProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(RuntimeInoutParam, TEXT("MutateInout runtime slot should be FStructProperty")));
		if (ParamSlot == nullptr || RuntimeInoutParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(WritePayloadStructValue(*TestRunner, *RuntimeInoutParam, ParamSlot, 10, FString(TEXT("Input")))));
		ASSERT_THAT(AreEqual(42, InoutInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("AS USTRUCT inout parameter should execute through reflection")));
		ASSERT_THAT(IsTrue(VerifyPayloadStructValue(*TestRunner, *RuntimeInoutParam, ParamSlot, 29, FString(TEXT("Input|Mutated")),
			TEXT("AS USTRUCT inout parameter"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bInoutSawOriginal"), true,
			TEXT("AS USTRUCT inout parameter should read caller-provided fields before mutation"))));

		FReflectedCallShapesCall ReturnInvoker(*TestRunner, Actor, TEXT("ReturnPayload"));
		ASSERT_THAT(IsTrue(ReturnInvoker.IsValid(), TEXT("ReturnPayload should be invokable")));
		if (!ReturnInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ReturnInvoker.Call(), TEXT("AS USTRUCT return should execute through reflection")));
		void* ReturnSlot = ReturnParam->ContainerPtrToValuePtr<void>(ReturnInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnSlot, TEXT("AS USTRUCT return slot should be readable")));
		if (ReturnSlot == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(VerifyPayloadStructValue(*TestRunner, *ReturnParam, ReturnSlot, 42, FString(TEXT("ReturnPayload")),
			TEXT("AS USTRUCT return"))));
	}

    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::OptionalReturnReflectionMatrix.
	TEST_METHOD(OptionalReturnReflectionMatrix)
	{

        const FString ScriptSource=TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FUFunctionOptionalPayload
			{
				UPROPERTY()
				int Count = 0;

				UPROPERTY()
				FString Label;
			}

			UCLASS()
			class ACoverageUFunctionOptionalReturnActor : AActor
			{
				UPROPERTY()
				bool bSetIntObserved = false;

				UPROPERTY()
				bool bEmptyIntObserved = false;

				UPROPERTY()
				bool bSetPayloadObserved = false;

				UPROPERTY()
				bool bEmptyPayloadObserved = false;

				UFUNCTION(BlueprintCallable, Category="Coverage|Optional")
				TOptional<int> ReturnSetInt()
				{
					TOptional<int> Result;
					Result.Set(42);
					bSetIntObserved = Result.IsSet() && Result.GetValue() == 42;
					return Result;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Optional")
				TOptional<int> ReturnEmptyInt()
				{
					TOptional<int> Result;
					bEmptyIntObserved = !Result.IsSet();
					return Result;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Optional")
				TOptional<FUFunctionOptionalPayload> ReturnSetPayload()
				{
					FUFunctionOptionalPayload Payload;
					Payload.Count = 42;
					Payload.Label = "OptionalPayload";

					TOptional<FUFunctionOptionalPayload> Result;
					Result.Set(Payload);
					bSetPayloadObserved = Result.IsSet()
						&& Result.GetValue().Count == 42
						&& Result.GetValue().Label == "OptionalPayload";
					return Result;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Optional")
				TOptional<FUFunctionOptionalPayload> ReturnEmptyPayload()
				{
					TOptional<FUFunctionOptionalPayload> Result;
					bEmptyPayloadObserved = !Result.IsSet();
					return Result;
				}
			}
			)AS");
        FUFunctionCallShapesFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionOptionalReturnMatrix.as"),TEXT("ACoverageUFunctionOptionalReturnActor"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionOptionalReturnActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("optional-return UFUNCTION actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* ReturnSetInt = FindFunctionForTest(ScriptClass, TEXT("ReturnSetInt"));
		UFunction* ReturnEmptyInt = FindFunctionForTest(ScriptClass, TEXT("ReturnEmptyInt"));
		UFunction* ReturnSetPayload = FindFunctionForTest(ScriptClass, TEXT("ReturnSetPayload"));
		UFunction* ReturnEmptyPayload = FindFunctionForTest(ScriptClass, TEXT("ReturnEmptyPayload"));
		ASSERT_THAT(IsNotNull(ReturnSetInt, TEXT("TOptional<int> set return UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ReturnEmptyInt, TEXT("TOptional<int> empty return UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ReturnSetPayload, TEXT("TOptional<USTRUCT> set return UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ReturnEmptyPayload, TEXT("TOptional<USTRUCT> empty return UFUNCTION should be generated")));
		if (ReturnSetInt == nullptr || ReturnEmptyInt == nullptr || ReturnSetPayload == nullptr || ReturnEmptyPayload == nullptr)
		{
			return;
		}

		FOptionalProperty* SetIntReturn = CastField<FOptionalProperty>(ReturnSetInt->GetReturnProperty());
		FOptionalProperty* EmptyIntReturn = CastField<FOptionalProperty>(ReturnEmptyInt->GetReturnProperty());
		FOptionalProperty* SetPayloadReturn = CastField<FOptionalProperty>(ReturnSetPayload->GetReturnProperty());
		FOptionalProperty* EmptyPayloadReturn = CastField<FOptionalProperty>(ReturnEmptyPayload->GetReturnProperty());
		ASSERT_THAT(IsNotNull(SetIntReturn, TEXT("TOptional<int> set return should reflect as FOptionalProperty")));
		ASSERT_THAT(IsNotNull(EmptyIntReturn, TEXT("TOptional<int> empty return should reflect as FOptionalProperty")));
		ASSERT_THAT(IsNotNull(SetPayloadReturn, TEXT("TOptional<USTRUCT> set return should reflect as FOptionalProperty")));
		ASSERT_THAT(IsNotNull(EmptyPayloadReturn, TEXT("TOptional<USTRUCT> empty return should reflect as FOptionalProperty")));
		if (SetIntReturn == nullptr || EmptyIntReturn == nullptr || SetPayloadReturn == nullptr || EmptyPayloadReturn == nullptr)
		{
			return;
		}

		FIntProperty* SetIntInner = CastField<FIntProperty>(SetIntReturn->GetValueProperty());
		FIntProperty* EmptyIntInner = CastField<FIntProperty>(EmptyIntReturn->GetValueProperty());
		FStructProperty* SetPayloadInner = CastField<FStructProperty>(SetPayloadReturn->GetValueProperty());
		FStructProperty* EmptyPayloadInner = CastField<FStructProperty>(EmptyPayloadReturn->GetValueProperty());
		ASSERT_THAT(IsNotNull(SetIntInner, TEXT("TOptional<int> set return inner should be FIntProperty")));
		ASSERT_THAT(IsNotNull(EmptyIntInner, TEXT("TOptional<int> empty return inner should be FIntProperty")));
		ASSERT_THAT(IsNotNull(SetPayloadInner, TEXT("TOptional<USTRUCT> set return inner should be FStructProperty")));
		ASSERT_THAT(IsNotNull(EmptyPayloadInner, TEXT("TOptional<USTRUCT> empty return inner should be FStructProperty")));
		if (SetIntInner == nullptr || EmptyIntInner == nullptr || SetPayloadInner == nullptr || EmptyPayloadInner == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(SetPayloadInner->Struct.Get(), EmptyPayloadInner->Struct.Get(),
			TEXT("set and empty TOptional<USTRUCT> returns should use the same generated UScriptStruct")));
		ASSERT_THAT(IsTrue(SetIntReturn->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("TOptional<int> return should carry CPF_ReturnParm")));
		ASSERT_THAT(IsTrue(SetPayloadReturn->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("TOptional<USTRUCT> return should carry CPF_ReturnParm")));

		AActor* Actor=Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("optional-return UFUNCTION actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedCallShapesCall SetIntInvoker(*TestRunner, Actor, TEXT("ReturnSetInt"));
		ASSERT_THAT(IsTrue(SetIntInvoker.IsValid(), TEXT("ReturnSetInt should be invokable")));
		if (!SetIntInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(SetIntInvoker.Call(), TEXT("ReturnSetInt should execute through reflection")));
		void* OptionalSlot = SetIntReturn->ContainerPtrToValuePtr<void>(SetIntInvoker.GetParamsMemory());
		ASSERT_THAT(IsTrue(SetIntReturn->IsSet(OptionalSlot), TEXT("TOptional<int> set return should report IsSet=true")));
		ASSERT_THAT(AreEqual(42, SetIntInner->GetPropertyValue(SetIntReturn->GetValuePointerForRead(OptionalSlot)),
			TEXT("TOptional<int> set return should preserve inner value")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bSetIntObserved"), true,
			TEXT("TOptional<int> set return should be observable in AS"))));

		FReflectedCallShapesCall EmptyIntInvoker(*TestRunner, Actor, TEXT("ReturnEmptyInt"));
		ASSERT_THAT(IsTrue(EmptyIntInvoker.IsValid(), TEXT("ReturnEmptyInt should be invokable")));
		if (!EmptyIntInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(EmptyIntInvoker.Call(), TEXT("ReturnEmptyInt should execute through reflection")));
		OptionalSlot = EmptyIntReturn->ContainerPtrToValuePtr<void>(EmptyIntInvoker.GetParamsMemory());
		ASSERT_THAT(IsFalse(EmptyIntReturn->IsSet(OptionalSlot), TEXT("TOptional<int> empty return should report IsSet=false")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bEmptyIntObserved"), true,
			TEXT("TOptional<int> empty return should be observable in AS"))));

		FReflectedCallShapesCall SetPayloadInvoker(*TestRunner, Actor, TEXT("ReturnSetPayload"));
		ASSERT_THAT(IsTrue(SetPayloadInvoker.IsValid(), TEXT("ReturnSetPayload should be invokable")));
		if (!SetPayloadInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(SetPayloadInvoker.Call(), TEXT("ReturnSetPayload should execute through reflection")));
		OptionalSlot = SetPayloadReturn->ContainerPtrToValuePtr<void>(SetPayloadInvoker.GetParamsMemory());
		ASSERT_THAT(IsTrue(SetPayloadReturn->IsSet(OptionalSlot), TEXT("TOptional<USTRUCT> set return should report IsSet=true")));
		const void* InnerPayloadAddress = SetPayloadReturn->GetValuePointerForRead(OptionalSlot);
		ASSERT_THAT(IsNotNull(InnerPayloadAddress, TEXT("TOptional<USTRUCT> set return should expose inner payload memory")));
		if (InnerPayloadAddress == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(VerifyPayloadStructValue(*TestRunner, *SetPayloadInner, InnerPayloadAddress, 42, FString(TEXT("OptionalPayload")),
			TEXT("TOptional<USTRUCT> set return"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bSetPayloadObserved"), true,
			TEXT("TOptional<USTRUCT> set return should be observable in AS"))));

		FReflectedCallShapesCall EmptyPayloadInvoker(*TestRunner, Actor, TEXT("ReturnEmptyPayload"));
		ASSERT_THAT(IsTrue(EmptyPayloadInvoker.IsValid(), TEXT("ReturnEmptyPayload should be invokable")));
		if (!EmptyPayloadInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(EmptyPayloadInvoker.Call(), TEXT("ReturnEmptyPayload should execute through reflection")));
		OptionalSlot = EmptyPayloadReturn->ContainerPtrToValuePtr<void>(EmptyPayloadInvoker.GetParamsMemory());
		ASSERT_THAT(IsFalse(EmptyPayloadReturn->IsSet(OptionalSlot), TEXT("TOptional<USTRUCT> empty return should report IsSet=false")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bEmptyPayloadObserved"), true,
			TEXT("TOptional<USTRUCT> empty return should be observable in AS"))));
	}

    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::MixedParameterReflectionAndRuntimeCall.
	TEST_METHOD(MixedParameterReflectionAndRuntimeCall)
	{

        const FString ScriptSource=TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FUFunctionPayload
			{
				UPROPERTY()
				int Count = 0;

				UPROPERTY()
				FString Label;
			}

			UCLASS()
			class ACoverageUFunctionMixedParameterActor : AActor
			{
				UPROPERTY()
				int LastScore = 0;

				UPROPERTY()
				FString LastLabel;

				UPROPERTY()
				FName LastName = NAME_None;

				UPROPERTY()
				FText LastText;

				UPROPERTY()
				FVector LastVector = FVector::ZeroVector;

				UPROPERTY()
				UObject LastObject;

				UPROPERTY()
				FUFunctionPayload LastPayload;

				UFUNCTION(BlueprintCallable, Category="Coverage|MixedParameters")
				int AcceptMixedParameters(UObject ObjectValue, FName NameValue, const FText&in TextValue, FVector VectorValue, const FUFunctionPayload&in Payload, int Score = 5)
				{
					LastObject = ObjectValue;
					LastName = NameValue;
					LastText = TextValue;
					LastVector = VectorValue;
					LastPayload = Payload;
					LastScore = Score + Payload.Count + int(VectorValue.X);
					LastLabel = Payload.Label + ":" + TextValue.ToString();
					return LastScore;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|MixedParameters")
				void FillMixedOut(FName&out OutName, FText&out OutText, FVector&out OutVector, FUFunctionPayload&out OutPayload)
				{
					OutName = n"GeneratedName";
					OutText = FText::FromString("GeneratedText");
					OutVector = FVector(9.0, 8.0, 7.0);
					OutPayload.Count = 44;
					OutPayload.Label = "GeneratedPayload";
				}
			}
			)AS");
        FUFunctionCallShapesFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionMixedParameterRuntimeCall.as"),TEXT("ACoverageUFunctionMixedParameterActor"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionMixedParameterActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Mixed UFUNCTION parameter actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* AcceptMixedParameters = FindFunctionForTest(ScriptClass, TEXT("AcceptMixedParameters"));
		UFunction* FillMixedOut = FindFunctionForTest(ScriptClass, TEXT("FillMixedOut"));
		ASSERT_THAT(IsNotNull(AcceptMixedParameters, TEXT("AcceptMixedParameters should be generated")));
		ASSERT_THAT(IsNotNull(FillMixedOut, TEXT("FillMixedOut should be generated")));
		if (AcceptMixedParameters == nullptr || FillMixedOut == nullptr)
		{
			return;
		}

		FObjectProperty* ObjectParam = CastField<FObjectProperty>(FindParameterForTest(AcceptMixedParameters, TEXT("ObjectValue")));
		FNameProperty* NameParam = CastField<FNameProperty>(FindParameterForTest(AcceptMixedParameters, TEXT("NameValue")));
		FTextProperty* TextParam = CastField<FTextProperty>(FindParameterForTest(AcceptMixedParameters, TEXT("TextValue")));
		FStructProperty* VectorParam = CastField<FStructProperty>(FindParameterForTest(AcceptMixedParameters, TEXT("VectorValue")));
		FStructProperty* PayloadParam = CastField<FStructProperty>(FindParameterForTest(AcceptMixedParameters, TEXT("Payload")));
		FIntProperty* ScoreParam = CastField<FIntProperty>(FindParameterForTest(AcceptMixedParameters, TEXT("Score")));
		FIntProperty* ReturnValue = CastField<FIntProperty>(FindParameterForTest(AcceptMixedParameters, TEXT("ReturnValue")));
		ASSERT_THAT(IsNotNull(ObjectParam, TEXT("UObject parameter should reflect as FObjectProperty")));
		ASSERT_THAT(IsNotNull(NameParam, TEXT("FName parameter should reflect as FNameProperty")));
		ASSERT_THAT(IsNotNull(TextParam, TEXT("FText parameter should reflect as FTextProperty")));
		ASSERT_THAT(IsNotNull(VectorParam, TEXT("FVector parameter should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(PayloadParam, TEXT("AS USTRUCT parameter should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(ScoreParam, TEXT("default int parameter should reflect as FIntProperty")));
		ASSERT_THAT(IsNotNull(ReturnValue, TEXT("int return should reflect as FIntProperty")));
		if (ObjectParam == nullptr || NameParam == nullptr || TextParam == nullptr || VectorParam == nullptr
			|| PayloadParam == nullptr || ScoreParam == nullptr || ReturnValue == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(UObject::StaticClass(), ObjectParam->PropertyClass.Get(),
			TEXT("UObject parameter should preserve the UObject class")));
		ASSERT_THAT(AreEqual(TBaseStructure<FVector>::Get(), VectorParam->Struct.Get(),
			TEXT("FVector parameter should preserve the native struct type")));
		ASSERT_THAT(IsTrue(TextParam->HasAnyPropertyFlags(CPF_ConstParm),
			TEXT("const FText&in should carry CPF_ConstParm")));
		ASSERT_THAT(IsTrue(TextParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("const FText&in should carry CPF_OutParm reference metadata")));
		ASSERT_THAT(IsTrue(PayloadParam->HasAnyPropertyFlags(CPF_ConstParm),
			TEXT("const AS USTRUCT&in should carry CPF_ConstParm")));
		ASSERT_THAT(IsTrue(PayloadParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("const AS USTRUCT&in should carry CPF_OutParm reference metadata")));
		ASSERT_THAT(IsTrue(ReturnValue->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("mixed parameter function return should carry CPF_ReturnParm")));

		FIntProperty* PayloadCountProperty = FindFProperty<FIntProperty>(PayloadParam->Struct.Get(), TEXT("Count"));
		FStrProperty* PayloadLabelProperty = FindFProperty<FStrProperty>(PayloadParam->Struct.Get(), TEXT("Label"));
		ASSERT_THAT(IsNotNull(PayloadCountProperty, TEXT("FUFunctionPayload.Count should reflect")));
		ASSERT_THAT(IsNotNull(PayloadLabelProperty, TEXT("FUFunctionPayload.Label should reflect")));
		if (PayloadCountProperty == nullptr || PayloadLabelProperty == nullptr)
		{
			return;
		}

		AActor* Actor=Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("Mixed UFUNCTION parameter actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedCallShapesCall AcceptInvoker(*TestRunner, Actor, TEXT("AcceptMixedParameters"));
		ASSERT_THAT(IsTrue(AcceptInvoker.IsValid(), TEXT("AcceptMixedParameters should be invokable through reflection")));
		if (!AcceptInvoker.IsValid())
		{
			return;
		}
		AcceptInvoker.AddParam<UObject*>(Actor);
		AcceptInvoker.AddParam<FName>(FName(TEXT("InputName")));
		AcceptInvoker.AddParam<FText>(FText::FromString(TEXT("InputText")));
		AcceptInvoker.AddParam<FVector>(FVector(3.0, 4.0, 5.0));

		FProperty* PayloadSlotProperty = nullptr;
		void* PayloadSlot = nullptr;
		ASSERT_THAT(IsTrue(AcceptInvoker.AddParamSlot(PayloadSlotProperty, PayloadSlot),
			TEXT("AcceptMixedParameters should expose the AS USTRUCT parameter slot")));
		FStructProperty* PayloadSlotStructProperty = CastField<FStructProperty>(PayloadSlotProperty);
		ASSERT_THAT(IsNotNull(PayloadSlotStructProperty,
			TEXT("Payload parameter slot should be an FStructProperty")));
		if (PayloadSlot == nullptr || PayloadSlotStructProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(PayloadParam->Struct.Get(), PayloadSlotStructProperty->Struct.Get(),
			TEXT("Payload parameter slot should use the generated AS struct type")));
		if (PayloadSlotStructProperty->Struct.Get() != PayloadParam->Struct.Get())
		{
			return;
		}
		PayloadCountProperty->SetPropertyValue_InContainer(PayloadSlot, 11);
		PayloadLabelProperty->SetPropertyValue_InContainer(PayloadSlot, FString(TEXT("PayloadLabel")));
		AcceptInvoker.AddParam<int32>(7);
		ASSERT_THAT(AreEqual(21, AcceptInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("mixed UFUNCTION parameter invocation should return computed script result")));

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastScore"), 21,
			TEXT("mixed UFUNCTION parameters should update int state"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("LastLabel"), FString(TEXT("PayloadLabel:InputText")),
			TEXT("mixed UFUNCTION FText and USTRUCT fields should compose script state"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FNameProperty, FName>(*TestRunner, Actor, TEXT("LastName"), FName(TEXT("InputName")),
			TEXT("mixed UFUNCTION FName parameter should round-trip"))));
		FVector LastVector = FVector::ZeroVector;
		ASSERT_THAT(IsTrue(GetStructByPath<FVector>(*TestRunner, Actor, TEXT("LastVector"), LastVector),
			TEXT("LastVector should be readable after mixed parameter call")));
		ASSERT_THAT(IsTrue(LastVector.Equals(FVector(3.0, 4.0, 5.0), 0.001),
			TEXT("mixed UFUNCTION FVector parameter should round-trip")));
		UObject* LastObject = nullptr;
		ASSERT_THAT(IsTrue(GetObjectByPath(*TestRunner, Actor, TEXT("LastObject"), LastObject),
			TEXT("LastObject should be readable after mixed parameter call")));
		ASSERT_THAT(AreEqual(static_cast<UObject*>(Actor), LastObject,
			TEXT("mixed UFUNCTION UObject parameter should round-trip")));

		FReflectedCallShapesCall OutInvoker(*TestRunner, Actor, TEXT("FillMixedOut"));
		ASSERT_THAT(IsTrue(OutInvoker.IsValid(), TEXT("FillMixedOut should be invokable through reflection")));
		if (!OutInvoker.IsValid())
		{
			return;
		}
		FProperty* OutNameProperty = nullptr;
		void* OutNameSlot = nullptr;
		FProperty* OutTextProperty = nullptr;
		void* OutTextSlot = nullptr;
		FProperty* OutVectorProperty = nullptr;
		void* OutVectorSlot = nullptr;
		FProperty* OutPayloadProperty = nullptr;
		void* OutPayloadSlot = nullptr;
		ASSERT_THAT(IsTrue(OutInvoker.AddParamSlot(OutNameProperty, OutNameSlot), TEXT("FillMixedOut should expose FName out slot")));
		ASSERT_THAT(IsTrue(OutInvoker.AddParamSlot(OutTextProperty, OutTextSlot), TEXT("FillMixedOut should expose FText out slot")));
		ASSERT_THAT(IsTrue(OutInvoker.AddParamSlot(OutVectorProperty, OutVectorSlot), TEXT("FillMixedOut should expose FVector out slot")));
		ASSERT_THAT(IsTrue(OutInvoker.AddParamSlot(OutPayloadProperty, OutPayloadSlot), TEXT("FillMixedOut should expose payload out slot")));
		FNameProperty* OutNameParam = CastField<FNameProperty>(OutNameProperty);
		FTextProperty* OutTextParam = CastField<FTextProperty>(OutTextProperty);
		FStructProperty* OutVectorParam = CastField<FStructProperty>(OutVectorProperty);
		FStructProperty* OutPayloadParam = CastField<FStructProperty>(OutPayloadProperty);
		ASSERT_THAT(IsNotNull(OutNameParam, TEXT("FName out parameter should reflect as FNameProperty")));
		ASSERT_THAT(IsNotNull(OutTextParam, TEXT("FText out parameter should reflect as FTextProperty")));
		ASSERT_THAT(IsNotNull(OutVectorParam, TEXT("FVector out parameter should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(OutPayloadParam, TEXT("AS USTRUCT out parameter should reflect as FStructProperty")));
		if (OutNameSlot == nullptr || OutTextSlot == nullptr || OutVectorSlot == nullptr || OutPayloadSlot == nullptr
			|| OutNameParam == nullptr || OutTextParam == nullptr || OutVectorParam == nullptr || OutPayloadParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(OutNameParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("FName &out parameter should carry CPF_OutParm")));
		ASSERT_THAT(IsTrue(OutTextParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("FText &out parameter should carry CPF_OutParm")));
		ASSERT_THAT(IsTrue(OutVectorParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("FVector &out parameter should carry CPF_OutParm")));
		ASSERT_THAT(IsTrue(OutPayloadParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("AS USTRUCT &out parameter should carry CPF_OutParm")));
		ASSERT_THAT(AreEqual(PayloadParam->Struct.Get(), OutPayloadParam->Struct.Get(),
			TEXT("AS USTRUCT out parameter should use the same generated struct type")));
		if (OutPayloadParam->Struct.Get() != PayloadParam->Struct.Get())
		{
			return;
		}
		ASSERT_THAT(IsTrue(OutInvoker.Call(), TEXT("FillMixedOut should write all reflected out parameters")));

		ASSERT_THAT(AreEqual(FName(TEXT("GeneratedName")), OutNameParam->GetPropertyValue(OutNameSlot),
			TEXT("FName &out value should be written into caller buffer")));
		ASSERT_THAT(AreEqual(FString(TEXT("GeneratedText")), OutTextParam->GetPropertyValue(OutTextSlot).ToString(),
			TEXT("FText &out value should be written into caller buffer")));
		const FVector& OutVectorValue = *static_cast<const FVector*>(OutVectorSlot);
		ASSERT_THAT(IsTrue(OutVectorValue.Equals(FVector(9.0, 8.0, 7.0), 0.001),
			TEXT("FVector &out value should be written into caller buffer")));
		ASSERT_THAT(AreEqual(44, PayloadCountProperty->GetPropertyValue_InContainer(OutPayloadSlot),
			TEXT("AS USTRUCT &out int field should be written into caller buffer")));
		ASSERT_THAT(AreEqual(FString(TEXT("GeneratedPayload")), PayloadLabelProperty->GetPropertyValue_InContainer(OutPayloadSlot),
			TEXT("AS USTRUCT &out string field should be written into caller buffer")));
	}
};
}
#endif
