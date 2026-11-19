#include "RuntimePreprocessorTestUtils.h"
#include "GameFramework/Actor.h"
#include "UObject/SoftObjectPath.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptSyncAssetLoadingTests
{
using namespace AngelscriptPreprocessorTestUtils;

	inline bool IsInlineASWhitespace(const TCHAR Character)
	{
		return Character == TEXT(' ') || Character == TEXT('\t') || Character == TEXT('\r');
	}

	inline bool IsInlineASWhitespaceOnlyLine(const FString& Line)
	{
		for (const TCHAR Character : Line)
		{
			if (!IsInlineASWhitespace(Character))
			{
				return false;
			}
		}

		return true;
	}

	inline int32 CountInlineASIndent(const FString& Line)
	{
		int32 Count = 0;
		for (const TCHAR Character : Line)
		{
			if (!IsInlineASWhitespace(Character))
			{
				break;
			}

			++Count;
		}

		return Count;
	}

	inline FString NormalizeInlineASSource(const TCHAR* Source)
	{
		if (Source == nullptr)
		{
			return FString();
		}

		FString Text(Source);
		Text.ReplaceInline(TEXT("\r\n"), TEXT("\n"));
		Text.ReplaceInline(TEXT("\r"), TEXT("\n"));

		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines, false);
		while (Lines.Num() > 0 && IsInlineASWhitespaceOnlyLine(Lines[0]))
		{
			Lines.RemoveAt(0, 1, EAllowShrinking::No);
		}
		while (Lines.Num() > 0 && IsInlineASWhitespaceOnlyLine(Lines.Last()))
		{
			Lines.Pop(EAllowShrinking::No);
		}

		int32 CommonIndent = MAX_int32;
		for (const FString& Line : Lines)
		{
			if (!IsInlineASWhitespaceOnlyLine(Line))
			{
				CommonIndent = FMath::Min(CommonIndent, CountInlineASIndent(Line));
			}
		}
		if (CommonIndent == MAX_int32)
		{
			CommonIndent = 0;
		}

		FString Result;
		for (int32 LineIndex = 0; LineIndex < Lines.Num(); ++LineIndex)
		{
			FString Line = Lines[LineIndex];
			if (!IsInlineASWhitespaceOnlyLine(Line) && CommonIndent > 0)
			{
				Line.RightChopInline(CommonIndent, EAllowShrinking::No);
			}

			if (LineIndex > 0)
			{
				Result += TEXT("\n");
			}
			Result += Line;
		}

		return Result;
	}


struct FAssetModule
{
    asIScriptModule* Module = nullptr;

    FAssetModule(FAutomationTestBase& Test, FRuntimeLiteralFixture& Owner,
        const TCHAR* Name, const FString& Source)
    {
        FCompileObservation Observation;
        if (Owner.Compile(FName(Name), FString(Name) + TEXT(".as"), Source, Observation))
        {
            Module = Owner.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name));
        }
        else if (Owner.CompiledOwner)
        {
            Test.AddInfo(TEXT("AssetLoadingStartupDiagnostic ") + Owner.CompiledOwner->GetDiagnostic());
        }
    }

    bool IsValid() const { return Module != nullptr; }
    asIScriptModule& GetModule() const { check(Module); return *Module; }
};

bool ExecuteAndExpectInt(FAutomationTestBase& Test, FRuntimeLiteralFixture& Owner,
    asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
{
    FString Name(Declaration);
    if (!Test.TestTrue(TEXT("Original asset test uses an int function with no arguments"),
        Name.RemoveFromStart(TEXT("int ")) && Name.RemoveFromEnd(TEXT("()"))))
    {
        return false;
    }

    asIScriptFunction* Function = nullptr;
    for (asUINT Index = 0; Index < Module.GetFunctionCount(); ++Index)
    {
        asIScriptFunction* Candidate = Module.GetFunctionByIndex(Index);
        if (!Candidate || Candidate->GetObjectType() || Candidate->GetParamCount() != 0 ||
            Candidate->GetReturnTypeId() != asTYPEID_INT32 || *Candidate->GetNamespace() ||
            Name != UTF8_TO_TCHAR(Candidate->GetName()))
        {
            continue;
        }
        if (Function)
        {
            Test.AddError(TEXT("Original asset function is ambiguous: ") + Name);
            return false;
        }
        Function = Candidate;
    }
    if (!Test.TestNotNull(*Name, Function)) return false;

    auto* SDK = Owner.CompiledOwner->GetScriptEngine();
    auto* Engine = FAngelscriptEngine::TryGetByScriptEngine(SDK);
    if (!Test.TestNotNull(TEXT("Script is owned by its Runtime context"), Engine)) return false;
    FAngelscriptEngineScope Scope(*Engine);
    asIScriptContext* Context = SDK->CreateContext();
    if (!Test.TestNotNull(TEXT("Asset test VM context is available"), Context)) return false;
    ON_SCOPE_EXIT { Context->Release(); };
    if (!Test.TestEqual(TEXT("Prepare original asset function"), Context->Prepare(Function), int32(asSUCCESS)) ||
        !Test.TestEqual(TEXT("Execute original asset function"), Context->Execute(), int32(asEXECUTION_FINISHED)))
    {
        return false;
    }

    const int32 Actual = static_cast<int32>(Context->GetReturnDWord());
    Test.AddInfo(FString::Printf(TEXT("SyncAssetLoadingResult %s Actual=%d Expected=%d"), Declaration, Actual, Expected));
    return Test.TestEqual(Label, Actual, Expected);
}

TEST_CLASS_WITH_FLAGS(SyncAssetLoading, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	static constexpr const TCHAR* DefaultTexturePath = TEXT("/Engine/EngineResources/DefaultTexture.DefaultTexture");
	static constexpr const TCHAR* MissingTexturePath = TEXT("/Engine/EngineResources/DefinitelyMissingCoverageTexture.DefinitelyMissingCoverageTexture");
	static constexpr const TCHAR* MissingActorClassPath = TEXT("/Game/Coverage/DefinitelyMissingCoverageActor.DefinitelyMissingCoverageActor_C");

public:
	TEST_METHOD(SynchronousSoftObjectPathLoad)
	{
		FRuntimeLiteralFixture Engine(*TestRunner);

		FString Script = NormalizeInlineASSource(TEXT(R"AS(
			int TryLoadKnownTexture()
			{
				FSoftObjectPath TexturePath("__DEFAULT_TEXTURE_PATH__");
				UObject Loaded = TexturePath.TryLoad();
				return Cast<UTexture2D>(Loaded) != null ? 1 : 0;
			}

			int ResolveKnownTextureAfterLoad()
			{
				FSoftObjectPath TexturePath("__DEFAULT_TEXTURE_PATH__");
				UObject Loaded = TexturePath.TryLoad();
				UObject Resolved = TexturePath.ResolveObject();
				return Loaded != null && Resolved == Loaded ? 1 : 0;
			}

			int MissingTextureReturnsNull()
			{
				FSoftObjectPath TexturePath("__MISSING_TEXTURE_PATH__");
				return TexturePath.TryLoad() == null ? 1 : 0;
			}
			)AS"));
		Script.ReplaceInline(TEXT("__DEFAULT_TEXTURE_PATH__"), DefaultTexturePath, ESearchCase::CaseSensitive);
		Script.ReplaceInline(TEXT("__MISSING_TEXTURE_PATH__"), MissingTexturePath, ESearchCase::CaseSensitive);

		FAssetModule Module(*TestRunner, Engine, TEXT("ASCoverageAssetLoading_SoftObjectPath"), Script);
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("soft object path module should compile")));
		if (!Module.IsValid())
		{
			return;
		}

		asIScriptModule& ScriptModule = Module.GetModule();
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int TryLoadKnownTexture()"),
			TEXT("FSoftObjectPath.TryLoad should synchronously load a known engine texture"), 1)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int ResolveKnownTextureAfterLoad()"),
			TEXT("FSoftObjectPath.ResolveObject should return the same object after TryLoad"), 1)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int MissingTextureReturnsNull()"),
			TEXT("FSoftObjectPath.TryLoad should return null for a missing path"), 1)));
	}

	TEST_METHOD(SynchronousSoftClassPathLoad)
	{
		FRuntimeLiteralFixture Engine(*TestRunner);

		const FString ActorClassPath = AActor::StaticClass()->GetPathName();
		FString Script = NormalizeInlineASSource(TEXT(R"AS(
			int TryLoadKnownActorClass()
			{
				FSoftClassPath ClassPath("__ACTOR_CLASS_PATH__");
				return ClassPath.TryLoadClass() == AActor::StaticClass() ? 1 : 0;
			}

			int ResolveKnownActorClassAfterLoad()
			{
				FSoftClassPath ClassPath("__ACTOR_CLASS_PATH__");
				UClass LoadedClass = ClassPath.TryLoadClass();
				UClass ResolvedClass = ClassPath.ResolveClass();
				return LoadedClass != null && ResolvedClass == LoadedClass ? 1 : 0;
			}
			)AS"));
		Script.ReplaceInline(TEXT("__ACTOR_CLASS_PATH__"), *ActorClassPath.ReplaceCharWithEscapedChar(), ESearchCase::CaseSensitive);

		FAssetModule Module(*TestRunner, Engine, TEXT("ASCoverageAssetLoading_SoftClassPath"), Script);
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("soft class path module should compile")));
		if (!Module.IsValid())
		{
			return;
		}

		asIScriptModule& ScriptModule = Module.GetModule();
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int TryLoadKnownActorClass()"),
			TEXT("FSoftClassPath.TryLoadClass should synchronously load AActor"), 1)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int ResolveKnownActorClassAfterLoad()"),
			TEXT("FSoftClassPath.ResolveClass should return the same class after TryLoadClass"), 1)));
	}

	TEST_METHOD(SoftPathStringIdentityAndMissingClassBoundaries)
	{
		FRuntimeLiteralFixture Engine(*TestRunner);

		const FSoftObjectPath DefaultTextureSoftPath(DefaultTexturePath);
		const FSoftClassPath ActorSoftClassPath(AActor::StaticClass());
		FString Script = NormalizeInlineASSource(TEXT(R"AS(
			int SoftObjectPathStringIdentity()
			{
				FSoftObjectPath TexturePath("__DEFAULT_TEXTURE_PATH__");
				if (!TexturePath.IsValid() || TexturePath.IsNull())
					return 0;

				if (!TexturePath.IsAsset() || TexturePath.IsSubobject())
					return 0;

				if (TexturePath.ToString() != "__DEFAULT_TEXTURE_PATH__")
					return 0;

				if (TexturePath.GetLongPackageName() != "__DEFAULT_TEXTURE_PACKAGE__")
					return 0;

				return TexturePath.GetAssetName() == "__DEFAULT_TEXTURE_ASSET__" ? 1 : 0;
			}

			int SoftClassPathStringIdentity()
			{
				FSoftClassPath ClassPath("__ACTOR_CLASS_PATH__");
				if (!ClassPath.IsValid() || ClassPath.IsNull())
					return 0;

				if (!ClassPath.IsAsset() || ClassPath.IsSubobject())
					return 0;

				if (ClassPath.ToString() != "__ACTOR_CLASS_PATH__")
					return 0;

				if (ClassPath.GetLongPackageName() != "__ACTOR_CLASS_PACKAGE__")
					return 0;

				return ClassPath.GetAssetName() == "__ACTOR_CLASS_ASSET__" ? 1 : 0;
			}

			int MissingSoftClassPathResolveBoundaries()
			{
				FSoftClassPath ClassPath("__MISSING_CLASS_PATH__");
				return ClassPath.IsValid()
					&& ClassPath.ResolveClass() == null
					&& ClassPath.TryLoadClass() == null ? 1 : 0;
			}
			)AS"));
		Script.ReplaceInline(TEXT("__DEFAULT_TEXTURE_PATH__"), *DefaultTextureSoftPath.ToString().ReplaceCharWithEscapedChar(), ESearchCase::CaseSensitive);
		Script.ReplaceInline(TEXT("__DEFAULT_TEXTURE_PACKAGE__"), *DefaultTextureSoftPath.GetLongPackageName().ReplaceCharWithEscapedChar(), ESearchCase::CaseSensitive);
		Script.ReplaceInline(TEXT("__DEFAULT_TEXTURE_ASSET__"), *DefaultTextureSoftPath.GetAssetName().ReplaceCharWithEscapedChar(), ESearchCase::CaseSensitive);
		Script.ReplaceInline(TEXT("__ACTOR_CLASS_PATH__"), *ActorSoftClassPath.ToString().ReplaceCharWithEscapedChar(), ESearchCase::CaseSensitive);
		Script.ReplaceInline(TEXT("__ACTOR_CLASS_PACKAGE__"), *ActorSoftClassPath.GetLongPackageName().ReplaceCharWithEscapedChar(), ESearchCase::CaseSensitive);
		Script.ReplaceInline(TEXT("__ACTOR_CLASS_ASSET__"), *ActorSoftClassPath.GetAssetName().ReplaceCharWithEscapedChar(), ESearchCase::CaseSensitive);
		Script.ReplaceInline(TEXT("__MISSING_CLASS_PATH__"), MissingActorClassPath, ESearchCase::CaseSensitive);

		FAssetModule Module(*TestRunner, Engine, TEXT("ASCoverageAssetLoading_SoftPathStringIdentity"), Script);
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("soft path string identity module should compile")));
		if (!Module.IsValid())
		{
			return;
		}

		asIScriptModule& ScriptModule = Module.GetModule();
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int SoftObjectPathStringIdentity()"),
			TEXT("FSoftObjectPath string and metadata identity should match the native path"), 1)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int SoftClassPathStringIdentity()"),
			TEXT("FSoftClassPath string and metadata identity should match the native class path"), 1)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int MissingSoftClassPathResolveBoundaries()"),
			TEXT("FSoftClassPath missing-class resolve and load boundaries should return null"), 1)));
	}

	TEST_METHOD(GlobalLoadObject)
	{
		FRuntimeLiteralFixture Engine(*TestRunner);

		FString Script = NormalizeInlineASSource(TEXT(R"AS(
			int LoadObjectKnownTexture()
			{
				UObject Outer = nullptr;
				UObject Loaded = LoadObject(Outer, "__DEFAULT_TEXTURE_PATH__");
				return Cast<UTexture2D>(Loaded) != null ? 1 : 0;
			}

			int LoadObjectMissingTexture()
			{
				UObject Outer = nullptr;
				UObject Loaded = LoadObject(Outer, "__MISSING_TEXTURE_PATH__");
				return Loaded == null ? 1 : 0;
			}
			)AS"));
		Script.ReplaceInline(TEXT("__DEFAULT_TEXTURE_PATH__"), DefaultTexturePath, ESearchCase::CaseSensitive);
		Script.ReplaceInline(TEXT("__MISSING_TEXTURE_PATH__"), MissingTexturePath, ESearchCase::CaseSensitive);

		FAssetModule Module(*TestRunner, Engine, TEXT("ASCoverageAssetLoading_LoadObject"), Script);
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("global LoadObject module should compile")));
		if (!Module.IsValid())
		{
			return;
		}

		asIScriptModule& ScriptModule = Module.GetModule();
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int LoadObjectKnownTexture()"),
			TEXT("global LoadObject should synchronously load a known engine texture"), 1)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int LoadObjectMissingTexture()"),
			TEXT("global LoadObject should return null for a missing path"), 1)));
	}
};
}
#endif
