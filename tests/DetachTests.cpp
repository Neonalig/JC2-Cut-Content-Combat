#include "Detach.h"
#include "JC2GameplayPatches.h"

int wmain(int argc, wchar_t** argv)
{
    using combat::CanDetachMountedGun;
    if (!CanDetachMountedGun(2, 4, false, true))
        return 1;
    if (CanDetachMountedGun(2, 4, false, false) || CanDetachMountedGun(2, 4, true, true))
        return 2;
    if (CanDetachMountedGun(0, 4, false, true) || CanDetachMountedGun(1, 4, false, true) ||
        CanDetachMountedGun(3, 4, false, true) || CanDetachMountedGun(2, 9, false, true) ||
        CanDetachMountedGun(2, 12, false, true))
        return 3;

    constexpr DWORD offset = combat::mountExitSite - 0x400000;
    auto stock = combat::mountExitLoad;
    if (argc > 1)
    {
        const auto file = LoadLibraryExW(argv[1], nullptr, LOAD_LIBRARY_AS_IMAGE_RESOURCE);
        if (!file)
            return 4;
        const auto* image = reinterpret_cast<const BYTE*>(reinterpret_cast<uintptr_t>(file) & ~uintptr_t{3});
        std::memcpy(stock.data(), image + offset, stock.size());
        FreeLibrary(file);
        if (stock != combat::mountExitLoad)
            return 5;
    }

    auto* image = static_cast<BYTE*>(VirtualAlloc(nullptr, offset + 4096, MEM_RESERVE | MEM_COMMIT,
        PAGE_EXECUTE_READWRITE));
    if (!image)
        return 6;
    auto* site = image + offset;
    std::memcpy(site, stock.data(), stock.size());
    const auto* target = site + 32;
    jc2::Patch patches[]{{combat::mountExitSite, target, 0xE9, combat::mountExitLoad, stock.size()}};
    jc2::HookTiming timing;
    const bool installed = jc2::WriteGameplayPatches(image, patches, true, timing) &&
        site[0] == 0xE9 && site[1] == 27 && site[2] == 0 && site[3] == 0 && site[4] == 0 && site[5] == 0x90;
    const bool restored = jc2::WriteGameplayPatches(image, patches, false, timing) &&
        !std::memcmp(site, stock.data(), stock.size());
    VirtualFree(image, 0, MEM_RELEASE);
    return installed && restored ? 0 : 7;
}
