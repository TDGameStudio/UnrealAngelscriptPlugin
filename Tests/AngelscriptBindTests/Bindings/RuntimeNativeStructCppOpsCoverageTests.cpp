#include "BindTestHarness.h"
#include "Core/AngelscriptBindsInternal.h"
#include "Framework/RuntimeStructCppOpsTestTypes.h"
#include "frontend/AST/as_type_context.h"
#include "as_definitions.h"
#include "Misc/ScopeExit.h"
#include "UObject/UnrealType.h"
#if WITH_ANGELSCRIPT_TESTS
namespace NativeStructCppOpsCoveragePrivate
{
    struct FCurrentNativeStructOpsHost
    {
        TUniquePtr<asCDefinitions> Definitions;FAngelscriptBindState State;
        explicit FCurrentNativeStructOpsHost(FAutomationTestBase& Test)
        {
            asSDefinitionOptions Options;Options.Kind=asETypeInfoKind::HostProcess;
            Definitions=asCDefinitions::Create(Options);
            if(!Test.TestNotNull(TEXT("Actual detached Host definitions for native struct authoring"),Definitions.Get()))return;
            auto Types=MakeShared<asCTypeContext,ESPMode::ThreadSafe>();
            Test.TestEqual(TEXT("Host type identity context is retained"),Definitions->SetIdentityContext(Types),asEDefinitionResult::Succeeded);
        }
    };
struct FBindFixture_RuntimeNativeStructCppOpsCoverageTests_NativeStructCppOpsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
public:
	void ValueClassUsesCppStructOps()
	{
        FCurrentNativeStructOpsHost Host(*TestRunner);
        ASSERT_THAT(IsNotNull(Host.Definitions.Get(),TEXT("Native cpp ops uses current detached Host authoring")));


		FAngelscriptStructCppOpsLifecycleFixture::ResetCounters();
		UScriptStruct* Struct = FAngelscriptStructCppOpsLifecycleFixture::StaticStruct();
		ASSERT_THAT(IsNotNull(Struct,
			TEXT("StructCppOps fixture should expose a native UScriptStruct")));

		UScriptStruct::ICppStructOps* Ops = Struct->GetCppStructOps();
		ASSERT_THAT(IsNotNull(Ops,
			TEXT("StructCppOps fixture should expose cpp struct ops")));

		ASSERT_THAT(AreEqual(static_cast<int32>(alignof(FAngelscriptStructCppOpsLifecycleFixture)), Struct->GetMinAlignment(),
			TEXT("StructCppOps fixture should keep the expected native alignment")));
		ASSERT_THAT(AreEqual(static_cast<int32>(sizeof(FAngelscriptStructCppOpsLifecycleFixture)), Ops->GetSize(),
			TEXT("StructCppOps fixture should report cpp ops size")));
		ASSERT_THAT(IsTrue(Ops->HasCopy(),
			TEXT("StructCppOps fixture should expose copy support through cpp ops")));
		ASSERT_THAT(IsTrue(Ops->HasDestructor(),
			TEXT("StructCppOps fixture should expose destructor support through cpp ops")));

		FAngelscriptBinds Binds(*Host.Definitions,Host.State);
		FAngelscriptBinds BoundType =
			Binds.ValueClassForTarget("FStructCppOpsLifecycleFixtureNative", Struct, FBindFlags());
		asITypeInfo* TypeInfo = BoundType.GetTypeInfo();
		ASSERT_THAT(IsNotNull(TypeInfo,
			TEXT("ValueClass should register a script type for the native struct")));

		ASSERT_THAT(AreEqual(Ops->GetSize(), static_cast<int32>(TypeInfo->GetSize()),
			TEXT("ValueClass should use cpp ops size for the bound type")));
		ASSERT_THAT(AreEqual(Struct->GetMinAlignment(), TypeInfo->alignment,
			TEXT("ValueClass should preserve the struct alignment")));

		void* SourceMemory = FMemory::Malloc(Ops->GetSize(), Struct->GetMinAlignment());
		void* DestinationMemory = FMemory::Malloc(Ops->GetSize(), Struct->GetMinAlignment());
		bool bSourceInitialized = false;
		bool bDestinationInitialized = false;
		ON_SCOPE_EXIT
		{
			if (bDestinationInitialized)
			{
				Struct->DestroyStruct(DestinationMemory, 1);
			}

			if (bSourceInitialized)
			{
				Struct->DestroyStruct(SourceMemory, 1);
			}

			FMemory::Free(DestinationMemory);
			FMemory::Free(SourceMemory);
		};

		ASSERT_THAT(IsNotNull(SourceMemory,
			TEXT("StructCppOps fixture should allocate source memory")));
		ASSERT_THAT(IsNotNull(DestinationMemory,
			TEXT("StructCppOps fixture should allocate destination memory")));

		Struct->InitializeStruct(SourceMemory, 1);
		bSourceInitialized = true;
		auto* SourceValue = static_cast<FAngelscriptStructCppOpsLifecycleFixture*>(SourceMemory);
		ASSERT_THAT(AreEqual(1, FAngelscriptStructCppOpsLifecycleFixture::DefaultConstructorCount,
			TEXT("InitializeStruct should run the default constructor once")));
		ASSERT_THAT(AreEqual(FAngelscriptStructCppOpsLifecycleFixture::DefaultSentinelValue, SourceValue->SentinelValue,
			TEXT("InitializeStruct should write the sentinel value")));
		ASSERT_THAT(AreEqual(FAngelscriptStructCppOpsLifecycleFixture::DefaultPayloadValue, SourceValue->PayloadValue,
			TEXT("InitializeStruct should write the payload value")));

		SourceValue->PayloadValue = 9001;

		Struct->InitializeStruct(DestinationMemory, 1);
		bDestinationInitialized = true;
		ASSERT_THAT(AreEqual(2, FAngelscriptStructCppOpsLifecycleFixture::DefaultConstructorCount,
			TEXT("Destination InitializeStruct should run the default constructor again")));

		Struct->CopyScriptStruct(DestinationMemory, SourceMemory, 1);
		auto* DestinationValue = static_cast<FAngelscriptStructCppOpsLifecycleFixture*>(DestinationMemory);
		ASSERT_THAT(AreEqual(1, FAngelscriptStructCppOpsLifecycleFixture::CopyCount,
			TEXT("CopyScriptStruct should route through the native copy op")));
		ASSERT_THAT(AreEqual(SourceValue->SentinelValue, DestinationValue->SentinelValue,
			TEXT("CopyScriptStruct should copy the sentinel value")));
		ASSERT_THAT(AreEqual(SourceValue->PayloadValue, DestinationValue->PayloadValue,
			TEXT("CopyScriptStruct should copy the payload value")));

		Struct->DestroyStruct(DestinationMemory, 1);
		bDestinationInitialized = false;
		Struct->DestroyStruct(SourceMemory, 1);
		bSourceInitialized = false;
		ASSERT_THAT(AreEqual(2, FAngelscriptStructCppOpsLifecycleFixture::DestructorCount,
			TEXT("DestroyStruct should run both native destructors")));

	}
};

TEST_CASE("AngelscriptBind.Bindings.NativeStructCppOpsCoverage.ValueClassUsesCppStructOps", "[Bindings][NativeStructCppOpsCoverage]")
{
	FBindFixture_RuntimeNativeStructCppOpsCoverageTests_NativeStructCppOpsCoverage_0 FixtureInstance;
	FixtureInstance.ValueClassUsesCppStructOps();
}

}
#endif
