#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Core/AngelscriptBindsInternal.h"
#include "as_definitions.h"
#include "as_scriptfunction.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
	struct FHostOutputTypeValue { int32 Echo(int32 Value) const { return Value; } };
	int32 HostOutputTypeGlobal(int32 Value) { return Value; }
	int32 HostOutputTypeExternal(const FHostOutputTypeValue*, int32 Value) { return Value; }
	void DeclareHostOutputType(FAngelscriptBinds& Binds)
	{
		FBindFlags Flags; Flags.bPOD = true;
		Binds.ValueClassForTarget<FHostOutputTypeValue>("FHostOutputTypeValue", Flags);
	}
	void BindHostOutputType(FAngelscriptBinds& Binds)
	{
		Binds.BindGlobalFunctionForTarget("int32 GlobalOutputMetadata(int32 Value)", &HostOutputTypeGlobal).DeterminesOutputType(0);
		auto Type = Binds.ExistingClassForTarget("FHostOutputTypeValue");
		Type.Method("int32 MethodOutputMetadata(int32 Value) const", &FHostOutputTypeValue::Echo).DeterminesOutputType(0);
		Type.Method("int32 ExternalOutputMetadata(int32 Value) const", &HostOutputTypeExternal).DeterminesOutputType(0);
	}
}

TEST_CLASS_WITH_FLAGS(HostOutputType, "Angelscript.UnitTest.Bindings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(GlobalAndBothMethodCallersRetainOutputArgumentMetadata)
	{
		UE::Angelscript::Private::FAngelscriptBindCollection Collection;
		FString Diagnostic;
		auto Append = [&](FName Name, EAngelscriptBindPhase Phase, FAngelscriptBindCallback Callback)
		{
			FAngelscriptBindRecord Record; Record.OwnerModule = TEXT("AngelscriptTest"); Record.BindName = Name;
			Record.Phase = Phase; Record.Callback = Callback; Record.SourceFile = "RuntimeBindingHostOutputTypeTests.cpp"; Record.SourceLine = __LINE__;
			return Collection.Append(Record, Diagnostic);
		};
		ASSERT_THAT(IsTrue(Append(TEXT("HostOutputType.Type"), EAngelscriptBindPhase::TypeDeclarations, &DeclareHostOutputType)));
		ASSERT_THAT(IsTrue(Append(TEXT("HostOutputType.Functions"), EAngelscriptBindPhase::ExplicitBindings, &BindHostOutputType)));
		ASSERT_THAT(IsTrue(Collection.Finalize(Diagnostic), *Diagnostic));
		const bool bReady = Collection.ExecuteToHost(Diagnostic);
		ASSERT_THAT(IsTrue(bReady, *Diagnostic)); if (!bReady) return;
		int32 Matched = 0;
		for (asCScriptFunction* Function : Collection.GetSharedDefinitions()->GetFunctions())
		{
			if (Function->name != "GlobalOutputMetadata" && Function->name != "MethodOutputMetadata" && Function->name != "ExternalOutputMetadata") continue;
			++Matched;
			ASSERT_THAT(AreEqual(int32(0), int32(Function->determinesOutputTypeArgumentIndex)));
		}
		ASSERT_THAT(AreEqual(3, Matched));
	}
#if WITH_EDITOR
	TEST_METHOD(TypedSubclassValueDeterminesFactoryAndOuterResults)
	{
		using namespace AngelscriptPreprocessorTestUtils;
		FRuntimeLiteralFixture Runtime(*TestRunner); FCompileObservation Observation;
		const bool bReady = Runtime.Compile(TEXT("TypedFactoryClassValue"), TEXT("TypedFactoryClassValue.as"), TEXT(R"AS(
			int Probe()
			{
				TSubclassOf<UTexture2D> TextureClass = UTexture2D::StaticClass();
				UTexture2D Parent = NewObject(GetTransientPackage(), TextureClass, FName("TypedFactoryParent"));
				UTexture2D Child = NewObject(Parent, TextureClass, FName("TypedFactoryChild"));
				UTexture2D TypedOuter = Child.GetTypedOuter(TextureClass);
				TSubclassOf<UTexture> BaseClass = UTexture2D::StaticClass();
				UTexture BaseOuter = Child.GetTypedOuter(BaseClass);
				return Parent != nullptr && TypedOuter == Parent && BaseOuter == Parent ? 1 : 0;
			}
		)AS"), Observation);
		ASSERT_THAT(IsTrue(bReady)); if (!bReady) return;
		auto* Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule("TypedFactoryClassValue");
		ASSERT_THAT(IsNotNull(Module)); if (!Module) return;
		AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(*TestRunner, *Module, TEXT("int Probe()"));
		ASSERT_THAT(IsTrue(Invoke.IsValid()));
		ASSERT_THAT(AreEqual(1, Invoke.CallAndReturn<int32>(0)));
	}
#endif

};
#endif
