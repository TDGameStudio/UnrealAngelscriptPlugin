#include "RuntimePreprocessorTestUtils.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/Blueprint.h"
#include "GameFramework/Actor.h"
#include "Modules/ModuleManager.h"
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


// The original null-parent path accepts an out array. Call through the VM and
// check its actual exception without suppressing unrelated automation errors.
struct FRegistryEntryInvoker
{
    FAutomationTestBase& Test;
    FRuntimeLiteralFixture& Owner;
    asIScriptFunction* Function;

    FRegistryEntryInvoker(FAutomationTestBase& InTest, FRuntimeLiteralFixture& InOwner,
        asIScriptModule& Module, const TCHAR* Declaration)
        : Test(InTest), Owner(InOwner), Function(Module.GetFunctionByName("Entry"))
    {
        if (!Test.TestEqual(TEXT("Original entry declaration"), FString(Declaration), FString(TEXT("int Entry()"))) ||
            !Test.TestNotNull(TEXT("Original entry function exists"), Function))
        {
            Function = nullptr;
        }
    }

    bool IsValid() const { return Function != nullptr; }

    template<typename T>
    T CallAndReturn(T Failure)
    {
        if (!Function || Function->GetParamCount() != 0 ||
            !Test.TestEqual(TEXT("Original entry returns an int"), Function->GetReturnTypeId(), int32(asTYPEID_INT32)))
        {
            return Failure;
        }
        auto* SDK = Owner.CompiledOwner->GetScriptEngine();
        auto* Engine = FAngelscriptEngine::TryGetByScriptEngine(SDK);
        if (!Test.TestNotNull(TEXT("Original entry Runtime context"), Engine)) return Failure;
        FAngelscriptEngineScope Scope(*Engine);
        auto* Context = SDK->CreateContext();
        if (!Test.TestNotNull(TEXT("Original entry VM context"), Context)) return Failure;
        ON_SCOPE_EXIT { Context->Release(); };
        if (Context->Prepare(Function) != asSUCCESS || Context->Execute() != asEXECUTION_FINISHED)
        {
            Test.AddError(TEXT("Original Registry entry execution failed"));
            return Failure;
        }
        return static_cast<T>(Context->GetReturnDWord());
    }
};

bool SetRegistryArgAddressChecked(FAutomationTestBase& Test, asIScriptContext& Context,
    asUINT Index, void* Buffer, const TCHAR* Label)
{
    return Test.TestEqual(Label, Context.SetArgAddress(Index, Buffer), int32(asSUCCESS));
}

bool ExecuteRegistryFunctionExpectingException(FAutomationTestBase& Test, FRuntimeLiteralFixture& Owner,
    asIScriptModule& Module, const TCHAR* Declaration, TFunctionRef<bool(asIScriptContext&)> SetArgs,
    const TCHAR* Name, const TCHAR* ExpectedException)
{
    if (!Test.TestEqual(TEXT("Original null-parent declaration"), FString(Declaration),
        FString(TEXT("void TriggerNullParent(TArray<UObject>& OutAssets)")))) return false;
    auto* Function = Module.GetFunctionByName(TCHAR_TO_UTF8(Name));
    if (!Test.TestNotNull(TEXT("Original null-parent function"), Function) ||
        !Test.TestEqual(TEXT("Original null-parent argument count"), Function->GetParamCount(), asUINT(1)) ||
        !Test.TestEqual(TEXT("Original null-parent return type"), Function->GetReturnTypeId(), int32(asTYPEID_VOID)))
    {
        return false;
    }
    auto* SDK = Owner.CompiledOwner->GetScriptEngine();
    auto* Engine = FAngelscriptEngine::TryGetByScriptEngine(SDK);
    if (!Test.TestNotNull(TEXT("Null-parent Runtime context"), Engine)) return false;
    FAngelscriptEngineScope Scope(*Engine);
    auto* Context = SDK->CreateContext();
    if (!Test.TestNotNull(TEXT("Null-parent VM context"), Context)) return false;
    ON_SCOPE_EXIT { Context->Release(); };
    if (!Test.TestEqual(TEXT("Prepare original null-parent function"), Context->Prepare(Function), int32(asSUCCESS)) ||
        !SetArgs(*Context)) return false;
    if (!Test.TestEqual(TEXT("Null parent throws a script exception"), Context->Execute(), int32(asEXECUTION_EXCEPTION)))
    {
        return false;
    }
    return Test.TestEqual(TEXT("Exact original null-parent exception"),
        FString(UTF8_TO_TCHAR(Context->GetExceptionString() ? Context->GetExceptionString() : "")),
        FString(ExpectedException));
}

TEST_CLASS_WITH_FLAGS(SyncAssetLoading, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	static constexpr const TCHAR* DefaultTexturePath = TEXT("/Engine/EngineResources/DefaultTexture.DefaultTexture");
	static constexpr const TCHAR* MissingTexturePath = TEXT("/Engine/EngineResources/DefinitelyMissingCoverageTexture.DefinitelyMissingCoverageTexture");
	static constexpr const TCHAR* MissingActorClassPath = TEXT("/Game/Coverage/DefinitelyMissingCoverageActor.DefinitelyMissingCoverageActor_C");
	static constexpr const TCHAR* CrossLevelActorPath = TEXT("/Game/Coverage/OtherMap.OtherMap:PersistentLevel.OtherActor");

	static IAssetRegistry& GetAssetRegistryChecked()
	{
		FAssetRegistryModule& AssetRegistryModule = FModuleManager::Get().LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
		return AssetRegistryModule.Get();
	}

	static bool ContainsAssetObjectPath(const TArray<FAssetData>& Assets, const FString& ObjectPath)
	{
		return Assets.ContainsByPredicate([&ObjectPath](const FAssetData& AssetData)
		{
			return AssetData.GetObjectPathString() == ObjectPath;
		});
	}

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

	TEST_METHOD(AssetRegistryLiveQueryParity)
	{
		static const FName EngineMaterialsPath(TEXT("/Engine/EngineMaterials"));
		static const FString TargetObjectPath(TEXT("/Engine/EngineMaterials/DefaultMaterial.DefaultMaterial"));

		IAssetRegistry& AssetRegistry = GetAssetRegistryChecked();
		const bool bNativeHasAssets = AssetRegistry.HasAssets(EngineMaterialsPath, false);

		TArray<FAssetData> NativeAssetsByPath;
		const bool bNativeGetAssetsByPath = AssetRegistry.GetAssetsByPath(EngineMaterialsPath, NativeAssetsByPath, false, false);

		const FAssetData NativeAssetByObjectPath = AssetRegistry.GetAssetByObjectPath(FSoftObjectPath(TargetObjectPath), false);
		const FString NativeObjectPathString = NativeAssetByObjectPath.GetObjectPathString();
		const FString NativeSoftObjectPathString = NativeAssetByObjectPath.GetSoftObjectPath().ToString();

		TArray<FAssetData> NativeAllAssets;
		const bool bNativeGetAllAssets = AssetRegistry.GetAllAssets(NativeAllAssets, false);
		const bool bNativeAllAssetsContainTarget = ContainsAssetObjectPath(NativeAllAssets, TargetObjectPath);

		ASSERT_THAT(IsTrue(bNativeHasAssets, TEXT("Native HasAssets baseline")));
		ASSERT_THAT(IsTrue(bNativeGetAssetsByPath, TEXT("Native GetAssetsByPath baseline")));
		ASSERT_THAT(IsTrue(NativeObjectPathString == TargetObjectPath, TEXT("Native GetAssetByObjectPath baseline")));
		ASSERT_THAT(IsTrue(bNativeGetAllAssets, TEXT("Native GetAllAssets baseline")));
		ASSERT_THAT(IsTrue(bNativeAllAssetsContainTarget, TEXT("Native GetAllAssets contains target")));

		FRuntimeLiteralFixture Engine(*TestRunner);

		FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			int HasAssetsParity()
			{
				const bool bExpectedHasAssets = __EXPECTED_HAS_ASSETS__;
				const bool bActualHasAssets = IAssetRegistry::HasAssets(FName("__ENGINE_MATERIALS_PATH__"), false);
				return bActualHasAssets == bExpectedHasAssets ? 1 : 0;
			}

			int GetAssetsByPathParity()
			{
				const bool bExpectedGetAssetsByPath = __EXPECTED_GET_ASSETS_BY_PATH__;
				const int ExpectedAssetsByPathCount = __EXPECTED_ASSETS_BY_PATH_COUNT__;
				const FString ExpectedObjectPathString = "__EXPECTED_OBJECT_PATH_STRING__";
				const FString ExpectedSoftObjectPathString = "__EXPECTED_SOFT_OBJECT_PATH_STRING__";

				TArray<FAssetData> AssetsByPath;
				const bool bActualGetAssetsByPath = IAssetRegistry::GetAssetsByPath(FName("__ENGINE_MATERIALS_PATH__"), AssetsByPath, false, false);
				if (bActualGetAssetsByPath != bExpectedGetAssetsByPath)
				{
					return 0;
				}
				if (AssetsByPath.Num() != ExpectedAssetsByPathCount)
				{
					return 0;
				}

				for (int Index = 0; Index < AssetsByPath.Num(); ++Index)
				{
					if (AssetsByPath[Index].GetObjectPathString() == ExpectedObjectPathString)
					{
						return AssetsByPath[Index].GetSoftObjectPath().ToString() == ExpectedSoftObjectPathString ? 1 : 0;
					}
				}
				return 0;
			}

			int GetAssetByObjectPathParity()
			{
				const FString TargetObjectPath = "__TARGET_OBJECT_PATH__";
				const FString ExpectedObjectPathString = "__EXPECTED_OBJECT_PATH_STRING__";
				const FString ExpectedSoftObjectPathString = "__EXPECTED_SOFT_OBJECT_PATH_STRING__";

				FAssetData AssetByObjectPath = IAssetRegistry::GetAssetByObjectPath(FSoftObjectPath(TargetObjectPath), false);
				return AssetByObjectPath.GetObjectPathString() == ExpectedObjectPathString
					&& AssetByObjectPath.GetSoftObjectPath().ToString() == ExpectedSoftObjectPathString ? 1 : 0;
			}

			int GetAllAssetsParity()
			{
				const bool bExpectedGetAllAssets = __EXPECTED_GET_ALL_ASSETS__;
				const bool bExpectedAllAssetsContainTarget = __EXPECTED_ALL_ASSETS_CONTAIN_TARGET__;
				const int ExpectedAllAssetsCount = __EXPECTED_ALL_ASSETS_COUNT__;
				const FString ExpectedObjectPathString = "__EXPECTED_OBJECT_PATH_STRING__";

				TArray<FAssetData> AllAssets;
				const bool bActualGetAllAssets = IAssetRegistry::GetAllAssets(AllAssets, false);
				if (bActualGetAllAssets != bExpectedGetAllAssets)
				{
					return 0;
				}
				if (AllAssets.Num() != ExpectedAllAssetsCount)
				{
					return 0;
				}

				bool bFoundTargetInAllAssets = false;
				for (int Index = 0; Index < AllAssets.Num(); ++Index)
				{
					if (AllAssets[Index].GetObjectPathString() == ExpectedObjectPathString)
					{
						bFoundTargetInAllAssets = true;
						break;
					}
				}
				return bFoundTargetInAllAssets == bExpectedAllAssetsContainTarget ? 1 : 0;
			}
			)AS"));
		ScriptSource.ReplaceInline(TEXT("__TARGET_OBJECT_PATH__"), *TargetObjectPath, ESearchCase::CaseSensitive);
		ScriptSource.ReplaceInline(TEXT("__EXPECTED_HAS_ASSETS__"), bNativeHasAssets ? TEXT("true") : TEXT("false"), ESearchCase::CaseSensitive);
		ScriptSource.ReplaceInline(TEXT("__EXPECTED_GET_ASSETS_BY_PATH__"), bNativeGetAssetsByPath ? TEXT("true") : TEXT("false"), ESearchCase::CaseSensitive);
		ScriptSource.ReplaceInline(TEXT("__EXPECTED_GET_ALL_ASSETS__"), bNativeGetAllAssets ? TEXT("true") : TEXT("false"), ESearchCase::CaseSensitive);
		ScriptSource.ReplaceInline(TEXT("__EXPECTED_ALL_ASSETS_CONTAIN_TARGET__"), bNativeAllAssetsContainTarget ? TEXT("true") : TEXT("false"), ESearchCase::CaseSensitive);
		ScriptSource.ReplaceInline(TEXT("__EXPECTED_ASSETS_BY_PATH_COUNT__"), *FString::FromInt(NativeAssetsByPath.Num()), ESearchCase::CaseSensitive);
		ScriptSource.ReplaceInline(TEXT("__EXPECTED_ALL_ASSETS_COUNT__"), *FString::FromInt(NativeAllAssets.Num()), ESearchCase::CaseSensitive);
		ScriptSource.ReplaceInline(TEXT("__EXPECTED_OBJECT_PATH_STRING__"), *NativeObjectPathString, ESearchCase::CaseSensitive);
		ScriptSource.ReplaceInline(TEXT("__EXPECTED_SOFT_OBJECT_PATH_STRING__"), *NativeSoftObjectPathString, ESearchCase::CaseSensitive);
		ScriptSource.ReplaceInline(TEXT("__ENGINE_MATERIALS_PATH__"), *EngineMaterialsPath.ToString(), ESearchCase::CaseSensitive);

		FAssetModule Module(*TestRunner, Engine, TEXT("ASCoverageAssetLoading_AssetRegistryLiveQueryParity"), ScriptSource);
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("AssetRegistry live query parity module should compile")));
		if (!Module.IsValid())
		{
			return;
		}

		asIScriptModule& ScriptModule = Module.GetModule();
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int HasAssetsParity()"),
			TEXT("IAssetRegistry::HasAssets should match the native baseline"), 1)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int GetAssetsByPathParity()"),
			TEXT("IAssetRegistry::GetAssetsByPath should match the native baseline"), 1)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int GetAssetByObjectPathParity()"),
			TEXT("IAssetRegistry::GetAssetByObjectPath should match the native baseline"), 1)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int GetAllAssetsParity()"),
			TEXT("IAssetRegistry::GetAllAssets should match the native baseline"), 1)));
	}

	TEST_METHOD(SoftReferencePathConstructionAndPending)
	{
		FRuntimeLiteralFixture Engine(*TestRunner);

		const FSoftClassPath ActorSoftClassPath(AActor::StaticClass());
		FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			int SoftObjectPtrConstructedFromPathKeepsIdentity()
			{
				FSoftObjectPath TexturePath("__DEFAULT_TEXTURE_PATH__");
				TSoftObjectPtr<UTexture2D> TextureRef(TexturePath);
				return !TextureRef.IsNull()
					&& TextureRef.ToSoftObjectPath() == TexturePath
					&& TextureRef.ToString() == TexturePath.ToString()
					&& TextureRef.GetLongPackageName() == TexturePath.GetLongPackageName()
					&& TextureRef.GetAssetName() == TexturePath.GetAssetName() ? 1 : 0;
			}

			int MissingSoftObjectPtrReportsPending()
			{
				TSoftObjectPtr<UTexture2D> MissingRef(FSoftObjectPath("__MISSING_TEXTURE_PATH__"));
				return !MissingRef.IsNull()
					&& !MissingRef.IsValid()
					&& MissingRef.IsPending()
					&& MissingRef.Get() == null ? 1 : 0;
			}

			int CrossLevelSoftObjectPtrStaysPathOnly()
			{
				TSoftObjectPtr<AActor> ActorRef(FSoftObjectPath("__CROSS_LEVEL_ACTOR_PATH__"));
				return !ActorRef.IsNull()
					&& !ActorRef.IsValid()
					&& ActorRef.IsPending()
					&& ActorRef.ToString().Contains("PersistentLevel.OtherActor") ? 1 : 0;
			}

			int SoftClassPtrConstructedFromPathResolvesActor()
			{
				FSoftObjectPath ClassObjectPath("__ACTOR_CLASS_PATH__");
				TSoftClassPtr<AActor> ActorClassRef(ClassObjectPath);
				TSubclassOf<AActor> LoadedClass = ActorClassRef.Get();
				return !ActorClassRef.IsNull()
					&& ActorClassRef.IsValid()
					&& ActorClassRef.ToSoftObjectPath() == ClassObjectPath
					&& LoadedClass.IsValid()
					&& LoadedClass.IsChildOf(AActor::StaticClass()) ? 1 : 0;
			}

			int MissingSoftClassPtrReportsPending()
			{
				TSoftClassPtr<AActor> MissingClassRef(FSoftObjectPath("__MISSING_CLASS_PATH__"));
				TSubclassOf<AActor> MissingClass = MissingClassRef.Get();
				return !MissingClassRef.IsNull()
					&& !MissingClassRef.IsValid()
					&& MissingClassRef.IsPending()
					&& !MissingClass.IsValid() ? 1 : 0;
			}

			int ResetSoftReferencesClearPaths()
			{
				TSoftObjectPtr<UTexture2D> TextureRef(FSoftObjectPath("__DEFAULT_TEXTURE_PATH__"));
				TSoftClassPtr<AActor> ActorClassRef(FSoftObjectPath("__ACTOR_CLASS_PATH__"));
				TextureRef.Reset();
				ActorClassRef.Reset();
				return TextureRef.IsNull()
					&& ActorClassRef.IsNull()
					&& !TextureRef.IsPending()
					&& !ActorClassRef.IsPending()
					&& TextureRef.ToString().IsEmpty()
					&& ActorClassRef.ToString().IsEmpty() ? 1 : 0;
			}
			)AS"));
		ScriptSource.ReplaceInline(TEXT("__DEFAULT_TEXTURE_PATH__"), DefaultTexturePath, ESearchCase::CaseSensitive);
		ScriptSource.ReplaceInline(TEXT("__MISSING_TEXTURE_PATH__"), MissingTexturePath, ESearchCase::CaseSensitive);
		ScriptSource.ReplaceInline(TEXT("__CROSS_LEVEL_ACTOR_PATH__"), CrossLevelActorPath, ESearchCase::CaseSensitive);
		ScriptSource.ReplaceInline(TEXT("__ACTOR_CLASS_PATH__"), *ActorSoftClassPath.ToString().ReplaceCharWithEscapedChar(), ESearchCase::CaseSensitive);
		ScriptSource.ReplaceInline(TEXT("__MISSING_CLASS_PATH__"), MissingActorClassPath, ESearchCase::CaseSensitive);

		FAssetModule ModuleScope(*TestRunner, Engine, TEXT("ASCoverageAssetLoading_SoftReferencePathConstruction"), ScriptSource);
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("soft-reference path construction module should compile")));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		asIScriptModule& ScriptModule = ModuleScope.GetModule();
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int SoftObjectPtrConstructedFromPathKeepsIdentity()"),
			TEXT("TSoftObjectPtr should preserve FSoftObjectPath identity and metadata"), 1)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int MissingSoftObjectPtrReportsPending()"),
			TEXT("TSoftObjectPtr should report pending for path-only missing assets"), 1)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int CrossLevelSoftObjectPtrStaysPathOnly()"),
			TEXT("TSoftObjectPtr should preserve cross-level actor object paths without loading"), 1)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int SoftClassPtrConstructedFromPathResolvesActor()"),
			TEXT("TSoftClassPtr should construct from a class path and resolve the loaded actor class"), 1)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int MissingSoftClassPtrReportsPending()"),
			TEXT("TSoftClassPtr should report pending for path-only missing classes"), 1)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int ResetSoftReferencesClearPaths()"),
			TEXT("soft reference Reset should clear stored object and class paths"), 1)));
	}

	TEST_METHOD(SoftReferenceAsyncBoundaries)
	{
		FRuntimeLiteralFixture Engine(*TestRunner);

		const FString ActorClassPath = AActor::StaticClass()->GetPathName();
		FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UCoverageSoftReferenceAsyncReceiver : UObject
			{
				UPROPERTY()
				int ObjectCallbackCount = 0;

				UPROPERTY()
				bool bObjectPayloadWasTexture = false;

				UPROPERTY()
				int MissingObjectCallbackCount = 0;

				UPROPERTY()
				bool bMissingObjectPayloadWasNull = false;

				UPROPERTY()
				int ClassCallbackCount = 0;

				UPROPERTY()
				bool bClassPayloadWasActorClass = false;

				UFUNCTION()
				void HandleObjectLoaded(UObject Loaded)
				{
					ObjectCallbackCount += 1;
					bObjectPayloadWasTexture = Cast<UTexture2D>(Loaded) != nullptr;
				}

				UFUNCTION()
				void HandleMissingObject(UObject Loaded)
				{
					MissingObjectCallbackCount += 1;
					bMissingObjectPayloadWasNull = Loaded == nullptr;
				}

				UFUNCTION()
				void HandleClassLoaded(UClass Loaded)
				{
					ClassCallbackCount += 1;
					bClassPayloadWasActorClass = Loaded != nullptr && Loaded.IsChildOf(AActor::StaticClass());
				}
			}

			int AsyncObjectLoadedPathInvokesCallback()
			{
				UCoverageSoftReferenceAsyncReceiver Receiver = Cast<UCoverageSoftReferenceAsyncReceiver>(
					NewObject(GetTransientPackage(), UCoverageSoftReferenceAsyncReceiver::StaticClass(), FName("CoverageSoftReferenceObjectReceiver"), true));
				if (Receiver == nullptr)
					return 0;

				FOnSoftObjectLoaded Delegate;
				Delegate.BindUFunction(Receiver, FName("HandleObjectLoaded"));

				FSoftObjectPath TexturePath("__DEFAULT_TEXTURE_PATH__");
				UObject LoadedTexture = TexturePath.TryLoad();
				if (LoadedTexture == nullptr)
				{
					return 0;
				}
				TSoftObjectPtr<UTexture2D> TextureRef(TexturePath);
				TextureRef.LoadAsync(Delegate);
				return Receiver.ObjectCallbackCount == 1 && Receiver.bObjectPayloadWasTexture ? 1 : 0;
			}

			int AsyncObjectMissingPathReportsNull()
			{
				UCoverageSoftReferenceAsyncReceiver Receiver = Cast<UCoverageSoftReferenceAsyncReceiver>(
					NewObject(GetTransientPackage(), UCoverageSoftReferenceAsyncReceiver::StaticClass(), FName("CoverageSoftReferenceMissingReceiver"), true));
				if (Receiver == nullptr)
					return 0;

				FOnSoftObjectLoaded Delegate;
				Delegate.BindUFunction(Receiver, FName("HandleMissingObject"));

				TSoftObjectPtr<UTexture2D> MissingRef(FSoftObjectPath("__MISSING_TEXTURE_PATH__"));
				MissingRef.LoadAsync(Delegate);
				return Receiver.MissingObjectCallbackCount == 1 && Receiver.bMissingObjectPayloadWasNull ? 1 : 0;
			}

			int AsyncClassLoadedPathInvokesCallback()
			{
				UCoverageSoftReferenceAsyncReceiver Receiver = Cast<UCoverageSoftReferenceAsyncReceiver>(
					NewObject(GetTransientPackage(), UCoverageSoftReferenceAsyncReceiver::StaticClass(), FName("CoverageSoftReferenceClassReceiver"), true));
				if (Receiver == nullptr)
					return 0;

				FOnSoftClassLoaded Delegate;
				Delegate.BindUFunction(Receiver, FName("HandleClassLoaded"));

				FSoftClassPath ClassPath("__ACTOR_CLASS_PATH__");
				UClass LoadedClass = ClassPath.TryLoadClass();
				if (LoadedClass == nullptr)
				{
					return 0;
				}
				TSoftClassPtr<AActor> ActorClassRef(FSoftObjectPath("__ACTOR_CLASS_PATH__"));
				ActorClassRef.LoadAsync(Delegate);
				return Receiver.ClassCallbackCount == 1 && Receiver.bClassPayloadWasActorClass ? 1 : 0;
			}
			)AS"));
		ScriptSource.ReplaceInline(TEXT("__DEFAULT_TEXTURE_PATH__"), DefaultTexturePath, ESearchCase::CaseSensitive);
		ScriptSource.ReplaceInline(TEXT("__MISSING_TEXTURE_PATH__"), MissingTexturePath, ESearchCase::CaseSensitive);
		ScriptSource.ReplaceInline(TEXT("__ACTOR_CLASS_PATH__"), *ActorClassPath.ReplaceCharWithEscapedChar(), ESearchCase::CaseSensitive);

		FAssetModule ModuleScope(*TestRunner, Engine, TEXT("ASCoverageAssetLoading_SoftReferenceAsyncBoundaries"), ScriptSource);
		ASSERT_THAT(IsTrue(ModuleScope.IsValid(), TEXT("soft-reference async boundary module should compile")));
		if (!ModuleScope.IsValid())
		{
			return;
		}

		asIScriptModule& ScriptModule = ModuleScope.GetModule();
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int AsyncObjectLoadedPathInvokesCallback()"),
			TEXT("TSoftObjectPtr.LoadAsync should synchronously invoke callback for an already loaded texture"), 1)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int AsyncObjectMissingPathReportsNull()"),
			TEXT("TSoftObjectPtr.LoadAsync should report null for a missing package path"), 1)));
		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, ScriptModule, TEXT("int AsyncClassLoadedPathInvokesCallback()"),
			TEXT("TSoftClassPtr.LoadAsync should synchronously invoke callback for an already loaded native class"), 1)));
	}

	TEST_METHOD(TopLevelPathAndNullParent)
	{

		FRuntimeLiteralFixture Engine(*TestRunner);

		const FString ScriptSource = NormalizeInlineASSource(TEXT(R"AS(
			int Entry()
			{
				FTopLevelAssetPath PathFromClass(AActor::StaticClass());
				if (!PathFromClass.IsValid())
				{
					return 10;
				}
				if (PathFromClass.IsNull())
				{
					return 20;
				}

				FString PathString = PathFromClass.ToString();
				if (PathString.IsEmpty())
				{
					return 30;
				}

				FTopLevelAssetPath PathFromString(PathString);
				if (!PathFromString.IsValid())
				{
					return 40;
				}
				if (!(PathFromString == PathFromClass))
				{
					return 50;
				}

				FTopLevelAssetPath AssignedPath;
				AssignedPath = PathString;
				if (!(AssignedPath == PathFromClass))
				{
					return 60;
				}

				TArray<FAssetData> Assets;
				if (!IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(UBlueprint::StaticClass()), Assets))
				{
					return 70;
				}

				for (int Index = 0; Index < Assets.Num(); ++Index)
				{
					if (Assets[Index].GetObjectPathString().IsEmpty())
					{
						return 80;
					}
					if (Assets[Index].GetSoftObjectPath().ToString().IsEmpty())
					{
						return 90;
					}
				}

				return Assets.Num() + 1;
			}

			void TriggerNullParent(TArray<UObject>& OutAssets)
			{
				UClass NullClass;
				IAssetRegistry::GetBlueprintCDOsByParentClass(NullClass, OutAssets);
			}
			)AS"));

		FAssetModule Mod(*TestRunner, Engine, TEXT("ASAssetRegistry_TopLevelPathAndNullParent"), ScriptSource);
		if (!TestRunner->TestTrue(TEXT("Original Registry checks compile"), Mod.IsValid())) return;
		auto& M = Mod.GetModule();

		// Compute native baseline
		TArray<FAssetData> NativeAssets;
		const bool bNativeQuerySucceeded = GetAssetRegistryChecked().GetAssetsByClass(FTopLevelAssetPath(UBlueprint::StaticClass()), NativeAssets);
		ASSERT_THAT(IsTrue(bNativeQuerySucceeded, TEXT("Native AssetRegistry GetAssetsByClass(UBlueprint) baseline should succeed")));

		// Validate Entry result matches native count
		FRegistryEntryInvoker EntryInvoker(*TestRunner, Engine, M, TEXT("int Entry()"));
		if (EntryInvoker.IsValid())
		{
			const int32 ScriptResult = EntryInvoker.CallAndReturn<int32>(INDEX_NONE);
			ASSERT_THAT(AreEqual(
				NativeAssets.Num() + 1,
				ScriptResult,
				TEXT("FTopLevelAssetPath round-trip and IAssetRegistry::GetAssetsByClass should preserve native UBlueprint asset count")));
		}

		// Negative path: null parent exception
		TArray<UObject*> NativeBlueprintCDOs;
		if (ExecuteRegistryFunctionExpectingException(
			*TestRunner,
			Engine,
			M,
			TEXT("void TriggerNullParent(TArray<UObject>& OutAssets)"),
			[this, &NativeBlueprintCDOs](asIScriptContext& Context)
			{
				return SetRegistryArgAddressChecked(*TestRunner, Context, 0, &NativeBlueprintCDOs, TEXT("TriggerNullParent"));
			},
			TEXT("TriggerNullParent"),
			TEXT("A null Class was passed to GetBlueprintCDOsByParentClass.")))
		{
			ASSERT_THAT(AreEqual(
				0,
				NativeBlueprintCDOs.Num(),
				TEXT("GetBlueprintCDOsByParentClass(null) should leave output array empty")));
		}
	}
};
}
#endif
