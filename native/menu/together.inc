// Play Together (together.hpp), included in native_menu.cpp before the screens of either edition, which show it in their own frame: what the page
// says and what its items do. How the two play is the leader's to choose; the one who follows sees it here.
namespace tg = together;
enum class TogetherGo { Invite, Friend, Cancel, Choose, Wait, Partner, Resume, Nothing };   // what its button does
struct TogetherIs {   // where things stand (the developer's pictures have their own)
    TogetherGo go = TogetherGo::Nothing;
    bool available = false, on = false, lead = true, level = false, theirLevel = false, local = false, overlay = false;
    int state = 0;                     // co-op's SessionState
    std::string me, them;
    int cast = -1, suit = 1;           // how the friend looks
    ScRules rules{};
};
bool SuitShows() { return !core::kDefinitive || !gameplay::heroes::Here(gameplay::heroes::kRosso); }   // else the row says who you play as
int TogetherWho() { return core::kDefinitive ? PickNow() : Cfg().plusSuit ? int(rendering::portraits::kSantaPlus) : int(rendering::portraits::kSantaHD); }

TogetherIs TogetherNow() {
    namespace co = gameplay::coop;
    const auto& c = Cfg();
    TogetherIs s;
    s.available = co::Available();
    s.on = co::Active();
    s.lead = co::Leading();
    s.level = game::InLevel();
    s.theirLevel = co::PartnerInLevel();
    s.local = co::Local();
    s.overlay = co::CanSteamInvite();
    s.state = co::SessionState();
    s.me = co::MyName();
    s.them = co::PartnerName().empty() ? std::string("your friend") : co::PartnerName();
    s.cast = co::PartnerCast();
    s.suit = co::PartnerSuit(c);
    s.rules = s.lead ? co::MyRules(c) : co::TeamNow().rules;
    s.go = !s.available ? TogetherGo::Nothing : s.on ? (s.level ? (co::CanGoToPartner() ? TogetherGo::Partner : TogetherGo::Resume) : s.lead ? TogetherGo::Choose : TogetherGo::Wait)
         : s.state ? TogetherGo::Cancel : s.local ? (co::FriendCount() ? TogetherGo::Friend : TogetherGo::Nothing) : s.overlay ? TogetherGo::Invite : TogetherGo::Nothing;
    return s;
}
std::string Capital(std::string s) { if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = char(s[0] - 32); return s; }

void FillTogether(tg::View& v, int focus, const TogetherIs& s) {
    using Go = TogetherGo;
    auto& c = Cfg();
    const std::string& them = s.them;
    v = {};
    // ---- the two of them
    auto& me = v.seat[0];
    auto& you = v.seat[1];
    me = { s.me, s.on && s.level ? "Playing" : s.on && s.lead ? "Picks the levels" : "Ready", s.on && s.lead ? "You Lead" : "", TogetherWho(), -1, true };
    if (s.on) you = { them, s.theirLevel ? "Playing" : s.level ? "In the menus" : s.lead ? "Ready" : "Picks the levels", s.lead ? "" : "Leads", s.cast >= 0 ? s.cast : TogetherWho() < 3 ? TogetherWho() : 1, s.suit, true };
    else you = { s.state ? Capital(them) : "Nobody Here Yet", s.state == 1 ? "Invited" : s.state == 2 ? "Joining their game" : !s.available ? "Steam is not available" : "This place is for a friend", "", TogetherWho() < 3 ? TogetherWho() : 1, 1, false };
    v.link = s.on ? 2 : s.state ? 1 : 0;
    // ---- the rows below them
    if (SuitShows()) {
        v.look = "Suit Colour";
        for (int k = 0; k < anim::skin::kSuitColours; ++k) {
            const int i = anim::skin::kSuitOrder[k];
            const uint8_t* q = anim::skin::SuitColourOf(i).rgb;
            const auto lit = [](int x) { return unsigned(std::min(255, x * 5 / 4)); };   // a little lighter than the cloth: they are small
            v.colours.push_back(i == anim::skin::kRainbow ? 0u : lit(q[0]) << 16 | lit(q[1]) << 8 | lit(q[2]));
            if (i == c.suit_colour) v.lookNow = k;
        }
    } else {
        v.look = "You Play As";
        v.looks = { "Default", "Santa", "Rosso" };
        v.lookNow = std::clamp(c.hero, 0, 2);
    }
    v.openShows = s.available && !s.on && !s.local && !s.level;
    v.open = c.coop_open;
    // ---- how they play
    v.mine = s.lead;
    v.rules = s.rules.team != 0;
    v.style = { "Free", "Team" };
    v.styleLine = { "The normal game, shared", c.fpsShell ? "Freeze, and thaw each other" : "Moves and goals for two" };
    v.styleNow = v.rules ? 1 : 0;
    v.head = "Made for Two";
    v.headTag = !v.rules ? "Only with Team" : !v.mine ? them + " chose these" : "";
    if (c.fpsShell) {   // v125: Blizzard's own (shooter/duo_math.hpp)
        shooter::duo::Rules r;
        shooter::duo::Unpack(s.rules.beasts, r);
        int thaw = 0;
        for (int i = 0; i < 3; ++i) if (shooter::duo::kThawTenths[i] == s.rules.ice) thaw = i;
        v.ruleCount = 4;
        v.rule[0] = { "Thaw Time", { "1 Second", "2 Seconds", "3 Seconds" }, thaw };
        v.rule[1] = { "Leave Together", {}, s.rules.exit };
        v.rule[2] = { "Tougher Creatures", {}, v.rules ? r.tough : c.coop_tough };
        v.rule[3] = { "Weapons for Both", {}, v.rules ? r.share : c.coop_share };
    } else {
    v.rule[0] = { "Bubble", { "Off", std::to_string(int(s.rules.limit)) + " a Level", "Always" }, std::clamp(int(s.rules.bubble), 0, 2) };
    v.rule[1] = { "Head Bounce", {}, s.rules.bounce };
    v.rule[2] = { "Twin Presents", {}, s.rules.twins };
    v.rule[3] = { "Leave Together", {}, s.rules.exit };
    v.rule[4] = { "Shared Combo", {}, s.rules.combo };
    v.rule[5] = { "Team Rank", {}, s.rules.rank };
    }
    v.both = c.fpsShell ? "Creatures, difficulty, presents, lives" : SuitShows() ? "Presents, lives, checkpoints, creatures" : "Presents, vegetables, lives, checkpoints, creatures";
    v.own = c.fpsShell ? "Health, ammo, moves, suit colour, music" : core::kDefinitive ? "Hero, moves, speed, camera, music" : "Moves, camera, suit colour, music";
    // ---- the buttons
    static const char* const kGoNames[] = { "Invite a Friend", "Invite a Friend", "Cancel", "Choose a Level", "", "", "Back to the Game", "Invite a Friend" };
    v.go = s.go == Go::Wait ? "Waiting for " + them : s.go == Go::Partner ? "Go to " + them : kGoNames[int(s.go)];
    v.goOff = s.go == Go::Wait || s.go == Go::Nothing;
    v.goOn = !v.goOff && s.go != Go::Cancel;
    v.leaveShows = s.on;
    v.dot = s.on ? 2 : s.state || !s.available || s.go == Go::Nothing ? 1 : 0;
    v.board = s.on ? "Connected" : s.state ? "Connecting" : !s.available ? "Steam is not available" : s.go == Go::Nothing ? s.local ? "No second game yet" : "The Steam overlay is off" : "Not connected";
    v.boardWhy = s.on ? s.lead || s.level ? "Best times and scores don't count" : "Your game goes where theirs goes"
               : s.state ? "This can take a moment" : !s.available ? "Start the game from Steam" : s.go == Go::Nothing ? s.local ? "Start the game once more on this PC" : "Your friend can pick Join Game on you" : v.open && !s.local ? "Friends can join you" : "";
    // ---- the words about what is looked at
    const std::string leads = Capital(them) + " leads and picks this for both of you.";
    static const wchar_t* const kSuits = L"The colour of your coat, trousers and hat. Your friend sees it too, unless you both wear the same one.";
    static const char* const kHeroes[3] = { "Each game with its own hero: Santa in his levels, Rosso in his.", "Santa runs through every level, Rosso's meadows too.", "Rosso hops through every level, Santa's snow too." };
    static const char* const kRuleWords[tg::kRules] = {
        "After a fall or a hit you float in a bubble until your friend touches it, and no life is lost. Off: it costs a life, as usual.",
        "Land on your friend's head to jump higher. Hold jump to go higher still.",
        "Three sparkling presents in every level that only open when you are both there. All three give a life.",
        "The level ends when you are both at the exit. Off: the first one there ends it for both.",
        "Presents that either of you picks up quickly count up together.",
        "A rank from S to D at the exit, for your presents. If you were both down at once, it is one lower." };
    static const char* const kIceWords[4] = {
        "Without health, or after a fall, you are frozen in ice, and no life is lost. Your friend stands beside you this long to thaw you. Both frozen: back to the checkpoint, and it costs a life.",
        "The level ends when you are both at the exit. Off: the first one there ends it for both.",
        "Creatures take more hits, because there are two of you shooting. Off: they are as they are for one.",
        "A new weapon that either of you finds is there for both." };
    const bool ice = c.fpsShell;
    switch (focus) {
    case tg::kLook:
        v.boxTitle = v.look;
        if (SuitShows()) { v.boxTag = Utf8(anim::skin::SuitColourOf(c.suit_colour).name); v.box = Utf8(kSuits); }
        else { v.boxTag = v.looks[size_t(v.lookNow)]; v.box = kHeroes[v.lookNow]; }
        break;
    case tg::kOpen:
        v.boxTitle = "Friends Can Join";
        v.box = v.open ? "While you play alone, a friend can pick Join Game on you in their Steam friends list." : "Only a friend you invite can join you.";
        break;
    case tg::kStyle:
        v.boxTitle = "How You Play";
        v.box = v.rules ? ice ? "Team: out of health you are frozen until your friend thaws you. Its rules are below." : "Team: you need each other. Each of its rules can be switched off." :
                ice ? "Free: the levels as they are, for two. Without health you lose a life, and go on from the checkpoint." : "Free: the levels as they are, for two. Everyone goes their own way, and a fall costs a life.";
        if (!v.mine) v.more = leads;
        break;
    case tg::kBack:
        v.boxTitle = "Back";
        v.box = s.level ? "To the pause menu." : s.on ? "To the main menu. You stay together." : "To the main menu.";
        break;
    case tg::kLeave:
        v.boxTitle = "Stop Playing Together";
        v.box = "Each of you goes on alone, from where you are now.";
        break;
    default:
        if (focus >= tg::kRule0 && focus < tg::kRule0 + v.ruleCount) {
            v.boxTitle = v.rule[focus - tg::kRule0].label;
            v.box = (ice ? kIceWords : kRuleWords)[focus - tg::kRule0];
            if (!v.mine) v.more = leads;
            break;
        }
        v.boxTitle = v.go;
        switch (s.go) {
        case Go::Invite: v.box = "Opens your Steam friends list. When your friend accepts, their game starts and they come in here."; v.more = std::string("You both need ") + (core::kDefinitive ? "Double Trouble Deluxe " : c.fpsShell ? "Blizzard " : "Rewrapped ") + core::VersionText() + "."; break;
        case Go::Friend: v.box = "Asks the other game on this PC to play with you."; break;
        case Go::Cancel: v.box = "Stops waiting for your friend."; break;
        case Go::Choose: v.box = "Pick a level and press Start: " + them + "'s game goes there too."; break;
        case Go::Partner: v.box = "Takes you to where they are in this level."; break;
        case Go::Resume: v.box = "You are playing with " + them + "."; break;
        default: v.boxTitle = "Play Together"; v.box = "Two of you in the same levels, each on your own PC.";
        }
    }
}

// What an item does. dir: left or right; part: the option clicked on; -1: none. False: nothing to change there.
bool ChangeTogether(tg::View& v, int f, int dir, int part) {
    auto& c = Cfg();
    const auto turn = [&](int now, int n) { return part >= 0 ? std::min(part, n - 1) : Wrap(now + dir, n); };
    if (f == tg::kLook) {
        const int to = turn(v.lookNow, int(v.colours.empty() ? v.looks.size() : v.colours.size()));
        if (v.colours.empty()) c.hero = to; else c.suit_colour = anim::skin::kSuitOrder[to];
    } else if (f == tg::kOpen) c.coop_open = !c.coop_open;
    else if (f == tg::kStyle || (f >= tg::kRule0 && f < tg::kRule0 + tg::kRules)) {
        if (!v.mine) { PlayMenuSound(4); return true; }
        static constexpr bool core::ModConfig::* kSwitch[tg::kRules] = { nullptr, &core::ModConfig::coop_bounce, &core::ModConfig::coop_twins, &core::ModConfig::coop_exit, &core::ModConfig::coop_combo, &core::ModConfig::coop_rank };
        const int i = f - tg::kRule0;
        if (c.fpsShell) {   // v125
            static constexpr bool core::ModConfig::* kIce[4] = { nullptr, &core::ModConfig::coop_exit, &core::ModConfig::coop_tough, &core::ModConfig::coop_share };
            if (f == tg::kStyle) c.coop_ice = turn(c.coop_ice ? 1 : 0, 2) == 1;
            else if (i == 0) c.coop_thaw = turn(c.coop_thaw, 3);
            else if (i < 4) c.*kIce[i] = !(c.*kIce[i]);
        } else if (f == tg::kStyle) c.coop_style = turn(c.coop_style, 2);
        else if (i == 0) c.coop_bubble = turn(c.coop_bubble, 3);
        else c.*kSwitch[i] = !(c.*kSwitch[i]);
    } else return false;
    PlayMenuSound(3);
    return true;
}
// Its button and the one that ends it. Choosing a level and going back are the screens' own affair: they are told.
TogetherGo PressTogether() {
    namespace co = gameplay::coop;
    const TogetherGo what = TogetherNow().go;
    PlayMenuSound(what == TogetherGo::Wait || what == TogetherGo::Nothing ? 4 : 0);
    switch (what) {
    case TogetherGo::Invite: co::SteamInvite(); break;
    case TogetherGo::Friend: co::PickFriend(0); break;
    case TogetherGo::Cancel: co::Leave(); break;
    case TogetherGo::Partner: co::GoToPartner(); break;
    default: break;
    }
    return what;
}

std::string ShotFriend() {   // the friend's name in the developer's pictures (SCIT_UI_FRIEND: another one, a long one)
    char b[40]{};
    return GetEnvironmentVariableA("SCIT_UI_FRIEND", b, sizeof b) && b[0] ? b : "Rosalind";
}
// Developer preview: SCIT_UI_TOGETHER=<0 alone, 1 invited, 2 together and leading, 3 together and following, 4 the same in a level, 5 no Steam>[t: the Team style].
TogetherIs TogetherShot() {
    char b[8]{};
    GetEnvironmentVariableA("SCIT_UI_TOGETHER", b, sizeof b);
    const int n = b[0] ? std::clamp(b[0] - '0', 0, 5) : 0;
    auto& c = Cfg();
    static bool set = false;
    if (!set) { set = true; if (c.fpsShell) c.coop_ice = b[1] == 't'; else c.coop_style = b[1] == 't'; }
    TogetherIs s;
    s.me = "Nicholas";
    s.them = n ? ShotFriend() : "your friend";
    s.available = n != 5;
    s.on = n >= 2 && n <= 4;
    s.state = n == 1 ? 1 : s.on ? 3 : 0;
    s.lead = n != 3 && n != 4;
    s.level = s.theirLevel = n == 4;
    s.suit = c.suit_colour == 1 ? 2 : 1;
    s.cast = core::kDefinitive ? (SuitShows() ? 2 : 4) : -1;
    s.rules = gameplay::coop::MyRules(c);
    static constexpr TogetherGo go[6] = { TogetherGo::Invite, TogetherGo::Cancel, TogetherGo::Choose, TogetherGo::Wait, TogetherGo::Partner, TogetherGo::Nothing };
    s.go = go[n];
    return s;
}
