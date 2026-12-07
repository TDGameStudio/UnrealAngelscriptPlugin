#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/Class.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"
#include <type_traits>

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptUFunctionStaticAdvancedTests
{
    struct FStaticAdvancedFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-ufunction-static-advanced")/Id);
        FAngelscriptEngine Runtime;
        bool Start(const FString& Source,const FString& Filename)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))return false;
            FAngelscriptEngineStartupRequest Request{true,true};
            Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASUFunctionStaticAdvanced_")+Id;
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
    struct FStaticAdvancedCall
    {
        FAutomationTestBase& Test;UObject* Target;UFunction* Function=nullptr;
        TUniquePtr<FStructOnScope> Parameters;TArray<FProperty*> Inputs;int32 Next=0;bool Valid=false;
        FStaticAdvancedCall(FAutomationTestBase& InTest,UObject* InTarget,FName Name):Test(InTest),Target(InTarget)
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
    TArray<FProperty*> GetOrderedParameters(UFunction* Function)
    {
        TArray<FProperty*> Parameters;
        for(TFieldIterator<FProperty> It(Function);It;++It)
            if(It->HasAnyPropertyFlags(CPF_Parm)&&!It->HasAnyPropertyFlags(CPF_ReturnParm))Parameters.Add(*It);
        Parameters.Sort([](const FProperty& A,const FProperty& B){return A.GetOffset_ForUFunction()<B.GetOffset_ForUFunction();});
        return Parameters;
    }
TEST_CLASS_WITH_FLAGS(UFunctionStaticAdvanced,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::StaticGlobalAdvancedMetadataAndNamespaceMatrix.
TEST_METHOD(StaticGlobalAdvancedMetadataAndNamespaceMatrix)
	{
		static const FString Filename(TEXT("ASCoverageUFunctionStaticAdvancedMetadata.as"));

		const FString ScriptSource = TEXT(R"AS(
			namespace CoverageUFunctionStaticHelpers
			{
				int Scale(int Value)
				{
					return Value * 2;
				}

				int Mix(int A, int B)
				{
					return A + B + 3;
				}
			}

			UFUNCTION(BlueprintCallable, Category="Coverage|StaticMeta", meta=(DisplayName="Static Meta Action", Keywords="static meta coverage", ToolTip="Static meta tooltip", ShortToolTip="Static short tooltip", CompactNodeTitle="SMA", DeprecatedFunction, DeprecationMessage="Use StaticMetaReplacement", DevelopmentOnly, BlueprintInternalUseOnly, CustomCoverageKey="StaticCustom"))
			int StaticMetadataAction(int Value)
			{
				return CoverageUFunctionStaticHelpers::Scale(Value) + 2;
			}

			UFUNCTION(BlueprintPure, Category="Coverage|StaticMeta", meta=(ScriptName="StaticAliasName", ReturnDisplayName="Coverage Return", AdvancedDisplay="Bias"))
			int StaticPureAlias(int Value, int Bias = 1)
			{
				return CoverageUFunctionStaticHelpers::Mix(Value, Bias);
			}

			UFUNCTION(BlueprintCallable, Category="Coverage|StaticMeta")
			void StaticOutAction(int Input, int&out Output)
			{
				Output = CoverageUFunctionStaticHelpers::Scale(Input) + 10;
			}
			)AS");
		FStaticAdvancedFixture Fixture;
		const bool bCompiled = Fixture.Start(ScriptSource, Filename);
		if (!bCompiled) TestRunner->AddError(Fixture.Runtime.GetDiagnostic());
		ASSERT_THAT(IsTrue(bCompiled, TEXT("static advanced metadata UFUNCTION module should compile")));
		if (!bCompiled)
		{
			return;
		}

		UClass* StaticsClass = Fixture.Runtime.FindScriptClass(GetStaticsClassNameFromFilename(Filename).ToString().RightChop(1));
		ASSERT_THAT(IsNotNull(StaticsClass, TEXT("static advanced metadata functions should generate a statics class")));
		if (StaticsClass == nullptr)
		{
			return;
		}

		UFunction* StaticMetadataAction = FindFunctionForTest(StaticsClass, TEXT("StaticMetadataAction"));
		UFunction* StaticPureAlias = FindFunctionForTest(StaticsClass, TEXT("StaticPureAlias"));
		UFunction* StaticOutAction = FindFunctionForTest(StaticsClass, TEXT("StaticOutAction"));
		ASSERT_THAT(IsNotNull(StaticMetadataAction, TEXT("StaticMetadataAction should be generated")));
		ASSERT_THAT(IsNotNull(StaticPureAlias, TEXT("StaticPureAlias should be generated")));
		ASSERT_THAT(IsNotNull(StaticOutAction, TEXT("StaticOutAction should be generated")));
		if (StaticMetadataAction == nullptr || StaticPureAlias == nullptr || StaticOutAction == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(HasAllFunctionFlags(StaticMetadataAction, FUNC_Static | FUNC_BlueprintCallable),
			TEXT("static metadata action should be static and BlueprintCallable")));
		ASSERT_THAT(IsFalse(StaticMetadataAction->HasAnyFunctionFlags(FUNC_BlueprintPure),
			TEXT("static metadata action should not accidentally become pure")));
		ASSERT_THAT(AreEqual(FString(TEXT("Coverage|StaticMeta")), StaticMetadataAction->GetMetaData(TEXT("Category")),
			TEXT("static metadata action Category should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Static Meta Action")), StaticMetadataAction->GetMetaData(TEXT("DisplayName")),
			TEXT("static metadata action DisplayName should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("static meta coverage")), StaticMetadataAction->GetMetaData(TEXT("Keywords")),
			TEXT("static metadata action Keywords should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Static meta tooltip")), StaticMetadataAction->GetMetaData(TEXT("ToolTip")),
			TEXT("static metadata action ToolTip should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Static short tooltip")), StaticMetadataAction->GetMetaData(TEXT("ShortToolTip")),
			TEXT("static metadata action ShortToolTip should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("SMA")), StaticMetadataAction->GetMetaData(TEXT("CompactNodeTitle")),
			TEXT("static metadata action CompactNodeTitle should round-trip")));
		ASSERT_THAT(IsTrue(StaticMetadataAction->HasMetaData(TEXT("DeprecatedFunction")),
			TEXT("static metadata action DeprecatedFunction should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Use StaticMetaReplacement")), StaticMetadataAction->GetMetaData(TEXT("DeprecationMessage")),
			TEXT("static metadata action DeprecationMessage should round-trip")));
		ASSERT_THAT(IsTrue(StaticMetadataAction->HasMetaData(TEXT("DevelopmentOnly")),
			TEXT("static metadata action DevelopmentOnly should round-trip")));
		ASSERT_THAT(IsTrue(StaticMetadataAction->HasMetaData(TEXT("BlueprintInternalUseOnly")),
			TEXT("static metadata action BlueprintInternalUseOnly should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("StaticCustom")), StaticMetadataAction->GetMetaData(TEXT("CustomCoverageKey")),
			TEXT("static metadata action custom metadata should round-trip")));

		ASSERT_THAT(IsTrue(HasAllFunctionFlags(StaticPureAlias, FUNC_Static | FUNC_BlueprintCallable | FUNC_BlueprintPure),
			TEXT("static pure alias should be static, callable, and pure")));
		ASSERT_THAT(AreEqual(FString(TEXT("StaticAliasName")), StaticPureAlias->GetMetaData(TEXT("ScriptName")),
			TEXT("static pure alias ScriptName should round-trip as opaque metadata")));
		ASSERT_THAT(IsNull(FindFunctionForTest(StaticsClass, TEXT("StaticAliasName")),
			TEXT("ScriptName metadata must be ignored and must not create a renamed static UFunction alias")));
		ASSERT_THAT(AreEqual(FString(TEXT("Coverage Return")), StaticPureAlias->GetMetaData(TEXT("ReturnDisplayName")),
			TEXT("static pure alias ReturnDisplayName should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Bias")), StaticPureAlias->GetMetaData(TEXT("AdvancedDisplay")),
			TEXT("static pure alias AdvancedDisplay should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("1")), StaticPureAlias->GetMetaData(TEXT("CPP_Default_Bias")),
			TEXT("static pure alias default parameter should round-trip")));

		FIntProperty* StaticActionValue = CastField<FIntProperty>(FindParameterForTest(StaticMetadataAction, TEXT("Value")));
		FObjectProperty* StaticActionWorld = CastField<FObjectProperty>(FindParameterForTest(StaticMetadataAction, TEXT("_World_Context")));
		FIntProperty* StaticActionReturn = CastField<FIntProperty>(StaticMetadataAction->GetReturnProperty());
		FIntProperty* StaticPureValue = CastField<FIntProperty>(FindParameterForTest(StaticPureAlias, TEXT("Value")));
		FIntProperty* StaticPureBias = CastField<FIntProperty>(FindParameterForTest(StaticPureAlias, TEXT("Bias")));
		FObjectProperty* StaticPureWorld = CastField<FObjectProperty>(FindParameterForTest(StaticPureAlias, TEXT("_World_Context")));
		FIntProperty* StaticPureReturn = CastField<FIntProperty>(StaticPureAlias->GetReturnProperty());
		ASSERT_THAT(IsNotNull(StaticActionValue, TEXT("StaticMetadataAction Value parameter should reflect")));
		ASSERT_THAT(IsNotNull(StaticActionWorld, TEXT("StaticMetadataAction should reflect generated world-context parameter")));
		ASSERT_THAT(IsNotNull(StaticActionReturn, TEXT("StaticMetadataAction return should reflect")));
		ASSERT_THAT(IsNotNull(StaticPureValue, TEXT("StaticPureAlias Value parameter should reflect")));
		ASSERT_THAT(IsNotNull(StaticPureBias, TEXT("StaticPureAlias Bias parameter should reflect")));
		ASSERT_THAT(IsNotNull(StaticPureWorld, TEXT("StaticPureAlias should reflect generated world-context parameter")));
		ASSERT_THAT(IsNotNull(StaticPureReturn, TEXT("StaticPureAlias return should reflect")));
		if (StaticActionValue == nullptr || StaticActionWorld == nullptr || StaticActionReturn == nullptr || StaticPureValue == nullptr
			|| StaticPureBias == nullptr || StaticPureWorld == nullptr || StaticPureReturn == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(UObject::StaticClass(), StaticActionWorld->PropertyClass,
			TEXT("StaticMetadataAction generated world-context parameter should be UObject")));
		ASSERT_THAT(AreEqual(UObject::StaticClass(), StaticPureWorld->PropertyClass,
			TEXT("StaticPureAlias generated world-context parameter should be UObject")));
		ASSERT_THAT(IsFalse(StaticPureValue->HasAnyPropertyFlags(CPF_AdvancedDisplay),
			TEXT("AdvancedDisplay should not mark StaticPureAlias Value")));
		ASSERT_THAT(IsTrue(StaticPureBias->HasAnyPropertyFlags(CPF_AdvancedDisplay),
			TEXT("AdvancedDisplay should mark StaticPureAlias Bias")));
		ASSERT_THAT(IsTrue(StaticPureReturn->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("StaticPureAlias return should carry CPF_ReturnParm")));

		const TArray<FProperty*> StaticOutParams = GetOrderedParameters(StaticOutAction);
		ASSERT_THAT(AreEqual(3, StaticOutParams.Num(), TEXT("StaticOutAction should expose two declared parameters plus generated world context")));
		ASSERT_THAT(IsTrue(StaticOutParams.IsValidIndex(1) && StaticOutParams[1]->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("static output should carry CPF_OutParm")));
		ASSERT_THAT(IsFalse(StaticOutParams.IsValidIndex(1) && StaticOutParams[1]->HasAnyPropertyFlags(CPF_ReferenceParm),
			TEXT("static output should remain out-only")));
		FObjectProperty* StaticOutWorld = CastField<FObjectProperty>(StaticOutParams.IsValidIndex(2) ? StaticOutParams[2] : nullptr);
		ASSERT_THAT(IsNotNull(StaticOutWorld, TEXT("StaticOutAction should append generated UObject world context")));
		if (StaticOutWorld == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(FName(TEXT("_World_Context")), StaticOutWorld->GetFName(),
			TEXT("StaticOutAction generated world-context parameter should keep the standard name")));
		ASSERT_THAT(AreEqual(UObject::StaticClass(), StaticOutWorld->PropertyClass,
			TEXT("StaticOutAction generated world-context parameter should be UObject")));

		UObject* StaticsDefaultObject = StaticsClass->GetDefaultObject();
		ASSERT_THAT(IsNotNull(StaticsDefaultObject, TEXT("static advanced metadata statics class should expose CDO")));
		if (StaticsDefaultObject == nullptr)
		{
			return;
		}

		FStaticAdvancedCall MetadataInvoker(*TestRunner, StaticsDefaultObject, TEXT("StaticMetadataAction"));
		ASSERT_THAT(IsTrue(MetadataInvoker.IsValid(), TEXT("StaticMetadataAction should be invokable")));
		if (!MetadataInvoker.IsValid())
		{
			return;
		}
		MetadataInvoker.AddParam<int32>(20);
		MetadataInvoker.AddParam<UObject*>(StaticsDefaultObject);
		ASSERT_THAT(AreEqual(42, MetadataInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("StaticMetadataAction should execute namespace helper call through statics class")));

		FStaticAdvancedCall PureInvoker(*TestRunner, StaticsDefaultObject, TEXT("StaticPureAlias"));
		ASSERT_THAT(IsTrue(PureInvoker.IsValid(), TEXT("StaticPureAlias should be invokable")));
		if (!PureInvoker.IsValid())
		{
			return;
		}
		PureInvoker.AddParam<int32>(30);
		PureInvoker.AddParam<int32>(9);
		PureInvoker.AddParam<UObject*>(StaticsDefaultObject);
		ASSERT_THAT(AreEqual(42, PureInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("StaticPureAlias should execute namespace helper with explicit default override")));

		FStaticAdvancedCall OutInvoker(*TestRunner, StaticsDefaultObject, TEXT("StaticOutAction"));
		ASSERT_THAT(IsTrue(OutInvoker.IsValid(), TEXT("StaticOutAction should be invokable")));
		if (!OutInvoker.IsValid())
		{
			return;
		}
		OutInvoker.AddParam<int32>(16);
		FProperty* OutputSlotProperty = nullptr;
		void* OutputSlot = nullptr;
		ASSERT_THAT(IsTrue(OutInvoker.AddParamSlot(OutputSlotProperty, OutputSlot),
			TEXT("StaticOutAction should expose out parameter slot")));
		FIntProperty* OutputIntProperty = CastField<FIntProperty>(OutputSlotProperty);
		ASSERT_THAT(IsNotNull(OutputIntProperty, TEXT("StaticOutAction out slot should be FIntProperty")));
		if (OutputSlot == nullptr || OutputIntProperty == nullptr)
		{
			return;
		}
		OutInvoker.AddParam<UObject*>(StaticsDefaultObject);
		ASSERT_THAT(IsTrue(OutInvoker.Call(), TEXT("StaticOutAction should write reflected out parameter")));
		ASSERT_THAT(AreEqual(42, OutputIntProperty->GetPropertyValue(OutputSlot),
			TEXT("StaticOutAction should write namespace-computed out value")));
	}
};
}
#endif
