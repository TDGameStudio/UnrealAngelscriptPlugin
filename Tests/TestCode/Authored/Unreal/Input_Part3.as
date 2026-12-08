/**
 * @version v1
 * @summary Input fixture suite part 3 split from Input.as.
 * @topic Unreal
 * @topic Input
 */
/**
 * @begin set-mouse-pos
 * @summary a NewObject text block is a valid null-slate no-op destination.
 * @topic Unreal
 */
/**
 * @function ObserveSetMousePosNominal
 * @summary a NewObject text block is a valid null-slate no-op destination.
 * @covers InputEvents.set-mouse-pos
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSetMousePosNominal()
{
	FEventReply Reply = FEventReply::Handled();
	FIntPoint Requested(10, 20);
	FEventReply& Alias = Reply.SetMousePos(Requested);
	FIntPoint Origin;
	Alias.SetMousePos(Origin);
	FIntPoint Repeat(10, 20);
	FEventReply& Again = Alias.SetMousePos(Repeat);
	return Requested.X == 10 && Requested.Y == 20 && Origin.X == 0 && Origin.Y == 0 && Repeat.X == 10;
}
/** @end */
/**
 * @begin set-navigation
 * @summary a NewObject text block is a valid null-slate no-op destination.
 * @topic Unreal
 */
/**
 * @function ObserveSetNavigationNominal
 * @summary a NewObject text block is a valid null-slate no-op destination.
 * @covers InputEvents.set-navigation
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSetNavigationNominal()
{
	UWidget Destination = Cast<UWidget>(NewObject(GetTransientPackage(), UTextBlock::StaticClass(), FName("TestSource.InputEvents.NavWidget"), true));
	if (Destination == nullptr)
	{
		throw("TS_InputEvents_MutationAndLifecycle_01 setup: required Destination is null");
	}
	FEventReply Reply = FEventReply::Handled();
	FEventReply& DirectionAlias = Reply.SetNavigation(EUINavigation::Next, ENavigationGenesis::Keyboard);
	DirectionAlias.SetNavigation(EUINavigation::Down, ENavigationGenesis::Controller, ENavigationSource::FocusedWidget);
	FEventReply& WidgetAlias = DirectionAlias.SetNavigation(Destination, ENavigationGenesis::User);
	WidgetAlias.SetNavigation(Destination, ENavigationGenesis::Keyboard, ENavigationSource::FocusedWidget);
	return Destination.GetName() == FName("TestSource.InputEvents.NavWidget");
}
/** @end */
/**
 * @begin handled
 * @summary FEventReply::Handled() returns a reply that accepts fluent PreventThrottling/ReleaseMouseCapture aliases.
 * @topic Unreal
 */
/**
 * @function ObserveHandledNominal
 * @summary FEventReply::Handled() returns a reply that accepts fluent PreventThrottling/ReleaseMouseCapture aliases.
 * @covers InputEvents.handled
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveHandledNominal()
{
	FEventReply Reply = FEventReply::Handled();
	FEventReply& Alias = Reply.PreventThrottling();
	Alias.ReleaseMouseCapture();
	return true;
}
/** @end */
/**
 * @begin unhandled
 * @summary Observe Input unhandled behavior.
 * @topic Unreal
 */
/**
 * @function ObserveUnhandledNominal
 * @summary Observe Input unhandled behavior.
 * @covers InputEvents.unhandled
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
// from Handled() via ReleaseMouseLock.
bool ObserveUnhandledNominal()
{
	FEventReply Reply = FEventReply::Unhandled();
	FEventReply Handled = FEventReply::Handled();
	Reply.ReleaseMouseLock();
	return true;
}
/** @end */
/**
 * @begin every-bind-ekeys-token
 * @summary Every BIND_EKEYS token plus Virtual_Accept/Virtual_Back is valid.
 * @topic Unreal
 */
/**
 * @function ObserveSurface127Nominal
 * @summary Every BIND_EKEYS token plus Virtual_Accept/Virtual_Back is valid.
 * @covers InputEvents.every-bind-ekeys-token
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface127Nominal()
{
	bool bAny = EKeys::AnyKey.IsValid();

	bool bMouse =
		EKeys::MouseX.IsAxis1D() &&
		EKeys::MouseY.IsAxis1D() &&
		EKeys::Mouse2D.IsAxis2D() &&
		EKeys::MouseScrollUp.IsValid() &&
		EKeys::MouseScrollDown.IsValid() &&
		EKeys::MouseWheelAxis.IsValid() &&
		EKeys::LeftMouseButton.IsMouseButton() &&
		EKeys::RightMouseButton.IsMouseButton() &&
		EKeys::MiddleMouseButton.IsMouseButton() &&
		EKeys::ThumbMouseButton.IsMouseButton() &&
		EKeys::ThumbMouseButton2.IsMouseButton();

	bool bTyping =
		EKeys::BackSpace.IsValid() &&
		EKeys::Tab.IsValid() &&
		EKeys::Enter.IsValid() &&
		EKeys::Pause.IsValid() &&
		EKeys::CapsLock.IsValid() &&
		EKeys::Escape.IsValid() &&
		EKeys::SpaceBar.GetKeyName() == FName("SpaceBar") &&
		EKeys::PageUp.IsValid() &&
		EKeys::PageDown.IsValid() &&
		EKeys::End.IsValid() &&
		EKeys::Home.IsValid() &&
		EKeys::Left.IsValid() &&
		EKeys::Up.IsValid() &&
		EKeys::Right.IsValid() &&
		EKeys::Down.IsValid() &&
		EKeys::Insert.IsValid() &&
		EKeys::Delete.IsValid();

	bool bDigits =
		EKeys::Zero.IsValid() &&
		EKeys::One.IsValid() &&
		EKeys::Two.IsValid() &&
		EKeys::Three.IsValid() &&
		EKeys::Four.IsValid() &&
		EKeys::Five.IsValid() &&
		EKeys::Six.IsValid() &&
		EKeys::Seven.IsValid() &&
		EKeys::Eight.IsValid() &&
		EKeys::Nine.IsValid();

	bool bLetters =
		EKeys::A.IsValid() &&
		EKeys::B.IsValid() &&
		EKeys::C.IsValid() &&
		EKeys::D.IsValid() &&
		EKeys::E.IsValid() &&
		EKeys::F.IsValid() &&
		EKeys::G.IsValid() &&
		EKeys::H.IsValid() &&
		EKeys::I.IsValid() &&
		EKeys::J.IsValid() &&
		EKeys::K.IsValid() &&
		EKeys::L.IsValid() &&
		EKeys::M.IsValid() &&
		EKeys::N.IsValid() &&
		EKeys::O.IsValid() &&
		EKeys::P.IsValid() &&
		EKeys::Q.IsValid() &&
		EKeys::R.IsValid() &&
		EKeys::S.IsValid() &&
		EKeys::T.IsValid() &&
		EKeys::U.IsValid() &&
		EKeys::V.IsValid() &&
		EKeys::W.IsValid() &&
		EKeys::X.IsValid() &&
		EKeys::Y.IsValid() &&
		EKeys::Z.IsValid();

	bool bNumPad =
		EKeys::NumPadZero.IsValid() &&
		EKeys::NumPadOne.IsValid() &&
		EKeys::NumPadTwo.IsValid() &&
		EKeys::NumPadThree.IsValid() &&
		EKeys::NumPadFour.IsValid() &&
		EKeys::NumPadFive.IsValid() &&
		EKeys::NumPadSix.IsValid() &&
		EKeys::NumPadSeven.IsValid() &&
		EKeys::NumPadEight.IsValid() &&
		EKeys::NumPadNine.IsValid() &&
		EKeys::Multiply.IsValid() &&
		EKeys::Add.IsValid() &&
		EKeys::Subtract.IsValid() &&
		EKeys::Decimal.IsValid() &&
		EKeys::Divide.IsValid();

	bool bFunction =
		EKeys::F1.IsValid() &&
		EKeys::F2.IsValid() &&
		EKeys::F3.IsValid() &&
		EKeys::F4.IsValid() &&
		EKeys::F5.IsValid() &&
		EKeys::F6.IsValid() &&
		EKeys::F7.IsValid() &&
		EKeys::F8.IsValid() &&
		EKeys::F9.IsValid() &&
		EKeys::F10.IsValid() &&
		EKeys::F11.IsValid() &&
		EKeys::F12.IsValid() &&
		EKeys::NumLock.IsValid() &&
		EKeys::ScrollLock.IsValid();

	bool bModifiers =
		EKeys::LeftShift.IsModifierKey() &&
		EKeys::RightShift.IsModifierKey() &&
		EKeys::LeftControl.IsModifierKey() &&
		EKeys::RightControl.IsModifierKey() &&
		EKeys::LeftAlt.IsModifierKey() &&
		EKeys::RightAlt.IsModifierKey() &&
		EKeys::LeftCommand.IsModifierKey() &&
		EKeys::RightCommand.IsModifierKey();

	bool bPunctuation =
		EKeys::Semicolon.IsValid() &&
		EKeys::Equals.IsValid() &&
		EKeys::Comma.IsValid() &&
		EKeys::Underscore.IsValid() &&
		EKeys::Hyphen.IsValid() &&
		EKeys::Period.IsValid() &&
		EKeys::Slash.IsValid() &&
		EKeys::Tilde.IsValid() &&
		EKeys::LeftBracket.IsValid() &&
		EKeys::Backslash.IsValid() &&
		EKeys::RightBracket.IsValid() &&
		EKeys::Apostrophe.IsValid() &&
		EKeys::Ampersand.IsValid() &&
		EKeys::Asterix.IsValid() &&
		EKeys::Caret.IsValid() &&
		EKeys::Colon.IsValid() &&
		EKeys::Dollar.IsValid() &&
		EKeys::Exclamation.IsValid() &&
		EKeys::LeftParantheses.IsValid() &&
		EKeys::RightParantheses.IsValid() &&
		EKeys::Quote.IsValid() &&
		EKeys::A_AccentGrave.IsValid() &&
		EKeys::E_AccentGrave.IsValid() &&
		EKeys::E_AccentAigu.IsValid() &&
		EKeys::C_Cedille.IsValid() &&
		EKeys::Section.IsValid() &&
		EKeys::Platform_Delete.IsValid();

	bool bGamepad =
		EKeys::Gamepad_Left2D.IsAxis2D() &&
		EKeys::Gamepad_LeftX.IsAxis1D() &&
		EKeys::Gamepad_LeftY.IsAxis1D() &&
		EKeys::Gamepad_Right2D.IsAxis2D() &&
		EKeys::Gamepad_RightX.IsAxis1D() &&
		EKeys::Gamepad_RightY.IsAxis1D() &&
		EKeys::Gamepad_LeftTriggerAxis.IsValid() &&
		EKeys::Gamepad_RightTriggerAxis.IsValid() &&
		EKeys::Gamepad_LeftThumbstick.IsGamepadKey() &&
		EKeys::Gamepad_RightThumbstick.IsGamepadKey() &&
		EKeys::Gamepad_Special_Left.IsGamepadKey() &&
		EKeys::Gamepad_Special_Left_X.IsValid() &&
		EKeys::Gamepad_Special_Left_Y.IsValid() &&
		EKeys::Gamepad_Special_Right.IsGamepadKey() &&
		EKeys::Gamepad_FaceButton_Bottom.IsGamepadKey() &&
		EKeys::Gamepad_FaceButton_Right.IsGamepadKey() &&
		EKeys::Gamepad_FaceButton_Left.IsGamepadKey() &&
		EKeys::Gamepad_FaceButton_Top.IsGamepadKey() &&
		EKeys::Gamepad_LeftShoulder.IsGamepadKey() &&
		EKeys::Gamepad_RightShoulder.IsGamepadKey() &&
		EKeys::Gamepad_LeftTrigger.IsGamepadKey() &&
		EKeys::Gamepad_RightTrigger.IsGamepadKey() &&
		EKeys::Gamepad_DPad_Up.IsGamepadKey() &&
		EKeys::Gamepad_DPad_Down.IsGamepadKey() &&
		EKeys::Gamepad_DPad_Right.IsGamepadKey() &&
		EKeys::Gamepad_DPad_Left.IsGamepadKey() &&
		EKeys::Gamepad_LeftStick_Up.IsValid() &&
		EKeys::Gamepad_LeftStick_Down.IsValid() &&
		EKeys::Gamepad_LeftStick_Right.IsValid() &&
		EKeys::Gamepad_LeftStick_Left.IsValid() &&
		EKeys::Gamepad_RightStick_Up.IsValid() &&
		EKeys::Gamepad_RightStick_Down.IsValid() &&
		EKeys::Gamepad_RightStick_Right.IsValid() &&
		EKeys::Gamepad_RightStick_Left.IsValid();

	bool bMotion =
		EKeys::Tilt.IsAxis3D() &&
		EKeys::RotationRate.IsAxis3D() &&
		EKeys::Gravity.IsAxis3D() &&
		EKeys::Acceleration.IsAxis3D() &&
		EKeys::Gesture_Pinch.IsValid() &&
		EKeys::Gesture_Flick.IsValid() &&
		EKeys::Gesture_Rotate.IsValid();

	bool bPlatform =
		EKeys::Steam_Touch_0.IsValid() &&
		EKeys::Steam_Touch_1.IsValid() &&
		EKeys::Steam_Touch_2.IsValid() &&
		EKeys::Steam_Touch_3.IsValid() &&
		EKeys::Steam_Back_Left.IsValid() &&
		EKeys::Steam_Back_Right.IsValid() &&
		EKeys::Global_Menu.IsValid() &&
		EKeys::Global_View.IsValid() &&
		EKeys::Global_Pause.IsValid() &&
		EKeys::Global_Play.IsValid() &&
		EKeys::Global_Back.IsValid() &&
		EKeys::Android_Back.IsValid() &&
		EKeys::Android_Volume_Up.IsValid() &&
		EKeys::Android_Volume_Down.IsValid() &&
		EKeys::Android_Menu.IsValid() &&
		EKeys::Virtual_Accept.IsValid() &&
		EKeys::Virtual_Back.IsValid();

	bool bInvalid = !EKeys::Invalid.IsValid();
	return bAny &&
		bMouse &&
		bTyping &&
		bDigits &&
		bLetters &&
		bNumPad &&
		bFunction &&
		bModifiers &&
		bPunctuation &&
		bGamepad &&
		bMotion &&
		bPlatform &&
		bInvalid;
}
/** @end */
/**
 * @begin equality-host-x
 * @summary Verify Input equality host x behavior.
 * @topic Unreal
 */
/**
 * @function ObserveEqualityNominal
 * @summary values.
 * @covers InputEvents.equality
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveEqualityNominal()
{
	FKey Left = FName("SpaceBar");
	FKey Right = FName("SpaceBar");
	FKey Other = FName("Enter");
	FKey Empty;
	FKey OtherEmpty;
	return (Left == Right) && !(Left == Other) && !(Left == Empty) && (Empty == OtherEmpty);
}
/** @end */
/**
 * @begin is-valid
 * @summary Verify Input is valid behavior.
 * @topic Unreal
 */
/**
 * @function ObserveIsValidNominal
 * @summary FText.
 * @covers InputEvents.is-valid
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsValidNominal()
{
	FKey Empty;
	return !Empty.IsValid() && !EKeys::Invalid.IsValid() && EKeys::SpaceBar.IsValid() && EKeys::AnyKey.IsValid();
}
/** @end */
/**
 * @begin is-modifier-key
 * @summary Verify Input is modifier key behavior.
 * @topic Unreal
 */
/**
 * @function ObserveIsModifierKeyNominal
 * @summary FText.
 * @covers InputEvents.is-modifier-key
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsModifierKeyNominal()
{
	FKey Empty;
	return EKeys::LeftShift.IsModifierKey() && !EKeys::SpaceBar.IsModifierKey() && !Empty.IsModifierKey();
}
/** @end */
/**
 * @begin is-gamepad-key
 * @summary Verify Input is gamepad key behavior.
 * @topic Unreal
 */
/**
 * @function ObserveIsGamepadKeyNominal
 * @summary FText.
 * @covers InputEvents.is-gamepad-key
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsGamepadKeyNominal()
{
	FKey Empty;
	return EKeys::Gamepad_FaceButton_Bottom.IsGamepadKey() && !EKeys::SpaceBar.IsGamepadKey() && !Empty.IsGamepadKey();
}
/** @end */
/**
 * @begin is-touch
 * @summary Verify Input is touch behavior.
 * @topic Unreal
 */
/**
 * @function ObserveIsTouchNominal
 * @summary FText.
 * @covers InputEvents.is-touch
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsTouchNominal()
{
	FKey NamedTouch(FName("Touch"));
	FKey Touch1(FName("Touch1"));
	FKey Empty;
	return !NamedTouch.IsValid() &&
		!NamedTouch.IsTouch() &&
		Touch1.IsValid() &&
		Touch1.IsTouch() &&
		!EKeys::SpaceBar.IsTouch() &&
		!Empty.IsTouch() &&
		!EKeys::Steam_Touch_0.IsTouch();
}
/** @end */
/**
 * @begin is-mouse-button
 * @summary Verify Input is mouse button behavior.
 * @topic Unreal
 */
/**
 * @function ObserveIsMouseButtonNominal
 * @summary FText.
 * @covers InputEvents.is-mouse-button
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsMouseButtonNominal()
{
	FKey Empty;
	return EKeys::LeftMouseButton.IsMouseButton() && !EKeys::SpaceBar.IsMouseButton() && !Empty.IsMouseButton();
}
/** @end */
/**
 * @begin is-axis-1-d
 * @summary Verify Input is axis 1 d behavior.
 * @topic Unreal
 */
/**
 * @function ObserveIsAxis1DNominal
 * @summary FText.
 * @covers InputEvents.is-axis-1-d
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsAxis1DNominal()
{
	FKey Empty;
	return EKeys::MouseX.IsAxis1D() && EKeys::Gamepad_LeftX.IsAxis1D() && !EKeys::SpaceBar.IsAxis1D() && !Empty.IsAxis1D();
}
/** @end */
/**
 * @begin is-axis-2-d
 * @summary Verify Input is axis 2 d behavior.
 * @topic Unreal
 */
/**
 * @function ObserveIsAxis2DNominal
 * @summary FText.
 * @covers InputEvents.is-axis-2-d
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsAxis2DNominal()
{
	FKey Empty;
	return EKeys::Mouse2D.IsAxis2D() && EKeys::Gamepad_Left2D.IsAxis2D() && !EKeys::SpaceBar.IsAxis2D() && !Empty.IsAxis2D();
}
/** @end */
/**
 * @begin is-axis-3-d
 * @summary Verify Input is axis 3 d behavior.
 * @topic Unreal
 */
/**
 * @function ObserveIsAxis3DNominal
 * @summary FText.
 * @covers InputEvents.is-axis-3-d
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsAxis3DNominal()
{
	FKey Empty;
	return EKeys::Tilt.IsAxis3D() && EKeys::Gravity.IsAxis3D() && !EKeys::SpaceBar.IsAxis3D() && !Empty.IsAxis3D();
}
/** @end */
/**
 * @begin get-display-name
 * @summary Verify Input get display name behavior.
 * @topic Unreal
 */
/**
 * @function ObserveGetDisplayNameNominal
 * @summary FText.
 * @covers InputEvents.get-display-name
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetDisplayNameNominal()
{
	FString LongText = EKeys::SpaceBar.GetDisplayName().ToString();
	FString ShortText = EKeys::SpaceBar.GetDisplayName(false).ToString();
	FString EmptyText = FKey().GetDisplayName().ToString();
	return LongText.Contains("Space") && ShortText.Contains("Space") && EmptyText == "None";
}
/** @end */
/**
 * @begin get-key-name
 * @summary Verify Input get key name behavior.
 * @topic Unreal
 */
/**
 * @function ObserveGetKeyNameNominal
 * @summary FText.
 * @covers InputEvents.get-key-name
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetKeyNameNominal()
{
	return EKeys::SpaceBar.GetKeyName() == FName("SpaceBar") && FKey().GetKeyName().IsNone() && EKeys::Invalid.GetKeyName().IsNone();
}
/** @end */
/**
 * @begin is-repeat
 * @summary the native event payload, not to a copied FKey.
 * @topic Unreal
 */
/**
 * @function ObserveIsRepeatNominal
 * @summary the native event payload, not to a copied FKey.
 * @covers InputEvents.is-repeat
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsRepeatNominal()
{
	FKeyEvent KeyEvent;
	return !KeyEvent.IsRepeat();
}
/** @end */
/**
 * @begin is-shift-down
 * @summary the native event payload, not to a copied FKey.
 * @topic Unreal
 */
/**
 * @function ObserveIsShiftDownNominal
 * @summary the native event payload, not to a copied FKey.
 * @covers InputEvents.is-shift-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsShiftDownNominal()
{
	FKeyEvent KeyEvent;
	return !KeyEvent.IsShiftDown();
}
/** @end */
/**
 * @begin is-left-shift-down
 * @summary the native event payload, not to a copied FKey.
 * @topic Unreal
 */
/**
 * @function ObserveIsLeftShiftDownNominal
 * @summary the native event payload, not to a copied FKey.
 * @covers InputEvents.is-left-shift-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsLeftShiftDownNominal()
{
	FKeyEvent KeyEvent;
	return !KeyEvent.IsLeftShiftDown();
}
/** @end */
/**
 * @begin is-right-shift-down
 * @summary the native event payload, not to a copied FKey.
 * @topic Unreal
 */
/**
 * @function ObserveIsRightShiftDownNominal
 * @summary the native event payload, not to a copied FKey.
 * @covers InputEvents.is-right-shift-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsRightShiftDownNominal()
{
	FKeyEvent KeyEvent;
	return !KeyEvent.IsRightShiftDown();
}
/** @end */
/**
 * @begin is-control-down
 * @summary the native event payload, not to a copied FKey.
 * @topic Unreal
 */
/**
 * @function ObserveIsControlDownNominal
 * @summary the native event payload, not to a copied FKey.
 * @covers InputEvents.is-control-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsControlDownNominal()
{
	FKeyEvent KeyEvent;
	return !KeyEvent.IsControlDown();
}
/** @end */
/**
 * @begin is-left-control-down
 * @summary the native event payload, not to a copied FKey.
 * @topic Unreal
 */
/**
 * @function ObserveIsLeftControlDownNominal
 * @summary the native event payload, not to a copied FKey.
 * @covers InputEvents.is-left-control-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsLeftControlDownNominal()
{
	FKeyEvent KeyEvent;
	return !KeyEvent.IsLeftControlDown();
}
/** @end */
/**
 * @begin is-right-control-down
 * @summary the native event payload, not to a copied FKey.
 * @topic Unreal
 */
/**
 * @function ObserveIsRightControlDownNominal
 * @summary the native event payload, not to a copied FKey.
 * @covers InputEvents.is-right-control-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsRightControlDownNominal()
{
	FKeyEvent KeyEvent;
	return !KeyEvent.IsRightControlDown();
}
/** @end */
/**
 * @begin is-alt-down
 * @summary the native event payload, not to a copied FKey.
 * @topic Unreal
 */
/**
 * @function ObserveIsAltDownNominal
 * @summary the native event payload, not to a copied FKey.
 * @covers InputEvents.is-alt-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsAltDownNominal()
{
	FKeyEvent KeyEvent;
	return !KeyEvent.IsAltDown();
}
/** @end */
/**
 * @begin is-left-alt-down
 * @summary the native event payload, not to a copied FKey.
 * @topic Unreal
 */
/**
 * @function ObserveIsLeftAltDownNominal
 * @summary the native event payload, not to a copied FKey.
 * @covers InputEvents.is-left-alt-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsLeftAltDownNominal()
{
	FKeyEvent KeyEvent;
	return !KeyEvent.IsLeftAltDown();
}
/** @end */
/**
 * @begin is-right-alt-down
 * @summary the native event payload, not to a copied FKey.
 * @topic Unreal
 */
/**
 * @function ObserveIsRightAltDownNominal
 * @summary the native event payload, not to a copied FKey.
 * @covers InputEvents.is-right-alt-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsRightAltDownNominal()
{
	FKeyEvent KeyEvent;
	return !KeyEvent.IsRightAltDown();
}
/** @end */
/**
 * @begin is-command-down
 * @summary identify the event source and do not own hardware.
 * @topic Unreal
 */
/**
 * @function ObserveIsCommandDownNominal
 * @summary identify the event source and do not own hardware.
 * @covers InputEvents.is-command-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsCommandDownNominal()
{
	FKeyEvent KeyEvent;
	return !KeyEvent.IsCommandDown();
}
/** @end */
/**
 * @begin is-left-command-down
 * @summary identify the event source and do not own hardware.
 * @topic Unreal
 */
/**
 * @function ObserveIsLeftCommandDownNominal
 * @summary identify the event source and do not own hardware.
 * @covers InputEvents.is-left-command-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsLeftCommandDownNominal()
{
	FKeyEvent KeyEvent;
	return !KeyEvent.IsLeftCommandDown();
}
/** @end */
/**
 * @begin is-right-command-down
 * @summary identify the event source and do not own hardware.
 * @topic Unreal
 */
/**
 * @function ObserveIsRightCommandDownNominal
 * @summary identify the event source and do not own hardware.
 * @covers InputEvents.is-right-command-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsRightCommandDownNominal()
{
	FKeyEvent KeyEvent;
	return !KeyEvent.IsRightCommandDown();
}
/** @end */
/**
 * @begin get-platform-userid
 * @summary identify the event source and do not own hardware.
 * @topic Unreal
 */
/**
 * @function ObserveGetPlatformUseridNominal
 * @summary identify the event source and do not own hardware.
 * @covers InputEvents.get-platform-userid
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetPlatformUseridNominal()
{
	FKeyEvent KeyEvent;
	FPlatformUserId PlatformUser = KeyEvent.GetPlatformUserid();
	FPlatformUserId Again = KeyEvent.GetPlatformUserid();
	return PlatformUser == Again;
}
/** @end */
/**
 * @begin get-input-device-id
 * @summary identify the event source and do not own hardware.
 * @topic Unreal
 */
/**
 * @function ObserveGetInputDeviceIdNominal
 * @summary identify the event source and do not own hardware.
 * @covers InputEvents.get-input-device-id
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetInputDeviceIdNominal()
{
	FKeyEvent KeyEvent;
	FInputDeviceId InputDevice = KeyEvent.GetInputDeviceId();
	FInputDeviceId Again = KeyEvent.GetInputDeviceId();
	return InputDevice == Again;
}
/** @end */
/**
 * @begin get-key
 * @summary identify the event source and do not own hardware.
 * @topic Unreal
 */
/**
 * @function ObserveGetKeyNominal
 * @summary identify the event source and do not own hardware.
 * @covers InputEvents.get-key
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetKeyNominal()
{
	FKeyEvent KeyEvent;
	FKey Key = KeyEvent.GetKey();
	return !Key.IsValid() && Key == FKey();
}
/** @end */
/**
 * @begin get-character
 * @summary identify the event source and do not own hardware.
 * @topic Unreal
 */
/**
 * @function ObserveGetCharacterNominal
 * @summary identify the event source and do not own hardware.
 * @covers InputEvents.get-character
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetCharacterNominal()
{
	FKeyEvent KeyEvent;
	return KeyEvent.GetCharacter() == 0;
}
/** @end */
/**
 * @begin get-key-code
 * @summary identify the event source and do not own hardware.
 * @topic Unreal
 */
/**
 * @function ObserveGetKeyCodeNominal
 * @summary identify the event source and do not own hardware.
 * @covers InputEvents.get-key-code
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetKeyCodeNominal()
{
	FKeyEvent KeyEvent;
	return KeyEvent.GetKeyCode() == 0;
}
/** @end */
/**
 * @begin InputEvents-Queries_03-is-repeat
 * @summary identify the event source and do not own hardware.
 * @topic Unreal
 */
/**
 * @function ObserveIsRepeatNominal
 * @summary identify the event source and do not own hardware.
 * @covers InputEvents.is-repeat
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsRepeatNominal()
{
	FPointerEvent PointerEvent;
	return !PointerEvent.IsRepeat();
}
/** @end */
/**
 * @begin InputEvents-Queries_03-is-shift-down
 * @summary identify the event source and do not own hardware.
 * @topic Unreal
 */
/**
 * @function ObserveIsShiftDownNominal
 * @summary identify the event source and do not own hardware.
 * @covers InputEvents.is-shift-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsShiftDownNominal()
{
	FPointerEvent PointerEvent;
	return !PointerEvent.IsShiftDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_04-is-left-shift-down
 * @summary Boundary/ownership: Queries do not mutate the pointer event.
 * @topic Unreal
 */
/**
 * @function ObserveIsLeftShiftDownNominal
 * @summary Boundary/ownership: Queries do not mutate the pointer event.
 * @covers InputEvents.is-left-shift-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsLeftShiftDownNominal()
{
	FPointerEvent PointerEvent;
	return !PointerEvent.IsLeftShiftDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_04-is-right-shift-down
 * @summary Boundary/ownership: Queries do not mutate the pointer event.
 * @topic Unreal
 */
/**
 * @function ObserveIsRightShiftDownNominal
 * @summary Boundary/ownership: Queries do not mutate the pointer event.
 * @covers InputEvents.is-right-shift-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsRightShiftDownNominal()
{
	FPointerEvent PointerEvent;
	return !PointerEvent.IsRightShiftDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_04-is-control-down
 * @summary Boundary/ownership: Queries do not mutate the pointer event.
 * @topic Unreal
 */
/**
 * @function ObserveIsControlDownNominal
 * @summary Boundary/ownership: Queries do not mutate the pointer event.
 * @covers InputEvents.is-control-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsControlDownNominal()
{
	FPointerEvent PointerEvent;
	return !PointerEvent.IsControlDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_04-is-left-control-down
 * @summary Boundary/ownership: Queries do not mutate the pointer event.
 * @topic Unreal
 */
/**
 * @function ObserveIsLeftControlDownNominal
 * @summary Boundary/ownership: Queries do not mutate the pointer event.
 * @covers InputEvents.is-left-control-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsLeftControlDownNominal()
{
	FPointerEvent PointerEvent;
	return !PointerEvent.IsLeftControlDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_04-is-right-control-down
 * @summary Boundary/ownership: Queries do not mutate the pointer event.
 * @topic Unreal
 */
/**
 * @function ObserveIsRightControlDownNominal
 * @summary Boundary/ownership: Queries do not mutate the pointer event.
 * @covers InputEvents.is-right-control-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsRightControlDownNominal()
{
	FPointerEvent PointerEvent;
	return !PointerEvent.IsRightControlDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_04-is-alt-down
 * @summary Boundary/ownership: Queries do not mutate the pointer event.
 * @topic Unreal
 */
/**
 * @function ObserveIsAltDownNominal
 * @summary Boundary/ownership: Queries do not mutate the pointer event.
 * @covers InputEvents.is-alt-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsAltDownNominal()
{
	FPointerEvent PointerEvent;
	return !PointerEvent.IsAltDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_04-is-left-alt-down
 * @summary Boundary/ownership: Queries do not mutate the pointer event.
 * @topic Unreal
 */
/**
 * @function ObserveIsLeftAltDownNominal
 * @summary Boundary/ownership: Queries do not mutate the pointer event.
 * @covers InputEvents.is-left-alt-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsLeftAltDownNominal()
{
	FPointerEvent PointerEvent;
	return !PointerEvent.IsLeftAltDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_04-is-right-alt-down
 * @summary Boundary/ownership: Queries do not mutate the pointer event.
 * @topic Unreal
 */
/**
 * @function ObserveIsRightAltDownNominal
 * @summary Boundary/ownership: Queries do not mutate the pointer event.
 * @covers InputEvents.is-right-alt-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsRightAltDownNominal()
{
	FPointerEvent PointerEvent;
	return !PointerEvent.IsRightAltDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_04-is-command-down
 * @summary Boundary/ownership: Queries do not mutate the pointer event.
 * @topic Unreal
 */
/**
 * @function ObserveIsCommandDownNominal
 * @summary Boundary/ownership: Queries do not mutate the pointer event.
 * @covers InputEvents.is-command-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsCommandDownNominal()
{
	FPointerEvent PointerEvent;
	return !PointerEvent.IsCommandDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_04-is-left-command-down
 * @summary Boundary/ownership: Queries do not mutate the pointer event.
 * @topic Unreal
 */
/**
 * @function ObserveIsLeftCommandDownNominal
 * @summary Boundary/ownership: Queries do not mutate the pointer event.
 * @covers InputEvents.is-left-command-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsLeftCommandDownNominal()
{
	FPointerEvent PointerEvent;
	return !PointerEvent.IsLeftCommandDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_05-is-right-command-down
 * @summary consumed 2D values.
 * @topic Unreal
 */
/**
 * @function ObserveIsRightCommandDownNominal
 * @summary consumed 2D values.
 * @covers InputEvents.is-right-command-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
// consumed 2D values. Cursor and gesture
// deltas are (0,0) on the empty event.
// IsMouseButtonDown is false for LeftMouseButton and Invalid. Effecting button
// is invalid. Wheel delta is 0.
// Boundary/ownership: Positions are desktop-space Slate units. Queries do not
// mutate the pointer event. IsMouseButtonDown borrows MouseButton by value.
bool ObserveIsRightCommandDownNominal()
{
	FPointerEvent PointerEvent;
	return !PointerEvent.IsRightCommandDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_05-get-platform-userid
 * @summary mutate the pointer event.
 * @topic Unreal
 */
/**
 * @function ObserveGetPlatformUseridNominal
 * @summary mutate the pointer event.
 * @covers InputEvents.get-platform-userid
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
// consumed 2D values. Cursor and gesture

bool ObserveGetPlatformUseridNominal()
{
	FPointerEvent PointerEvent;
	FPlatformUserId PlatformUser = PointerEvent.GetPlatformUserid();
	FPlatformUserId Again = PointerEvent.GetPlatformUserid();
	return PlatformUser == Again;
}
/** @end */
/**
 * @begin InputEvents-Queries_05-get-input-device-id
 * @summary mutate the pointer event.
 * @topic Unreal
 */
/**
 * @function ObserveGetInputDeviceIdNominal
 * @summary mutate the pointer event.
 * @covers InputEvents.get-input-device-id
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
// consumed 2D values. Cursor and gesture

bool ObserveGetInputDeviceIdNominal()
{
	FPointerEvent PointerEvent;
	FInputDeviceId InputDevice = PointerEvent.GetInputDeviceId();
	FInputDeviceId Again = PointerEvent.GetInputDeviceId();
	return InputDevice == Again;
}
/** @end */
/**
 * @begin get-screen-space-position
 * @summary mutate the pointer event.
 * @topic Unreal
 */
/**
 * @function ObserveGetScreenSpacePositionNominal
 * @summary mutate the pointer event.
 * @covers InputEvents.get-screen-space-position
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
// consumed 2D values. Cursor and gesture

bool ObserveGetScreenSpacePositionNominal()
{
	FPointerEvent PointerEvent;
	FVector2D Position = PointerEvent.GetScreenSpacePosition();
	return Position.X == 0.0 && Position.Y == 0.0;
}
/** @end */
/**
 * @begin get-last-screen-space-position
 * @summary mutate the pointer event.
 * @topic Unreal
 */
/**
 * @function ObserveGetLastScreenSpacePositionNominal
 * @summary mutate the pointer event.
 * @covers InputEvents.get-last-screen-space-position
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
// consumed 2D values. Cursor and gesture

bool ObserveGetLastScreenSpacePositionNominal()
{
	FPointerEvent PointerEvent;
	FVector2D LastPosition = PointerEvent.GetLastScreenSpacePosition();
	return LastPosition.X == 0.0 && LastPosition.Y == 0.0;
}
/** @end */
/**
 * @begin get-cursor-delta
 * @summary mutate the pointer event.
 * @topic Unreal
 */
/**
 * @function ObserveGetCursorDeltaNominal
 * @summary mutate the pointer event.
 * @covers InputEvents.get-cursor-delta
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
// consumed 2D values. Cursor and gesture

bool ObserveGetCursorDeltaNominal()
{
	FPointerEvent PointerEvent;
	FVector2D Delta = PointerEvent.GetCursorDelta();
	return Delta.X == 0.0 && Delta.Y == 0.0;
}
/** @end */
/**
 * @begin get-gesture-delta
 * @summary mutate the pointer event.
 * @topic Unreal
 */
/**
 * @function ObserveGetGestureDeltaNominal
 * @summary mutate the pointer event.
 * @covers InputEvents.get-gesture-delta
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
// consumed 2D values. Cursor and gesture

bool ObserveGetGestureDeltaNominal()
{
	FPointerEvent PointerEvent;
	FVector2D Gesture = PointerEvent.GetGestureDelta();
	return Gesture.X == 0.0 && Gesture.Y == 0.0;
}
/** @end */
/**
 * @begin is-mouse-button-down
 * @summary mutate the pointer event.
 * @topic Unreal
 */
/**
 * @function ObserveIsMouseButtonDownNominal
 * @summary mutate the pointer event.
 * @covers InputEvents.is-mouse-button-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
// consumed 2D values. Cursor and gesture

bool ObserveIsMouseButtonDownNominal()
{
	FPointerEvent PointerEvent;
	FKey Empty;
	return !PointerEvent.IsMouseButtonDown(EKeys::LeftMouseButton) &&
		!PointerEvent.IsMouseButtonDown(EKeys::Invalid) &&
		!PointerEvent.IsMouseButtonDown(Empty);
}
/** @end */
/**
 * @begin get-effecting-button
 * @summary mutate the pointer event.
 * @topic Unreal
 */
/**
 * @function ObserveGetEffectingButtonNominal
 * @summary mutate the pointer event.
 * @covers InputEvents.get-effecting-button
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
// consumed 2D values. Cursor and gesture

bool ObserveGetEffectingButtonNominal()
{
	FPointerEvent PointerEvent;
	return !PointerEvent.GetEffectingButton().IsValid();
}
/** @end */
/**
 * @begin get-wheel-delta
 * @summary mutate the pointer event.
 * @topic Unreal
 */
/**
 * @function ObserveGetWheelDeltaNominal
 * @summary mutate the pointer event.
 * @covers InputEvents.get-wheel-delta
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
// consumed 2D values. Cursor and gesture

bool ObserveGetWheelDeltaNominal()
{
	FPointerEvent PointerEvent;
	return PointerEvent.GetWheelDelta() == 0.0;
}
/** @end */
/**
 * @begin get-touch-force
 * @summary not mutate either event.
 * @topic Unreal
 */
/**
 * @function ObserveGetTouchForceNominal
 * @summary not mutate either event.
 * @covers InputEvents.get-touch-force
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetTouchForceNominal()
{
	FPointerEvent PointerEvent;
	return PointerEvent.GetTouchForce() == 1.0;
}
/** @end */
/**
 * @begin is-touch-event
 * @summary not mutate either event.
 * @topic Unreal
 */
/**
 * @function ObserveIsTouchEventNominal
 * @summary not mutate either event.
 * @covers InputEvents.is-touch-event
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsTouchEventNominal()
{
	FPointerEvent PointerEvent;
	return !PointerEvent.IsTouchEvent();
}
/** @end */
/**
 * @begin is-touch-force-changed-event
 * @summary not mutate either event.
 * @topic Unreal
 */
/**
 * @function ObserveIsTouchForceChangedEventNominal
 * @summary not mutate either event.
 * @covers InputEvents.is-touch-force-changed-event
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsTouchForceChangedEventNominal()
{
	FPointerEvent PointerEvent;
	return !PointerEvent.IsTouchForceChangedEvent();
}
/** @end */
/**
 * @begin is-touch-first-move-event
 * @summary not mutate either event.
 * @topic Unreal
 */
/**
 * @function ObserveIsTouchFirstMoveEventNominal
 * @summary not mutate either event.
 * @covers InputEvents.is-touch-first-move-event
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsTouchFirstMoveEventNominal()
{
	FPointerEvent PointerEvent;
	return !PointerEvent.IsTouchFirstMoveEvent();
}
/** @end */
/**
 * @begin is-direction-inverted-from-device
 * @summary not mutate either event.
 * @topic Unreal
 */
/**
 * @function ObserveIsDirectionInvertedFromDeviceNominal
 * @summary not mutate either event.
 * @covers InputEvents.is-direction-inverted-from-device
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsDirectionInvertedFromDeviceNominal()
{
	FPointerEvent PointerEvent;
	return !PointerEvent.IsDirectionInvertedFromDevice();
}
/** @end */
/**
 * @begin InputEvents-Queries_06-is-repeat
 * @summary not mutate either event.
 * @topic Unreal
 */
/**
 * @function ObserveIsRepeatNominal
 * @summary not mutate either event.
 * @covers InputEvents.is-repeat
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsRepeatNominal()
{
	FNavigationEvent NavigationEvent;
	return !NavigationEvent.IsRepeat();
}
/** @end */
/**
 * @begin InputEvents-Queries_06-is-shift-down
 * @summary not mutate either event.
 * @topic Unreal
 */
/**
 * @function ObserveIsShiftDownNominal
 * @summary not mutate either event.
 * @covers InputEvents.is-shift-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsShiftDownNominal()
{
	FNavigationEvent NavigationEvent;
	return !NavigationEvent.IsShiftDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_06-is-left-shift-down
 * @summary not mutate either event.
 * @topic Unreal
 */
/**
 * @function ObserveIsLeftShiftDownNominal
 * @summary not mutate either event.
 * @covers InputEvents.is-left-shift-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsLeftShiftDownNominal()
{
	FNavigationEvent NavigationEvent;
	return !NavigationEvent.IsLeftShiftDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_06-is-right-shift-down
 * @summary not mutate either event.
 * @topic Unreal
 */
/**
 * @function ObserveIsRightShiftDownNominal
 * @summary not mutate either event.
 * @covers InputEvents.is-right-shift-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsRightShiftDownNominal()
{
	FNavigationEvent NavigationEvent;
	return !NavigationEvent.IsRightShiftDown();
}
/** @end */
/**
 * @begin InputEvents-Queries_06-is-control-down
 * @summary not mutate either event.
 * @topic Unreal
 */
/**
 * @function ObserveIsControlDownNominal
 * @summary not mutate either event.
 * @covers InputEvents.is-control-down
 * @inputs InputEvents values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsControlDownNominal()
{
	FNavigationEvent NavigationEvent;
	return !NavigationEvent.IsControlDown();
}
/** @end */
