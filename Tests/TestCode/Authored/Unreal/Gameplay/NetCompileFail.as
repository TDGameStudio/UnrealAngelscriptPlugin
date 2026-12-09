/**
 * @summary Migrated Gameplay NetCompileFail scenarios (4 cases).
 * @topic Unreal, Gameplay, GameHost, CompileFail
 */

/**
 * @begin client-travel-unsupported
 * @summary APlayerController.ClientTravel is not exposed to script, so this program is rejected. C++ compiles it as the module ASCoverageNetworking_ClientTravelUnsupported and expects the diagnostic to name ClientTravel. The CSV.
 */
/*
 * The isolated failing program: APlayerController.ClientTravel has no script-facing
 * signature.
 */
void TryClientTravel(APlayerController Controller)
{
	Controller.ClientTravel("/Game/Maps/NetworkingCoverage", ETravelType::TRAVEL_Absolute);
}
/** @end */

/**
 * @begin global-net-console-unsupported
 * @summary Global ConsoleCommand is not exposed to script, so this program is rejected. C++ compiles it as the module ASCoverageNetworking_GlobalNetConsoleUnsupported and expects the diagnostic to name ConsoleCommand. The CSV.
 */
// The isolated failing program: ConsoleCommand has no script-facing signature.
void TryNetworkConsoleCommands()
{
	ConsoleCommand("Net PktLag=100");
	ConsoleCommand("Net PktLoss=10");
	ConsoleCommand("stat net");
	ConsoleCommand("stat netgraph");
	ConsoleCommand("Log LogNet Verbose");
	ConsoleCommand("Log LogNetTraffic Verbose");
	ConsoleCommand("Log LogRep Verbose");
}
/** @end */

/**
 * @begin player-controller-net-console-unsupported
 * @summary APlayerController.ConsoleCommand is not exposed to script, so this program is rejected. C++ compiles it as the module ASCoverageNetworking_PlayerControllerNetConsoleUnsupported and expects the diagnostic to name.
 */
/*
 * The isolated failing program: APlayerController.ConsoleCommand has no script-facing
 * signature.
 */
void TryPlayerControllerNetworkConsoleCommands(APlayerController Controller)
{
	Controller.ConsoleCommand("Net PktLag=100");
	Controller.ConsoleCommand("Net PktLoss=10");
	Controller.ConsoleCommand("stat net");
	Controller.ConsoleCommand("stat netgraph");
}
/** @end */

/**
 * @begin unknown-replication-condition-reports-diagnostic
 * @summary An unknown ReplicationCondition is a preprocessor error, so this program is rejected. C++ expects the diagnostic "Unknown ReplicationCondition DefinitelyUnknown on property UBadPropertyCarrier::TrackedValue." The illegal.
 */
UCLASS()
class UBadPropertyCarrier : UObject
{
	UPROPERTY(Replicated, ReplicationCondition=DefinitelyUnknown)
	int TrackedValue;
}
/** @end */
