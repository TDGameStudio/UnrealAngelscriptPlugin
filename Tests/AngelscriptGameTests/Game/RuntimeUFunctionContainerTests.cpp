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
#include "UObject/EnumProperty.h"
#include "UObject/StructOnScope.h"
#include "ClassGenerator/ASStruct.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_value_operations.h"

#if WITH_ANGELSCRIPT_TESTS
namespace
{
    struct FUFunctionContainerFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-ufunction-containers")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write UFunction container script"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASUFunctionContainers_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing UFunction container Actor class"); return false; }
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASUFunctionContainers_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing UFunction container World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set UFunction container GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FUFunctionContainerFixture()
        {
            if(!World) return;
            if(World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown) World->BeginTearingDown();
            if(Instance) AngelscriptBindTests::ShutdownHeadlessGameInstance(Instance);
            GEngine->ShutdownWorldNetDriver(World); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };
}

namespace
{
    // Each invocation owns initialized UE storage and enters the real ProcessEvent route.
    struct FReflectedContainerCall
    {
        FAutomationTestBase& Test;
        UObject* Target=nullptr;
        UFunction* Function=nullptr;
        TUniquePtr<FStructOnScope> Parameters;
        TArray<FProperty*> Inputs;
        int32 NextInput=0;
        bool Valid=false;
        FReflectedContainerCall(FAutomationTestBase& InTest,UObject* InTarget,FName Name):Test(InTest),Target(InTarget)
        {
            if(!Test.TestNotNull(TEXT("Reflected call requires a UObject"),Target)) return;
            Function=Target->FindFunction(Name);
            if(!Test.TestNotNull(*FString::Printf(TEXT("Missing reflected function %s"),*Name.ToString()),Function)) return;
            if(Function->ParmsSize>0)
            {
                Parameters=MakeUnique<FStructOnScope>(Function);
                if(!Test.TestNotNull(TEXT("Reflected call requires initialized parameter storage"),Parameters->GetStructMemory())) return;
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
            if(!Valid||!Test.TestTrue(TEXT("Reflected input slot must exist"),Inputs.IsValidIndex(NextInput))) return false;
            Property=Inputs[NextInput++]; Slot=Property->ContainerPtrToValuePtr<void>(GetParamsMemory());
            return Test.TestNotNull(TEXT("Reflected input storage must exist"),Slot);
        }
        bool Call()
        {
            if(!Valid||!Test.TestEqual(TEXT("Every reflected input must have a slot"),NextInput,Inputs.Num())) return false;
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
    bool AddIntArrayValue(FAutomationTestBase& Test,const FArrayProperty& Property,void* Address,int32 Value)
    {
        const auto* Inner=CastField<FIntProperty>(Property.Inner);
        if(!Test.TestNotNull(TEXT("TArray<int> inner property should be FIntProperty"),Inner)) return false;
        FScriptArrayHelper Array(&Property,Address); const int32 Index=Array.AddValue();
        Inner->SetPropertyValue(Array.GetRawPtr(Index),Value); return true;
    }
    bool AddNameIntMapValue(FAutomationTestBase& Test,const FMapProperty& Property,void* Address,FName Key,int32 Value)
    {
        const auto* KeyProperty=CastField<FNameProperty>(Property.KeyProp);
        const auto* ValueProperty=CastField<FIntProperty>(Property.ValueProp);
        if(!Test.TestNotNull(TEXT("TMap<FName,int> key property should be FNameProperty"),KeyProperty)
            ||!Test.TestNotNull(TEXT("TMap<FName,int> value property should be FIntProperty"),ValueProperty)) return false;
        FScriptMapHelper Map(&Property,Address); Map.AddPair(&Key,&Value); return true;
    }
    bool AddIntSetValue(FAutomationTestBase& Test,const FSetProperty& Property,void* Address,int32 Value)
    {
        const auto* Inner=CastField<FIntProperty>(Property.ElementProp);
        if(!Test.TestNotNull(TEXT("TSet<int> element property should be FIntProperty"),Inner)) return false;
        FScriptSetHelper Set(&Property,Address); const int32 Index=Set.AddDefaultValue_Invalid_NeedsRehash();
        Inner->SetPropertyValue(Set.GetElementPtr(Index),Value); Set.Rehash(); return true;
    }
    bool FindNameIntMapValue(FAutomationTestBase& Test,const FMapProperty& Property,const void* Address,FName Key,int32& OutValue)
    {
        const auto* KeyProperty=CastField<FNameProperty>(Property.KeyProp);
        const auto* ValueProperty=CastField<FIntProperty>(Property.ValueProp);
        if(!Test.TestNotNull(TEXT("TMap<FName,int> key property should be FNameProperty"),KeyProperty)
            ||!Test.TestNotNull(TEXT("TMap<FName,int> value property should be FIntProperty"),ValueProperty)) return false;
        FScriptMapHelper Map(&Property,Address);
        for(int32 Index=0;Index<Map.GetMaxIndex();++Index)
            if(Map.IsValidIndex(Index)&&KeyProperty->GetPropertyValue(Map.GetKeyPtr(Index))==Key)
            {OutValue=ValueProperty->GetPropertyValue(Map.GetValuePtr(Index)); return true;}
        return Test.TestTrue(*FString::Printf(TEXT("TMap<FName,int> should contain key '%s'"),*Key.ToString()),false);
    }
    bool SetContainsIntValue(FAutomationTestBase& Test,const FSetProperty& Property,const void* Address,int32 Value)
    {
        const auto* Inner=CastField<FIntProperty>(Property.ElementProp);
        if(!Test.TestNotNull(TEXT("TSet<int> element property should be FIntProperty"),Inner)) return false;
        FScriptSetHelper Set(&Property,Address);
        for(int32 Index=0;Index<Set.GetMaxIndex();++Index)
            if(Set.IsValidIndex(Index)&&Inner->GetPropertyValue(Set.GetElementPtr(Index))==Value) return true;
        return Test.TestTrue(*FString::Printf(TEXT("TSet<int> should contain value %d"),Value),false);
    }
}

struct FBindFixture_RuntimeUFunctionContainerTests_UFunctionContainers_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using UFunctionContainers = FBindFixture_RuntimeUFunctionContainerTests_UFunctionContainers_0;

    // Source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::ContainerParameterAndReturnReflectionMatrix.
    void ContainerParameterAndReturnReflectionMatrix()
	{
		const FString ScriptSource = TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionContainerActor : AActor
			{
				UPROPERTY()
				int LastArrayCount = 0;

				UPROPERTY()
				int LastMapScore = 0;

				UPROPERTY()
				bool bSetInoutSawOriginal = false;

				UFUNCTION(BlueprintCallable, Category="Coverage|Containers")
				int CountArray(const TArray<int>&in Values)
				{
					LastArrayCount = Values.Num();
					int Total = 0;
					for (int Index = 0; Index < Values.Num(); ++Index)
					{
						Total += Values[Index];
					}
					return Total;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Containers")
				void FillArray(TArray<int>&out Values)
				{
					Values.Add(7);
					Values.Add(11);
					Values.Add(13);
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Containers")
				int ScoreMap(TMap<FName, int> Scores)
				{
					int Alpha = 0;
					int Beta = 0;
					Scores.Find(n"Alpha", Alpha);
					Scores.Find(n"Beta", Beta);
					LastMapScore = Alpha + Beta;
					return LastMapScore + Scores.Num();
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Containers")
				void FillMap(TMap<FName, int>&out Scores)
				{
					Scores.Add(n"Gamma", 17);
					Scores.Add(n"Delta", 19);
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Containers")
				int MutateSet(TSet<int>&inout Values)
				{
					bSetInoutSawOriginal = Values.Contains(5);
					Values.Add(42);
					return Values.Num();
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Containers")
				TArray<int> ReturnArray()
				{
					TArray<int> Values;
					Values.Add(3);
					Values.Add(4);
					Values.Add(5);
					return Values;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Containers")
				TMap<FName, int> ReturnMap()
				{
					TMap<FName, int> Scores;
					Scores.Add(n"ReturnA", 23);
					Scores.Add(n"ReturnB", 29);
					return Scores;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Containers")
				TSet<int> ReturnSet()
				{
					TSet<int> Values;
					Values.Add(31);
					Values.Add(37);
					return Values;
				}
			}
			)AS");
        FUFunctionContainerFixture Fixture; const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionContainerParameterReturn.as"),TEXT("ACoverageUFunctionContainerActor"));
        if(!Started){TestRunner->AddError(Fixture.Error);return;}
        UClass* ScriptClass=Fixture.Actor->GetClass();
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("container UFUNCTION actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* CountArray = FindFunctionForTest(ScriptClass, TEXT("CountArray"));
		UFunction* FillArray = FindFunctionForTest(ScriptClass, TEXT("FillArray"));
		UFunction* ScoreMap = FindFunctionForTest(ScriptClass, TEXT("ScoreMap"));
		UFunction* FillMap = FindFunctionForTest(ScriptClass, TEXT("FillMap"));
		UFunction* MutateSet = FindFunctionForTest(ScriptClass, TEXT("MutateSet"));
		UFunction* ReturnArray = FindFunctionForTest(ScriptClass, TEXT("ReturnArray"));
		UFunction* ReturnMap = FindFunctionForTest(ScriptClass, TEXT("ReturnMap"));
		UFunction* ReturnSet = FindFunctionForTest(ScriptClass, TEXT("ReturnSet"));
		ASSERT_THAT(IsNotNull(CountArray, TEXT("CountArray should be generated")));
		ASSERT_THAT(IsNotNull(FillArray, TEXT("FillArray should be generated")));
		ASSERT_THAT(IsNotNull(ScoreMap, TEXT("ScoreMap should be generated")));
		ASSERT_THAT(IsNotNull(FillMap, TEXT("FillMap should be generated")));
		ASSERT_THAT(IsNotNull(MutateSet, TEXT("MutateSet should be generated")));
		ASSERT_THAT(IsNotNull(ReturnArray, TEXT("ReturnArray should be generated")));
		ASSERT_THAT(IsNotNull(ReturnMap, TEXT("ReturnMap should be generated")));
		ASSERT_THAT(IsNotNull(ReturnSet, TEXT("ReturnSet should be generated")));
		if (CountArray == nullptr || FillArray == nullptr || ScoreMap == nullptr || FillMap == nullptr
			|| MutateSet == nullptr || ReturnArray == nullptr || ReturnMap == nullptr || ReturnSet == nullptr)
		{
			return;
		}

		FArrayProperty* CountArrayParam = CastField<FArrayProperty>(FindParameterForTest(CountArray, TEXT("Values")));
		FIntProperty* CountArrayReturn = CastField<FIntProperty>(FindParameterForTest(CountArray, TEXT("ReturnValue")));
		FArrayProperty* FillArrayParam = CastField<FArrayProperty>(FindParameterForTest(FillArray, TEXT("Values")));
		FMapProperty* ScoreMapParam = CastField<FMapProperty>(FindParameterForTest(ScoreMap, TEXT("Scores")));
		FIntProperty* ScoreMapReturn = CastField<FIntProperty>(FindParameterForTest(ScoreMap, TEXT("ReturnValue")));
		FMapProperty* FillMapParam = CastField<FMapProperty>(FindParameterForTest(FillMap, TEXT("Scores")));
		FSetProperty* MutateSetParam = CastField<FSetProperty>(FindParameterForTest(MutateSet, TEXT("Values")));
		FIntProperty* MutateSetReturn = CastField<FIntProperty>(FindParameterForTest(MutateSet, TEXT("ReturnValue")));
		FArrayProperty* ReturnArrayParam = CastField<FArrayProperty>(FindParameterForTest(ReturnArray, TEXT("ReturnValue")));
		FMapProperty* ReturnMapParam = CastField<FMapProperty>(FindParameterForTest(ReturnMap, TEXT("ReturnValue")));
		FSetProperty* ReturnSetParam = CastField<FSetProperty>(FindParameterForTest(ReturnSet, TEXT("ReturnValue")));
		ASSERT_THAT(IsNotNull(CountArrayParam, TEXT("const TArray<int> &in should reflect as FArrayProperty")));
		ASSERT_THAT(IsNotNull(CountArrayReturn, TEXT("CountArray return should reflect as FIntProperty")));
		ASSERT_THAT(IsNotNull(FillArrayParam, TEXT("TArray<int> &out should reflect as FArrayProperty")));
		ASSERT_THAT(IsNotNull(ScoreMapParam, TEXT("TMap<FName,int> parameter should reflect as FMapProperty")));
		ASSERT_THAT(IsNotNull(ScoreMapReturn, TEXT("ScoreMap return should reflect as FIntProperty")));
		ASSERT_THAT(IsNotNull(FillMapParam, TEXT("TMap<FName,int> &out should reflect as FMapProperty")));
		ASSERT_THAT(IsNotNull(MutateSetParam, TEXT("TSet<int> &inout should reflect as FSetProperty")));
		ASSERT_THAT(IsNotNull(MutateSetReturn, TEXT("MutateSet return should reflect as FIntProperty")));
		ASSERT_THAT(IsNotNull(ReturnArrayParam, TEXT("TArray<int> return should reflect as FArrayProperty")));
		ASSERT_THAT(IsNotNull(ReturnMapParam, TEXT("TMap<FName,int> return should reflect as FMapProperty")));
		ASSERT_THAT(IsNotNull(ReturnSetParam, TEXT("TSet<int> return should reflect as FSetProperty")));
		if (CountArrayParam == nullptr || CountArrayReturn == nullptr || FillArrayParam == nullptr || ScoreMapParam == nullptr
			|| ScoreMapReturn == nullptr || FillMapParam == nullptr || MutateSetParam == nullptr || MutateSetReturn == nullptr
			|| ReturnArrayParam == nullptr || ReturnMapParam == nullptr || ReturnSetParam == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(CountArrayParam->HasAllPropertyFlags(CPF_ConstParm | CPF_OutParm | CPF_ReferenceParm),
			TEXT("const TArray<int> &in should carry const/out/reference flags")));
		ASSERT_THAT(IsTrue(CastField<FIntProperty>(CountArrayParam->Inner) != nullptr,
			TEXT("TArray<int> parameter inner should be FIntProperty")));
		ASSERT_THAT(IsTrue(FillArrayParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("TArray<int> &out should carry CPF_OutParm")));
		ASSERT_THAT(IsFalse(FillArrayParam->HasAnyPropertyFlags(CPF_ConstParm | CPF_ReturnParm),
			TEXT("TArray<int> &out should not carry const or return flags")));
		ASSERT_THAT(IsTrue(ScoreMapParam->KeyProp->IsA<FNameProperty>() && ScoreMapParam->ValueProp->IsA<FIntProperty>(),
			TEXT("TMap<FName,int> parameter should preserve key/value property types")));
		ASSERT_THAT(IsFalse(ScoreMapParam->HasAnyPropertyFlags(CPF_OutParm | CPF_ReturnParm),
			TEXT("TMap<FName,int> by-value parameter should remain a plain input")));
		ASSERT_THAT(IsTrue(FillMapParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("TMap<FName,int> &out should carry CPF_OutParm")));
		ASSERT_THAT(IsTrue(MutateSetParam->HasAllPropertyFlags(CPF_OutParm | CPF_ReferenceParm),
			TEXT("TSet<int> &inout should carry out/reference flags")));
		ASSERT_THAT(IsFalse(MutateSetParam->HasAnyPropertyFlags(CPF_ConstParm | CPF_ReturnParm),
			TEXT("TSet<int> &inout should not carry const or return flags")));
		ASSERT_THAT(IsTrue(ReturnArrayParam->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("TArray<int> return should carry CPF_ReturnParm")));
		ASSERT_THAT(IsTrue(ReturnMapParam->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("TMap<FName,int> return should carry CPF_ReturnParm")));
		ASSERT_THAT(IsTrue(ReturnSetParam->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("TSet<int> return should carry CPF_ReturnParm")));

        AActor* Actor=Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("container UFUNCTION actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FProperty* ParamProperty = nullptr;
		void* ParamSlot = nullptr;

		FReflectedContainerCall CountArrayInvoker(*TestRunner, Actor, TEXT("CountArray"));
		ASSERT_THAT(IsTrue(CountArrayInvoker.IsValid(), TEXT("CountArray should be invokable")));
		if (!CountArrayInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(CountArrayInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("CountArray should expose TArray<int> const-ref parameter slot")));
		FArrayProperty* ArrayProperty = CastField<FArrayProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(ArrayProperty, TEXT("CountArray parameter slot should be FArrayProperty")));
		if (ParamSlot == nullptr || ArrayProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddIntArrayValue(*TestRunner, *ArrayProperty, ParamSlot, 10)));
		ASSERT_THAT(IsTrue(AddIntArrayValue(*TestRunner, *ArrayProperty, ParamSlot, 15)));
		ASSERT_THAT(IsTrue(AddIntArrayValue(*TestRunner, *ArrayProperty, ParamSlot, 17)));
		ASSERT_THAT(AreEqual(42, CountArrayInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("TArray<int> const-ref parameter should execute through reflection")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastArrayCount"), 3,
			TEXT("TArray<int> const-ref call should update script state"))));

		FReflectedContainerCall FillArrayInvoker(*TestRunner, Actor, TEXT("FillArray"));
		ASSERT_THAT(IsTrue(FillArrayInvoker.IsValid(), TEXT("FillArray should be invokable")));
		if (!FillArrayInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(FillArrayInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("FillArray should expose TArray<int> out parameter slot")));
		ArrayProperty = CastField<FArrayProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(ArrayProperty, TEXT("FillArray parameter slot should be FArrayProperty")));
		if (ParamSlot == nullptr || ArrayProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(FillArrayInvoker.Call(), TEXT("FillArray should write reflected array out parameter")));
		FScriptArrayHelper FillArrayHelper(ArrayProperty, ParamSlot);
		ASSERT_THAT(AreEqual(3, FillArrayHelper.Num(), TEXT("TArray<int> &out should write three elements")));
		FIntProperty* ArrayInnerProperty = CastField<FIntProperty>(ArrayProperty->Inner);
		ASSERT_THAT(IsNotNull(ArrayInnerProperty, TEXT("TArray<int> &out inner should be FIntProperty")));
		if (ArrayInnerProperty == nullptr || FillArrayHelper.Num() < 3)
		{
			return;
		}
		ASSERT_THAT(AreEqual(31,
			ArrayInnerProperty->GetPropertyValue(FillArrayHelper.GetRawPtr(0))
			+ ArrayInnerProperty->GetPropertyValue(FillArrayHelper.GetRawPtr(1))
			+ ArrayInnerProperty->GetPropertyValue(FillArrayHelper.GetRawPtr(2)),
			TEXT("TArray<int> &out should preserve written element values")));

		FReflectedContainerCall ScoreMapInvoker(*TestRunner, Actor, TEXT("ScoreMap"));
		ASSERT_THAT(IsTrue(ScoreMapInvoker.IsValid(), TEXT("ScoreMap should be invokable")));
		if (!ScoreMapInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ScoreMapInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("ScoreMap should expose TMap<FName,int> parameter slot")));
		FMapProperty* MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("ScoreMap parameter slot should be FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddNameIntMapValue(*TestRunner, *MapProperty, ParamSlot, FName(TEXT("Alpha")), 20)));
		ASSERT_THAT(IsTrue(AddNameIntMapValue(*TestRunner, *MapProperty, ParamSlot, FName(TEXT("Beta")), 20)));
		ASSERT_THAT(AreEqual(42, ScoreMapInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("TMap<FName,int> by-value parameter should execute through reflection")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastMapScore"), 40,
			TEXT("TMap<FName,int> parameter should update script state"))));

		FReflectedContainerCall FillMapInvoker(*TestRunner, Actor, TEXT("FillMap"));
		ASSERT_THAT(IsTrue(FillMapInvoker.IsValid(), TEXT("FillMap should be invokable")));
		if (!FillMapInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(FillMapInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("FillMap should expose TMap<FName,int> out parameter slot")));
		MapProperty = CastField<FMapProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(MapProperty, TEXT("FillMap parameter slot should be FMapProperty")));
		if (ParamSlot == nullptr || MapProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(FillMapInvoker.Call(), TEXT("FillMap should write reflected map out parameter")));
		FScriptMapHelper FillMapHelper(MapProperty, ParamSlot);
		ASSERT_THAT(AreEqual(2, FillMapHelper.Num(), TEXT("TMap<FName,int> &out should write two entries")));
		int32 MapValue = 0;
		ASSERT_THAT(IsTrue(FindNameIntMapValue(*TestRunner, *MapProperty, ParamSlot, FName(TEXT("Delta")), MapValue)));
		ASSERT_THAT(AreEqual(19, MapValue, TEXT("TMap<FName,int> &out should preserve map value")));

		FReflectedContainerCall MutateSetInvoker(*TestRunner, Actor, TEXT("MutateSet"));
		ASSERT_THAT(IsTrue(MutateSetInvoker.IsValid(), TEXT("MutateSet should be invokable")));
		if (!MutateSetInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(MutateSetInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("MutateSet should expose TSet<int> inout parameter slot")));
		FSetProperty* SetProperty = CastField<FSetProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(SetProperty, TEXT("MutateSet parameter slot should be FSetProperty")));
		if (ParamSlot == nullptr || SetProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddIntSetValue(*TestRunner, *SetProperty, ParamSlot, 5),
			TEXT("MutateSet caller buffer should accept an initial TSet<int> element")));
		ASSERT_THAT(AreEqual(2, MutateSetInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("TSet<int> &inout parameter should execute through reflection")));
		ASSERT_THAT(IsTrue(SetContainsIntValue(*TestRunner, *SetProperty, ParamSlot, 42),
			TEXT("TSet<int> &inout should contain script-added value")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bSetInoutSawOriginal"), true,
			TEXT("TSet<int> &inout should read caller-provided values before mutation"))));

		FReflectedContainerCall ReturnArrayInvoker(*TestRunner, Actor, TEXT("ReturnArray"));
		ASSERT_THAT(IsTrue(ReturnArrayInvoker.IsValid(), TEXT("ReturnArray should be invokable")));
		if (!ReturnArrayInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ReturnArrayInvoker.Call(), TEXT("ReturnArray should execute through reflection")));
		void* ReturnSlot = ReturnArrayParam->ContainerPtrToValuePtr<void>(ReturnArrayInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnSlot, TEXT("TArray<int> return slot should be readable")));
		if (ReturnSlot == nullptr)
		{
			return;
		}
		FScriptArrayHelper ReturnArrayHelper(ReturnArrayParam, ReturnSlot);
		ASSERT_THAT(AreEqual(3, ReturnArrayHelper.Num(), TEXT("TArray<int> return should contain three elements")));
		ArrayInnerProperty = CastField<FIntProperty>(ReturnArrayParam->Inner);
		ASSERT_THAT(IsNotNull(ArrayInnerProperty, TEXT("TArray<int> return inner should be FIntProperty")));
		if (ArrayInnerProperty == nullptr || ReturnArrayHelper.Num() < 3)
		{
			return;
		}
		ASSERT_THAT(AreEqual(12,
			ArrayInnerProperty->GetPropertyValue(ReturnArrayHelper.GetRawPtr(0))
			+ ArrayInnerProperty->GetPropertyValue(ReturnArrayHelper.GetRawPtr(1))
			+ ArrayInnerProperty->GetPropertyValue(ReturnArrayHelper.GetRawPtr(2)),
			TEXT("TArray<int> return should preserve element values")));

		FReflectedContainerCall ReturnMapInvoker(*TestRunner, Actor, TEXT("ReturnMap"));
		ASSERT_THAT(IsTrue(ReturnMapInvoker.IsValid(), TEXT("ReturnMap should be invokable")));
		if (!ReturnMapInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ReturnMapInvoker.Call(), TEXT("ReturnMap should execute through reflection")));
		ReturnSlot = ReturnMapParam->ContainerPtrToValuePtr<void>(ReturnMapInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnSlot, TEXT("TMap<FName,int> return slot should be readable")));
		if (ReturnSlot == nullptr)
		{
			return;
		}
		FScriptMapHelper ReturnMapHelper(ReturnMapParam, ReturnSlot);
		ASSERT_THAT(AreEqual(2, ReturnMapHelper.Num(), TEXT("TMap<FName,int> return should contain two entries")));
		MapValue = 0;
		ASSERT_THAT(IsTrue(FindNameIntMapValue(*TestRunner, *ReturnMapParam, ReturnSlot, FName(TEXT("ReturnB")), MapValue)));
		ASSERT_THAT(AreEqual(29, MapValue, TEXT("TMap<FName,int> return should preserve map values")));

		FReflectedContainerCall ReturnSetInvoker(*TestRunner, Actor, TEXT("ReturnSet"));
		ASSERT_THAT(IsTrue(ReturnSetInvoker.IsValid(), TEXT("ReturnSet should be invokable")));
		if (!ReturnSetInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ReturnSetInvoker.Call(), TEXT("ReturnSet should execute through reflection")));
		ReturnSlot = ReturnSetParam->ContainerPtrToValuePtr<void>(ReturnSetInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnSlot, TEXT("TSet<int> return slot should be readable")));
		if (ReturnSlot == nullptr)
		{
			return;
		}
		FScriptSetHelper ReturnSetHelper(ReturnSetParam, ReturnSlot);
		ASSERT_THAT(AreEqual(2, ReturnSetHelper.Num(), TEXT("TSet<int> return should contain two entries")));
		ASSERT_THAT(IsTrue(SetContainsIntValue(*TestRunner, *ReturnSetParam, ReturnSlot, 37),
			TEXT("TSet<int> return should preserve set values")));
	}

    void ValueInputReflectionKeepsAuthoredReferenceDirections()
    {
        const FString Source=TEXT(R"AS(
USTRUCT()
struct FValuePinPayload { UPROPERTY() int Number; }
UCLASS()
class ACoverageUFunctionValuePinActor : AActor
{
    UFUNCTION() int ArrayInput(TArray<int> Value) { return Value.Num(); }
    UFUNCTION() int MapInput(TMap<FName,int> Value) { return Value.Num(); }
    UFUNCTION() int SetInput(TSet<int> Value) { return Value.Num(); }
    UFUNCTION() FString StringInput(FString Value) { return Value; }
    UFUNCTION() FName NameInput(FName Value) { return Value; }
    UFUNCTION() int PayloadInput(FValuePinPayload Value) { return Value.Number; }
    UFUNCTION() int ScalarInput(int Value) { return Value; }
    UFUNCTION() UObject ObjectInput(UObject Value) { return Value; }
    UFUNCTION() int ExplicitIn(const TMap<FName,int>&in Value) { return Value.Num(); }
    UFUNCTION() void ExplicitOut(TMap<FName,int>&out Value) { Value.Add(n"Out",17); }
    UFUNCTION() void ExplicitInOut(TMap<FName,int>&inout Value) { Value.Add(n"InOut",19); }
}
)AS");
        FUFunctionContainerFixture Fixture;
        const bool Started=Fixture.Start(Source,TEXT("ValueInputReflectionKeepsAuthoredReferenceDirections.as"),TEXT("ACoverageUFunctionValuePinActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); if(!Started) return;
        const struct FInput { const TCHAR* Function; const FFieldClass* Type; } Inputs[]={
            {TEXT("ArrayInput"),FArrayProperty::StaticClass()}, {TEXT("MapInput"),FMapProperty::StaticClass()},
            {TEXT("SetInput"),FSetProperty::StaticClass()}, {TEXT("StringInput"),FStrProperty::StaticClass()},
            {TEXT("NameInput"),FNameProperty::StaticClass()}, {TEXT("PayloadInput"),FStructProperty::StaticClass()},
            {TEXT("ScalarInput"),FIntProperty::StaticClass()}, {TEXT("ObjectInput"),FObjectProperty::StaticClass()}};
        for(const auto& Input:Inputs)
        {
            UFunction* Function=Fixture.Actor->FindFunction(Input.Function);
            ASSERT_THAT(IsNotNull(Function)); if(!Function) continue;
            FProperty* Value=FindFProperty<FProperty>(Function,TEXT("Value"));
            ASSERT_THAT(IsNotNull(Value)); if(!Value) continue;
            ASSERT_THAT(IsTrue(Value->GetClass()==Input.Type,Input.Function));
            ASSERT_THAT(IsTrue(Value->HasAnyPropertyFlags(CPF_Parm),Input.Function));
            if(Input.Type==FArrayProperty::StaticClass())
            {
                // Arrays retain their native binding's forced const input reference policy.
                ASSERT_THAT(IsTrue(Value->HasAllPropertyFlags(CPF_OutParm|CPF_ReferenceParm|CPF_ConstParm),Input.Function));
                ASSERT_THAT(IsFalse(Value->HasAnyPropertyFlags(CPF_ReturnParm),Input.Function));
            }
            else
            {
                ASSERT_THAT(IsFalse(Value->HasAnyPropertyFlags(CPF_OutParm|CPF_ReferenceParm|CPF_ConstParm|CPF_ReturnParm),Input.Function));
            }
        }
        for(const TCHAR* Name:{TEXT("ExplicitIn"),TEXT("ExplicitOut"),TEXT("ExplicitInOut")})
        {
            UFunction* Function=Fixture.Actor->FindFunction(Name); ASSERT_THAT(IsNotNull(Function)); if(!Function) continue;
            const auto* Value=FindFProperty<FMapProperty>(Function,TEXT("Value")); ASSERT_THAT(IsNotNull(Value)); if(!Value) continue;
            if(FString(Name)==TEXT("ExplicitIn"))
            {
                ASSERT_THAT(IsTrue(Value->HasAllPropertyFlags(CPF_ConstParm|CPF_OutParm|CPF_ReferenceParm),Name));
            }
            else if(FString(Name)==TEXT("ExplicitOut"))
            {
                ASSERT_THAT(IsTrue(Value->HasAnyPropertyFlags(CPF_OutParm),Name));
                ASSERT_THAT(IsFalse(Value->HasAnyPropertyFlags(CPF_ReferenceParm|CPF_ConstParm),Name));
            }
            else
            {
                ASSERT_THAT(IsTrue(Value->HasAllPropertyFlags(CPF_OutParm|CPF_ReferenceParm),Name));
                ASSERT_THAT(IsFalse(Value->HasAnyPropertyFlags(CPF_ConstParm),Name));
            }
        }
    }


    void DelegateValueAndExplicitReferencePinsRemainDistinctAndBothDispatch()
    {
        const FString Source=TEXT(R"AS(
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FValuePinEvent,FName,Label);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FReferencePinEvent,const FName&in,Label);
UCLASS()
class ACoverageUFunctionDelegatePinActor : AActor
{
    UPROPERTY() FValuePinEvent ValueEvent;
    UPROPERTY() FReferencePinEvent ReferenceEvent;
    UPROPERTY() FName Input=n"Health";
    UPROPERTY() FName LastValue;
    UPROPERTY() FName LastReference;
    UPROPERTY() int Fired=0;
    UFUNCTION() void ValueTarget(FName Label) { FName Local=Label; LastValue=Local; Fired++; }
    UFUNCTION() void ReferenceTarget(const FName&in Label) { FName Local=Label; LastReference=Local; Fired++; }
    UFUNCTION(BlueprintOverride) void BeginPlay()
    {
        ValueEvent.AddDynamic(this,n"ValueTarget");
        ReferenceEvent.AddDynamic(this,n"ReferenceTarget");
        ValueEvent.Broadcast(Input);
        ReferenceEvent.Broadcast(Input);
    }
}
)AS");
        FUFunctionContainerFixture Fixture;
        const bool Started=Fixture.Start(Source,TEXT("DelegateValueAndExplicitReferencePins.as"),TEXT("ACoverageUFunctionDelegatePinActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); if(!Started) return;
        auto* ValueEvent=FindFProperty<FMulticastDelegateProperty>(Fixture.Actor->GetClass(),TEXT("ValueEvent"));
        auto* ReferenceEvent=FindFProperty<FMulticastDelegateProperty>(Fixture.Actor->GetClass(),TEXT("ReferenceEvent"));
        ASSERT_THAT(IsNotNull(ValueEvent)); ASSERT_THAT(IsNotNull(ReferenceEvent)); if(!ValueEvent||!ReferenceEvent) return;
        auto* Value=FindFProperty<FNameProperty>(ValueEvent->SignatureFunction,TEXT("Label"));
        auto* Reference=FindFProperty<FNameProperty>(ReferenceEvent->SignatureFunction,TEXT("Label"));
        ASSERT_THAT(IsNotNull(Value)); ASSERT_THAT(IsNotNull(Reference)); if(!Value||!Reference) return;
        ASSERT_THAT(IsFalse(Value->HasAnyPropertyFlags(CPF_OutParm|CPF_ReferenceParm|CPF_ConstParm)));
        ASSERT_THAT(IsTrue(Reference->HasAllPropertyFlags(CPF_OutParm|CPF_ReferenceParm|CPF_ConstParm)));
        auto* Fired=FindFProperty<FIntProperty>(Fixture.Actor->GetClass(),TEXT("Fired")); ASSERT_THAT(IsNotNull(Fired));
        ASSERT_THAT(AreEqual(2,Fired->GetPropertyValue_InContainer(Fixture.Actor)));
        for(const TCHAR* Name:{TEXT("Input"),TEXT("LastValue"),TEXT("LastReference")})
        {
            auto* Property=FindFProperty<FNameProperty>(Fixture.Actor->GetClass(),Name); ASSERT_THAT(IsNotNull(Property));
            ASSERT_THAT(AreEqual(FName(TEXT("Health")),Property->GetPropertyValue_InContainer(Fixture.Actor),Name));
        }
    }

};

TEST_CASE("AngelscriptBind.Game.UFunctionContainers.ContainerParameterAndReturnReflectionMatrix", "[Game][UFunctionContainers]")
{
	FBindFixture_RuntimeUFunctionContainerTests_UFunctionContainers_0 FixtureInstance;
	FixtureInstance.ContainerParameterAndReturnReflectionMatrix();
}
TEST_CASE("AngelscriptBind.Game.UFunctionContainers.ValueInputReflectionKeepsAuthoredReferenceDirections", "[Game][UFunctionContainers]")
{
	FBindFixture_RuntimeUFunctionContainerTests_UFunctionContainers_0 FixtureInstance;
	FixtureInstance.ValueInputReflectionKeepsAuthoredReferenceDirections();
}
TEST_CASE("AngelscriptBind.Game.UFunctionContainers.DelegateValueAndExplicitReferencePinsRemainDistinctAndBothDispatch", "[Game][UFunctionContainers]")
{
	FBindFixture_RuntimeUFunctionContainerTests_UFunctionContainers_0 FixtureInstance;
	FixtureInstance.DelegateValueAndExplicitReferencePinsRemainDistinctAndBothDispatch();
}

#endif
