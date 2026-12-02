#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Core/AngelscriptEngine.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASStruct.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "StartAngelscriptHeaders.h"
#include "angelscript.h"
#include "EndAngelscriptHeaders.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
#define ASTEST_AS(Source) TEXT(Source)
namespace AngelscriptRuntimeStructDependencyTests
{
    struct FRuntimeStructDependencyFixture
    {
        FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/struct-dependency") / Id);
        FAngelscriptRuntime Runtime;
        TArray<TStrongObjectPtr<UObject>> ReflectedObjects;
        int32 CompileSequence = 0;
        void ObserveCompile()
        {
            ++CompileSequence;
            auto Desc = GetClass(TEXT("FHotReloadDependencyPayload"));
            UClass* Consumer = Runtime.FindScriptClass(TEXT("UHotReloadDependencyConsumer"));
            UFunction* Function = Consumer ? Consumer->FindFunctionByName(TEXT("ReadPayload")) : nullptr;
            FStructProperty* Parameter = Function ? FindFProperty<FStructProperty>(Function, TEXT("Payload")) : nullptr;
            auto ConsumerDesc = Context() ? Context()->GetClass(TEXT("UHotReloadDependencyConsumer")) : nullptr;
            auto Method = ConsumerDesc ? ConsumerDesc->GetMethod(TEXT("ReadPayload")) : nullptr;
            asITypeInfo* ArgumentType = Method && Method->Arguments.Num() ? Method->Arguments[0].Type.ScriptClass : nullptr;
            UE_LOG(LogTemp, Display, TEXT("[StructDependency] step=%d provider=%p consumer=%p parameterStruct=%p sourceCount=%d moduleCount=%d"),
                CompileSequence, Desc ? Desc->Struct : nullptr, Consumer, Parameter ? Parameter->Struct.Get() : nullptr,
                Runtime.GetDiscoveredSourceCount(), Runtime.GetPublishedModuleCount());
            UE_LOG(LogTemp, Display, TEXT("[StructDependencyTypes] step=%d providerType=%p consumerType=%p argumentType=%p sdkMethods=%u descriptorMethods=%d"),
                CompileSequence, Desc ? Desc->ScriptType : nullptr, ConsumerDesc ? ConsumerDesc->ScriptType : nullptr, ArgumentType,
                ConsumerDesc && ConsumerDesc->ScriptType ? ConsumerDesc->ScriptType->GetMethodCount() : 0u, ConsumerDesc ? ConsumerDesc->Methods.Num() : 0);
        }
        FAngelscriptEngine* Context() const { return FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine()); }
        bool Write(FName ModuleName, const FString& RelativePath, const FString& Source)
        {
            FString Expected = RelativePath.LeftChop(3).Replace(TEXT("/"), TEXT("."));
            if (Expected != ModuleName.ToString()) return false;
            const FString File = Root / RelativePath;
            return IFileManager::Get().MakeDirectory(*FPaths::GetPath(File), true)
                && FFileHelper::SaveStringToFile(Source, *File);
        }
        bool Compile()
        {
            if (Runtime.GetState() == EAngelscriptRuntimeState::Stopped)
            {
                FAngelscriptRuntimeStartupRequest Request{true, true};
                Request.SourceRoots.Add(Root);
                Request.ScriptPackageName = TEXT("/Script/ASStructDependency_") + Id;
                Runtime.Start(Request);
                ObserveCompile();
                return Runtime.IsReady();
            }
            const auto Result = Runtime.ReloadSources(EAngelscriptSourceReloadMode::Structural);
            ObserveCompile();
            return Result == EAngelscriptSourceReloadResult::Applied || Result == EAngelscriptSourceReloadResult::NoChanges;
        }
        TSharedPtr<FAngelscriptClassDesc> GetClass(const FString& Name)
        {
            if (!Context()) return nullptr;
            FAngelscriptEngineScope Scope(*Context());
            auto Desc = Context()->GetClass(Name);
            if (Desc)
            {
                if (Desc->Struct) ReflectedObjects.Emplace(Desc->Struct);
                if (Desc->Class) ReflectedObjects.Emplace(Desc->Class);
            }
            return Desc;
        }
        bool DiscardModule(const TCHAR* Name)
        {
            if (!Context()) return false;
            FAngelscriptEngineScope Scope(*Context());
            return Context()->DiscardModule(Name);
        }
    };
    static bool CompileAnnotatedModuleFromMemory(FRuntimeStructDependencyFixture* Fixture, FName Module,
        const FString& Filename, const FString& Source)
    {
        return Fixture->Write(Module, Filename, Source) && Fixture->Compile();
    }
    static bool CompileModuleWithResult(FRuntimeStructDependencyFixture* Fixture, ECompileType Type, FName Module,
        const FString& Filename, const FString& Source, ECompileResult& Result)
    {
        Result = ECompileResult::Error;
        if (Type != ECompileType::FullReload || !Fixture->Write(Module, Filename, Source) || !Fixture->Compile()) return false;
        Result = ECompileResult::FullyHandled;
        return true;
    }
    static UClass* FindGeneratedClass(FRuntimeStructDependencyFixture* Fixture, const TCHAR* Name)
    {
        UClass* Class = Fixture->Runtime.FindScriptClass(Name);
        if (Class) Fixture->ReflectedObjects.Emplace(Class);
        return Class;
    }
    static UFunction* FindGeneratedFunction(UClass* Class, const TCHAR* Name)
    { return Class ? Class->FindFunctionByName(Name) : nullptr; }
}
using FRuntimeStructDependencyFixture = AngelscriptRuntimeStructDependencyTests::FRuntimeStructDependencyFixture;
TEST_CLASS_WITH_FLAGS(StructDependencyReload, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
    static UFunction* FindGeneratedFunction(UClass* Class, const TCHAR* Name)
    { return AngelscriptRuntimeStructDependencyTests::FindGeneratedFunction(Class, Name); }
	inline static const FName ProviderModuleName = FName(TEXT("HotReload.Dependency.HotReloadDependencyProvider"));
	inline static const FName ConsumerModuleName = FName(TEXT("HotReload.Dependency.HotReloadDependencyConsumer"));
	inline static const FString ProviderRelativeScriptPath = FString(TEXT("HotReload/Dependency/HotReloadDependencyProvider.as"));
	inline static const FString ConsumerRelativeScriptPath = FString(TEXT("HotReload/Dependency/HotReloadDependencyConsumer.as"));

public:
	TEST_METHOD(ProviderStructFullReloadRetargetsConsumerFunctionParameter)
	{
		FRuntimeStructDependencyFixture Engine;

		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ConsumerModuleName.ToString());
			Engine.DiscardModule(*ProviderModuleName.ToString());
		};

		const FString ProviderV1Source = ASTEST_AS(R"AS(
			USTRUCT()
			struct FHotReloadDependencyPayload
			{
				UPROPERTY()
				int Value = 1;
			}
			)AS");

		const FString ConsumerV1Source = ASTEST_AS(R"AS(
			import HotReload.Dependency.HotReloadDependencyProvider;

			UCLASS()
			class UHotReloadDependencyConsumer : UObject
			{
				UFUNCTION()
				int ReadPayload(FHotReloadDependencyPayload Payload)
				{
					return Payload.Value;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, ProviderModuleName, ProviderRelativeScriptPath, ProviderV1Source),
			TEXT("Initial dependency provider struct module should compile")));
		ASSERT_THAT(IsTrue(
			CompileAnnotatedModuleFromMemory(&Engine, ConsumerModuleName, ConsumerRelativeScriptPath, ConsumerV1Source),
			TEXT("Initial dependency consumer module should compile")));

		const TSharedPtr<FAngelscriptClassDesc> StructDescBeforeReload = Engine.GetClass(TEXT("FHotReloadDependencyPayload"));
		UClass* ConsumerClassBeforeReload = FindGeneratedClass(&Engine, TEXT("UHotReloadDependencyConsumer"));
		ASSERT_THAT(IsTrue(StructDescBeforeReload.IsValid(), TEXT("Provider struct should be registered before reload")));
		ASSERT_THAT(IsNotNull(StructDescBeforeReload->Struct, TEXT("Provider struct object should exist before reload")));
		ASSERT_THAT(IsNotNull(ConsumerClassBeforeReload, TEXT("Consumer class should exist before provider reload")));

		UFunction* ReadPayloadBeforeReload = FindGeneratedFunction(ConsumerClassBeforeReload, TEXT("ReadPayload"));
		ASSERT_THAT(IsNotNull(ReadPayloadBeforeReload, TEXT("Consumer ReadPayload should exist before provider reload")));
		FStructProperty* PayloadParameterBeforeReload = FindFProperty<FStructProperty>(ReadPayloadBeforeReload, TEXT("Payload"));
		ASSERT_THAT(IsNotNull(PayloadParameterBeforeReload, TEXT("Consumer payload parameter should exist before reload")));
		ASSERT_THAT(AreEqual(StructDescBeforeReload->Struct, PayloadParameterBeforeReload->Struct, TEXT("Consumer parameter should target provider struct before reload")));

		const FString ProviderV2Source = ASTEST_AS(R"AS(
			USTRUCT()
			struct FHotReloadDependencyPayload
			{
				UPROPERTY()
				int Value = 1;

				UPROPERTY()
				int Bonus = 2;
			}
			)AS");

		ECompileResult ReloadResult = ECompileResult::Error;
		ASSERT_THAT(IsTrue(
			CompileModuleWithResult(&Engine, ECompileType::FullReload, ProviderModuleName, ProviderRelativeScriptPath, ProviderV2Source, ReloadResult),
			TEXT("Provider struct full reload should compile")));
		ASSERT_THAT(IsTrue(
			ReloadResult == ECompileResult::FullyHandled || ReloadResult == ECompileResult::PartiallyHandled,
			TEXT("Provider struct full reload should be handled")));

		const TSharedPtr<FAngelscriptClassDesc> StructDescAfterReload = Engine.GetClass(TEXT("FHotReloadDependencyPayload"));
		ASSERT_THAT(IsTrue(StructDescAfterReload.IsValid(), TEXT("Provider struct should be registered after reload")));
		ASSERT_THAT(IsNotNull(StructDescAfterReload->Struct, TEXT("Provider struct object should exist after reload")));
		ASSERT_THAT(AreNotEqual(StructDescBeforeReload->Struct, StructDescAfterReload->Struct, TEXT("Provider full reload should replace the struct object")));
		ASSERT_THAT(IsNotNull(FindFProperty<FIntProperty>(StructDescAfterReload->Struct, TEXT("Bonus")), TEXT("Provider struct reload should expose the new Bonus field")));

		const FString ConsumerV2Source = ASTEST_AS(R"AS(
			import HotReload.Dependency.HotReloadDependencyProvider;

			UCLASS()
			class UHotReloadDependencyConsumer : UObject
			{
				UFUNCTION()
				int ReadPayload(FHotReloadDependencyPayload Payload)
				{
					return Payload.Value + Payload.Bonus;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(
			CompileModuleWithResult(&Engine, ECompileType::FullReload, ConsumerModuleName, ConsumerRelativeScriptPath, ConsumerV2Source, ReloadResult),
			TEXT("Consumer full reload against provider V2 should compile")));
		ASSERT_THAT(IsTrue(
			ReloadResult == ECompileResult::FullyHandled || ReloadResult == ECompileResult::PartiallyHandled,
			TEXT("Consumer full reload should be handled")));

		UClass* ConsumerClassAfterReload = FindGeneratedClass(&Engine, TEXT("UHotReloadDependencyConsumer"));
		UFunction* ReadPayloadAfterReload = FindGeneratedFunction(ConsumerClassAfterReload, TEXT("ReadPayload"));
		FStructProperty* PayloadParameterAfterReload = ReadPayloadAfterReload != nullptr ? FindFProperty<FStructProperty>(ReadPayloadAfterReload, TEXT("Payload")) : nullptr;
		ASSERT_THAT(IsNotNull(ConsumerClassAfterReload, TEXT("Consumer class should exist after provider reload")));
		ASSERT_THAT(IsNotNull(ReadPayloadAfterReload, TEXT("Consumer ReadPayload should exist after provider reload")));
		ASSERT_THAT(IsNotNull(PayloadParameterAfterReload, TEXT("Consumer payload parameter should exist after provider reload")));
		ASSERT_THAT(AreEqual(StructDescAfterReload->Struct, PayloadParameterAfterReload->Struct, TEXT("Consumer parameter should retarget to the reloaded provider struct")));
		ASSERT_THAT(AreNotEqual(PayloadParameterBeforeReload->Struct, PayloadParameterAfterReload->Struct, TEXT("Consumer parameter should no longer target the old provider struct")));
        TestRunner->AddInfo(TEXT("Retained struct dependency: ProviderStructFullReloadRetargetsConsumerFunctionParameter originalAssertions=21 originalScripts=4"));
	}
};
#undef ASTEST_AS
#endif
