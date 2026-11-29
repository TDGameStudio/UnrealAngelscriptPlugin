#include "BindTestHarness.h"
#include "Core/AngelscriptBindsInternal.h"
#include "NativeEngine/SourceExecution/NativeSourceExecutionTestSupport.h"
#include "Misc/Guid.h"

#if WITH_ANGELSCRIPT_TESTS

namespace
{
	struct FContainerHandleIteratorFixture
	{
		UE::Angelscript::Private::FAngelscriptBindCollection Collection;
		asCDefinitionGraphLease Host;
		TUniquePtr<FSourceExecutionInput> Input;
		TUniquePtr<asCBuilder> Builder;
		FNativeEngineOwner Engine;
		asCDefinitions* Definitions = nullptr;
		asCExecutableSnapshot* Snapshot = nullptr;
		FString Error;
		~FContainerHandleIteratorFixture()
		{
			if (Engine.Ptr) { Engine.Ptr->ShutDownAndRelease(); Engine.Ptr = nullptr; }
			if (Snapshot) Snapshot->Release();
		}
		bool Start(const FString& Source)
		{
			for (const FName Name : {FName(TEXT("TArray.Declaration")), FName(TEXT("TArray.MethodSurface")),
				FName(TEXT("TMap.Declaration")), FName(TEXT("TMap.MethodSurface")),
				FName(TEXT("TSet.Declaration")), FName(TEXT("TSet.MethodSurface"))})
			{
				bool Found = false;
				for (const FAngelscriptBindRecord& Record : FAngelscriptBind::GetRegisteredCollection().GetRecords())
					if (Record.BindName == Name) { if (!Collection.Append(Record, Error)) return false; Found = true; break; }
				if (!Found) { Error = TEXT("Missing production container binding"); return false; }
			}
			if (!Collection.Finalize(Error) || !Collection.ExecuteToHost(Error)) return false;
			Host = Collection.RetainHostGraph();
			auto Types = ConstCastSharedPtr<asCTypeContext>(Host->GetIdentityContext());
			Input = MakeUnique<FSourceExecutionInput>(Source, Types, Host.Get());
			Input->Options.StableScope = TEXT("container-handle-iterator-") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
			Builder = MakeUnique<asCBuilder>(Input->Sources, Input->Options);
			if (!Builder->RunThrough())
			{
				for (uint8 Stage = 0; Stage <= uint8(asEBuilderStage::ByteCodeEmitted); ++Stage)
					if (const auto* Result = Builder->GetStageResult(asEBuilderStage(Stage)); Result && !Result->Succeeded)
						Error += FString::Printf(TEXT("stage=%d %s\n"), int(Stage), *Result->Error);
				return false;
			}
			Definitions = Builder->GetDefinitions();
			auto Emitted = EmitFromSession(*Builder);
			if (!Emitted.Image) { Error = TEXT("No emitted container image"); return false; }
			if (Engine.Ptr->InjectDefinitions(*Host) != asERegistrationResult::Succeeded
				|| RegisterCompiledDefinitions(*Engine.Ptr, *Builder) != asERegistrationResult::Succeeded)
			{ Error = TEXT("Could not register source container definitions"); return false; }
			if (asLinkByteCodeImage(*Engine.Ptr, *Emitted.Image, Snapshot) != asEByteCodeLinkStatus::Succeeded)
			{ Error = TEXT("Could not link source container image"); return false; }
			return Engine.Ptr->InitializeScriptGlobals(Error) == asSUCCESS;
		}
		bool Run(int32& Result)
		{
			asCScriptFunction* Function = nullptr;
			for (auto* Candidate : Definitions->GetFunctions())
				if (Candidate && Candidate->name == "Run") Function = Candidate;
			asIScriptContext* Context = Engine.Ptr->CreateContext();
			const int Prepared = Function ? Context->Prepare(Function) : -999;
			const int Executed = Prepared >= 0 ? Context->Execute() : -999;
			if (Executed == asEXECUTION_FINISHED) Result = static_cast<int32>(Context->GetReturnDWord());
			else Error = FString::Printf(TEXT("Run prepare=%d execution=%d: %s"), Prepared, Executed,
				Context->GetExceptionString() ? UTF8_TO_TCHAR(Context->GetExceptionString()) : TEXT("no exception"));
			Context->Release();
			return Executed == asEXECUTION_FINISHED;
		}
	};
}

struct FBindFixture_RuntimeContainerHandleIteratorTests_ContainerHandleIterator_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void ExpectRun(const TCHAR* Name, const FString& Source, int32 Expected)
	{
		TestRunner->AddInfo(Name);
		FContainerHandleIteratorFixture Fixture;
		const bool Started = Fixture.Start(Source);
		ASSERT_THAT(IsTrue(Started, *Fixture.Error));
		if (!Started) return;
		int32 Result = -99;
		ASSERT_THAT(IsTrue(Fixture.Run(Result), *Fixture.Error));
		ASSERT_THAT(AreEqual(Expected, Result));
	}

	void ExpectRejected(const TCHAR* Name, const FString& Source)
	{
		TestRunner->AddInfo(Name);
		FContainerHandleIteratorFixture Fixture;
		ASSERT_THAT(IsFalse(Fixture.Start(Source)));
		ASSERT_THAT(IsNull(Fixture.Snapshot));
		ASSERT_THAT(IsNull(Fixture.Definitions));
		ASSERT_THAT(IsTrue(Fixture.Error.Contains(TEXT("assignment"))
			|| Fixture.Error.Contains(TEXT("initializer")) || Fixture.Error.Contains(TEXT("const")), *Fixture.Error));
	}

	void MapHandleKeysPreserveMutablePointees()
	{
		ExpectRun(TEXT("ASMapHandleKeyRead"), TEXT(R"AS(
			class FKey { int Value = 0; }
			int Run()
			{
				FKey@ Original = FKey(); Original.Value = 7;
				TMap<FKey@, int> Values; Values.Add(Original, 19);
				auto It = Values.Iterator(); It.Proceed();
				FKey@ Copy = It.GetKey(); Copy.Value = 11;
				return Copy == Original && Values.Contains(Copy) ? Copy.Value + Values[Original] : -1;
			}
		)AS"), 30);
	}

	void ConstMapHandleValuesPreserveMutablePointees()
	{
		ExpectRun(TEXT("ASConstMapHandleValueRead"), TEXT(R"AS(
			class FValue { int Value = 0; }
			int Read(const TMap<int, FValue@>&in Values)
			{
				auto It = Values.Iterator(); It.Proceed();
				FValue@ Copy = It.GetValue(); Copy.Value += 5;
				return Copy.Value;
			}
			int Run()
			{
				FValue@ Original = FValue(); Original.Value = 17;
				TMap<int, FValue@> Values; Values.Add(1, Original);
				return Read(Values) == 22 ? Original.Value : -1;
			}
		)AS"), 22);
	}

	void SetHandleElementsPreserveMutablePointees()
	{
		ExpectRun(TEXT("ASSetHandleRead"), TEXT(R"AS(
			class FValue { int Value = 0; }
			int Run()
			{
				FValue@ Original = FValue(); Original.Value = 13;
				TSet<FValue@> Values; Values.Add(Original);
				auto It = Values.Iterator(); FValue@ Copy = It.Proceed(); Copy.Value += 7;
				return Values.Contains(Original) ? Original.Value : -1;
			}
		)AS"), 20);
	}

	void IteratorHandleCopyOutlivesTheContainerEntry()
	{
		ExpectRun(TEXT("ASIteratorHandleLifetime"), TEXT(R"AS(
			int Released = 0;
			class FValue { int Value = 29; ~FValue() { Released += 1; } }
			int Run()
			{
				FValue@ Held = nullptr;
				TMap<FValue@, int> Values;
				{ FValue@ Original = FValue(); Values.Add(Original, 1); }
				{ auto It = Values.Iterator(); It.Proceed(); Held = It.GetKey(); }
				Values.Empty();
				if (Released != 0 || Held.Value != 29) return -1;
				Held = nullptr;
				return Released;
			}
		)AS"), 1);
	}

	void MutableHandleValueReferenceStillWritesThrough()
	{
		ExpectRun(TEXT("ASMutableHandleValueSlot"), TEXT(R"AS(
			class FValue { int Value = 0; }
			int Run()
			{
				FValue@ First = FValue(); First.Value = 3;
				FValue@ Second = FValue(); Second.Value = 31;
				TMap<int, FValue@> Values; Values.Add(1, First);
				{ auto It = Values.Iterator(); It.Proceed(); It.GetValue() = Second; }
				FValue@ Found = nullptr;
				return Values.Find(1, Found) && Found == Second ? Found.Value : -1;
			}
		)AS"), 31);
	}

	void ReadonlyHandleSlotsRemainUnassignable()
	{
		ExpectRejected(TEXT("ASReadonlyHandleKeySlot"), TEXT(R"AS(
			class FValue {}
			void F(TMap<FValue@, int>&inout Values, FValue@ Other)
			{ auto It = Values.Iterator(); It.Proceed(); It.GetKey() = Other; }
		)AS"));
		ExpectRejected(TEXT("ASReadonlyConstMapValueSlot"), TEXT(R"AS(
			class FValue {}
			void F(const TMap<int, FValue@>&in Values, FValue@ Other)
			{ auto It = Values.Iterator(); It.Proceed(); It.GetValue() = Other; }
		)AS"));
	}

	void ConstPointeeHandleCannotBecomeMutable()
	{
		ExpectRejected(TEXT("ASConstPointeeMapKey"), TEXT(R"AS(
			class FValue {}
			void F(TMap<const FValue@, int>&inout Values)
			{ auto It = Values.Iterator(); It.Proceed(); FValue@ Mutable = It.GetKey(); }
		)AS"));
	}
};

TEST_CASE("AngelscriptBind.Bindings.ContainerHandleIterator.MapHandleKeysPreserveMutablePointees", "[Bindings][ContainerHandleIterator]")
{
	FBindFixture_RuntimeContainerHandleIteratorTests_ContainerHandleIterator_0 FixtureInstance;
	FixtureInstance.MapHandleKeysPreserveMutablePointees();
}
TEST_CASE("AngelscriptBind.Bindings.ContainerHandleIterator.ConstMapHandleValuesPreserveMutablePointees", "[Bindings][ContainerHandleIterator]")
{
	FBindFixture_RuntimeContainerHandleIteratorTests_ContainerHandleIterator_0 FixtureInstance;
	FixtureInstance.ConstMapHandleValuesPreserveMutablePointees();
}
TEST_CASE("AngelscriptBind.Bindings.ContainerHandleIterator.SetHandleElementsPreserveMutablePointees", "[Bindings][ContainerHandleIterator]")
{
	FBindFixture_RuntimeContainerHandleIteratorTests_ContainerHandleIterator_0 FixtureInstance;
	FixtureInstance.SetHandleElementsPreserveMutablePointees();
}
TEST_CASE("AngelscriptBind.Bindings.ContainerHandleIterator.IteratorHandleCopyOutlivesTheContainerEntry", "[Bindings][ContainerHandleIterator]")
{
	FBindFixture_RuntimeContainerHandleIteratorTests_ContainerHandleIterator_0 FixtureInstance;
	FixtureInstance.IteratorHandleCopyOutlivesTheContainerEntry();
}
TEST_CASE("AngelscriptBind.Bindings.ContainerHandleIterator.MutableHandleValueReferenceStillWritesThrough", "[Bindings][ContainerHandleIterator]")
{
	FBindFixture_RuntimeContainerHandleIteratorTests_ContainerHandleIterator_0 FixtureInstance;
	FixtureInstance.MutableHandleValueReferenceStillWritesThrough();
}
TEST_CASE("AngelscriptBind.Bindings.ContainerHandleIterator.ReadonlyHandleSlotsRemainUnassignable", "[Bindings][ContainerHandleIterator]")
{
	FBindFixture_RuntimeContainerHandleIteratorTests_ContainerHandleIterator_0 FixtureInstance;
	FixtureInstance.ReadonlyHandleSlotsRemainUnassignable();
}
TEST_CASE("AngelscriptBind.Bindings.ContainerHandleIterator.ConstPointeeHandleCannotBecomeMutable", "[Bindings][ContainerHandleIterator]")
{
	FBindFixture_RuntimeContainerHandleIteratorTests_ContainerHandleIterator_0 FixtureInstance;
	FixtureInstance.ConstPointeeHandleCannotBecomeMutable();
}


#endif
