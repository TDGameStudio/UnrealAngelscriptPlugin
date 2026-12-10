#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Components/SceneComponent.h"
#include "UObject/StrongObjectPtr.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeMeshComponentBindingsCoverageTests_MeshComponentBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    class FScopedAngelscriptModule
    {
        FRuntimeLiteralFixture Runtime;
        asIScriptModule* Module = nullptr;
    public:
        FScopedAngelscriptModule(FAutomationTestBase& Test, const TCHAR* Name, const FString& Source) : Runtime(Test)
        {
            FCompileObservation Observation;
            const bool Ready = Runtime.Compile(FName(Name), FString(Name)+TEXT(".as"), Source, Observation);
            if (!Test.TestTrue(TEXT("Original input module should compile"), Ready)) return;
            Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name));
            Test.TestNotNull(TEXT("Find the published original input module"), Module);
        }
        bool IsValid() const { return Module != nullptr; }
        asIScriptModule& GetModule() const { check(Module); return *Module; }
    };

    static bool ExecuteAndExpectInt(FAutomationTestBase& Test, asIScriptModule& Module,
        const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    {
        Test.AddInfo(Label);
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<int32>(INDEX_NONE), Expected);
    }
    static bool ExpectGlobalInt(FAutomationTestBase& Test, asIScriptModule& Module,
        const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    { return ExecuteAndExpectInt(Test, Module, Declaration, Label, Expected); }

    class FASGlobalFunctionInvoker
    {
        FAutomationTestBase& Test;FAngelscriptEngine* Owner=nullptr;asIScriptContext* Context=nullptr;bool Ready=false;asUINT Argument=0;
    public:
        FASGlobalFunctionInvoker(FAutomationTestBase& InTest,asIScriptModule& Module,const TCHAR* Declaration):Test(InTest)
        {
            if(!Test.TestEqual(TEXT("Exact original projectile declaration"),FString(Declaration),FString(TEXT("int Projectile_HomingTargetRoundTrip(UProjectileMovementComponent, USceneComponent)"))))return;
            asIScriptFunction* Found=nullptr;
            for(asUINT Index=0;Index<Module.GetFunctionCount();++Index)
            {
                auto* Function=Module.GetFunctionByIndex(Index);
                if(!Function || Function->GetObjectType() || *Function->GetNamespace() || FCStringAnsi::Strcmp(Function->GetName(),"Projectile_HomingTargetRoundTrip")!=0)continue;
                if(!Test.TestNull(TEXT("Original projectile function unique identity"),Found))return;Found=Function;
            }
            if(!Test.TestNotNull(TEXT("Original projectile function published"),Found) || !Test.TestEqual(TEXT("Original projectile int result"),Found->GetReturnTypeId(),int32(asTYPEID_INT32)) || !Test.TestEqual(TEXT("Original projectile object argument count"),Found->GetParamCount(),asUINT(2)))return;
            const ANSICHAR* Names[]={"UProjectileMovementComponent","USceneComponent"};
            for(asUINT Index=0;Index<2;++Index)
            {
                int32 TypeId=0;asDWORD Flags=0;if(!Test.TestTrue(TEXT("Original projectile object parameter metadata"),Found->GetParam(Index,&TypeId,&Flags)>=0))return;
                const auto* Type=Module.GetEngine()->GetTypeInfoById(TypeId);
                if(!Test.TestNotNull(TEXT("Original native projectile parameter type"),Type) || !Test.TestTrue(TEXT("Exact native projectile/scene type"),FCStringAnsi::Strcmp(Type->GetName(),Names[Index])==0) || !Test.TestTrue(TEXT("Original object arguments are values"),(Flags&asTM_INOUTREF)==0))return;
            }
            Owner=FAngelscriptEngine::TryGetByScriptEngine(Module.GetEngine());if(!Test.TestNotNull(TEXT("Actual new Runtime owns projectile module"),Owner))return;
            FAngelscriptEngineScope Scope(*Owner);Context=Module.GetEngine()->CreateContext();Ready=Test.TestNotNull(TEXT("Original projectile VM context"),Context) && Test.TestEqual(TEXT("Prepare original projectile function"),Context->Prepare(Found),int32(asSUCCESS));
        }
        ~FASGlobalFunctionInvoker(){if(Context){FAngelscriptEngineScope Scope(*Owner);Context->Release();}}
        bool IsValid()const{return Ready;}
        FASGlobalFunctionInvoker& AddArgObject(UObject* Object)
        {if(Ready){FAngelscriptEngineScope Scope(*Owner);Ready=Test.TestEqual(TEXT("Bind original native projectile object"),Context->SetArgObject(Argument++,Object),int32(asSUCCESS));}return *this;}
        template<typename T>T CallAndReturn(T Default)
        {
            if(!Ready || !Test.TestEqual(TEXT("Both original native objects supplied"),Argument,asUINT(2)))return Default;
            FAngelscriptEngineScope Scope(*Owner);if(!Test.TestEqual(TEXT("Execute original projectile object round-trip"),Context->Execute(),int32(asEXECUTION_FINISHED)))return Default;
            return T(int32(Context->GetReturnDWord()));
        }
    };

public:
	void ProjectileMovement()
	{
		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASMeshComponent_Projectile"), TEXT(R"AS(
			int Projectile_HomingTargetRoundTrip(UProjectileMovementComponent Comp, USceneComponent Target)
			{
				if (Comp == nullptr)
				{
					return 0;
				}
				if (Target == nullptr)
				{
					return 0;
				}
				Comp.SetHomingTargetComponent(Target);
				const USceneComponent Current = Comp.GetHomingTargetComponent();
				return (Current == Target) ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid())
		{
			return;
		}

		UProjectileMovementComponent* Movement = NewObject<UProjectileMovementComponent>();
		USceneComponent* Target = NewObject<USceneComponent>();
		TStrongObjectPtr<UProjectileMovementComponent> MovementRoot(Movement);
		TStrongObjectPtr<USceneComponent> TargetRoot(Target);
		ASSERT_THAT(IsNotNull(Movement, TEXT("Projectile movement component should be constructible from C++ in headless automation")));
		ASSERT_THAT(IsNotNull(Target, TEXT("Scene component target should be constructible from C++ in headless automation")));

		FASGlobalFunctionInvoker Invoker(
			*TestRunner,
			Mod.GetModule(),
			TEXT("int Projectile_HomingTargetRoundTrip(UProjectileMovementComponent, USceneComponent)"));
		if (!Invoker.IsValid())
		{
			return;
		}
		Invoker.AddArgObject(Movement).AddArgObject(Target);
		ASSERT_THAT(AreEqual(
			1,
			Invoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("UProjectileMovementComponent homing target binding should round-trip a C++-constructed component")));
	}

	void SkeletalMeshTypeCheck()
	{
		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASMeshComponent_Skeletal"), TEXT(R"AS(
			int Skeletal_TypeExists()
			{
				USkeletalMeshComponent Comp;
				return 1;
			}
		)AS"));
		if (!Mod.IsValid())
		{
			ASSERT_THAT(IsTrue(false, TEXT("USkeletalMeshComponent type binding module should compile")));
			return;
		}
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, Mod.GetModule(), TEXT("int Skeletal_TypeExists()"), TEXT("USkeletalMeshComponent compiles"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}

	void SkeletalMeshAssetAccessorsCompile()
	{
		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASMeshComponent_SkeletalAssetAccessors"), TEXT(R"AS(
			void Skeletal_SetAndGetAsset(USkeletalMeshComponent Comp, USkeletalMesh Mesh)
			{
				Comp.SetSkeletalMeshAsset(Mesh);
				USkeletalMesh CurrentMesh = Comp.GetSkeletalMeshAsset();
			}

			int Skeletal_SetAndGetAssetEntry()
			{
				return 1;
			}
		)AS"));
		if (!Mod.IsValid())
		{
			ASSERT_THAT(IsTrue(false, TEXT("USkeletalMeshComponent asset accessor binding module should compile")));
			return;
		}
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, Mod.GetModule(), TEXT("int Skeletal_SetAndGetAssetEntry()"), TEXT("USkeletalMeshComponent asset accessors compile"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.MeshComponentBindingsCoverage.ProjectileMovement", "[Bindings][MeshComponentBindingsCoverage]")
{
	FBindFixture_RuntimeMeshComponentBindingsCoverageTests_MeshComponentBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ProjectileMovement();
}
TEST_CASE("AngelscriptBind.Bindings.MeshComponentBindingsCoverage.SkeletalMeshTypeCheck", "[Bindings][MeshComponentBindingsCoverage]")
{
	FBindFixture_RuntimeMeshComponentBindingsCoverageTests_MeshComponentBindingsCoverage_0 FixtureInstance;
	FixtureInstance.SkeletalMeshTypeCheck();
}
TEST_CASE("AngelscriptBind.Bindings.MeshComponentBindingsCoverage.SkeletalMeshAssetAccessorsCompile", "[Bindings][MeshComponentBindingsCoverage]")
{
	FBindFixture_RuntimeMeshComponentBindingsCoverageTests_MeshComponentBindingsCoverage_0 FixtureInstance;
	FixtureInstance.SkeletalMeshAssetAccessorsCompile();
}

#endif
