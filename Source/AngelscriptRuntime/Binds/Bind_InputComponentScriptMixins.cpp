#include "AngelscriptBinds.h"
#include "Core/FunctionCallers.h"

#include "FunctionLibraries/InputComponentScriptMixinLibrary.h"
#include "Binds/Bind_NativeSingleCastDelegate.h"

using FInputActionDelegateHost = AngelscriptNativeSingleCastDelegateBinds::TEvent<FInputActionHandlerDynamicSignature>;
using FInputAxisDelegateHost = AngelscriptNativeSingleCastDelegateBinds::TEvent<FInputAxisHandlerDynamicSignature>;
using FInputVectorAxisDelegateHost = AngelscriptNativeSingleCastDelegateBinds::TEvent<FInputVectorAxisHandlerDynamicSignature>;

static UDelegateFunction* InputMixinDelegateSignature(const TCHAR* FunctionName)
{
	UFunction* Function = UInputComponentScriptMixinLibrary::StaticClass()->FindFunctionByName(FunctionName);
	const auto* Delegate = FindFProperty<FDelegateProperty>(Function, TEXT("Delegate"));
	check(Delegate && Delegate->SignatureFunction);
	return CastChecked<UDelegateFunction>(Delegate->SignatureFunction);
}

AS_FORCE_LINK const FAngelscriptBind Bind_InputComponentHostDelegates(
	TEXT("InputComponentScriptMixins.HostDelegates"), EAngelscriptBindPhase::TypeDeclarations,
	[](FAngelscriptBinds& Binds)
	{
		if (!Binds.IsSharedDefinitions()) return;
		FInputActionDelegateHost::Declare(Binds, TEXT("FInputActionHandlerDynamicSignature"),
			InputMixinDelegateSignature(TEXT("BindAction")), TEXT("Components/InputComponent.h"));
		FInputAxisDelegateHost::Declare(Binds, TEXT("FInputAxisHandlerDynamicSignature"),
			InputMixinDelegateSignature(TEXT("BindAxis")), TEXT("Components/InputComponent.h"));
		FInputVectorAxisDelegateHost::Declare(Binds, TEXT("FInputVectorAxisHandlerDynamicSignature"),
			InputMixinDelegateSignature(TEXT("BindVectorAxis")), TEXT("Components/InputComponent.h"));
	});

/**
 * UPlayerInput generated-binding overrides.
 * +------------------------------------------------------------------------------------------+--------------------------------------------------------------------------------------------------------------------+
 * | AngelScript usage signature                                                              | Purpose / parameter notes                                                                                          |
 * +------------------------------------------------------------------------------------------+--------------------------------------------------------------------------------------------------------------------+
 * | void PlayerInput.AddActionMapping(const FInputActionKeyMapping& Mapping);                | Adds one action-key mapping. @param Mapping Action name, key, and modifier-key settings.                           |
 * +------------------------------------------------------------------------------------------+--------------------------------------------------------------------------------------------------------------------+
 * | void PlayerInput.AddAxisMapping(const FInputAxisKeyMapping& Mapping);                    | Adds one axis-key mapping. @param Mapping Axis name, key, and scale.                                               |
 * +------------------------------------------------------------------------------------------+--------------------------------------------------------------------------------------------------------------------+
 * | void PlayerInput.RemoveActionMapping(const FInputActionKeyMapping& Mapping);             | Removes the matching action-key mapping.                                                                           |
 * +------------------------------------------------------------------------------------------+--------------------------------------------------------------------------------------------------------------------+
 * | void PlayerInput.RemoveAxisMapping(const FInputAxisKeyMapping& Mapping);                 | Removes the matching axis-key mapping.                                                                             |
 * +------------------------------------------------------------------------------------------+--------------------------------------------------------------------------------------------------------------------+
 */

AS_FORCE_LINK const FAngelscriptBind Bind_InputComponentScriptMixins(
	TEXT("InputComponentScriptMixins.GeneratedOverrides"),
	EAngelscriptBindPhase::ExplicitBindings,
	[](FAngelscriptBinds& Binds)
	{
		if (Binds.IsSharedDefinitions())
		{
			FInputActionDelegateHost::Bind(Binds, TEXT("FInputActionHandlerDynamicSignature"));
			FInputAxisDelegateHost::Bind(Binds, TEXT("FInputAxisHandlerDynamicSignature"));
			FInputVectorAxisDelegateHost::Bind(Binds, TEXT("FInputVectorAxisHandlerDynamicSignature"));
			auto Input = Binds.ExistingClassForTarget("UInputComponent");
			Input.Method("void BindAction(const FName& ActionName, EInputEvent KeyEvent, const FInputActionHandlerDynamicSignature& Delegate)",
				&UInputComponentScriptMixinLibrary::BindAction);
			Input.Method("void BindKey(const FKey& Key, EInputEvent KeyEvent, const FInputActionHandlerDynamicSignature& Delegate, bool bConsumeInput = true)",
				&UInputComponentScriptMixinLibrary::BindKey);
			Input.Method("void BindChord(const FInputChord& Chord, EInputEvent KeyEvent, const FInputActionHandlerDynamicSignature& Delegate)",
				&UInputComponentScriptMixinLibrary::BindChord);
			Input.Method("void BindAxis(const FName& AxisName, const FInputAxisHandlerDynamicSignature& Delegate)",
				&UInputComponentScriptMixinLibrary::BindAxis);
			Input.Method("void BindAxisKey(const FName& AxisKey, const FInputAxisHandlerDynamicSignature& Delegate)",
				&UInputComponentScriptMixinLibrary::BindAxisKey);
			Input.Method("void BindVectorAxis(const FKey& AxisKey, const FInputVectorAxisHandlerDynamicSignature& Delegate)",
				&UInputComponentScriptMixinLibrary::BindVectorAxis);
#if !WITH_UHT_ENGINE_BINDING
			Input.Method("int32 GetNumActionBindings() const", METHOD_TRIVIAL(UInputComponent, GetNumActionBindings));
			Input.Method("void ClearActionBindings()", METHOD_TRIVIAL(UInputComponent, ClearActionBindings));
			Input.Method("void ClearAxisBindings()", METHOD_TRIVIAL(UInputComponent, ClearAxisBindings));
			Input.Method("void RemoveActionBinding(int32 BindingIndex)", METHODPR_TRIVIAL(void, UInputComponent, RemoveActionBinding, (const int32)));
#endif
			Input.Method("void RemoveAxisBinding(const FName AxisName)", METHOD_TRIVIAL(UInputComponent, RemoveAxisBinding));
#if !WITH_UHT_ENGINE_BINDING
			Input.Method("void ClearBindingsForObject(UObject Object)", METHOD_TRIVIAL(UInputComponent, ClearBindingsForObject));
#endif
			auto Player = Binds.ExistingClassForTarget("UPlayerInput");
#if !WITH_UHT_ENGINE_BINDING
			Player.Method("void AddActionMapping(const FInputActionKeyMapping& Mapping)", &UPlayerInputScriptMixinLibrary::AddActionMapping);
			Player.Method("void AddAxisMapping(const FInputAxisKeyMapping& Mapping)", &UPlayerInputScriptMixinLibrary::AddAxisMapping);
			Player.Method("void RemoveActionMapping(const FInputActionKeyMapping& Mapping)", &UPlayerInputScriptMixinLibrary::RemoveActionMapping);
			Player.Method("void RemoveAxisMapping(const FInputAxisKeyMapping& Mapping)", &UPlayerInputScriptMixinLibrary::RemoveAxisMapping);
#endif
			Player.Method("void ForceRebuildingKeyMaps(bool bRestoreDefaults = false)", &UPlayerInputScriptMixinLibrary::ForceRebuildingKeyMaps);
			Player.Method("void InvertAxis(const FName AxisName)", &UPlayerInputScriptMixinLibrary::InvertAxis);
#if !WITH_UHT_ENGINE_BINDING
			Player.Method("void SetMouseSensitivity(float32 Sensitivity)", &UPlayerInputScriptMixinLibrary::SetMouseSensitivity);
			Player.Method("float32 GetMouseSensitivityX()", &UPlayerInputScriptMixinLibrary::GetMouseSensitivityX);
			Player.Method("float32 GetMouseSensitivityY()", &UPlayerInputScriptMixinLibrary::GetMouseSensitivityY);
#endif
			auto Controller = Binds.ExistingClassForTarget("APlayerController");
#if !WITH_UHT_ENGINE_BINDING
			Controller.Method("void PushInputComponent(UInputComponent Component)", &UPlayerControllerInputScriptMixinLibrary::PushInputComponent);
			Controller.Method("void PopInputComponent(UInputComponent Component)", &UPlayerControllerInputScriptMixinLibrary::PopInputComponent);
#endif
			Controller.Method("UPlayerInput GetPlayerInput()", &UPlayerControllerInputScriptMixinLibrary::GetPlayerInput);
			Controller.Method("void GetInputTouchState(ETouchIndex FingerIndex, float32& LocationX, float32& LocationY, bool& bIsCurrentlyPressed) const",
				METHODPR_TRIVIAL(void, APlayerController, GetInputTouchState, (ETouchIndex::Type, float&, float&, bool&) const));
			Controller.Method("void GetInputTouchState(ETouchIndex FingerIndex, float64& LocationX, float64& LocationY, bool& bIsCurrentlyPressed) const",
				METHODPR_TRIVIAL(void, APlayerController, GetInputTouchState, (ETouchIndex::Type, double&, double&, bool&) const));
			return;
		}
		// Detached reflection recording already captures these UFUNCTION wrappers and
		// their generated/reflective dispatch. The legacy function-map overrides are
		// meaningful only for direct Engine registration.
		if (Binds.IsRecording())
		{
			return;
		}

		// UHT marks these wrappers overloaded-unresolved. Install the exact signatures
		// in the selected engine before GeneratedBindings falls back to reflection.
		Binds.RegisterFunctionBindingForTarget(
			UPlayerInputScriptMixinLibrary::StaticClass(),
			"AddActionMapping",
			{ERASE_FUNCTION_PTR(UPlayerInputScriptMixinLibrary::AddActionMapping, (UPlayerInput*, const FInputActionKeyMapping&), ERASE_ARGUMENT_PACK(void))});
		Binds.RegisterFunctionBindingForTarget(
			UPlayerInputScriptMixinLibrary::StaticClass(),
			"AddAxisMapping",
			{ERASE_FUNCTION_PTR(UPlayerInputScriptMixinLibrary::AddAxisMapping, (UPlayerInput*, const FInputAxisKeyMapping&), ERASE_ARGUMENT_PACK(void))});
		Binds.RegisterFunctionBindingForTarget(
			UPlayerInputScriptMixinLibrary::StaticClass(),
			"RemoveActionMapping",
			{ERASE_FUNCTION_PTR(UPlayerInputScriptMixinLibrary::RemoveActionMapping, (UPlayerInput*, const FInputActionKeyMapping&), ERASE_ARGUMENT_PACK(void))});
		Binds.RegisterFunctionBindingForTarget(
			UPlayerInputScriptMixinLibrary::StaticClass(),
			"RemoveAxisMapping",
			{ERASE_FUNCTION_PTR(UPlayerInputScriptMixinLibrary::RemoveAxisMapping, (UPlayerInput*, const FInputAxisKeyMapping&), ERASE_ARGUMENT_PACK(void))});
	});

AS_FORCE_LINK const FAngelscriptBind Bind_InputComponentHostArrays(
	TEXT("InputComponentScriptMixins.HostArrays"), EAngelscriptBindPhase::PostReflectionBindings,
	[](FAngelscriptBinds& Binds)
	{
		if (!Binds.IsSharedDefinitions()) return;
		// Native array specialization requires the reflected elements' copy behavior.
		auto Player = Binds.ExistingClassForTarget("UPlayerInput");
		Player.Method("const TArray<FInputActionKeyMapping>& GetKeysForAction(const FName ActionName)", &UPlayerInputScriptMixinLibrary::GetKeysForAction);
		Player.Method("const TArray<FInputAxisKeyMapping>& GetKeysForAxis(const FName AxisName)", &UPlayerInputScriptMixinLibrary::GetKeysForAxis);
	});

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_InputComponentScriptMixins() { return 1; } }
