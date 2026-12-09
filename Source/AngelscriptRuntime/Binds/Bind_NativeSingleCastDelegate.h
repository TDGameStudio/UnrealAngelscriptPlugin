#pragma once
#include "AngelscriptBinds.h"
#include "Binds/Bind_Delegates.h"
#include "UObject/UnrealType.h"

// The owning binding supplies the exact native signature and source header.
namespace AngelscriptNativeSingleCastDelegateBinds
{
	template<typename Delegate>
	struct TEvent
	{
		static void Declare(FAngelscriptBinds& Binds, const TCHAR* Name, UDelegateFunction* NativeSignature, const TCHAR* NativeHeader)
		{
			static_assert(TIsDerivedFrom<Delegate, FScriptDelegate>::Value);
			check(NativeSignature);
			Binds.RegisterTypeForTarget(MakeShared<FScriptDelegateType>(Name, NativeSignature, FString(NativeHeader)));
			Binds.ValueClassForTarget<Delegate>(FString(Name), {});
		}
		static void Construct(Delegate* Self) { new(Self) Delegate(); }
		static void ConstructBound(Delegate* Self, asCScriptFunction* ScriptFunction, UObject* Object, const FName& Function)
		{
			new(Self) Delegate();
			UDelegateFunction* Signature = static_cast<UDelegateFunction*>(ScriptFunction->userData);
			FAngelscriptDelegateOperations::BindUFunction_Signature(Self, Object, Function, Signature);
		}
		static void CopyConstruct(Delegate* Self, const Delegate& Other) { new(Self) Delegate(Other); }
		static void Destruct(Delegate* Self) { Self->~Delegate(); }
		static Delegate& Assign(Delegate* Self, const Delegate& Other) { *Self = Other; return *Self; }
		static bool IsBound(const Delegate* Self) { return Self->IsBound(); }
		static void Clear(Delegate* Self) { Self->Clear(); }
		static void BindUFunction(Delegate* Self, asCScriptFunction* ScriptFunction, UObject* Object, const FName& Function)
		{
			UDelegateFunction* Signature = static_cast<UDelegateFunction*>(ScriptFunction->userData);
			FAngelscriptDelegateOperations::BindUFunction_Signature(Self, Object, Function, Signature);
		}
		static void Bind(FAngelscriptBinds& Binds, const TCHAR* Name)
		{
			const TSharedRef<FAngelscriptType>* RegisteredType = Binds.IsSharedDefinitions()
				? Binds.GetTargetBindState().HostTypeAdapters.Find(FString(Name))
				: Binds.GetTargetTypeDatabase().TypesByAngelscriptName.Find(FString(Name));
			check(RegisteredType != nullptr);
			UDelegateFunction* Signature = static_cast<UDelegateFunction*>((*RegisteredType)->GetData());
			check(Signature != nullptr);

			auto Event = Binds.ExistingClassForTarget(FString(Name));
			Event.Constructor("void f()", &Construct);
			Event.Constructor("void f(UObject Object,const FName& FunctionName)", &ConstructBound, Signature)
				.PassScriptFunctionAsFirstParam();
			Event.Constructor(FString::Printf(TEXT("void f(const %s& Other)"), Name), &CopyConstruct);
			Event.Destructor("void f()", &Destruct);
			Event.Method(FString::Printf(TEXT("%s& opAssign(const %s& Other)"), Name, Name), &Assign);
			Event.Method("bool IsBound() const", &IsBound);
			Event.Method("void Clear()", &Clear);
			Event.Method("void BindUFunction(UObject Object,const FName& FunctionName)", &BindUFunction, Signature)
				.PassScriptFunctionAsFirstParam();
		}
	};
}
