#include "JC2Settings.h"
#include <Windows.h>
#include "Aerial.h"
#include "Detach.h"
#include "Grenade.h"
#include "Kick.h"
#include "JC2Gameplay.h"
#include "JC2GameplayPatches.h"
#include "JC2Handlers.h"
#include "JC2Logging.h"
#include "JC2Startup.h"
#include <atomic>
#include <cstdio>
#include <filesystem>
#include <mutex>

namespace {
constexpr DWORD preferredBase = 0x400000;
constexpr DWORD inputSite = 0x5DD24D, grenadeInput = 0x6322D0, actionRead = 0x984140;
constexpr DWORD weaponInputSite = 0x5DD244, weaponInput = 0x75EAD0, fineAimFlag = 0x14;
constexpr DWORD velocitySite = 0x606854, grenadeTable = 0xEB439C;
constexpr DWORD prepareGrenade = 0x5C4190, releaseGrenade = 0x5CC630, launchSite = 0x5CC964;
constexpr DWORD nativeLaunch = 0x606350, setGrenadeFrame = 0x747480;
constexpr DWORD canThrow = 0x5D8DB0, aimBlocked = 0x6EE160;
constexpr DWORD attackSite = 0x4F9EBA, attackTail = 0x5C7960, attackTable = 0xEC1A74;
constexpr DWORD targetRecord = 0x6C0DA0, resolveTarget = 0x522F00, actorVehicle = 0x6962E0;
constexpr DWORD requestAction = 0x73F7F0, readState = 0x7F5240, canMelee = 0x7BD080;
constexpr DWORD kickAction = 0x11964EC, kickState = 0x1196B14, runningKickState = 0x1196A4C;
constexpr DWORD damageCharacter = 0x681480, factionRelations = 0x1191064, isHostile = 0x71F6D0;
constexpr DWORD physicsWorld = 0x118FFF4, rayCast = 0x9A9A50, initCollector = 0x9ACCA0;
constexpr DWORD filterCollector = 0x5EF990, collectorTable = 0xEB4D74;
constexpr DWORD planeUpdate = 0x797130, planeControllerTable = 0xEC22D0, characterBaseTable = 0xE5602C;
constexpr DWORD airplaneTable = 0xEBFDDC, helicopterTable = 0xEBF804, actionWrite = 0x986860;
constexpr DWORD dispatchEvent = 0x4E3790, missionManager = 0x11919FC, unboundAction = 0x12A1EE8;
constexpr DWORD mountExitTable = 0xEC7C1C, mountTable = 0xEB4154;
constexpr DWORD transferMountGun = 0x763FE0, finishMountExit = 0x6FEBF0;
constexpr unsigned government = 0, locomotionLayer = 0;
constexpr DWORD characterTable = 0xEB881C, inventoryTable = 0xEBA66C, weaponTable = 0xEB455C;
constexpr DWORD weaponTypeLookup = 0x4FFEA0, weaponRegistry = 0x11917F4, playerManager = 0x118FB24;
constexpr DWORD actionNames = 0x1071DE8, activeGunSlot = 0x7B6F20, secondaryGunRef = 0x51D0B0;
constexpr unsigned fireLeft = 12, fireRight = 13, throwGrenade = 15;
BYTE* game{};
jc2::logging::Live pluginLog;
std::filesystem::path root;
jc2::LiveSettings liveSettings{"jc2.cut-content-combat"};

/// The saved feature choices, before compatibility checks.
struct Settings {
    bool signatureGrenade{}, requireFineAim{}, muzzleLaunch{};
    combat::Offhand offhand{};
    bool militaryKick{}, runningKick{}, fighterPursuit{}, aerialCombat{}, mountedDetach{};
};
Settings settings;
unsigned installedFeatures = ~0u;

// The features active for the current gameplay session. Written only while the hooks are removed.
std::atomic<bool> requireFineAim{true};
std::atomic<bool> muzzleLaunch{};
std::atomic<bool> offhandLaunch{}, dualOffhand{}, leftHandFire{};
std::atomic<bool> signatureGrenade{true};
std::atomic<bool> militaryKick{}, runningKick{}, fighterPursuit{};
std::atomic<bool> aerialCombat{};
std::atomic<bool> mountedDetach{};
BYTE* resumePlaneUpdate{};
BYTE* resumeMountExit{};
std::atomic<bool> active{};
std::atomic<unsigned> generation{};
std::mutex requestMutex;
combat::LaunchRequest request;
thread_local combat::SuppressedThrow suppressed;
thread_local combat::OffhandInput offhandInput;
thread_local bool leftHandOpen{};
thread_local const BYTE* launchedGrenade{};
thread_local const combat::MuzzleFrame* muzzleFrame{};

struct KickAttempt {
    const BYTE* action{};
    const BYTE* actor{};
    const BYTE* victim{};
    combat::KickWindow window{};
};
std::mutex kickMutex;
KickAttempt kick;
std::array<combat::RunUp, 32> approaches{};
std::atomic<DWORD> lastBurst{};

BYTE* At(DWORD address) { return game + (address - preferredBase); }

template<class T> T Read(const void* object, DWORD offset)
{
    T value;
    std::memcpy(&value, static_cast<const BYTE*>(object) + offset, sizeof(value));
    return value;
}

const BYTE* LocalPlayer(const BYTE* owner)
{
    const auto* manager = Read<const BYTE*>(At(playerManager), 0);
    const auto* player = manager ? Read<const BYTE*>(manager, 0x3570) : nullptr;
    if (!owner || !player || Read<const BYTE*>(player, 0x48) != owner ||
        Read<const BYTE*>(owner, 0) != At(characterTable) || !(Read<float>(owner, 0xE8) > 0.0f) ||
        !owner[0x728])
        return nullptr;
    return player;
}

const BYTE* LiveTarget(const BYTE* action)
{
    using Record = const BYTE*(__cdecl*)(const BYTE*);
    using Resolve = const BYTE*(__thiscall*)(const BYTE*);
    const auto* filter = Read<const BYTE*>(action, 0x9C);
    if (!filter)
        return nullptr;
    const auto* entry = reinterpret_cast<Record>(At(targetRecord))(filter);
    return entry && Read<unsigned>(entry, 0x1C) != 4 ?
        reinterpret_cast<Resolve>(At(resolveTarget))(entry + 4) : nullptr;
}

const BYTE* AttackingCharacter(const BYTE* action)
{
    const auto* agent = Read<const BYTE*>(action, 0x88);
    const auto* controller = agent ? Read<const BYTE*>(agent, 0x14) : nullptr;
    const auto* actor = controller ? Read<const BYTE*>(controller, 0x54) : nullptr;
    if (!actor || Read<const BYTE*>(actor, 0) != At(characterTable) || actor[0x728] ||
        Read<unsigned>(actor, 0x480) != government || !(Read<float>(actor, 0xE8) > 0.0f))
        return nullptr;
    return actor;
}

bool GovernmentEnemy(const BYTE* victim)
{
    using Relation = bool(__thiscall*)(const void*, unsigned, unsigned);
    const auto* relations = Read<const BYTE*>(At(factionRelations), 0);
    return relations && reinterpret_cast<Relation>(At(isHostile))(relations, government, Read<unsigned>(victim, 0x480));
}

const BYTE* VehicleOf(const BYTE* actor)
{
    using Vehicle = const BYTE*(__thiscall*)(const BYTE*);
    return reinterpret_cast<Vehicle>(At(actorVehicle))(actor);
}

bool HostileOnFoot(const BYTE* actor, const BYTE* victim)
{
    using Check = bool(__thiscall*)(const BYTE*);
    return GovernmentEnemy(victim) && !VehicleOf(actor) && !VehicleOf(victim) &&
        !reinterpret_cast<Check>(At(aimBlocked))(victim);
}

combat::Velocity KickOffset(const BYTE* actor, const BYTE* victim)
{
    const auto from = Read<combat::Velocity>(actor, 0x18C);
    const auto to = Read<combat::Velocity>(victim, 0x18C);
    return {to.x - from.x, to.y - from.y, to.z - from.z};
}

bool KickReach(const BYTE* actor, const BYTE* victim)
{
    const auto backward = Read<combat::Velocity>(actor, 0x17C);
    return combat::CanReach(KickOffset(actor, victim), {-backward.x, -backward.y, -backward.z});
}

bool RayClear(combat::Velocity origin, combat::Velocity direction, float distance)
{
    auto* world = Read<BYTE*>(At(physicsWorld), 0);
    if (!world)
        return false;
    struct Ray { combat::Velocity origin, direction; };
    const Ray ray{origin, direction};
    struct Hit {
        const void* object{};
        combat::Velocity normal{};
        float fraction{1.0f};
        std::array<DWORD, 7> details{};
    } hit;
    static_assert(offsetof(Hit, fraction) == 0x10);
    hit.details.fill(~DWORD{});
    hit.details[0] = hit.details[1] = 0;
    alignas(16) BYTE collector[0xA0]{};
    using Init = void*(__thiscall*)(void*, void*, void*, void*);
    using Filter = void(__thiscall*)(void*, unsigned);
    using Cast = bool(__thiscall*)(void*, const Ray*, float, float, Hit*, void*, int, int, unsigned);
    reinterpret_cast<Init>(At(initCollector))(collector, nullptr, nullptr, nullptr);
    const auto* table = At(collectorTable);
    std::memcpy(collector, &table, sizeof(table));
    reinterpret_cast<Filter>(At(filterCollector))(collector, 1);
    return !reinterpret_cast<Cast>(At(rayCast))(world, &ray, 0.0f, distance, &hit, collector, 0, 0, 0);
}

bool KickPathClear(const BYTE* actor, const BYTE* victim, float limit = 1.8f)
{
    const auto offset = KickOffset(actor, victim);
    const float distance = std::sqrt(offset.x * offset.x + offset.y * offset.y + offset.z * offset.z);
    if (!(distance > 0.5f && distance < limit))
        return false;
    const combat::Velocity direction{offset.x / distance, offset.y / distance, offset.z / distance};
    const auto source = Read<combat::Velocity>(actor, 0x18C);
    // Keep the short ray between the two body capsules.
    return RayClear({source.x + direction.x * 0.25f, source.y + 0.85f + direction.y * 0.25f,
        source.z + direction.z * 0.25f}, direction, distance - 0.5f);
}

bool KickAnimation(const BYTE* actor)
{
    using State = const unsigned*(__thiscall*)(const BYTE*, unsigned);
    const auto* state = reinterpret_cast<State>(At(readState))(actor, locomotionLayer);
    return state && *state && (*state == Read<unsigned>(At(kickState), 0) ||
        *state == Read<unsigned>(At(runningKickState), 0));
}

bool BeginKick(const BYTE* action, const BYTE* actor, const BYTE* victim, DWORD now, unsigned observedGeneration)
{
    const std::lock_guard guard(kickMutex);
    if (!active.load() || observedGeneration != generation.load() ||
        (kick.actor && now - kick.window.requested < 2300))
        return false;
    kick = {action, actor, victim, {now}};
    return true;
}

combat::KickProgress ObserveKick(const BYTE* action, const BYTE* actor, const BYTE* victim, DWORD now)
{
    const bool playing = KickAnimation(actor);
    const std::lock_guard guard(kickMutex);
    if (kick.action != action || kick.actor != actor || kick.victim != victim)
        return combat::KickProgress::Pending;
    return kick.window.Observe(playing, now);
}

void StopKick(const BYTE* actor)
{
    const std::lock_guard guard(kickMutex);
    if (kick.actor == actor)
        kick.window.finished = true;
}

void ApplyKick(const BYTE* actor, const BYTE* victim)
{
    if (!KickPathClear(actor, victim))
        return;
    const auto maximum = Read<float>(victim, 0xE4);
    const auto health = Read<float>(victim, 0xE8);
    if (!std::isfinite(maximum) || !(health > 0.0f && maximum >= health))
        return;
    using Damage = float(__thiscall*)(const BYTE*, float, int, int, int);
    const float applied = reinterpret_cast<Damage>(At(damageCharacter))(victim, maximum * 0.08f, 5, -1, 1);
    if (applied > 0)
        pluginLog.Write("A military kick hit Rico.");
}

bool RunningApproach(const BYTE* actor, const BYTE* victim, DWORD now)
{
    const auto offset = KickOffset(actor, victim);
    const auto position = Read<combat::Velocity>(actor, 0x18C);
    const auto back = Read<combat::Velocity>(actor, 0x17C);
    const float distance = std::hypot(offset.x, offset.z);
    if (!(distance > 0.5f && distance < 7.0f && std::abs(offset.y) < 0.65f &&
        -(back.x * offset.x + back.z * offset.z) > distance * 0.85f))
        return false;
    const std::lock_guard guard(kickMutex);
    auto* track = &approaches.front();
    for (auto& entry : approaches)
    {
        if (entry.actor == actor)
            return entry.Closing(actor, position, offset, now);
        if (!entry.actor || now - entry.at > now - track->at)
            track = &entry;
    }
    *track = {actor, position, now};
    return false;
}

void UpdateKick(const BYTE* action)
{
    const auto observedGeneration = generation.load();
    __try
    {
        if (!active.load() || Read<const BYTE*>(action, 0) != At(attackTable) || !jc2::ReadGameplayState(game).Active())
            return;
        const auto* actor = AttackingCharacter(action);
        const auto* victim = actor ? LiveTarget(action) : nullptr;
        if (!victim || !LocalPlayer(victim) || !HostileOnFoot(actor, victim))
            return;
        const auto now = GetTickCount();
        const auto progress = ObserveKick(action, actor, victim, now);
        if (progress == combat::KickProgress::MissingAnimation)
            pluginLog.Write("The military kick request did not enter a kick state.");
        const bool inReach = KickReach(actor, victim);
        if (progress == combat::KickProgress::Contact)
        {
            if (inReach && active.load() && observedGeneration == generation.load())
                ApplyKick(actor, victim);
            return;
        }
        if (!inReach && (!runningKick || !RunningApproach(actor, victim, now)))
            return;
        using ActorCheck = bool(__thiscall*)(const BYTE*);
        if (!Read<unsigned>(At(kickAction), 0) || !reinterpret_cast<ActorCheck>(At(canMelee))(actor) ||
            !BeginKick(action, actor, victim, now, observedGeneration))
            return;
        if (!KickPathClear(actor, victim, inReach ? 1.8f : 3.1f))
        {
            StopKick(actor);
            return;
        }
        using RequestAction = bool(__thiscall*)(const BYTE*, const unsigned*, unsigned);
        const bool accepted = reinterpret_cast<RequestAction>(At(requestAction))(actor,
            reinterpret_cast<const unsigned*>(At(kickAction)), locomotionLayer);
        pluginLog.Write(accepted ? "The military actor accepted the close combat kick request." :
            "The military actor rejected the close combat kick request.");
        if (!accepted)
            StopKick(actor);
    }
    __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION || GetExceptionCode() == EXCEPTION_IN_PAGE_ERROR ?
        EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
    {
        pluginLog.Write("Could not read the military close combat state.");
    }
}

void __fastcall AttackTail(const BYTE* action, void*)
{
    const jc2::HandlerScope handler("CutContentCombat::AttackTail");
    using Tail = void(__thiscall*)(const BYTE*);
    reinterpret_cast<Tail>(At(attackTail))(action);
    if (active.load())
        UpdateKick(action);
}

struct AxisSnapshot {
    BYTE* state{};
    std::array<BYTE, 8> saved{};

    void Apply(float magnitude) const
    {
        using SetAction = void(__thiscall*)(BYTE*, float);
        if (magnitude > 0)
            reinterpret_cast<SetAction>(At(actionWrite))(state, magnitude);
        else
        {
            const auto neutral = combat::NeutralAction(Read<DWORD>(state, 0));
            std::memcpy(state, &neutral, sizeof(neutral));
        }
    }

    void Restore() const { std::memcpy(state, saved.data(), saved.size()); }
};

using PlaneAxes = std::array<AxisSnapshot, 6>;

bool CapturePlaneAxes(BYTE* input, PlaneAxes& axes)
{
    using ReadAction = BYTE*(__thiscall*)(BYTE*, unsigned);
    for (unsigned index = 0; index < axes.size(); ++index)
    {
        const auto state = reinterpret_cast<ReadAction>(At(actionRead))(input, 58 + index);
        if (!state || state == At(unboundAction) || std::any_of(axes.begin(), axes.begin() + index,
            [state](const AxisSnapshot& axis) { return axis.state == state; }))
            return false;
        axes[index].state = state;
        std::memcpy(axes[index].saved.data(), state, axes[index].saved.size());
    }
    return true;
}

const BYTE* ActivePlayerActor()
{
    const auto* manager = Read<const BYTE*>(At(playerManager), 0);
    const auto* player = manager ? Read<const BYTE*>(manager, 0x3570) : nullptr;
    return player ? Read<const BYTE*>(player, 0x48) : nullptr;
}

bool HasMountedGun(const BYTE* controller)
{
    const auto* primary = Read<const BYTE*>(controller, 0x10);
    return primary && (*primary & 0x3Fu);
}

void FireAtAircraft(BYTE* controller, combat::Velocity origin, combat::Velocity target)
{
    const combat::Velocity delta{target.x - origin.x, target.y - origin.y, target.z - origin.z};
    const float distance = std::sqrt(delta.x * delta.x + delta.y * delta.y + delta.z * delta.z);
    const combat::Velocity direction{delta.x / distance, delta.y / distance, delta.z / distance};
    const auto now = GetTickCount();
    auto last = lastBurst.load();
    if ((last && now - last < 200) ||
        !RayClear({origin.x + direction.x * 8, origin.y + direction.y * 8, origin.z + direction.z * 8},
            direction, distance - 18) ||
        !lastBurst.compare_exchange_strong(last, now))
        return;
    struct FireEvent { combat::Velocity target; float channel; };
    const FireEvent event{target, static_cast<float>(Read<int>(controller, 0xC))};
    using Dispatch = void(__thiscall*)(BYTE*, const FireEvent*);
    reinterpret_cast<Dispatch>(At(dispatchEvent))(controller + 0x10, &event);
    pluginLog.Write("A military fighter fired its primary mount during an attack pass.");
}

combat::FighterPass PlanAirCombat(BYTE* controller, const BYTE* characterRef, BYTE* input, PlaneAxes& axes)
{
    __try
    {
        if (!active.load() || !controller || !characterRef || !input ||
            Read<const BYTE*>(controller, 0) != At(planeControllerTable) || !HasMountedGun(controller))
            return {};
        const auto* base = Read<const BYTE*>(characterRef, 0);
        if (!base || Read<const BYTE*>(base, 0) != At(characterBaseTable))
            return {};
        const auto* pilot = base - 0xF0;
        if (Read<const BYTE*>(pilot, 0) != At(characterTable) || pilot[0x728] ||
            Read<unsigned>(pilot, 0x480) != government || !(Read<float>(pilot, 0xE8) > 0))
            return {};
        const auto* missions = Read<const BYTE*>(At(missionManager), 0);
        if (!missions || Read<const BYTE*>(missions, 0xD8) || !jc2::ReadGameplayState(game).Active())
            return {};
        const auto* target = ActivePlayerActor();
        const auto* player = LocalPlayer(target);
        if (!player || !GovernmentEnemy(target))
            return {};
        const auto* binding = Read<const BYTE*>(player, 0x188);
        if (!binding || Read<const BYTE*>(binding, 4) == input)
            return {};
        const auto* aircraft = VehicleOf(pilot);
        const auto* targetVehicle = VehicleOf(target);
        if (!aircraft || !targetVehicle || aircraft == targetVehicle || Read<const BYTE*>(aircraft, 0) != At(airplaneTable))
            return {};
        const auto* victimTable = Read<const BYTE*>(targetVehicle, 0);
        if (victimTable != At(airplaneTable) && victimTable != At(helicopterTable))
            return {};
        const auto frame = Read<combat::MuzzleFrame>(aircraft, 0x2E8);
        const auto destination = Read<combat::Velocity>(target, 0x18C);
        if (!frame.Near(Read<combat::Velocity>(pilot, 0x18C), 20.0f))
            return {};
        auto aim = destination;
        const float range = std::hypot(destination.x - frame.position[0], destination.y - frame.position[1],
            destination.z - frame.position[2]);
        if (fighterPursuit && range >= 75 && range < 850)
        {
            combat::Velocity velocity{};
            using ReadVelocity = void(__thiscall*)(const BYTE*, combat::Velocity*);
            Read<ReadVelocity>(victimTable, 0xC4)(targetVehicle, &velocity);
            aim = combat::LeadAircraft(destination, velocity, range);
        }
        auto pass = combat::PlanFighterPass(frame, aim, fighterPursuit && range < 850);
        if (range < 75 || range > 185)
            pass.fire = false;
        if (!pass.active)
            return {};
        const combat::Velocity origin{frame.position[0], frame.position[1], frame.position[2]};
        const combat::Velocity ahead{origin.x - frame.forward[0] * 50, origin.y,
            origin.z - frame.forward[2] * 50};
        constexpr combat::Velocity down{0, -1, 0};
        if (!RayClear(origin, down, 45.0f) || !RayClear(ahead, down, 45.0f) ||
            !RayClear(destination, down, 30.0f) || !CapturePlaneAxes(input, axes))
            return {};
        if (pass.fire && active.load())
            FireAtAircraft(controller, origin, aim);
        return pass;
    }
    __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION || GetExceptionCode() == EXCEPTION_IN_PAGE_ERROR ?
        EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
    {
        return {};
    }
}

__declspec(naked) void StockPlaneUpdate()
{
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 14h
        jmp dword ptr [resumePlaneUpdate]
    }
}

void CallPlaneUpdate(BYTE* controller, const BYTE* characterRef, BYTE* input, const PlaneAxes& axes,
    combat::FighterPass pass)
{
    using Update = void(__thiscall*)(BYTE*, const BYTE*, BYTE*);
    const auto stock = reinterpret_cast<Update>(&StockPlaneUpdate);
    if (!pass.active || !active.load())
    {
        stock(controller, characterRef, input);
        return;
    }
    __try
    {
        axes[0].Apply(pass.pitch);
        axes[1].Apply(-pass.pitch);
        axes[2].Apply(-pass.turn);
        axes[3].Apply(pass.turn);
        axes[4].Apply(-pass.roll);
        axes[5].Apply(pass.roll);
        stock(controller, characterRef, input);
    }
    __finally
    {
        for (const auto& axis : axes)
            axis.Restore();
    }
}

void __fastcall PlaneUpdate(BYTE* controller, void*, const BYTE* characterRef, BYTE* input)
{
    const jc2::HandlerScope handler("CutContentCombat::PlaneUpdate");
    PlaneAxes axes{};
    const auto pass = PlanAirCombat(controller, characterRef, input, axes);
    CallPlaneUpdate(controller, characterRef, input, axes, pass);
}

const BYTE* SingleWeapon(const BYTE* owner, bool checkExplosive)
{
    const auto* inventory = Read<const BYTE*>(owner, 0x484);
    if (!inventory || Read<const BYTE*>(inventory, 0) != At(inventoryTable) ||
        Read<const BYTE*>(inventory, 0xC8) != owner || (checkExplosive && Read<unsigned>(inventory, 0xE4)))
        return nullptr;
    const auto mode = Read<unsigned>(inventory, 0x64);
    return combat::SingleHand(mode) ? Read<const BYTE*>(inventory, 0x3C + (mode - 1) * 8) : nullptr;
}

bool IsWeaponType(const BYTE* weapon, const char* name)
{
    const auto* registry = Read<const BYTE*>(At(weaponRegistry), 0);
    if (!registry || !weapon || Read<const BYTE*>(weapon, 0) != At(weaponTable))
        return false;
    const auto* definition = Read<const BYTE*>(weapon, 0x224);
    if (!definition)
        return false;
    using FindType = unsigned(__thiscall*)(const BYTE*, const char*);
    const auto type = reinterpret_cast<FindType>(At(weaponTypeLookup))(registry, name);
    return type != ~0u && Read<unsigned>(definition, 0) == type;
}

/// The dual-wielded Signature Gun, left hand first.
const BYTE* DualSignature(const BYTE* owner)
{
    const auto* inventory = Read<const BYTE*>(owner, 0x484);
    if (!inventory || Read<const BYTE*>(inventory, 0) != At(inventoryTable) ||
        Read<const BYTE*>(inventory, 0xC8) != owner || Read<unsigned>(inventory, 0xE4) ||
        !combat::DualWield(Read<unsigned>(inventory, 0x64)))
        return nullptr;
    const auto* left = Read<const BYTE*>(inventory, 0x3C);
    const auto* right = Read<const BYTE*>(inventory, 0x44);
    return IsWeaponType(left, "Signature Gun") ? left : IsWeaponType(right, "Signature Gun") ? right : nullptr;
}

bool TryDetachMountGun(BYTE* action, const BYTE* actorRef, const BYTE* mountRef)
{
    __try
    {
        if (!active.load() || Read<const BYTE*>(action, 0) != At(mountExitTable) ||
            !jc2::ReadGameplayState(game).Active())
            return false;
        constexpr unsigned mode = 0x12C, stage = 0xCC, carryFlag = 0x128;
        if (!combat::CanDetachMountedGun(Read<unsigned>(action, mode), Read<unsigned>(action, stage),
            action[carryFlag] != 0, (GetAsyncKeyState(VK_LCONTROL) & 0x8000) != 0))
            return false;
        const auto* missions = Read<const BYTE*>(At(missionManager), 0);
        const auto* base = Read<const BYTE*>(actorRef, 0);
        if (!missions || Read<unsigned>(missions, 0xD8) || !base ||
            Read<const BYTE*>(base, 0) != At(characterBaseTable))
            return false;
        const auto* actor = base - 0xF0;
        if (!LocalPlayer(actor))
            return false;
        const auto* inventory = Read<const BYTE*>(actor, 0x484);
        const auto* node = Read<const BYTE*>(mountRef, 0);
        if (!inventory || Read<const BYTE*>(inventory, 0) != At(inventoryTable) ||
            Read<const BYTE*>(inventory, 0xC8) != actor || Read<const BYTE*>(inventory, 0x5C) ||
            !node || !Read<const BYTE*>(mountRef, 4) || Read<const BYTE*>(base, 0x1F0) != node)
            return false;
        const auto* count = Read<const BYTE*>(node, 0x1C);
        const auto* mountBase = count && Read<long>(count, 4) > 0 ? Read<const BYTE*>(node, 0x18) : nullptr;
        const auto* mount = mountBase ? mountBase - 4 : nullptr;
        if (!mount || Read<const BYTE*>(mount, 0) != At(mountTable))
            return false;
        const auto* weapon = Read<const BYTE*>(mount, 0x200);
        if (!IsWeaponType(weapon, "HeavyMachineGun") || Read<const BYTE*>(weapon, 0x94) == actor ||
            Read<const BYTE*>(weapon, 0x224)[0x1CA] || !active.load())
            return false;

        const void* const ownerRef[]{actor, Read<const void*>(actorRef, 4)};
        using Transfer = void(__thiscall*)(BYTE*, const void*, const BYTE*);
        action[carryFlag] = 1;
        reinterpret_cast<Transfer>(At(transferMountGun))(action, ownerRef, mountRef);
        const bool carried = Read<const BYTE*>(inventory, 0x5C) == weapon &&
            Read<const BYTE*>(weapon, 0x94) == actor && !Read<const BYTE*>(mount, 0x200);
        pluginLog.Write(carried ? "Detached the vehicle's mounted machine gun." :
            "The vehicle's native mounted machine gun transfer did not complete.");
        return carried;
    }
    __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION || GetExceptionCode() == EXCEPTION_IN_PAGE_ERROR ?
        EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
    {
        pluginLog.Write("Could not complete the mounted machine gun transfer.");
        return false;
    }
}

void __cdecl FinishMountedExit(BYTE* action, const BYTE* actorRef, const BYTE* mountRef, const void* finish)
{
    using Finish = void(__thiscall*)(BYTE*, const BYTE*);
    const auto stock = reinterpret_cast<Finish>(finish);
    if (finish != At(finishMountExit))
    {
        stock(action, actorRef);
        return;
    }
    const auto flag = action[0x128];
    __try
    {
        if (!TryDetachMountGun(action, actorRef, mountRef))
            action[0x128] = flag;
        stock(action, actorRef);
    }
    __finally
    {
        action[0x128] = flag;
    }
}

__declspec(naked) void MountedExit()
{
    __asm {
        mov eax, dword ptr [ebp - 0B4h]
        mov edx, dword ptr [edx + 54h]
        push edx
        lea edx, [ebp - 0C4h]
        push edx
        push eax
        push esi
        call FinishMountedExit
        add esp, 10h
        jmp dword ptr [resumeMountExit]
    }
}

void QueueRequest(combat::LaunchRequest next, unsigned observedGeneration)
{
    const std::lock_guard guard(requestMutex);
    if (active.load() && generation.load() == observedGeneration)
        request = next;
}

bool ConsumeRequest(const BYTE* owner, const BYTE* weapon)
{
    const std::lock_guard guard(requestMutex);
    return active.load() && request.Consume(owner, weapon, GetTickCount());
}

bool LaunchFromWeapon(const BYTE* owner, const BYTE* weapon)
{
    const auto* inventory = Read<const BYTE*>(owner, 0x484);
    const auto* controls = Read<const BYTE*>(owner, 0xA34);
    if (!controls || Read<unsigned>(controls, 0x2AC) == 4 || Read<BYTE>(At(0x11958C0), 0) ||
        Read<const BYTE*>(owner, 0x470) || Read<int>(inventory, 0xD4) <= 0 ||
        Read<const BYTE*>(weapon, 0x94) != owner)
        return false;
    using ActorCheck = bool(__thiscall*)(const BYTE*);
    if (!reinterpret_cast<ActorCheck>(At(canThrow))(owner) || reinterpret_cast<ActorCheck>(At(aimBlocked))(owner))
        return false;

    auto frame = Read<combat::MuzzleFrame>(weapon, 0x124);
    if (!frame.Near(Read<combat::Velocity>(owner, 0x18C)))
    {
        pluginLog.Write(offhandLaunch ? "Offhand launch skipped because the muzzle frame was unavailable." :
            "Signature Grenade used a hand throw because the muzzle frame was unavailable.");
        return false;
    }
    using ActorAction = void(__thiscall*)(const BYTE*);
    reinterpret_cast<ActorAction>(At(prepareGrenade))(owner);
    const auto* grenade = Read<const BYTE*>(owner, 0x470);
    if (!grenade)
        return false;
    // The stock release clears the actor's grenade reference and registers the live projectile.
    launchedGrenade = grenade;
    muzzleFrame = &frame;
    __try
    {
        reinterpret_cast<ActorAction>(At(releaseGrenade))(owner);
    }
    __finally
    {
        muzzleFrame = nullptr;
        launchedGrenade = nullptr;
    }
    return true;
}

void ObserveOffhand(const BYTE* controller, const BYTE* owner, BYTE* input, const BYTE* player,
    unsigned observedGeneration)
{
    using ReadAction = BYTE*(__thiscall*)(BYTE*, unsigned);
    const auto read = reinterpret_cast<ReadAction>(At(actionRead));
    const auto phase = [input, read](unsigned command) {
        const auto* state = read(input, command);
        return state && state != At(unboundAction) ? state[3] & 7u : 0u;
    };
    if (!offhandInput.Pressed(input, observedGeneration, phase(fireLeft), phase(fireRight), phase(throwGrenade)))
        return;
    const auto aimMode = Read<unsigned>(player, 0x300);
    const auto* weapon = aimMode >= 1 && aimMode <= 3 ? SingleWeapon(owner, true) : nullptr;
    // Stock dual wield input skips the left gun while this controller flag marks Fine Aim.
    const bool dual = !weapon && dualOffhand && controller[fineAimFlag];
    if (dual)
        weapon = DualSignature(owner);
    if (IsWeaponType(weapon, "Signature Gun") && active.load() && generation.load() == observedGeneration &&
        LaunchFromWeapon(owner, weapon))
        pluginLog.Write(dual ? "Launched a grenade from the dual-wielded Signature Gun using Fire Left." :
            "Launched a grenade using the Signature Gun's Fire Left binding.");
}

BYTE* ObserveInput(const BYTE* controller, const BYTE* owner, BYTE* input)
{
    const auto observedGeneration = generation.load();
    __try
    {
        const auto* player = LocalPlayer(owner);
        if (!player || !input || !input[0x20] || !jc2::ReadGameplayState(game).Active())
            return nullptr;
        if (offhandLaunch)
        {
            ObserveOffhand(controller, owner, input, player, observedGeneration);
            return nullptr;
        }
        using ReadAction = BYTE*(__thiscall*)(BYTE*, unsigned);
        auto* action = reinterpret_cast<ReadAction>(At(actionRead))(input, throwGrenade);
        if (!action || action == At(unboundAction))
            return nullptr;
        const auto phase = action[3] & 7u;
        if (suppressed.Pending(input, observedGeneration, phase))
        {
            if (phase == 4)
                suppressed = {};
            return action;
        }
        suppressed = {};
        if (phase != 2)
            return nullptr;
        const auto aimMode = Read<unsigned>(player, 0x300);
        const auto* weapon = SingleWeapon(owner, true);
        const bool eligible = (!requireFineAim || (aimMode >= 1 && aimMode <= 3)) && IsWeaponType(weapon, "Signature Gun");
        if (eligible && muzzleLaunch && active.load() && generation.load() == observedGeneration &&
            LaunchFromWeapon(owner, weapon))
        {
            QueueRequest({}, observedGeneration);
            suppressed = {input, observedGeneration};
            return action;
        }
        QueueRequest(eligible ? combat::LaunchRequest{owner, weapon, GetTickCount()} : combat::LaunchRequest{},
            observedGeneration);
    }
    __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION || GetExceptionCode() == EXCEPTION_IN_PAGE_ERROR ?
        EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
    {
        pluginLog.Write("Could not read the Signature Grenade input state.");
    }
    return nullptr;
}

void NativeInput(BYTE* controller, const BYTE* owner, BYTE* input, BYTE* suppress)
{
    using InputUpdate = void(__thiscall*)(BYTE*, const BYTE*, BYTE*);
    const auto update = reinterpret_cast<InputUpdate>(At(grenadeInput));
    if (!suppress)
    {
        update(controller, owner, input);
        return;
    }
    const auto saved = Read<DWORD>(suppress, 0);
    const auto neutral = combat::NeutralAction(saved);
    std::memcpy(suppress, &neutral, sizeof(neutral));
    __try
    {
        update(controller, owner, input);
    }
    __finally
    {
        std::memcpy(suppress, &saved, sizeof(saved));
    }
}

void __fastcall GrenadeInput(BYTE* controller, void*, const BYTE* owner, BYTE* input)
{
    const jc2::HandlerScope handler("CutContentCombat::GrenadeInput");
    auto* suppress = active.load() ? ObserveInput(controller, owner, input) : nullptr;
    NativeInput(controller, owner, input, suppress);
}

bool LeftHandOpen(const BYTE* controller, const BYTE* owner)
{
    __try
    {
        if (!active.load() || !controller[fineAimFlag] || !LocalPlayer(owner) || !jc2::ReadGameplayState(game).Active())
            return false;
        const auto* inventory = Read<const BYTE*>(owner, 0x484);
        if (!inventory || Read<const BYTE*>(inventory, 0) != At(inventoryTable) ||
            Read<const BYTE*>(inventory, 0xC8) != owner || !Read<const BYTE*>(inventory, 0x3C))
            return false;
        const auto* right = Read<const BYTE*>(inventory, 0x44);
        const auto* definition = right && Read<const BYTE*>(right, 0) == At(weaponTable) ?
            Read<const BYTE*>(right, 0x224) : nullptr;
        return definition && combat::OpenLeftHand(Read<unsigned>(inventory, 0x64), true,
            DualSignature(owner) != nullptr, Read<unsigned>(definition, 0x1B8));
    }
    __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION || GetExceptionCode() == EXCEPTION_IN_PAGE_ERROR ?
        EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
    {
        pluginLog.Write("Could not read the dual wield Fine Aim state.");
        return false;
    }
}

void NativeWeaponInput(BYTE* controller, const BYTE* owner, BYTE* input, unsigned action, unsigned hold, bool open)
{
    using Update = void(__thiscall*)(BYTE*, const BYTE*, BYTE*, unsigned, unsigned);
    const auto update = reinterpret_cast<Update>(At(weaponInput));
    if (!open)
    {
        update(controller, owner, input, action, hold);
        return;
    }
    const auto flag = controller[fineAimFlag];
    controller[fineAimFlag] = 0;
    __try
    {
        update(controller, owner, input, action, hold);
    }
    __finally
    {
        controller[fineAimFlag] = flag;
    }
}

/// Runs stock on-foot fire input with the left gun's Fine Aim gate open while dual wielding.
void __fastcall WeaponInput(BYTE* controller, void*, const BYTE* owner, BYTE* input, unsigned action, unsigned hold)
{
    const jc2::HandlerScope handler("CutContentCombat::WeaponInput");
    const bool open = LeftHandOpen(controller, owner);
    if (open != std::exchange(leftHandOpen, open))
        pluginLog.Write(open ? "Opened Fire Left for the left gun in Fine Aim while dual wielding." :
            "Closed Fire Left for the left gun.");
    NativeWeaponInput(controller, owner, input, action, hold, open);
}

void __fastcall PositionGrenade(BYTE* grenade, void*, const combat::Velocity* target)
{
    if (muzzleFrame && launchedGrenade == grenade && Read<const BYTE*>(grenade, 0) == At(grenadeTable))
    {
        const auto* table = Read<const BYTE*>(grenade, 4);
        if (table && Read<const BYTE*>(table, 0x44) == At(setGrenadeFrame))
        {
            using SetFrame = void(__thiscall*)(BYTE*, const combat::MuzzleFrame*);
            reinterpret_cast<SetFrame>(At(setGrenadeFrame))(grenade + 4, muzzleFrame);
            pluginLog.Write("Moved the Signature Gun grenade to the weapon muzzle before release.");
        }
    }
    using Launch = void(__thiscall*)(BYTE*, const combat::Velocity*);
    reinterpret_cast<Launch>(At(nativeLaunch))(grenade, target);
}

void __cdecl AdjustVelocity(const BYTE* grenade, combat::Velocity* velocity)
{
    if (!active.load())
        return;
    __try
    {
        if (Read<const BYTE*>(grenade, 0) != At(grenadeTable))
            return;
        const auto* owner = Read<const BYTE*>(grenade, 0x120);
        if (!LocalPlayer(owner) || Read<const BYTE*>(owner, 0x470) != grenade)
            return;
        const auto* weapon = SingleWeapon(owner, false);
        if ((launchedGrenade == grenade || ConsumeRequest(owner, weapon)) && active.load() &&
            combat::Accelerate(*velocity))
            pluginLog.Write("Increased the Signature Gun grenade's launch speed.");
    }
    __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION || GetExceptionCode() == EXCEPTION_IN_PAGE_ERROR ?
        EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
    {
        pluginLog.Write("Could not read the Signature Grenade launch state.");
    }
}

// ECX and EDX are the grenade and its launch method. The native call still owns its stack argument.
__declspec(naked) void VelocityStore()
{
    __asm {
        movss dword ptr [ebp - 1Ch], xmm1
        pushfd
        push eax
        push ecx
        push edx
        lea eax, [ebp - 24h]
        push eax
        push ecx
        call AdjustVelocity
        add esp, 8
        pop edx
        pop ecx
        pop eax
        popfd
        ret
    }
}

constexpr BYTE velocityContext[]{0xF3, 0x0F, 0x11, 0x55, 0xE0, 0xF3, 0x0F, 0x11, 0x4D, 0xE4,
    0xFF, 0xD2, 0xE9, 0x66, 0x02, 0x00, 0x00};
constexpr BYTE aimModeStore[]{0x89, 0x86, 0x00, 0x03, 0x00, 0x00};
constexpr BYTE typeStart[]{0x55, 0x8B, 0xEC, 0x53, 0x8B, 0x5D, 0x08};
constexpr BYTE typeGetter[]{0x8B, 0x81, 0x24, 0x02, 0x00, 0x00, 0x8B, 0x00, 0xC3};
constexpr BYTE inputContext[]{0x57, 0x56, 0x8B, 0xCB};
constexpr BYTE prepareStart[]{0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x54, 0x56, 0x8B, 0xF1};
constexpr BYTE releaseStart[]{0x53, 0x8B, 0xDC, 0x83, 0xEC, 0x08, 0x83, 0xE4, 0xF0};
constexpr BYTE setFrameStart[]{0x55, 0x8B, 0xEC, 0x53, 0x8B, 0xD9, 0x56, 0x8B, 0x75, 0x08};
constexpr BYTE launchContext[]{0x8D, 0x85, 0x44, 0xFF, 0xFF, 0xFF, 0x50};
constexpr BYTE throwCheckStart[]{0x53, 0x56, 0x8B, 0xD9, 0x33, 0xF6};
constexpr BYTE aimCheckStart[]{0x56, 0x8B, 0xF1, 0x8D, 0x8E, 0xF0, 0x00, 0x00, 0x00};
constexpr BYTE attackEnd[]{0xB8, 0x04, 0x00, 0x00, 0x00, 0x5E, 0x8B, 0xE5, 0x5D, 0xC2, 0x0C, 0x00};
constexpr BYTE planeStart[]{0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x14};
constexpr BYTE mountExitCall[]{0x8B, 0x52, 0x54, 0x50, 0x8B, 0xCE, 0xFF, 0xD2};

bool MountCompatible()
{
    constexpr BYTE transferStart[]{0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x28, 0x53, 0x56, 0x8B, 0x75, 0x08};
    constexpr BYTE finishStart[]{0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x08, 0x56, 0x8B, 0xF1, 0x8B, 0x4D, 0x08};
    return !std::memcmp(At(combat::mountExitSite + combat::mountExitLoad.size()), mountExitCall,
            sizeof(mountExitCall)) &&
        !std::memcmp(At(transferMountGun), transferStart, sizeof(transferStart)) &&
        !std::memcmp(At(finishMountExit), finishStart, sizeof(finishStart)) &&
        !std::memcmp(At(weaponTypeLookup), typeStart, sizeof(typeStart)) &&
        Read<const BYTE*>(At(mountExitTable), 0x54) == At(finishMountExit) &&
        Read<const BYTE*>(At(mountExitTable), 0x60) == At(transferMountGun);
}

bool TerrainCompatible()
{
    constexpr BYTE castStart[]{0x53, 0x8B, 0xDC, 0x83, 0xEC, 0x08, 0x83, 0xE4, 0xF0};
    constexpr BYTE initStart[]{0x55, 0x8B, 0xEC, 0xF3, 0x0F, 0x10, 0x05};
    constexpr BYTE filterStart[]{0x55, 0x8B, 0xEC, 0x80, 0x7D, 0x08, 0x00};
    return !std::memcmp(At(rayCast), castStart, sizeof(castStart)) &&
        !std::memcmp(At(initCollector), initStart, sizeof(initStart)) &&
        !std::memcmp(At(filterCollector), filterStart, sizeof(filterStart));
}

bool FactionCompatible()
{
    constexpr BYTE vehicleStart[]{0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x1C, 0x53, 0x56, 0x57};
    constexpr BYTE hostileStart[]{0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x08, 0x85, 0xC0, 0x7C, 0x29};
    return !std::memcmp(At(actorVehicle), vehicleStart, sizeof(vehicleStart)) &&
        !std::memcmp(At(isHostile), hostileStart, sizeof(hostileStart)) &&
        Read<DWORD>(At(0xEBD538), 0) == 0x6CA31249;
}

bool AerialCompatible()
{
    constexpr BYTE axisStart[]{0x55, 0x8B, 0xEC, 0x81, 0x21, 0xFF, 0x0F, 0x00, 0xFF};
    constexpr BYTE eventStart[]{0x55, 0x8B, 0xEC, 0x57, 0x8B, 0x39, 0x85, 0xFF};
    constexpr BYTE controllerCall[]{0xE8, 0x07, 0xB5, 0x04, 0x00};
    return (!fighterPursuit || (Read<const BYTE*>(At(airplaneTable), 0xC4) == At(0x725EA0) &&
        Read<const BYTE*>(At(helicopterTable), 0xC4) == At(0x725EA0))) &&
        !std::memcmp(At(planeUpdate + 0x14), controllerCall, sizeof(controllerCall)) &&
        !std::memcmp(At(actionWrite), axisStart, sizeof(axisStart)) &&
        !std::memcmp(At(dispatchEvent), eventStart, sizeof(eventStart)) &&
        Read<const BYTE*>(At(planeControllerTable), 0x18) == At(planeUpdate);
}

bool OffhandCompatible()
{
    constexpr BYTE rightSlotStart[]{0x83, 0x79, 0x4C, 0x00, 0xB8, 0x05, 0x00, 0x00, 0x00};
    constexpr BYTE leftSlotStart[]{0x33, 0xC0, 0x39, 0x41, 0x3C, 0x74, 0x06, 0x83, 0x79, 0x64, 0x04};
    return !std::memcmp(At(activeGunSlot), rightSlotStart, sizeof(rightSlotStart)) &&
        !std::memcmp(At(secondaryGunRef), leftSlotStart, sizeof(leftSlotStart)) &&
        Read<const BYTE*>(At(actionNames), fireLeft * 4) == At(0xE46678) &&
        Read<const BYTE*>(At(actionNames), fireRight * 4) == At(0xE461B4) &&
        Read<const BYTE*>(At(actionNames), throwGrenade * 4) == At(0xE4C950);
}

bool KickCompatible()
{
    constexpr BYTE targetStart[]{0x55, 0x8B, 0xEC, 0x56, 0x8B, 0x75, 0x08, 0x57, 0x8B, 0x3E};
    constexpr BYTE resolveStart[]{0x53, 0x56, 0x57, 0x8B, 0xF9, 0x8B, 0x77, 0x04};
    constexpr BYTE meleeStart[]{0x53, 0x56, 0x8B, 0xD9, 0x33, 0xF6, 0x39, 0xB3, 0x6C, 0x04};
    constexpr BYTE requestStart[]{0x55, 0x8B, 0xEC, 0x51, 0x56, 0x57, 0x8B, 0x7D, 0x0C};
    constexpr BYTE stateStart[]{0x55, 0x8B, 0xEC, 0x56, 0x57, 0x8B, 0x7D, 0x08};
    constexpr BYTE damageStart[]{0x55, 0x8B, 0xEC, 0x56, 0x8B, 0xF1, 0x80, 0x7E, 0x40, 0x00};
    return !std::memcmp(At(attackSite + 5), attackEnd, sizeof(attackEnd)) &&
        !std::memcmp(At(targetRecord), targetStart, sizeof(targetStart)) &&
        !std::memcmp(At(resolveTarget), resolveStart, sizeof(resolveStart)) &&
        !std::memcmp(At(canMelee), meleeStart, sizeof(meleeStart)) &&
        !std::memcmp(At(requestAction), requestStart, sizeof(requestStart)) &&
        !std::memcmp(At(readState), stateStart, sizeof(stateStart)) &&
        !std::memcmp(At(damageCharacter), damageStart, sizeof(damageStart)) &&
        !std::memcmp(At(aimBlocked), aimCheckStart, sizeof(aimCheckStart));
}

bool SetHooks(bool enable)
{
    jc2::Patch patches[]{
        {inputSite, signatureGrenade ? reinterpret_cast<const void*>(&GrenadeInput) : nullptr, 0xE8, {0xE8}, 5},
        {velocitySite, signatureGrenade ? reinterpret_cast<const void*>(&VelocityStore) : nullptr, 0xE8,
            {0xF3, 0x0F, 0x11, 0x4D, 0xE4}, 5},
        {launchSite, muzzleLaunch ? reinterpret_cast<const void*>(&PositionGrenade) : nullptr, 0xE8, {0xE8}, 5},
        {attackSite, militaryKick ? reinterpret_cast<const void*>(&AttackTail) : nullptr, 0xE8, {0xE8}, 5},
        {planeUpdate, aerialCombat ? reinterpret_cast<const void*>(&PlaneUpdate) : nullptr, 0xE9,
            {planeStart[0], planeStart[1], planeStart[2], planeStart[3], planeStart[4], planeStart[5]}, 6},
        {combat::mountExitSite, mountedDetach ? reinterpret_cast<const void*>(&MountedExit) : nullptr, 0xE9,
            combat::mountExitLoad, combat::mountExitLoad.size()},
        {weaponInputSite, leftHandFire ? reinterpret_cast<const void*>(&WeaponInput) : nullptr, 0xE8, {0xE8}, 5}
    };
    const DWORD relative = grenadeInput - inputSite - 5;
    std::memcpy(patches[0].expected.data() + 1, &relative, sizeof(relative));
    const DWORD releaseRelative = nativeLaunch - launchSite - 5;
    std::memcpy(patches[2].expected.data() + 1, &releaseRelative, sizeof(releaseRelative));
    const DWORD attackRelative = attackTail - attackSite - 5;
    std::memcpy(patches[3].expected.data() + 1, &attackRelative, sizeof(attackRelative));
    const DWORD weaponRelative = weaponInput - weaponInputSite - 5;
    std::memcpy(patches[6].expected.data() + 1, &weaponRelative, sizeof(weaponRelative));
    jc2::HookTiming timing;
    return jc2::WriteGameplayPatches(game, patches, enable, timing);
}

/// Re-reads the saved settings after a Mods menu save.
/// <remarks>Game window thread only, while the hooks are removed.</remarks>
void Refresh()
{
    if (!liveSettings.Changed() || root.empty())
        return;
    const auto ini = jc2::SettingsFile(root, "jc2.cut-content-combat", L"JC2CutContentCombat.ini");
    const auto read = [&](const wchar_t* key, int fallback) {
        return GetPrivateProfileIntW(L"General", key, fallback, ini.c_str()) != 0;
    };
    Settings next;
    next.signatureGrenade = read(L"SignatureGrenadeThrow", 1);
    next.requireFineAim = read(L"RequireFineAim", 1);
    next.offhand = next.signatureGrenade ?
        combat::ReadOffhand(GetPrivateProfileIntW(L"General", L"OffhandLaunch", 1, ini.c_str())) :
        combat::Offhand::Disabled;
    next.muzzleLaunch = next.signatureGrenade && (next.offhand != combat::Offhand::Disabled || read(L"MuzzleLaunch", 0));
    next.runningKick = read(L"RunningKick", 1);
    next.militaryKick = read(L"MilitaryKick", 1) || next.runningKick;
    next.fighterPursuit = read(L"FighterPursuit", 1);
    next.aerialCombat = read(L"AerialCombat", 1) || next.fighterPursuit;
    next.mountedDetach = read(L"MountedDetach", 1);
    settings = next;
    pluginLog.Enable(jc2::logging::Enabled(ini.c_str(), L"General"));
    char line[256];
    std::snprintf(line, sizeof(line), "Applied saved settings: grenade %d, fine aim %d, muzzle launch %d, offhand launch %d, "
        "military kick %d, running kick %d, aerial combat %d, fighter pursuit %d, mounted detach %d.",
        next.signatureGrenade, next.requireFineAim, next.muzzleLaunch, static_cast<int>(next.offhand), next.militaryKick,
        next.runningKick, next.aerialCombat, next.fighterPursuit, next.mountedDetach);
    pluginLog.Write(line);
}

bool MuzzleCompatible()
{
    return !std::memcmp(At(prepareGrenade), prepareStart, sizeof(prepareStart)) &&
        !std::memcmp(At(releaseGrenade), releaseStart, sizeof(releaseStart)) &&
        !std::memcmp(At(setGrenadeFrame), setFrameStart, sizeof(setFrameStart)) &&
        !std::memcmp(At(launchSite - sizeof(launchContext)), launchContext, sizeof(launchContext)) &&
        !std::memcmp(At(canThrow), throwCheckStart, sizeof(throwCheckStart)) &&
        !std::memcmp(At(aimBlocked), aimCheckStart, sizeof(aimCheckStart));
}

bool GrenadeCompatible()
{
    return !std::memcmp(At(velocitySite - 5), velocityContext, sizeof(velocityContext)) &&
        !std::memcmp(At(0x82531D), aimModeStore, sizeof(aimModeStore)) &&
        !std::memcmp(At(weaponTypeLookup), typeStart, sizeof(typeStart)) &&
        !std::memcmp(At(0x76F9B0), typeGetter, sizeof(typeGetter)) &&
        !std::memcmp(At(inputSite - 4), inputContext, sizeof(inputContext));
}

/// Sets the active features from the saved settings, dropping any whose stock code does not match.
void SelectFeatures()
{
    const auto& wanted = settings;
    const bool shared = (wanted.militaryKick || wanted.aerialCombat) && TerrainCompatible() && FactionCompatible();
    fighterPursuit = wanted.fighterPursuit;
    const bool grenade = wanted.signatureGrenade && GrenadeCompatible();
    signatureGrenade = grenade;
    requireFineAim = wanted.requireFineAim;
    offhandLaunch = grenade && wanted.offhand != combat::Offhand::Disabled && OffhandCompatible();
    muzzleLaunch = grenade && wanted.muzzleLaunch && MuzzleCompatible();
    if (offhandLaunch && !muzzleLaunch)
        offhandLaunch = false;
    dualOffhand = offhandLaunch && wanted.offhand >= combat::Offhand::DualWield;
    leftHandFire = offhandLaunch && wanted.offhand == combat::Offhand::LeftHandFire;
    militaryKick = wanted.militaryKick && shared && KickCompatible();
    runningKick = militaryKick && wanted.runningKick;
    aerialCombat = wanted.aerialCombat && shared && AerialCompatible();
    mountedDetach = wanted.mountedDetach && MountCompatible();

    const bool flags[]{signatureGrenade, muzzleLaunch, offhandLaunch, militaryKick, runningKick, aerialCombat,
        fighterPursuit, mountedDetach, dualOffhand, leftHandFire};
    unsigned features = 0;
    for (size_t i = 0; i < ARRAYSIZE(flags); ++i)
        features |= static_cast<unsigned>(flags[i]) << i;
    if (features == installedFeatures)
        return;
    installedFeatures = features;
    if (signatureGrenade)
        pluginLog.Write(leftHandFire ? "Installed Offhand Grenade Launch with dual wield Left Hand Fire." :
            dualOffhand ? "Installed Offhand Grenade Launch with dual wield." :
            offhandLaunch ? "Installed Offhand Grenade Launch." :
            muzzleLaunch ? "Installed Signature Grenade Launch." : "Installed Signature Grenade Throw.");
    else if (wanted.signatureGrenade)
        pluginLog.Write("Signature Grenade code does not match stock. Kept the stock grenade.");
    if (militaryKick)
        pluginLog.Write(runningKick ? "Installed running and standing kicks." : "Installed Military Kick Preview.");
    else if (wanted.militaryKick)
        pluginLog.Write("Military kick code does not match stock. Kept stock melee.");
    if (aerialCombat)
        pluginLog.Write(fighterPursuit ? "Installed extended fighter pursuit." : "Installed Armed Fighter Passes.");
    else if (wanted.aerialCombat)
        pluginLog.Write("Fighter code does not match stock. Kept stock fighters.");
    if (mountedDetach)
        pluginLog.Write("Installed Mounted Machine Gun Detach.");
    else if (wanted.mountedDetach)
        pluginLog.Write("Mounted gun code does not match stock. Kept stock mounted guns.");
}

bool AnyPatch()
{
    return signatureGrenade || muzzleLaunch || militaryKick || aerialCombat || mountedDetach;
}

bool Install()
{
    if (active.load())
        return false;
    Refresh();
    SelectFeatures();
    if (AnyPatch() && !SetHooks(true))
        return false;
    active.store(true);
    return true;
}

bool Suspend()
{
    const bool wasActive = active.exchange(false);
    generation.fetch_add(1);
    {
        const std::lock_guard guard(requestMutex);
        request = {};
    }
    {
        const std::lock_guard guard(kickMutex);
        kick = {};
        approaches = {};
    }
    lastBurst.store(0);
    return wasActive && (!AnyPatch() || SetHooks(false));
}

bool Start()
{
    if (!Install())
    {
        pluginLog.Write("Combat hooks do not match stock code.");
        return false;
    }
    if (jc2::WatchGameplay("CutContentCombat::Gameplay", Suspend, Install, pluginLog.Enabled() ? pluginLog.Path() : nullptr))
        return true;
    Suspend();
    return false;
}

bool Supported()
{
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(game);
    if (!dos || dos->e_magic != IMAGE_DOS_SIGNATURE)
        return false;
    const auto* header = reinterpret_cast<const IMAGE_NT_HEADERS32*>(game + dos->e_lfanew);
    return header->Signature == IMAGE_NT_SIGNATURE && header->FileHeader.Machine == IMAGE_FILE_MACHINE_I386 &&
        header->FileHeader.TimeDateStamp == 0x4C1B5791 && header->OptionalHeader.SizeOfImage == 0x10D2000;
}
}

extern "C" __declspec(dllexport) void __cdecl InitializeASI()
{
    static LONG initialized{};
    if (InterlockedExchange(&initialized, 1))
        return;
    wchar_t executable[MAX_PATH]{};
    const DWORD length = GetModuleFileNameW(nullptr, executable, MAX_PATH);
    if (!length || length >= MAX_PATH)
        return;
    root = std::filesystem::path(executable).parent_path();
    const auto ini = jc2::SettingsFile(root, "jc2.cut-content-combat", L"JC2CutContentCombat.ini");
    pluginLog.Begin((root / L"JC2CutContentCombat.log").c_str(), jc2::logging::Enabled(ini.c_str(), L"General"));
    game = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    const bool supported = Supported();
    pluginLog.Write(supported ? "Cut Content Combat " MOD_VERSION " loaded." :
        "Cut Content Combat " MOD_VERSION " unsupported executable.");
    if (!supported)
        return;
    resumePlaneUpdate = At(planeUpdate + sizeof(planeStart));
    resumeMountExit = At(combat::mountExitSite + combat::mountExitLoad.size() + sizeof(mountExitCall));
    jc2::QueueStartup("CutContentCombat::Install", Start, pluginLog.Enabled() ? pluginLog.Path() : nullptr);
}
