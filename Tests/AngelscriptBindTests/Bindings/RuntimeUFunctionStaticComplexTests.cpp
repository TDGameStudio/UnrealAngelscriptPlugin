#include "BindTestHarness.h"
#include "Runtime/AngelscriptRuntime.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/Class.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"
#include <type_traits>

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptUFunctionStaticComplexTests
{
    struct FStaticComplexFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-ufunction-static-complex")/Id);
        FAngelscriptRuntime Runtime;
        bool Start(const FString& Source,const FString& Filename)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))return false;
            FAngelscriptRuntimeStartupRequest Request{true,true};
            Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASUFunctionStaticComplex_")+Id;
            Runtime.Start(Request);return Runtime.IsReady();
        }
    };
    FName GetStaticsClassNameFromFilename(const FString& Filename)
    {
        FString Module=Filename.Replace(TEXT("\\"),TEXT("/"));
        Module.RemoveFromEnd(TEXT(".as"));Module=Module.Replace(TEXT("/"),TEXT("."));
        FString Identifier;
        for(TCHAR Character:Module)
            Identifier+=((Character>='A'&&Character<='Z')||(Character>='a'&&Character<='z')||(Character>='0'&&Character<='9')||Character=='_')?Character:TEXT('_');
        return FName(*FString::Printf(TEXT("UModule_%sStatics"),*Identifier));
    }
    UFunction* FindFunctionForTest(UClass* Class,FName Name){return Class?Class->FindFunctionByName(Name):nullptr;}
    FProperty* FindParameterForTest(UFunction* Function,FName Name){return Function?FindFProperty<FProperty>(Function,Name):nullptr;}
    struct FStaticComplexCall
    {
        FAutomationTestBase& Test;UObject* Target;UFunction* Function=nullptr;
        TUniquePtr<FStructOnScope> Parameters;TArray<FProperty*> Inputs;int32 Next=0;bool Valid=false;
        FStaticComplexCall(FAutomationTestBase& InTest,UObject* InTarget,FName Name):Test(InTest),Target(InTarget)
        {
            if(!Target)return;Function=Target->FindFunction(Name);if(!Function)return;
            Parameters=MakeUnique<FStructOnScope>(Function);if(!Parameters->GetStructMemory())return;
            for(TFieldIterator<FProperty> It(Function);It;++It)if(It->HasAnyPropertyFlags(CPF_Parm)&&!It->HasAnyPropertyFlags(CPF_ReturnParm))Inputs.Add(*It);
            Inputs.Sort([](const FProperty& A,const FProperty& B){return A.GetOffset_ForUFunction()<B.GetOffset_ForUFunction();});Valid=true;
        }
        bool IsValid()const{return Valid;}
        void* GetParamsMemory()const{return Parameters?Parameters->GetStructMemory():nullptr;}
        bool AddParamSlot(FProperty*& Property,void*& Slot)
        {
            Property=nullptr;Slot=nullptr;
            if(!Valid||!Test.TestTrue(TEXT("Complex reflected slot must exist"),Inputs.IsValidIndex(Next))){Valid=false;return false;}
            Property=Inputs[Next++];Slot=Property->ContainerPtrToValuePtr<void>(GetParamsMemory());
            if(!Test.TestNotNull(TEXT("Complex native slot must be initialized"),Slot)){Valid=false;return false;}
            return true;
        }
        bool Call()
        {
            if(!Valid||!Test.TestEqual(TEXT("Every complex reflected input requires native storage"),Next,Inputs.Num()))return false;
            Target->ProcessEvent(Function,GetParamsMemory());return true;
        }

        template<typename T> void AddParam(T Value)
        {
            if(!Valid||!Test.TestTrue(TEXT("Static function parameter must exist"),Inputs.IsValidIndex(Next))){Valid=false;return;}
            FProperty* Property=Inputs[Next++];
            if constexpr(std::is_same_v<T,UObject*>)
            {
                const auto* Typed=CastField<FObjectProperty>(Property);
                if(!Test.TestNotNull(TEXT("UObject input requires FObjectProperty"),Typed)){Valid=false;return;}
                Typed->SetObjectPropertyValue_InContainer(Parameters->GetStructMemory(),Value);
            }
            else
            {
                static_assert(std::is_same_v<T,int32>);const auto* Typed=CastField<FIntProperty>(Property);
                if(!Test.TestNotNull(TEXT("int32 input requires FIntProperty"),Typed)){Valid=false;return;}
                Typed->SetPropertyValue_InContainer(Parameters->GetStructMemory(),Value);
            }
        }
        template<typename T> T CallAndReturn(T Fallback)
        {
            static_assert(std::is_same_v<T,int32>);
            if(!Valid||!Test.TestEqual(TEXT("All static function inputs must be supplied"),Next,Inputs.Num()))return Fallback;
            const auto* Return=CastField<FIntProperty>(Function->GetReturnProperty());
            if(!Test.TestNotNull(TEXT("Static return requires FIntProperty"),Return))return Fallback;
            Target->ProcessEvent(Function,Parameters->GetStructMemory());
            return Return->GetPropertyValue_InContainer(Parameters->GetStructMemory());
        }
    };

    bool HasAllFunctionFlags(const UFunction* Function,EFunctionFlags Flags){return Function&&Function->HasAllFunctionFlags(Flags);}
    bool AddIntArrayValue(FAutomationTestBase& Test,const FArrayProperty& Property,void* Address,int32 Value)
    {
        const auto* Inner=CastField<FIntProperty>(Property.Inner);
        if(!Test.TestNotNull(TEXT("TArray<int> inner property should be FIntProperty"),Inner))return false;
        FScriptArrayHelper Array(&Property,Address);const int32 Index=Array.AddValue();void* Slot=Array.GetRawPtr(Index);
        if(!Test.TestNotNull(TEXT("TArray<int> added item should expose writable memory"),Slot))return false;
        Inner->SetPropertyValue(Slot,Value);return true;
    }
    bool WritePayloadStructValue(FAutomationTestBase& Test,const FStructProperty& Property,void* Address,int32 Count,const FString& Label)
    {
        const auto* CountProperty=FindFProperty<FIntProperty>(Property.Struct,TEXT("Count"));
        const auto* LabelProperty=FindFProperty<FStrProperty>(Property.Struct,TEXT("Label"));
        if(!Test.TestNotNull(TEXT("payload struct should expose Count"),CountProperty)||!Test.TestNotNull(TEXT("payload struct should expose Label"),LabelProperty))return false;
        CountProperty->SetPropertyValue_InContainer(Address,Count);LabelProperty->SetPropertyValue_InContainer(Address,Label);return true;
    }
    bool VerifyPayloadStructValue(FAutomationTestBase& Test,const FStructProperty& Property,const void* Address,int32 Count,const FString& Label,const TCHAR* Prefix)
    {
        const auto* CountProperty=FindFProperty<FIntProperty>(Property.Struct,TEXT("Count"));
        const auto* LabelProperty=FindFProperty<FStrProperty>(Property.Struct,TEXT("Label"));
        if(!Test.TestNotNull(TEXT("payload struct should expose Count"),CountProperty)||!Test.TestNotNull(TEXT("payload struct should expose Label"),LabelProperty))return false;
        return Test.TestEqual(*FString::Printf(TEXT("%s Count should match"),Prefix),CountProperty->GetPropertyValue_InContainer(Address),Count)
            &&Test.TestEqual(*FString::Printf(TEXT("%s Label should match"),Prefix),LabelProperty->GetPropertyValue_InContainer(Address),Label);
    }
struct FBindFixture_RuntimeUFunctionStaticComplexTests_UFunctionStaticComplex_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::StaticGlobalComplexParameterMatrix.
void StaticGlobalComplexParameterMatrix()
	{
		static const FString Filename(TEXT("ASCoverageUFunctionStaticGlobalComplexParameters.as"));

		const FString ScriptSource = TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FUFunctionGlobalPayload
			{
				UPROPERTY()
				int Count = 0;

				UPROPERTY()
				FString Label;
			}

			UFUNCTION(BlueprintCallable, Category="Coverage|GlobalComplex")
			int StaticScorePayload(UObject WorldContextObject, const FUFunctionGlobalPayload&in Payload, const TArray<int>&in Values)
			{
				int Sum = 0;
				for (int Value : Values)
				{
					Sum += Value;
				}

				return (WorldContextObject != nullptr ? 1 : 0) + Payload.Count + Payload.Label.Len() + Sum;
			}

			UFUNCTION(BlueprintCallable, Category="Coverage|GlobalComplex")
			void StaticFillPayload(UObject WorldContextObject, FUFunctionGlobalPayload&out OutPayload, int&out OutScore)
			{
				OutPayload.Count = WorldContextObject != nullptr ? 17 : -17;
				OutPayload.Label = "GlobalPayload";
				OutScore = OutPayload.Count + OutPayload.Label.Len();
			}

			UFUNCTION(BlueprintPure, Category="Coverage|GlobalComplex")
			FUFunctionGlobalPayload StaticReturnPayload(UObject WorldContextObject, int Value)
			{
				FUFunctionGlobalPayload Payload;
				Payload.Count = WorldContextObject != nullptr ? Value : -Value;
				Payload.Label = "ReturnedGlobal";
				return Payload;
			}
			)AS");
		FStaticComplexFixture Fixture;
		const bool bCompiled = Fixture.Start(ScriptSource, Filename);
		if (!bCompiled) TestRunner->AddError(Fixture.Runtime.GetDiagnostic());
		ASSERT_THAT(IsTrue(bCompiled, TEXT("static global complex UFUNCTION module should compile")));
		if (!bCompiled)
		{
			return;
		}

		UClass* StaticsClass = Fixture.Runtime.FindScriptClass(GetStaticsClassNameFromFilename(Filename).ToString().RightChop(1));
		ASSERT_THAT(IsNotNull(StaticsClass, TEXT("complex global UFUNCTIONs should generate a statics class")));
		if (StaticsClass == nullptr)
		{
			return;
		}

		UFunction* StaticScorePayload = FindFunctionForTest(StaticsClass, TEXT("StaticScorePayload"));
		UFunction* StaticFillPayload = FindFunctionForTest(StaticsClass, TEXT("StaticFillPayload"));
		UFunction* StaticReturnPayload = FindFunctionForTest(StaticsClass, TEXT("StaticReturnPayload"));
		ASSERT_THAT(IsNotNull(StaticScorePayload, TEXT("StaticScorePayload should be generated")));
		ASSERT_THAT(IsNotNull(StaticFillPayload, TEXT("StaticFillPayload should be generated")));
		ASSERT_THAT(IsNotNull(StaticReturnPayload, TEXT("StaticReturnPayload should be generated")));
		if (StaticScorePayload == nullptr || StaticFillPayload == nullptr || StaticReturnPayload == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(HasAllFunctionFlags(StaticScorePayload, FUNC_Static | FUNC_BlueprintCallable),
			TEXT("complex global callable should be static and BlueprintCallable")));
		ASSERT_THAT(IsTrue(HasAllFunctionFlags(StaticFillPayload, FUNC_Static | FUNC_BlueprintCallable),
			TEXT("complex global out-param function should be static and BlueprintCallable")));
		ASSERT_THAT(IsTrue(HasAllFunctionFlags(StaticReturnPayload, FUNC_Static | FUNC_BlueprintCallable | FUNC_BlueprintPure),
			TEXT("complex global pure function should be static, callable, and pure")));

		FObjectProperty* ScoreWorldParam = CastField<FObjectProperty>(FindParameterForTest(StaticScorePayload, TEXT("WorldContextObject")));
		FStructProperty* ScorePayloadParam = CastField<FStructProperty>(FindParameterForTest(StaticScorePayload, TEXT("Payload")));
		FArrayProperty* ScoreValuesParam = CastField<FArrayProperty>(FindParameterForTest(StaticScorePayload, TEXT("Values")));
		FIntProperty* ScoreReturnParam = CastField<FIntProperty>(StaticScorePayload->GetReturnProperty());
		ASSERT_THAT(IsNotNull(ScoreWorldParam, TEXT("StaticScorePayload should reflect explicit world-context object")));
		ASSERT_THAT(IsNotNull(ScorePayloadParam, TEXT("StaticScorePayload should reflect AS struct const-ref parameter")));
		ASSERT_THAT(IsNotNull(ScoreValuesParam, TEXT("StaticScorePayload should reflect TArray<int> const-ref parameter")));
		ASSERT_THAT(IsNotNull(ScoreReturnParam, TEXT("StaticScorePayload should reflect int return")));
		if (ScoreWorldParam == nullptr || ScorePayloadParam == nullptr || ScoreValuesParam == nullptr || ScoreReturnParam == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(UObject::StaticClass(), ScoreWorldParam->PropertyClass,
			TEXT("StaticScorePayload world-context parameter should preserve UObject")));
		ASSERT_THAT(IsTrue(ScorePayloadParam->HasAllPropertyFlags(CPF_ConstParm | CPF_OutParm | CPF_ReferenceParm),
			TEXT("global AS struct const-ref parameter should carry const/out/reference flags")));
		ASSERT_THAT(IsTrue(ScoreValuesParam->HasAllPropertyFlags(CPF_ConstParm | CPF_OutParm | CPF_ReferenceParm),
			TEXT("global TArray<int> const-ref parameter should carry const/out/reference flags")));
		ASSERT_THAT(IsNotNull(CastField<FIntProperty>(ScoreValuesParam->Inner),
			TEXT("global TArray<int> parameter inner should be FIntProperty")));
		ASSERT_THAT(IsTrue(ScoreReturnParam->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("global score return should carry CPF_ReturnParm")));

		FStructProperty* FillOutPayloadParam = CastField<FStructProperty>(FindParameterForTest(StaticFillPayload, TEXT("OutPayload")));
		FIntProperty* FillOutScoreParam = CastField<FIntProperty>(FindParameterForTest(StaticFillPayload, TEXT("OutScore")));
		ASSERT_THAT(IsNotNull(FillOutPayloadParam, TEXT("StaticFillPayload should reflect AS struct out parameter")));
		ASSERT_THAT(IsNotNull(FillOutScoreParam, TEXT("StaticFillPayload should reflect int out parameter")));
		if (FillOutPayloadParam == nullptr || FillOutScoreParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(ScorePayloadParam->Struct, FillOutPayloadParam->Struct,
			TEXT("global input and out payload parameters should share the generated struct type")));
		ASSERT_THAT(IsTrue(FillOutPayloadParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("global AS struct &out parameter should carry CPF_OutParm")));
		ASSERT_THAT(IsFalse(FillOutPayloadParam->HasAnyPropertyFlags(CPF_ConstParm | CPF_ReturnParm),
			TEXT("global AS struct &out parameter should not be const or return")));
		ASSERT_THAT(IsTrue(FillOutScoreParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("global int &out parameter should carry CPF_OutParm")));

		FStructProperty* ReturnPayloadParam = CastField<FStructProperty>(StaticReturnPayload->GetReturnProperty());
		FObjectProperty* ReturnWorldParam = CastField<FObjectProperty>(FindParameterForTest(StaticReturnPayload, TEXT("WorldContextObject")));
		FIntProperty* ReturnValueParam = CastField<FIntProperty>(FindParameterForTest(StaticReturnPayload, TEXT("Value")));
		ASSERT_THAT(IsNotNull(ReturnPayloadParam, TEXT("StaticReturnPayload should reflect AS struct return")));
		ASSERT_THAT(IsNotNull(ReturnWorldParam, TEXT("StaticReturnPayload should reflect explicit world-context object")));
		ASSERT_THAT(IsNotNull(ReturnValueParam, TEXT("StaticReturnPayload should reflect int input")));
		if (ReturnPayloadParam == nullptr || ReturnWorldParam == nullptr || ReturnValueParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(ScorePayloadParam->Struct, ReturnPayloadParam->Struct,
			TEXT("global AS struct return should share the generated struct type")));
		ASSERT_THAT(IsTrue(ReturnPayloadParam->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("global AS struct return should carry CPF_ReturnParm")));

		UObject* StaticsDefaultObject = StaticsClass->GetDefaultObject();
		ASSERT_THAT(IsNotNull(StaticsDefaultObject, TEXT("complex global statics class should expose a default object")));
		if (StaticsDefaultObject == nullptr)
		{
			return;
		}

		FStaticComplexCall ScoreInvoker(*TestRunner, StaticsDefaultObject, TEXT("StaticScorePayload"));
		ASSERT_THAT(IsTrue(ScoreInvoker.IsValid(), TEXT("StaticScorePayload should be invokable")));
		if (!ScoreInvoker.IsValid())
		{
			return;
		}
		ScoreInvoker.AddParam<UObject*>(StaticsDefaultObject);
		FProperty* PayloadSlotProperty = nullptr;
		void* PayloadSlot = nullptr;
		ASSERT_THAT(IsTrue(ScoreInvoker.AddParamSlot(PayloadSlotProperty, PayloadSlot),
			TEXT("StaticScorePayload should expose payload parameter slot")));
		FStructProperty* PayloadSlotStructProperty = CastField<FStructProperty>(PayloadSlotProperty);
		ASSERT_THAT(IsNotNull(PayloadSlotStructProperty, TEXT("payload parameter slot should be FStructProperty")));
		if (PayloadSlot == nullptr || PayloadSlotStructProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(ScorePayloadParam->Struct, PayloadSlotStructProperty->Struct,
			TEXT("payload parameter slot should use the generated struct type")));
		ASSERT_THAT(IsTrue(WritePayloadStructValue(*TestRunner, *PayloadSlotStructProperty, PayloadSlot, 10, FString(TEXT("Payload")))));

		FProperty* ValuesSlotProperty = nullptr;
		void* ValuesSlot = nullptr;
		ASSERT_THAT(IsTrue(ScoreInvoker.AddParamSlot(ValuesSlotProperty, ValuesSlot),
			TEXT("StaticScorePayload should expose TArray<int> parameter slot")));
		FArrayProperty* ValuesSlotArrayProperty = CastField<FArrayProperty>(ValuesSlotProperty);
		ASSERT_THAT(IsNotNull(ValuesSlotArrayProperty, TEXT("Values parameter slot should be FArrayProperty")));
		if (ValuesSlot == nullptr || ValuesSlotArrayProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AddIntArrayValue(*TestRunner, *ValuesSlotArrayProperty, ValuesSlot, 7)));
		ASSERT_THAT(IsTrue(AddIntArrayValue(*TestRunner, *ValuesSlotArrayProperty, ValuesSlot, 8)));
		ASSERT_THAT(IsTrue(AddIntArrayValue(*TestRunner, *ValuesSlotArrayProperty, ValuesSlot, 9)));
		ScoreInvoker.AddParam<UObject*>(StaticsDefaultObject);
		ASSERT_THAT(IsTrue(ScoreInvoker.Call(), TEXT("StaticScorePayload should execute through reflected parameter slots")));
		ASSERT_THAT(AreEqual(42, ScoreReturnParam->GetPropertyValue_InContainer(ScoreInvoker.GetParamsMemory()),
			TEXT("complex global UFUNCTION should score world context, AS struct, and array inputs")));

		FStaticComplexCall FillInvoker(*TestRunner, StaticsDefaultObject, TEXT("StaticFillPayload"));
		ASSERT_THAT(IsTrue(FillInvoker.IsValid(), TEXT("StaticFillPayload should be invokable")));
		if (!FillInvoker.IsValid())
		{
			return;
		}
		FillInvoker.AddParam<UObject*>(StaticsDefaultObject);
		FProperty* FillPayloadSlotProperty = nullptr;
		void* FillPayloadSlot = nullptr;
		FProperty* FillScoreSlotProperty = nullptr;
		void* FillScoreSlot = nullptr;
		ASSERT_THAT(IsTrue(FillInvoker.AddParamSlot(FillPayloadSlotProperty, FillPayloadSlot),
			TEXT("StaticFillPayload should expose payload out slot")));
		ASSERT_THAT(IsTrue(FillInvoker.AddParamSlot(FillScoreSlotProperty, FillScoreSlot),
			TEXT("StaticFillPayload should expose score out slot")));
		FStructProperty* FillPayloadSlotStructProperty = CastField<FStructProperty>(FillPayloadSlotProperty);
		FIntProperty* FillScoreSlotIntProperty = CastField<FIntProperty>(FillScoreSlotProperty);
		ASSERT_THAT(IsNotNull(FillPayloadSlotStructProperty, TEXT("payload out slot should be FStructProperty")));
		ASSERT_THAT(IsNotNull(FillScoreSlotIntProperty, TEXT("score out slot should be FIntProperty")));
		if (FillPayloadSlot == nullptr || FillScoreSlot == nullptr || FillPayloadSlotStructProperty == nullptr || FillScoreSlotIntProperty == nullptr)
		{
			return;
		}
		FillInvoker.AddParam<UObject*>(StaticsDefaultObject);
		ASSERT_THAT(IsTrue(FillInvoker.Call(), TEXT("StaticFillPayload should write reflected out parameters")));
		ASSERT_THAT(IsTrue(VerifyPayloadStructValue(*TestRunner, *FillPayloadSlotStructProperty, FillPayloadSlot, 17, FString(TEXT("GlobalPayload")),
			TEXT("StaticFillPayload out payload"))));
		ASSERT_THAT(AreEqual(30, FillScoreSlotIntProperty->GetPropertyValue(FillScoreSlot),
			TEXT("StaticFillPayload should write score out parameter")));

		FStaticComplexCall ReturnInvoker(*TestRunner, StaticsDefaultObject, TEXT("StaticReturnPayload"));
		ASSERT_THAT(IsTrue(ReturnInvoker.IsValid(), TEXT("StaticReturnPayload should be invokable")));
		if (!ReturnInvoker.IsValid())
		{
			return;
		}
		ReturnInvoker.AddParam<UObject*>(StaticsDefaultObject);
		ReturnInvoker.AddParam<int32>(42);
		ReturnInvoker.AddParam<UObject*>(StaticsDefaultObject);
		ASSERT_THAT(IsTrue(ReturnInvoker.Call(), TEXT("StaticReturnPayload should execute")));
		void* ReturnSlot = ReturnPayloadParam->ContainerPtrToValuePtr<void>(ReturnInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnSlot, TEXT("StaticReturnPayload return slot should be readable")));
		if (ReturnSlot == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(VerifyPayloadStructValue(*TestRunner, *ReturnPayloadParam, ReturnSlot, 42, FString(TEXT("ReturnedGlobal")),
			TEXT("StaticReturnPayload return payload"))));
	}
};

TEST_CASE("AngelscriptBind.Bindings.UFunctionStaticComplex.StaticGlobalComplexParameterMatrix", "[Bindings][UFunctionStaticComplex]")
{
	FBindFixture_RuntimeUFunctionStaticComplexTests_UFunctionStaticComplex_0 FixtureInstance;
	FixtureInstance.StaticGlobalComplexParameterMatrix();
}

}
#endif
