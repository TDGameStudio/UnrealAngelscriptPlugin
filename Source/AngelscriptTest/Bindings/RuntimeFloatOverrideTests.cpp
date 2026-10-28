#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
	struct FFloatOverrideSource
	{
		const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/float-overrides")/Id);
		bool Write(const TCHAR* ParameterType) const
		{
			const FString Code=FString::Printf(TEXT("class ARuntimeFloatOverride : AActor { UPROPERTY() float64 Seen = -1.0; UFUNCTION(BlueprintOverride) void Tick(%s DeltaSeconds) { Seen = DeltaSeconds; } }\n"),ParameterType);
			return IFileManager::Get().MakeDirectory(*Root,true)&&FFileHelper::SaveStringToFile(Code,*(Root/TEXT("FloatOverride.as")));
		}
		FAngelscriptRuntimeStartupRequest Request() const
		{
			FAngelscriptRuntimeStartupRequest Result{true,true}; Result.SourceRoots.Add(Root); Result.ScriptPackageName=TEXT("/Script/AngelscriptFloat_")+Id; return Result;
		}
	};
}
TEST_CLASS_WITH_FLAGS(FloatOverrides,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	void CheckInput(const TCHAR* Type)
	{
		FFloatOverrideSource Source; ASSERT_THAT(IsTrue(Source.Write(Type))); FAngelscriptRuntime Runtime; Runtime.Start(Source.Request());
		ASSERT_THAT(IsTrue(Runtime.IsReady(),*Runtime.GetDiagnostic()));
		UClass* Class=Runtime.FindScriptClass(TEXT("ARuntimeFloatOverride")); ASSERT_THAT(IsNotNull(Class));
		UFunction* Tick=Class->FindFunctionByName(TEXT("ReceiveTick")); ASSERT_THAT(IsNotNull(Tick)); ASSERT_THAT(IsTrue(Tick->GetOuter()==Class));
		ASSERT_THAT(IsNotNull(FindFProperty<FFloatProperty>(Tick,TEXT("DeltaSeconds"))));
		auto* Seen=FindFProperty<FDoubleProperty>(Class,TEXT("Seen")); ASSERT_THAT(IsNotNull(Seen));
		UObject* Object=Class->GetDefaultObject(); ASSERT_THAT(IsNotNull(Object));
		for(float Value : {0.125f,0.375f})
		{
			struct {float DeltaSeconds;} Parameters{Value}; Object->ProcessEvent(Tick,&Parameters);
			ASSERT_THAT(IsNear(double(Value),Seen->GetPropertyValue_InContainer(Object),0.000000001));
		}
	}
	TEST_METHOD(Float32OverrideKeepsTheNativeParameterWidth) {CheckInput(TEXT("float32"));}
	TEST_METHOD(Float64OverrideWidensTheNativeParameterValue) {CheckInput(TEXT("float64"));}
	TEST_METHOD(IntegerOverrideStillRejectsTheWrongSignature)
	{
		FFloatOverrideSource Source; ASSERT_THAT(IsTrue(Source.Write(TEXT("int"))));
		TestRunner->AddExpectedError(TEXT("Angelscript: An error was encountered during angelscript hot reload."),EAutomationExpectedErrorFlags::Contains,1);
		FAngelscriptRuntime Runtime; Runtime.Start(Source.Request()); ASSERT_THAT(IsFalse(Runtime.IsReady()));
		ASSERT_THAT(IsTrue(Runtime.GetDiagnostic().Contains(TEXT("does not match function signature")),*Runtime.GetDiagnostic()));
	}
};
#endif
