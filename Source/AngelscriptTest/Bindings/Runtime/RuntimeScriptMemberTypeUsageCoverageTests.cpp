#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptType.h"
#include "RuntimePreprocessorTestUtils.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace ScriptMemberTypeUsageCoveragePrivate
{
    struct FCurrentScriptMemberTypeRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentScriptMemberTypeRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("ScriptMemberTypeSeed"),TEXT("ScriptMemberTypeSeed.as"),TEXT("int ScriptMemberTypeSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
    };
    static asIScriptModule* BuildModule(FAutomationTestBase& Test,FCurrentScriptMemberTypeRuntime& Fixture,const char* ModuleName,const FString& Source)
    {
        const FString Name=UTF8_TO_TCHAR(ModuleName);
        const FString Path=Fixture.Runtime.Root/FString::Printf(TEXT("Compile-%d"),Fixture.Runtime.CompileIndex)/(Name+TEXT(".as"));
        if(!Test.TestTrue(TEXT("Original script member source stays in current Runtime scratch root"),FPaths::IsUnderDirectory(Path,Fixture.Runtime.Root))
            ||!Test.TestTrue(TEXT("Complete original script member source reaches disk"),FFileHelper::SaveStringToFile(Source,*Path)))return nullptr;
        const bool Applied=Fixture.Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural)==EAngelscriptSourceReloadResult::Applied;
        if(!Applied)Test.AddInfo(Fixture.Runtime.CompiledOwner->GetDiagnostic());
        if(!Test.TestTrue(TEXT("Current Runtime publishes original script member module"),Applied))return nullptr;
        auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Fixture.Runtime.CompiledOwner->GetScriptEngine());
        const auto Module=Owner?Owner->GetModuleByModuleName(Name):nullptr;
        asIScriptModule* Result=Module.IsValid()?Module->ScriptModule:nullptr;
        Test.TestNotNull(TEXT("Original script member module is actually published"),Result);return Result;
    }
TEST_CLASS_WITH_FLAGS(ScriptMemberTypeUsageCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	static asITypeInfo* FindTypeInfoByDecl(FAutomationTestBase& Test, asIScriptModule& Module, const FString& Declaration)
	{
		FTCHARToUTF8 DeclarationUtf8(*Declaration);
		asITypeInfo* TypeInfo = Module.GetTypeInfoByName(DeclarationUtf8.Get());
		FNoDiscardAsserter LocalAssert(Test);
		(void)LocalAssert.IsNotNull(
			TypeInfo,
			*FString::Printf(TEXT("Compiled module should expose script type '%s'"), *Declaration));
		return TypeInfo;
	}
	static int32 GetPropertyIndexByName(FAutomationTestBase& Test, asITypeInfo& ScriptType, const FString& PropertyName)
	{
		FTCHARToUTF8 PropertyNameUtf8(*PropertyName);
		for (asUINT PropertyIndex = 0, PropertyCount = ScriptType.GetPropertyCount(); PropertyIndex < PropertyCount; ++PropertyIndex)
		{
			const char* ActualName = nullptr;
			ScriptType.GetProperty(PropertyIndex, &ActualName, nullptr);
			if (ActualName != nullptr && FCStringAnsi::Strcmp(ActualName, PropertyNameUtf8.Get()) == 0)
			{
				return static_cast<int32>(PropertyIndex);
			}
		}

		Test.AddError(FString::Printf(
			TEXT("Compiled script type '%s' should expose property index for '%s'"),
			UTF8_TO_TCHAR(ScriptType.GetName()),
			*PropertyName));
		return INDEX_NONE;
	}
	static asITypeInfo* FindTypeInfoById(FAutomationTestBase& Test, asIScriptEngine& ScriptEngine, int TypeId, const FString& Context)
	{
		asITypeInfo* TypeInfo = (TypeId != asINVALID_TYPE) ? ScriptEngine.GetTypeInfoById(TypeId) : nullptr;
		FNoDiscardAsserter LocalAssert(Test);
		(void)LocalAssert.IsNotNull(TypeInfo, *FString::Printf(TEXT("%s should resolve to a script type"), *Context));
		return TypeInfo;
	}
	static bool ExpectUsageMatches(
		FAutomationTestBase& Test,
		const FString& Context,
		const FAngelscriptTypeUsage& Usage,
		const TSharedPtr<FAngelscriptType>& ExpectedType,
		asITypeInfo* ExpectedScriptClass)
	{
		FNoDiscardAsserter LocalAssert(Test);
		bool bMatches = true;
		bMatches &= LocalAssert.IsTrue(
			Usage.IsValid(),
			*FString::Printf(TEXT("%s should resolve to a valid type usage"), *Context));
		bMatches &= LocalAssert.IsTrue(
			Usage.Type.Get() == ExpectedType.Get(),
			*FString::Printf(TEXT("%s should resolve to the expected script kind"), *Context));
		bMatches &= LocalAssert.AreEqual(
			ExpectedScriptClass,
			Usage.ScriptClass,
			*FString::Printf(TEXT("%s should preserve the originating script type"), *Context));
		return bMatches;
	}
public:
	TEST_METHOD(ScriptMembersResolvePrimitiveContainerEnumAndObjectTypes)
	{
        FCurrentScriptMemberTypeRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Script member type fixture owns actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		asIScriptModule* Module = BuildModule(
			*TestRunner,
			Runtime,
			"ASTypeUsageFromPropertyScriptMemberTypes",
			TEXT(R"ANGELSCRIPT(
enum EMode
{
	Idle = 3,
	Running = 7
}

class FPayload
{
	int Value = 11;
}

class FHolder
{
	int Count;
	TArray<int> Values;
	EMode Mode;
	FPayload Payload;
}
)ANGELSCRIPT"));

		if (Module != nullptr)
		{
			asITypeInfo* HolderTypeInfo = FindTypeInfoByDecl(*TestRunner, *Module, TEXT("FHolder"));
			asITypeInfo* EnumTypeInfo = FindTypeInfoByDecl(*TestRunner, *Module, TEXT("EMode"));
			asITypeInfo* PayloadTypeInfo = FindTypeInfoByDecl(*TestRunner, *Module, TEXT("FPayload"));
			asIScriptEngine* ScriptEngine = Engine.GetScriptEngine();
		ASSERT_THAT(IsNotNull(ScriptEngine, TEXT("Script member type test should expose a script engine")));

			if (HolderTypeInfo != nullptr && EnumTypeInfo != nullptr && PayloadTypeInfo != nullptr && ScriptEngine != nullptr)
			{
				const int32 CountIndex = GetPropertyIndexByName(*TestRunner, *HolderTypeInfo, TEXT("Count"));
				const int32 ValuesIndex = GetPropertyIndexByName(*TestRunner, *HolderTypeInfo, TEXT("Values"));
				const int32 ModeIndex = GetPropertyIndexByName(*TestRunner, *HolderTypeInfo, TEXT("Mode"));
				const int32 PayloadIndex = GetPropertyIndexByName(*TestRunner, *HolderTypeInfo, TEXT("Payload"));

				if (CountIndex != INDEX_NONE && ValuesIndex != INDEX_NONE && ModeIndex != INDEX_NONE && PayloadIndex != INDEX_NONE)
				{
					int ValuesTypeId = asINVALID_TYPE;
					HolderTypeInfo->GetProperty(static_cast<asUINT>(ValuesIndex), nullptr, &ValuesTypeId);
					asITypeInfo* ValuesTypeInfo = FindTypeInfoById(*TestRunner, *ScriptEngine, ValuesTypeId, TEXT("Container property type id"));

					const FAngelscriptTypeUsage CountUsage = FAngelscriptTypeUsage::FromProperty(HolderTypeInfo, CountIndex);
					const FAngelscriptTypeUsage ValuesUsage = FAngelscriptTypeUsage::FromProperty(HolderTypeInfo, ValuesIndex);
					const FAngelscriptTypeUsage ModeUsage = FAngelscriptTypeUsage::FromProperty(HolderTypeInfo, ModeIndex);
					const FAngelscriptTypeUsage PayloadUsage = FAngelscriptTypeUsage::FromProperty(HolderTypeInfo, PayloadIndex);

					ASSERT_THAT(IsTrue(CountUsage.IsValid(), TEXT("Primitive member usage should resolve to a valid type")));
					ASSERT_THAT(AreEqual(
						FString(TEXT("int")),
						CountUsage.GetAngelscriptDeclaration(FAngelscriptType::EAngelscriptDeclarationMode::MemberVariable),
						TEXT("Primitive member usage should render as int")));
					ASSERT_THAT(AreEqual(0, CountUsage.SubTypes.Num(), TEXT("Primitive member usage should not report template subtypes")));

					const TSharedPtr<FAngelscriptType> ArrayType = FAngelscriptType::GetByAngelscriptTypeName(TEXT("TArray"));
					ASSERT_THAT(IsTrue(ValuesUsage.IsValid(), TEXT("Container member usage should resolve to a valid type")));
					ASSERT_THAT(IsTrue(ArrayType.IsValid() && ValuesUsage.Type.Get() == ArrayType.Get(), TEXT("Container member usage should resolve to the bound TArray type")));
					ASSERT_THAT(AreEqual(ValuesTypeInfo, ValuesUsage.ScriptClass, TEXT("Container member usage should preserve the instantiated container type")));
					ASSERT_THAT(AreEqual(1, ValuesUsage.SubTypes.Num(), TEXT("Container member usage should expose exactly one subtype")));
					ASSERT_THAT(AreEqual(
						FString(TEXT("TArray<int>")),
						ValuesUsage.GetAngelscriptDeclaration(FAngelscriptType::EAngelscriptDeclarationMode::MemberVariable),
						TEXT("Container member usage should render with its element type")));

					if (ValuesUsage.SubTypes.Num() == 1)
					{
						ASSERT_THAT(IsTrue(ValuesUsage.SubTypes[0].IsValid(), TEXT("Container element usage should resolve to a valid type")));
						ASSERT_THAT(AreEqual(
							FString(TEXT("int")),
							ValuesUsage.SubTypes[0].GetAngelscriptDeclaration(FAngelscriptType::EAngelscriptDeclarationMode::MemberVariable),
							TEXT("Container element usage should render as int")));
						ASSERT_THAT(AreEqual(0, ValuesUsage.SubTypes[0].SubTypes.Num(), TEXT("Container element usage should not recurse further")));
					}

					ExpectUsageMatches(*TestRunner, TEXT("Script enum member usage"), ModeUsage, FAngelscriptType::GetScriptEnum(), EnumTypeInfo);
					ASSERT_THAT(AreEqual(
						FString(TEXT("EMode")),
						ModeUsage.GetAngelscriptDeclaration(FAngelscriptType::EAngelscriptDeclarationMode::MemberVariable),
						TEXT("Script enum member usage should render the enum declaration")));

					ExpectUsageMatches(*TestRunner, TEXT("Script object member usage"), PayloadUsage, FAngelscriptType::GetScriptObject(), PayloadTypeInfo);
					ASSERT_THAT(AreEqual(
						FString(TEXT("FPayload")),
						PayloadUsage.GetAngelscriptDeclaration(FAngelscriptType::EAngelscriptDeclarationMode::MemberVariable),
						TEXT("Script object member usage should render the payload declaration")));
				}
			}
		}

		}
	}
};
}
#endif
