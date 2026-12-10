#include "BindTestHarness.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptType.h"
#include "RuntimePreprocessorTestUtils.h"
#include "GameFramework/Actor.h"
#include "StartAngelscriptHeaders.h"
#include "as_datatype.h"
#include "as_scriptengine.h"
#include "EndAngelscriptHeaders.h"
#if WITH_ANGELSCRIPT_TESTS
namespace TypeUsageDataTypesCoveragePrivate
{
    struct FCurrentTypeUsageRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentTypeUsageRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("ASTypeUsageCurrentSeed"),TEXT("ASTypeUsageCurrentSeed.as"),TEXT("class UTypeUsageCurrentSeed : UObject { UPROPERTY() TArray<int> Values; }"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
    };
struct FBindFixture_RuntimeTypeUsageDataTypesCoverageTests_TypeUsageDataTypesCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
private:
	static asITypeInfo* FindArrayIntTypeInfo(FAutomationTestBase& Test, asIScriptEngine& ScriptEngine)
	{
        auto* Module=ScriptEngine.GetModule("ASTypeUsageCurrentSeed");
        if(!Test.TestNotNull(TEXT("Type usage seed module is actually published"),Module))return nullptr;
        auto* Seed=Module->GetTypeInfoByName("UTypeUsageCurrentSeed");
        if(!Test.TestNotNull(TEXT("Type usage seed class has actual script metadata"),Seed))return nullptr;
        for(asUINT Index=0;Index<Seed->GetPropertyCount();++Index)
        {
            const char* Name=nullptr;int TypeId=asINVALID_TYPE;
            Seed->GetProperty(Index,&Name,&TypeId);
            if(!Name||FCStringAnsi::Strcmp(Name,"Values")!=0)continue;
            auto* TypeInfo=ScriptEngine.GetTypeInfoById(TypeId);
            if(!Test.TestNotNull(TEXT("Published Values property resolves its admitted template type"),TypeInfo))return nullptr;
            if(!Test.TestEqual(TEXT("Original candidate resolves actual TArray template"),FString(UTF8_TO_TCHAR(TypeInfo->GetName())),FString(TEXT("TArray")))
                ||!Test.TestEqual(TEXT("Actual Values template has exactly one subtype"),TypeInfo->GetSubTypeCount(),asUINT(1))
                ||!Test.TestEqual(TEXT("Actual Values template subtype is original int"),TypeInfo->GetSubTypeId(0),int(asTYPEID_INT32)))return nullptr;
            Test.AddInfo(FString::Printf(TEXT("ActualTypeUsageArrayMetadata Property=Values TypeId=%d SubtypeId=%d"),TypeId,TypeInfo->GetSubTypeId(0)));
            return TypeInfo;
        }
        Test.AddError(TEXT("TypeUsage FromDataType test could not resolve the array<int>/TArray<int> script type."));
        return nullptr;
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
	static bool ExpectQualifierFlags(
		FAutomationTestBase& Test,
		const FString& Context,
		const FAngelscriptTypeUsage& Usage,
		const bool bExpectedConst,
		const bool bExpectedReference)
	{
		FNoDiscardAsserter LocalAssert(Test);
		bool bMatches = true;
		bMatches &= LocalAssert.IsTrue(
			Usage.IsValid(),
			*FString::Printf(TEXT("%s should resolve to a valid type usage"), *Context));
		bMatches &= LocalAssert.AreEqual(
			bExpectedConst,
			Usage.bIsConst,
			*FString::Printf(TEXT("%s should preserve the const qualifier"), *Context));
		bMatches &= LocalAssert.AreEqual(
			bExpectedReference,
			Usage.bIsReference,
			*FString::Printf(TEXT("%s should preserve the reference qualifier"), *Context));
		return bMatches;
	}
public:
	void DataTypesResolveQualifiersHandlesAndContainers()
	{
        FCurrentTypeUsageRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Type usage fixture owns a real new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		FAngelscriptEngineScope EngineScope(Engine);
		asIScriptEngine* ScriptEngine = Engine.GetScriptEngine();
		ASSERT_THAT(IsNotNull(ScriptEngine, TEXT("Data type qualifier test should expose a script engine")));

		if (ScriptEngine != nullptr)
		{
			asCDataType IntConstRef = asCDataType::CreatePrimitive(ttInt, true);
			IntConstRef.MakeReference(true);

			asCTypeInfo* ActorTypeInfo = static_cast<asCTypeInfo*>(ScriptEngine->GetTypeInfoByName("AActor"));
			ASSERT_THAT(IsNotNull(ActorTypeInfo, TEXT("Data type qualifier test should resolve the native AActor script type")));

			asITypeInfo* ArrayTypeInfo = FindArrayIntTypeInfo(*TestRunner, *ScriptEngine);
			if (ActorTypeInfo != nullptr && ArrayTypeInfo != nullptr)
			{
				asCDataType ActorHandle = asCDataType::CreateObjectHandle(ActorTypeInfo, false);
				ActorHandle.MakeHandleToConst(true);

				asCDataType ArrayValue = asCDataType::CreateType(static_cast<asCTypeInfo*>(ArrayTypeInfo), false);

				const FAngelscriptTypeUsage IntConstRefUsage = FAngelscriptTypeUsage::FromDataType(IntConstRef);
				const FAngelscriptTypeUsage ActorHandleUsage = FAngelscriptTypeUsage::FromDataType(ActorHandle);
				const FAngelscriptTypeUsage ArrayValueUsage = FAngelscriptTypeUsage::FromDataType(ArrayValue);

				const TSharedPtr<FAngelscriptType> IntType = FAngelscriptType::GetByAngelscriptTypeName(TEXT("int"));
				ASSERT_THAT(IsTrue(IntType.IsValid() && IntConstRefUsage.Type.Get() == IntType.Get(), TEXT("const int& data type should resolve to the int wrapper")));
				ExpectQualifierFlags(*TestRunner, TEXT("const int& data type"), IntConstRefUsage, true, true);
				ASSERT_THAT(AreEqual(
					FString(TEXT("const int&")),
					IntConstRefUsage.GetAngelscriptDeclaration(FAngelscriptType::EAngelscriptDeclarationMode::FunctionArgument),
					TEXT("const int& data type should render its qualifiers")));

				ExpectUsageMatches(
					*TestRunner,
					TEXT("const AActor handle data type"),
					ActorHandleUsage,
					FAngelscriptType::GetByClass(AActor::StaticClass()),
					ActorTypeInfo);
				ExpectQualifierFlags(*TestRunner, TEXT("const AActor handle data type"), ActorHandleUsage, true, false);
				ASSERT_THAT(IsTrue(ActorHandleUsage.GetClass() == AActor::StaticClass(), TEXT("const AActor handle data type should stay bound to the native AActor class")));
				ASSERT_THAT(IsTrue(
					ActorHandleUsage.GetAngelscriptDeclaration(FAngelscriptType::EAngelscriptDeclarationMode::FunctionArgument).StartsWith(TEXT("const AActor")),
					TEXT("const AActor handle data type should render as a const object type")));

				const TSharedPtr<FAngelscriptType> ArrayType = FAngelscriptType::GetByAngelscriptTypeName(TEXT("TArray"));
				ExpectUsageMatches(
					*TestRunner,
					TEXT("array<int> data type"),
					ArrayValueUsage,
					ArrayType,
					ArrayTypeInfo);
				ExpectQualifierFlags(*TestRunner, TEXT("array<int> data type"), ArrayValueUsage, false, false);
				ASSERT_THAT(AreEqual(
					FString(TEXT("TArray<int>")),
					ArrayValueUsage.GetAngelscriptDeclaration(FAngelscriptType::EAngelscriptDeclarationMode::MemberVariable),
					TEXT("array<int> data type should render the bound container declaration")));
				ASSERT_THAT(AreEqual(1, ArrayValueUsage.SubTypes.Num(), TEXT("array<int> data type should expose exactly one template subtype")));

				if (ArrayValueUsage.SubTypes.Num() == 1)
				{
					ASSERT_THAT(IsTrue(ArrayValueUsage.SubTypes[0].IsValid(), TEXT("array<int> subtype should resolve to a valid type")));
					ASSERT_THAT(AreEqual(
						FString(TEXT("int")),
						ArrayValueUsage.SubTypes[0].GetAngelscriptDeclaration(FAngelscriptType::EAngelscriptDeclarationMode::MemberVariable),
						TEXT("array<int> subtype should render as int")));
					ASSERT_THAT(AreEqual(0, ArrayValueUsage.SubTypes[0].SubTypes.Num(), TEXT("array<int> subtype should not recurse further")));
				}
			}
		}

		}
	}
};

TEST_CASE("AngelscriptBind.Bindings.TypeUsageDataTypesCoverage.DataTypesResolveQualifiersHandlesAndContainers", "[Bindings][TypeUsageDataTypesCoverage]")
{
	FBindFixture_RuntimeTypeUsageDataTypesCoverageTests_TypeUsageDataTypesCoverage_0 FixtureInstance;
	FixtureInstance.DataTypesResolveQualifiersHandlesAndContainers();
}

}
#endif
