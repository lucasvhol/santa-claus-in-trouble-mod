// The Definitive edition's lists (definitive_pages.inc) as the menu's groups. Included after Category in native_menu.cpp.
std::vector<Category> DefinitiveCategories() {
    std::vector<Category> v(16, Category{ L"", L"", {}, {} });
    const auto group = [&v](int id, const wchar_t* name, const wchar_t* help) {
        v[size_t(id)] = { name, help, {}, {} };
        for (size_t i = 0; i < Pages().size(); ++i) if (!wcscmp(Pages()[i].name, name)) v[size_t(id)].pages.push_back(int(i));
    };
    group(kNewGameGroup, L"Play", L"Which game, who you are and how fast. Kept for next time.");
    group(kMainGroup, L"General", L"Graphics, who you play as, and how fast.");
    group(0, L"Characters", L"How Santa and Rosso look and move.");
    group(4, L"Moves", L"Ways to move, a dash, an attack and a finder. All off: as the games came.");
    group(1, L"World", L"The sky, the mist and the scenery round the levels.");
    group(2, L"Camera & Controls", L"The camera, the mouse and the controller.");
    group(3, L"Display", L"Screen mode, frame rate and picture quality.");
    group(9, L"Sound", L"Volumes and the soundtrack.");
    group(5, L"Co-op", L"Beta: play together with a Steam friend who has this mod.");
    for (const wchar_t* also : { L"Co-op style", L"Together" })
        for (size_t i = 0; i < Pages().size(); ++i) if (!wcscmp(Pages()[i].name, also)) v[5].pages.push_back(int(i));
    return v;
}
