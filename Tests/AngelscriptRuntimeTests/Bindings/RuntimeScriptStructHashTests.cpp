#include "BindTestHarness.h"
#include "RuntimeBoundValueTestInvokers.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptPreprocessorTestUtils;

struct FBindFixture_RuntimeScriptStructHashTests_ScriptStructHash_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void ExpectResult(const TCHAR* ModuleName, const FString& Source, int32 Expected, const TCHAR* ReflectedOwner = nullptr)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		FCompileObservation Observation;
		const bool bCompiled = Runtime.Compile(FName(ModuleName), FString(ModuleName) + TEXT(".as"), Source, Observation);
		ASSERT_THAT(IsTrue(bCompiled));
		if (!bCompiled) return;
		asIScriptModule* Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(ModuleName));
		ASSERT_THAT(IsNotNull(Module));
		if (!Module) return;
		AngelscriptBoundValueTest::FBoundValueVmInvoker Invoker(*TestRunner, *Module, TEXT("int Run()"));
		ASSERT_THAT(AreEqual(Expected, Invoker.CallAndReturn<int32>(-1)));
		if (!ReflectedOwner) return;
		UClass* OwnerClass = Runtime.CompiledOwner->FindScriptClass(ReflectedOwner);
		ASSERT_THAT(IsNotNull(OwnerClass));
		if (!OwnerClass) return;
		const auto* Set = FindFProperty<FSetProperty>(OwnerClass, TEXT("Keys"));
		const auto* Map = FindFProperty<FMapProperty>(OwnerClass, TEXT("Values"));
		ASSERT_THAT(IsNotNull(Set));
		ASSERT_THAT(IsNotNull(Map));
		if (!Set || !Map) return;
		const auto* Element = CastField<FStructProperty>(Set->ElementProp);
		ASSERT_THAT(IsNotNull(Element));
		if (!Element) return;
		const auto* KeyProperty = CastField<FStructProperty>(Map->KeyProp);
		ASSERT_THAT(IsNotNull(KeyProperty));
		if (!KeyProperty) return;
		ASSERT_THAT(AreEqual(Element->Struct, KeyProperty->Struct));
		FStructOnScope Key(Element->Struct);
		auto* ID = FindFProperty<FIntProperty>(Element->Struct, TEXT("ID"));
		ASSERT_THAT(IsNotNull(ID));
		if (!ID) return;
		ID->SetPropertyValue_InContainer(Key.GetStructMemory(), 3);
		ASSERT_THAT(AreEqual(uint32(3), Element->GetValueTypeHash(Key.GetStructMemory())));
		ASSERT_THAT(AreEqual(uint32(3), KeyProperty->GetValueTypeHash(Key.GetStructMemory())));
	}

	void AuthoredHashSupportsEquivalentMapKeysAndSetElements()
	{
		ExpectResult(TEXT("ASStructHashContainers"), TEXT(R"AS(
			int HashCalls = 0;
			USTRUCT()
			struct FHashItem
			{
				UPROPERTY()
				int ID = 0;
				UPROPERTY()
				FName Tag;
				bool opEquals(const FHashItem& Other) const { return ID == Other.ID && Tag == Other.Tag; }
				uint32 Hash() const { HashCalls += 1; return uint32(ID * 131) + Tag.GetHash(); }
			}
			int Run()
			{
				FHashItem Key;
				Key.ID = 7;
				Key.Tag = FName("Key");
				FHashItem Equivalent;
				Equivalent.ID = 7;
				Equivalent.Tag = FName("Key");
				TSet<FHashItem> Keys;
				TMap<FHashItem, int> Values;
				Keys.Add(Key);
				Keys.Add(Equivalent);
				Values.Add(Key, 29);
				Values.Add(Equivalent, 37);
				return Keys.Num() == 1 && Values.Num() == 1 && Keys.Contains(Equivalent)
					&& Values.Contains(Equivalent) && HashCalls > 0 ? 100 + Values[Equivalent] : -1;
			}
		)AS"), 137);
	}

	void ExistingHashAliasesKeepTheirSelection()
	{
		for (const TCHAR* Name : {TEXT("GetHash"), TEXT("opHash")})
		{
			const FString Source = FString::Printf(TEXT(R"AS(
				int ExistingCalls = 0;
				int AuthoredCalls = 0;
				USTRUCT()
				struct FHashSelectionItem
				{
					UPROPERTY()
					int ID = 0;
					bool opEquals(const FHashSelectionItem& Other) const { return ID == Other.ID; }
					uint32 %s() const { ExistingCalls += 1; return uint32(ID); }
					uint32 Hash() const { AuthoredCalls += 1; return uint32(ID + 17); }
				}
				UCLASS()
				class UHashSelectionOwner : UObject
				{
					UPROPERTY()
					TSet<FHashSelectionItem> Keys;
					UPROPERTY()
					TMap<FHashSelectionItem, int> Values;
				}
				int Run()
				{
					FHashSelectionItem Key;
					Key.ID = 3;
					TSet<FHashSelectionItem> Keys;
					TMap<FHashSelectionItem, int> Values;
					Keys.Add(Key);
					Values.Add(Key, 17);
					return Keys.Contains(Key) && Values[Key] == 17
						&& ExistingCalls > 0 && AuthoredCalls == 0 ? 1 : 0;
				}
			)AS"), Name);
			const FString ModuleName = FString(TEXT("ASStructHashSelection")) + Name;
			ExpectResult(*ModuleName, Source, 1, TEXT("UHashSelectionOwner"));
		}
	}

	void InvalidAuthoredHashSignaturesRemainRejected()
	{
		const TCHAR* HashSignatures[] = {
			TEXT("float32 Hash() const { return 1.0f; }"),
			TEXT("uint64 Hash() const { return 1; }"),
			TEXT("uint32 Hash() { return 1; }"),
			TEXT("uint32 Hash(int Value) const { return uint32(Value); }"),
		};
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(HashSignatures); ++Index)
		{
			const FString Source = FString::Printf(TEXT(R"AS(
				USTRUCT()
				struct FInvalidHashItem
				{
					UPROPERTY()
					int ID = 0;
					bool opEquals(const FInvalidHashItem& Other) const { return ID == Other.ID; }
					%s
				}
				UCLASS()
				class UInvalidHashOwner : UObject
				{
					UPROPERTY()
					TSet<FInvalidHashItem> Values;
				}
			)AS"), HashSignatures[Index]);
			const FString ModuleName = FString::Printf(TEXT("ASInvalidStructHash%d"), Index);
			FRuntimeLiteralFixture Runtime(*TestRunner);
			FCompileObservation Observation;
			const bool bCompiled = Runtime.Compile(FName(*ModuleName), ModuleName + TEXT(".as"), Source, Observation);
			ASSERT_THAT(IsFalse(bCompiled));
			ASSERT_THAT(AreEqual(ECompileResult::Error, Observation.CompileResult));
			ASSERT_THAT(AreEqual(0, Observation.CompiledModuleCount));
			ASSERT_THAT(IsTrue(Observation.bUsedPreprocessor));
			ASSERT_THAT(IsTrue(Observation.Diagnostics.ContainsByPredicate([](const FCompileDiagnosticObservation& Diagnostic)
			{
				return Diagnostic.bIsError && Diagnostic.Message.Contains(TEXT("Source-value native template specializations could not be completed"));
			})));
		}
	}
};

TEST_CASE("AngelscriptBind.Bindings.ScriptStructHash.AuthoredHashSupportsEquivalentMapKeysAndSetElements", "[Bindings][ScriptStructHash]")
{
	FBindFixture_RuntimeScriptStructHashTests_ScriptStructHash_0 FixtureInstance;
	FixtureInstance.AuthoredHashSupportsEquivalentMapKeysAndSetElements();
}
TEST_CASE("AngelscriptBind.Bindings.ScriptStructHash.ExistingHashAliasesKeepTheirSelection", "[Bindings][ScriptStructHash]")
{
	FBindFixture_RuntimeScriptStructHashTests_ScriptStructHash_0 FixtureInstance;
	FixtureInstance.ExistingHashAliasesKeepTheirSelection();
}
TEST_CASE("AngelscriptBind.Bindings.ScriptStructHash.InvalidAuthoredHashSignaturesRemainRejected", "[Bindings][ScriptStructHash]")
{
	FBindFixture_RuntimeScriptStructHashTests_ScriptStructHash_0 FixtureInstance;
	FixtureInstance.InvalidAuthoredHashSignaturesRemainRejected();
}


#endif
