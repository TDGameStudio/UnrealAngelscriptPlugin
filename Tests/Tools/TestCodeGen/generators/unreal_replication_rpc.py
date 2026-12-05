"""Offline generator for UnrealReplicationRpc (G2, GeneratedUE).

Covers:
1. All 14 ReplicationCondition values (`ReplicationCondition = ...`) with `Replicated` and `ReplicatedUsing`.
2. Valid Server / Client / NetMulticast RPC declarations (with/without Reliable/Unreliable).
3. CompileFail matrix: conflicting RPC specifiers, invalid ReplicationCondition, missing OnRep callback.
"""

from __future__ import annotations

from .common import NegativeCase, PositiveCase, PositiveGroup, ThemeOutput


def _build_replication_group() -> PositiveGroup:
    conditions = [
        "InitialOnly",
        "OwnerOnly",
        "SkipOwner",
        "SimulatedOnly",
        "AutonomousOnly",
        "SimulatedOrPhysics",
        "InitialOrOwner",
        "Custom",
        "ReplayOrOwner",
        "ReplayOnly",
        "SimulatedOnlyNoReplay",
        "SimulatedOrPhysicsNoReplay",
        "SkipReplay",
        "None",
    ]
    fields: list[str] = []
    for idx, cond in enumerate(conditions, start=1):
        fields.append(
            f"\tUPROPERTY(Replicated, ReplicationCondition = {cond})\n\tint32 Rep_{cond} = {idx};"
        )
    fields.append(
        "\tUPROPERTY(ReplicatedUsing = OnRep_Score)\n\tint32 RepScore = 42;\n\n"
        "\tUFUNCTION()\n\tvoid OnRep_Score() {}\n\n"
        "\tUFUNCTION(Server)\n\tvoid ServerPing(int32 Seq) {}\n\n"
        "\tUFUNCTION(Client)\n\tvoid ClientPong(int32 Seq) {}\n\n"
        "\tUFUNCTION(NetMulticast)\n\tvoid MulticastNotify(int32 Code) {}"
    )
    helpers = "UCLASS()\nclass AGenRepActor : AActor\n{\n" + "\n\n".join(fields) + "\n}"

    cases = (
        PositiveCase(
            "CheckRepActorStaticClass",
            """\
int CheckRepActorStaticClass()
{
\tUClass Cls = AGenRepActor::StaticClass();
\treturn Cls != nullptr ? 14 : 0;
}""",
            "14",
        ),
    )
    return PositiveGroup(
        version_tag="ue-replication-14-conditions-and-rpcs",
        summary="All 14 ReplicationCondition UPROPERTY specs plus ReplicatedUsing and Server/Client/NetMulticast RPCs.",
        helpers_code=helpers,
        cases=cases,
        extra_topics=("Replication", "RPC"),
    )


def _build_compile_fail() -> list[NegativeCase]:
    return [
        NegativeCase(
            "rep-fail-override-and-server",
            "UFUNCTION cannot be both BlueprintOverride and Server RPC.",
            "UCLASS()\nclass ABadRpc1 : AActor { UFUNCTION(BlueprintOverride, Server) void Bad() {} }",
        ),
        NegativeCase(
            "rep-fail-withvalidation-no-rpc",
            "WithValidation requires Server or Client RPC specifier.",
            "UCLASS()\nclass ABadRpc2 : AActor { UFUNCTION(WithValidation) void Bad() {} }",
        ),
        NegativeCase(
            "rep-fail-replicatedusing-no-func",
            "ReplicatedUsing without specifying a callback function.",
            "UCLASS()\nclass ABadRep3 : AActor { UPROPERTY(ReplicatedUsing) int32 X; }",
        ),
        NegativeCase(
            "rep-fail-unknown-cond",
            "Unknown ReplicationCondition value.",
            "UCLASS()\nclass ABadRep4 : AActor { UPROPERTY(Replicated, ReplicationCondition = BogusCond) int32 X; }",
        ),
    ]


def build_theme() -> ThemeOutput:
    return ThemeOutput(
        theme="UnrealReplicationRpc",
        summary="14 ReplicationCondition specifiers, ReplicatedUsing, Server/Client/NetMulticast RPCs, and conflicts.",
        positive_groups=[_build_replication_group()],
        compile_fail_cases=_build_compile_fail(),
        domain_topic="GeneratedUE",
    )
