#include <Windows.h>
#include "Grenade.h"
#include "JC2Gameplay.h"
#include "JC2GameplayPatches.h"
#include "JC2Handlers.h"
#include "JC2Logging.h"
#include "JC2Startup.h"
#include <atomic>
#include <filesystem>
#include <mutex>

namespace {
constexpr DWORD preferredBase = 0x400000;
constexpr DWORD inputSite = 0x5DD24D, grenadeInput = 0x6322D0, actionRead = 0x984140;
constexpr DWORD velocitySite = 0x606854, grenadeTable = 0xEB439C;
constexpr DWORD characterTable = 0xEB881C, inventoryTable = 0xEBA66C, weaponTable = 0xEB455C;
constexpr DWORD weaponTypeLookup = 0x4FFEA0, weaponRegistry = 0x11917F4, playerManager = 0x118FB24;
constexpr unsigned throwGrenade = 15;
BYTE* game{};
wchar_t logPath[MAX_PATH]{};
bool requireFineAim = true;
std::atomic<bool> active{};
std::atomic<unsigned> generation{};
std::mutex requestMutex;
combat::LaunchRequest request;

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

const BYTE* SingleWeapon(const BYTE* owner, bool checkExplosive)
{
    const auto* inventory = Read<const BYTE*>(owner, 0x484);
    if (!inventory || Read<const BYTE*>(inventory, 0) != At(inventoryTable) ||
        Read<const BYTE*>(inventory, 0xC8) != owner || (checkExplosive && Read<unsigned>(inventory, 0xE4)))
        return nullptr;
    const auto mode = Read<unsigned>(inventory, 0x64);
    return combat::SingleHand(mode) ? Read<const BYTE*>(inventory, 0x3C + (mode - 1) * 8) : nullptr;
}

bool IsSignatureGun(const BYTE* weapon)
{
    const auto* registry = Read<const BYTE*>(At(weaponRegistry), 0);
    if (!registry || !weapon || Read<const BYTE*>(weapon, 0) != At(weaponTable))
        return false;
    const auto* definition = Read<const BYTE*>(weapon, 0x224);
    if (!definition)
        return false;
    using FindType = unsigned(__thiscall*)(const BYTE*, const char*);
    const auto signatureType = reinterpret_cast<FindType>(At(weaponTypeLookup))(registry, "Signature Gun");
    return signatureType != ~0u && Read<unsigned>(definition, 0) == signatureType;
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

void ObserveInput(const BYTE* owner, BYTE* input)
{
    const auto observedGeneration = generation.load();
    __try
    {
        const auto* player = LocalPlayer(owner);
        if (!player || !input || !input[0x20] || !jc2::ReadGameplayState(game).Active())
            return;
        using ReadAction = const BYTE*(__thiscall*)(BYTE*, unsigned);
        const auto* action = reinterpret_cast<ReadAction>(At(actionRead))(input, throwGrenade);
        if (!action || (action[3] & 7u) != 2)
            return;
        const auto aimMode = Read<unsigned>(player, 0x300);
        const auto* weapon = SingleWeapon(owner, true);
        const bool eligible = (!requireFineAim || (aimMode >= 1 && aimMode <= 3)) && IsSignatureGun(weapon);
        QueueRequest(eligible ? combat::LaunchRequest{owner, weapon, GetTickCount()} : combat::LaunchRequest{},
            observedGeneration);
    }
    __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION || GetExceptionCode() == EXCEPTION_IN_PAGE_ERROR ?
        EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
    {
        jc2::logging::Write(logPath, "Could not read the Signature Grenade input state.");
    }
}

void __fastcall GrenadeInput(BYTE* controller, void*, const BYTE* owner, BYTE* input)
{
    const jc2::HandlerScope handler("CutContentCombat::GrenadeInput");
    if (active.load())
        ObserveInput(owner, input);
    using NativeInput = void(__thiscall*)(BYTE*, const BYTE*, BYTE*);
    reinterpret_cast<NativeInput>(At(grenadeInput))(controller, owner, input);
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
        if (ConsumeRequest(owner, weapon) && active.load() && combat::Accelerate(*velocity))
            jc2::logging::Write(logPath, "Increased the Signature Gun grenade's launch speed.");
    }
    __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION || GetExceptionCode() == EXCEPTION_IN_PAGE_ERROR ?
        EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
    {
        jc2::logging::Write(logPath, "Could not read the Signature Grenade launch state.");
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

bool SetHooks(bool enable)
{
    jc2::Patch patches[]{
        {inputSite, reinterpret_cast<const void*>(&GrenadeInput), 0xE8, {0xE8}, 5},
        {velocitySite, reinterpret_cast<const void*>(&VelocityStore), 0xE8, {0xF3, 0x0F, 0x11, 0x4D, 0xE4}, 5}
    };
    const DWORD relative = grenadeInput - inputSite - 5;
    std::memcpy(patches[0].expected.data() + 1, &relative, sizeof(relative));
    jc2::HookTiming timing;
    return jc2::WriteGameplayPatches(game, patches, enable, timing);
}

bool Install()
{
    if (active.load() || std::memcmp(At(velocitySite - 5), velocityContext, sizeof(velocityContext)) ||
        std::memcmp(At(0x82531D), aimModeStore, sizeof(aimModeStore)) ||
        std::memcmp(At(weaponTypeLookup), typeStart, sizeof(typeStart)) ||
        std::memcmp(At(0x76F9B0), typeGetter, sizeof(typeGetter)) ||
        std::memcmp(At(inputSite - 4), inputContext, sizeof(inputContext)) || !SetHooks(true))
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
    return wasActive && SetHooks(false);
}

bool Start()
{
    if (!Install())
    {
        jc2::logging::Write(logPath, "Signature Grenade hooks do not match stock code.");
        return false;
    }
    if (jc2::WatchGameplay("CutContentCombat::Gameplay", Suspend, Install, logPath))
    {
        jc2::logging::Write(logPath, "Installed Signature Grenade Throw.");
        return true;
    }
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
    const auto folder = std::filesystem::path(executable).parent_path();
    const auto ini = folder / L"JC2CutContentCombat.ini";
    const bool enabled = GetPrivateProfileIntW(L"General", L"Enabled", 1, ini.c_str()) &&
        GetPrivateProfileIntW(L"General", L"SignatureGrenadeThrow", 1, ini.c_str());
    if (jc2::logging::Enabled(ini.c_str(), L"General"))
    {
        wcscpy_s(logPath, (folder / L"JC2CutContentCombat.log").c_str());
        DeleteFileW(logPath);
    }
    game = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    const bool supported = Supported();
    if (!supported || !enabled)
    {
        jc2::logging::Write(logPath, !supported ? "Cut Content Combat " MOD_VERSION " unsupported executable." :
            "Cut Content Combat " MOD_VERSION " disabled.");
        return;
    }
    requireFineAim = GetPrivateProfileIntW(L"General", L"RequireFineAim", 1, ini.c_str()) != 0;
    jc2::QueueStartup("CutContentCombat::Install", Start, logPath);
}
