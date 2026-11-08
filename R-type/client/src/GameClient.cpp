/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GameClient
*/

#include <array>
#include <cmath>
#include <algorithm>
#include <iostream>
#include <sstream>
#include <string_view>
#include <unordered_set>
#include "GameClient.hpp"
#include "BossVisual.hpp"
#include "Charge.hpp"
#include "ChargeVisual.hpp"
#include "ChargeVisualSystem.hpp"
#include "HitFlash.hpp"
#include "Interpolation.hpp"
#include "Movement.hpp"
#include "NetworkIdentity.hpp"
#include "PlayerShip.hpp"
#include "StateAnimation.hpp"
#include "Sprite.hpp"
#include "Text.hpp"
#include "Transform.hpp"
#include "ResourceManager.hpp"
#include "SoundManager.hpp"
#include "GraphicsManager.hpp"
#include "NetworkManager.hpp"
#include "OnKeyPressed.hpp"
#include "SceneManager.hpp"

namespace {
    constexpr int SHIP_W = 33;
    constexpr int SHIP_H = 17;
    constexpr double RENDER_DRIFT_CORRECTION = 0.02;
    constexpr std::size_t MAX_PENDING_INPUTS = 120;
    constexpr float MENU_TOP = 170.f;
    constexpr float MENU_ROW_HEIGHT = 26.f;
    constexpr float STATUS_Y = 415.f;
    constexpr float LEVEL_Y = 105.f;
    constexpr float LEVEL_HINT_Y = 160.f;
    constexpr int BOSS_W = 260;
    constexpr int BOSS_H = 140;
    constexpr float BOSS_SCALE = 0.75f;
    constexpr float BOSS_MISSILE_SCALE = 0.6f;

    // One sprite-sheet row per ship color, indexed by the player's lobby slot.
    std::shared_ptr<const rengine::AnimationSet> shipAnimations(int row)
    {
        return std::make_shared<const rengine::AnimationSet>(rengine::AnimationSet{
            {"idle", rengine::AnimationClip(SHIP_W, SHIP_H, {{2, row}}, 0)},
            {"tiltUp", rengine::AnimationClip(SHIP_W, SHIP_H, {{3, row}, {4, row}}, 300, false)},
            {"tiltDown", rengine::AnimationClip(SHIP_W, SHIP_H, {{1, row}, {0, row}}, 300, false)},
        });
    }

    std::vector<sf::IntRect> bossFrames()
    {
        std::vector<sf::IntRect> frames;
        std::vector<int> const order = {0, 1, 2, 3, 4, 5, 6, 7, 6, 5, 4, 3, 2, 1};

        for (int i : order)
            frames.emplace_back(sf::Vector2i{2 + (i % 2) * 264, 3 + (i / 2) * 143},
                                sf::Vector2i{BOSS_W, BOSS_H});
        return frames;
    }

    // Bio-mechanical boss sheet (bio_boss.gif): 4 columns x 9 rows of 155x204 frames. Row 0 is
    // the closed chest; going down column 0, the chest opens and a creature emerges.
    constexpr int BIO_BOSS_W = 155;
    constexpr int BIO_BOSS_H = 204;
    constexpr std::array<int, 4> BIO_BOSS_COLUMNS = {27, 189, 351, 513};
    constexpr std::array<int, 9> BIO_BOSS_ROWS = {2, 217, 430, 644, 861, 1073, 1285, 1498, 1711};
    constexpr int BOSS_BAR_WIDTH = 300;
    constexpr int BOSS_BAR_SOURCE_WIDTH = 48;

    sf::IntRect bioBossFrame(std::size_t column, std::size_t row)
    {
        return {{BIO_BOSS_COLUMNS[column], BIO_BOSS_ROWS[row]}, {BIO_BOSS_W, BIO_BOSS_H}};
    }

    std::vector<sf::IntRect> bioBossColumn(std::vector<std::size_t> const &rows)
    {
        std::vector<sf::IntRect> frames;

        for (auto row : rows)
            frames.push_back(bioBossFrame(0, row));
        return frames;
    }

    std::vector<sf::IntRect> bioBossRow(std::size_t row, std::vector<std::size_t> const &columns)
    {
        std::vector<sf::IntRect> frames;

        for (auto column : columns)
            frames.push_back(bioBossFrame(column, row));
        return frames;
    }

    rengine::AnimationSet bioBossAnimations()
    {
        return {
            {"idle", rengine::AnimationClip(bioBossRow(0, {0, 1, 2, 3}), 160)},
            {"open", rengine::AnimationClip(bioBossColumn({1, 2, 3, 4, 5, 6, 7, 8}), 80, false)},
            {"openIdle", rengine::AnimationClip(bioBossRow(8, {0, 1, 2, 3, 2, 1}), 90)},
            {"close", rengine::AnimationClip(bioBossColumn({7, 6, 5, 4, 3, 2, 1, 0}), 80, false)},
        };
    }

    rengine::AnimationSet orbAnimations()
    {
        std::vector<sf::IntRect> frames;

        for (int i = 0; i < 9; ++i)
            frames.emplace_back(sf::Vector2i{508 + 18 * i, 2045}, sf::Vector2i{16, 16});
        return {{"spin", rengine::AnimationClip(std::move(frames), 50)}};
    }

    rengine::AnimationSet spinnerAnimations()
    {
        std::vector<sf::IntRect> frames;

        for (int x : {576, 599, 623, 646})
            frames.emplace_back(sf::Vector2i{x, 2063}, sf::Vector2i{22, 21});
        return {{"spin", rengine::AnimationClip(std::move(frames), 70)}};
    }

    rengine::AnimationSet explosionAnimations()
    {
        std::vector<sf::IntRect> frames;

        for (int x : {130, 162, 194, 228, 261, 294})
            frames.emplace_back(sf::Vector2i{x, 1}, sf::Vector2i{32, 32});
        return {{"blast", rengine::AnimationClip(std::move(frames), 60, false)}};
    }

    rengine::AnimationSet bigExplosionAnimations()
    {
        std::vector<sf::IntRect> frames;

        for (int x : {130, 196, 260})
            frames.emplace_back(sf::Vector2i{x, 34}, sf::Vector2i{64, 64});
        for (int i = 0; i < 6; ++i)
            frames.emplace_back(sf::Vector2i{1 + 65 * i, 99}, sf::Vector2i{64, 64});
        return {{"blast", rengine::AnimationClip(std::move(frames), 55, false)}};
    }

    // charge.gif: particles converging into the ship's nose, 8 frames of 33x32.
    rengine::AnimationSet chargeGlowClips()
    {
        return {{"charge", rengine::AnimationClip(0, 51, 33, 32, 8, 50)}};
    }

    // charge.gif: one 2-frame right-facing beam per charge level, growing with the level.
    rengine::AnimationSet beamAnimations()
    {
        struct Row
        {
            int y;
            int x1;
            int x2;
        };
        constexpr std::array<Row, rtype::charge::MAX_LEVEL> rows = {{
            {103, 232, 249},
            {120, 200, 233},
            {136, 168, 217},
            {154, 136, 201},
            {170, 104, 185},
        }};
        rengine::AnimationSet set;

        for (std::uint8_t level = 1; level <= rtype::charge::MAX_LEVEL; ++level) {
            auto const &row = rows[level - 1];
            auto const &spec = rtype::charge::beam(level);
            sf::Vector2i const size{static_cast<int>(spec.width), static_cast<int>(spec.height)};
            set.emplace(
                rtype::ChargeVisualSystem::beamClip(level),
                rengine::AnimationClip({{{row.x1, row.y}, size}, {{row.x2, row.y}, size}}, 80));
        }
        return set;
    }
}

namespace {
    using Clips = std::vector<std::string>;

    sf::IntRect rect(int x, int y, int w, int h)
    {
        return {{x, y}, {w, h}};
    }

    std::shared_ptr<const Clips> clips(Clips names)
    {
        return std::make_shared<const Clips>(std::move(names));
    }

    // zigzag.gif: a spinning bug, 2 rows of 8 frames of 33x34.
    rengine::AnimationSet zigzagAnimations()
    {
        std::vector<sf::IntRect> frames;

        for (int row = 0; row < 2; ++row)
            for (int i = 0; i < 8; ++i)
                frames.push_back(rect(i * 33, row * 34, 33, 34));
        return {{"spin", rengine::AnimationClip(std::move(frames), 55)}};
    }

    // seeker.gif: an armoured eye turning on itself, 7 frames per half turn.
    rengine::AnimationSet seekerAnimations()
    {
        constexpr std::array<int, 7> CENTERS = {16, 49, 82, 115, 148, 181, 214};
        std::vector<sf::IntRect> frames;

        for (int x : CENTERS)
            frames.push_back(rect(x - 16, 0, 32, 28));
        for (auto it = CENTERS.rbegin(); it != CENTERS.rend(); ++it)
            frames.push_back(rect(*it - 16, 37, 32, 28));
        return {{"spin", rengine::AnimationClip(std::move(frames), 70)}};
    }

    // walker.gif: row 0 walks (6 frames left, 6 right), row 1 aims upwards.
    rengine::AnimationSet walkerAnimations()
    {
        constexpr std::array<int, 12> WALK = {1,   34,  67,  100, 133, 166,
                                              200, 234, 267, 299, 332, 366};
        std::vector<sf::IntRect> left;
        std::vector<sf::IntRect> right;

        for (std::size_t i = 0; i < WALK.size(); ++i)
            (i < 6 ? left : right).push_back(rect(WALK[i], 0, 32, 28));
        auto pose = [](int x, int y = 0, int w = 32, int h = 28) {
            return rengine::AnimationClip({rect(x, y, w, h)}, 0);
        };
        return {
            {"walkLeft", rengine::AnimationClip(std::move(left), 110)},
            {"walkRight", rengine::AnimationClip(std::move(right), 110)},
            {"aimLeft", pose(1)},
            {"aimRight", pose(366)},
            {"aimDiagonalLeft", pose(164, 30, 32, 30)},
            {"aimDiagonalRight", pose(201, 30, 32, 30)},
            {"aimUpLeft", pose(100, 30, 32, 30)},
            {"aimUpRight", pose(266, 30, 32, 30)},
        };
    }

    // walker.gif, under the walker: rockets in 16 headings (see net::ROCKET_DIRECTIONS).
    rengine::AnimationSet rocketAnimations()
    {
        constexpr std::array<std::array<int, 4>, rtype::net::ROCKET_DIRECTIONS> FRAMES = {{
            {235, 78, 15, 6},
            {235, 86, 14, 9},
            {221, 86, 12, 12},
            {209, 86, 10, 13},
            {200, 86, 7, 13},
            {179, 86, 10, 13},
            {165, 86, 12, 12},
            {149, 86, 14, 9},
            {148, 78, 15, 6},
            {149, 67, 14, 9},
            {165, 64, 12, 12},
            {179, 63, 10, 13},
            {200, 63, 7, 13},
            {209, 63, 10, 13},
            {221, 64, 12, 12},
            {235, 67, 14, 9},
        }};
        rengine::AnimationSet set;

        for (std::size_t i = 0; i < FRAMES.size(); ++i) {
            auto const &[x, y, w, h] = FRAMES[i];
            set.emplace(std::to_string(i), rengine::AnimationClip({rect(x, y, w, h)}, 0));
        }
        return set;
    }

    std::shared_ptr<const Clips> rocketClips()
    {
        Clips names;

        for (std::size_t i = 0; i < rtype::net::ROCKET_DIRECTIONS; ++i)
            names.push_back(std::to_string(i));
        return clips(std::move(names));
    }

    // mine.gif: a grey shell rolling (frames 8-11) that opens on a glowing core (0-3).
    rengine::AnimationSet mineAnimations()
    {
        auto frames = [](std::vector<int> const &indices) {
            std::vector<sf::IntRect> out;
            for (int i : indices)
                out.push_back(rect(1 + 17 * i, 2, 16, 14));
            return out;
        };
        return {
            {"closed", rengine::AnimationClip(frames({8, 9, 10, 11}), 120)},
            {"armed", rengine::AnimationClip(frames({1, 2, 3, 2}), 70)},
        };
    }

    // hopper.gif: a jumping robot, left-facing poses on the left half of the sheet.
    rengine::AnimationSet hopperAnimations()
    {
        auto pose = [](int x, int y) { return rengine::AnimationClip({rect(x, y, 32, 32)}, 0); };
        return {
            {"standLeft", pose(1, 1)},     {"crouchLeft", pose(34, 1)},
            {"jumpLeft", pose(34, 34)},    {"standRight", pose(167, 1)},
            {"crouchRight", pose(134, 1)}, {"jumpRight", pose(134, 34)},
        };
    }

    // gunship.gif (r-typesheet24 mirrored to face left): a heavy ship whose maw opens and
    // closes, 5 frames of 48x48 from right to left.
    rengine::AnimationSet gunshipAnimations()
    {
        std::vector<sf::IntRect> frames;

        for (int i : {0, 1, 2, 3, 4, 3, 2, 1})
            frames.push_back(rect(269 - 65 * i, 9, 48, 48));
        return {{"idle", rengine::AnimationClip(std::move(frames), 110)}};
    }

    // powerups.png: one row of 2 frames of 16x16 per net::PowerUpKind.
    rengine::AnimationSet powerUpAnimations()
    {
        return {
            {"extraShot", rengine::AnimationClip(0, 0, 16, 16, 2, 200)},
            {"damage", rengine::AnimationClip(0, 16, 16, 16, 2, 200)},
            {"speed", rengine::AnimationClip(0, 32, 16, 16, 2, 200)},
        };
    }

    rengine::AnimationSet warshipAnimations()
    {
        return {
            {"dim", rengine::AnimationClip({rect(191, 2, 176, 144)}, 0)},
            {"lit", rengine::AnimationClip({rect(2, 2, 176, 144)}, 0)},
        };
    }

    rengine::AnimationSet warshipPodAnimations()
    {
        constexpr std::array<std::array<int, 2>, rtype::net::WARSHIP_POD_DIRECTIONS> FRAMES = {{
            {114, 21},
            {145, 25},
            {177, 27},
            {211, 25},
            {246, 21},
        }};
        rengine::AnimationSet set;

        for (std::size_t i = 0; i < FRAMES.size(); ++i) {
            auto const [x, w] = FRAMES[i];
            int const pad = (27 - w) / 2;
            set.emplace(std::to_string(i), rengine::AnimationClip({rect(x - pad, 363, 27, 24)}, 0));
        }
        return set;
    }

    std::shared_ptr<const Clips> warshipPodClips()
    {
        Clips names;

        for (std::size_t i = 0; i < rtype::net::WARSHIP_POD_DIRECTIONS; ++i)
            names.push_back(std::to_string(i));
        return clips(std::move(names));
    }

    // plasma.gif: a pulsing fire ball, 4 sizes.
    rengine::AnimationSet plasmaAnimations()
    {
        std::vector<sf::IntRect> frames;

        for (int x : {189, 206, 223, 240, 223, 206})
            frames.push_back(rect(x - 7, 139, 14, 14));
        return {{"pulse", rengine::AnimationClip(std::move(frames), 60)}};
    }
}

void rtype::GameClient::loadEnemyVisuals()
{
    using net::EntityType;
    auto &resources = _engine.getModule<rengine::ResourceManager>();
    auto set = [](rengine::AnimationSet animations) {
        return std::make_shared<const rengine::AnimationSet>(std::move(animations));
    };
    auto const walker = resources.loadTexture("walker.gif");

    _visuals.emplace(EntityType::Zigzag, Visual{.texture = resources.loadTexture("zigzag.gif"),
                                                .animations = set(zigzagAnimations()),
                                                .clip = "spin",
                                                .hitFlash = true});
    _visuals.emplace(EntityType::Seeker, Visual{.texture = resources.loadTexture("seeker.gif"),
                                                .animations = set(seekerAnimations()),
                                                .clip = "spin",
                                                .hitFlash = true});
    _visuals.emplace(EntityType::Walker,
                     Visual{.texture = walker,
                            .animations = set(walkerAnimations()),
                            .clip = "walkLeft",
                            .stateClips = clips({"walkLeft", "walkRight", "aimLeft", "aimRight",
                                                 "aimDiagonalLeft", "aimDiagonalRight", "aimUpLeft",
                                                 "aimUpRight"}),
                            .hitFlash = true});
    _visuals.emplace(EntityType::Mine, Visual{.texture = resources.loadTexture("mine.gif"),
                                              .animations = set(mineAnimations()),
                                              .clip = "closed",
                                              .stateClips = clips({"closed", "armed"}),
                                              .scale = 1.5f,
                                              .hitFlash = true});
    _visuals.emplace(EntityType::Hopper,
                     Visual{.texture = resources.loadTexture("hopper.gif"),
                            .animations = set(hopperAnimations()),
                            .clip = "standLeft",
                            .stateClips = clips({"standLeft", "crouchLeft", "jumpLeft",
                                                 "standRight", "crouchRight", "jumpRight"}),
                            .hitFlash = true});
    _visuals.emplace(EntityType::Gunship, Visual{.texture = resources.loadTexture("gunship.gif"),
                                                 .animations = set(gunshipAnimations()),
                                                 .clip = "idle",
                                                 .scale = 1.5f,
                                                 .zIndex = 1,
                                                 .hitFlash = true});
    _visuals.emplace(EntityType::Rocket, Visual{.texture = walker,
                                                .animations = set(rocketAnimations()),
                                                .clip = "0",
                                                .stateClips = rocketClips(),
                                                .zIndex = 2});
    auto const warship = resources.loadTexture("warship.gif");
    _visuals.emplace(EntityType::Warship, Visual{.texture = warship,
                                                 .animations = set(warshipAnimations()),
                                                 .clip = "dim",
                                                 .stateClips = clips({"dim", "lit"}),
                                                 .zIndex = 1,
                                                 .hitFlash = true});
    _visuals.emplace(EntityType::WarshipPod, Visual{.texture = warship,
                                                    .animations = set(warshipPodAnimations()),
                                                    .clip = "2",
                                                    .stateClips = warshipPodClips(),
                                                    .zIndex = 2});
    _visuals.emplace(EntityType::Plasma, Visual{.texture = resources.loadTexture("plasma.gif"),
                                                .animations = set(plasmaAnimations()),
                                                .clip = "pulse",
                                                .zIndex = 2});
    _visuals.emplace(EntityType::PowerUp,
                     Visual{.texture = resources.loadTexture("powerups.png"),
                            .animations = set(powerUpAnimations()),
                            .clip = "extraShot",
                            .stateClips = clips({"extraShot", "damage", "speed"}),
                            .scale = 1.5f,
                            .zIndex = 2});
}

rtype::GameClient::GameClient(rengine::Engine &engine) :
    _engine(engine),
    _playerTexture(engine.getModule<rengine::ResourceManager>().loadTexture("player.gif")),
    _enemyTexture(engine.getModule<rengine::ResourceManager>().loadTexture("enemy.gif")),
    _missileTexture(engine.getModule<rengine::ResourceManager>().loadTexture("missile.png")),
    _bossTexture(engine.getModule<rengine::ResourceManager>().loadTexture("boss.gif")),
    _bossMissileTexture(
        engine.getModule<rengine::ResourceManager>().loadTexture("boss_missile.gif")),
    _bioBossTexture(engine.getModule<rengine::ResourceManager>().loadTexture("bio_boss.gif")),
    _explosionTexture(engine.getModule<rengine::ResourceManager>().loadTexture("explosions.gif")),
    _effectsTexture(engine.getModule<rengine::ResourceManager>().loadTexture("effects.gif")),
    _chargeTexture(engine.getModule<rengine::ResourceManager>().loadTexture("charge.gif")),
    _shootSound(engine.getModule<rengine::ResourceManager>().loadSound("CMN.BD_00013.wav")),
    _font(engine.getModule<rengine::ResourceManager>().loadFont("fonts/r-type.otf")),
    _shipAnimations({shipAnimations(0), shipAnimations(1), shipAnimations(2), shipAnimations(3)}),
    _enemyAnimations(std::make_shared<const rengine::AnimationSet>(rengine::AnimationSet{
        {"fly", rengine::AnimationClip(0, 0, 33, 36, 8, 100)},
    })),
    _bossAnimations(std::make_shared<const rengine::AnimationSet>(rengine::AnimationSet{
        {"idle", rengine::AnimationClip(bossFrames(), 120)},
    })),
    _bossMissileAnimations(std::make_shared<const rengine::AnimationSet>(rengine::AnimationSet{
        {"spin", rengine::AnimationClip(
                     {{{1, 3}, {32, 28}}, {{35, 3}, {32, 28}}, {{69, 3}, {32, 28}}}, 80)},
    })),
    _bioBossAnimations(std::make_shared<const rengine::AnimationSet>(bioBossAnimations())),
    _orbAnimations(std::make_shared<const rengine::AnimationSet>(orbAnimations())),
    _spinnerAnimations(std::make_shared<const rengine::AnimationSet>(spinnerAnimations())),
    _explosionAnimations(std::make_shared<const rengine::AnimationSet>(explosionAnimations())),
    _bigExplosionAnimations(
        std::make_shared<const rengine::AnimationSet>(bigExplosionAnimations())),
    _chargeGlowAnimations(std::make_shared<const rengine::AnimationSet>(chargeGlowClips())),
    _beamAnimations(std::make_shared<const rengine::AnimationSet>(beamAnimations()))
{
    _engine.getEventBus().subscribe<rengine::OnKeyPressed>(
        [this](rengine::OnKeyPressed const &e) { onKey(e.event.code); });
    for (std::size_t i = 0; i < MENU_ROWS; ++i)
        _menuRows.push_back(spawnText(MENU_TOP + i * MENU_ROW_HEIGHT, 18));
    _statusRow = spawnText(STATUS_Y, 12);
    _levelRow = spawnText(LEVEL_Y, 40);
    _levelHintRow = spawnText(LEVEL_HINT_Y, 14);
    loadEnemyVisuals();
    requestScene(MENU_SCENE);
}

std::size_t rtype::GameClient::spawnText(float y, int size)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t e = r.spawnEntity();
    rengine::Text text("", _font, size);

    text.centered = true;
    text.zIndex = 10;
    r.addComponent(e, rengine::Transform(net::WORLD_WIDTH / 2.f, y));
    r.addComponent(e, std::move(text));
    return e;
}

void rtype::GameClient::onKey(sf::Keyboard::Key key)
{
    using Key = sf::Keyboard::Key;

    if (key == Key::F10)
        cycleColorblindMode();
    else if (key == Key::Escape && _room)
        leaveRoom();
    else if (key == Key::Escape)
        _engine.quit();
    else if (key == Key::Enter && inMenu())
        selectEntry();
    else if (key == Key::Enter)
        toggleReady();
    else if (key == Key::Up && inMenu())
        moveSelection(-1);
    else if (key == Key::Down && inMenu())
        moveSelection(1);
    else if (key == Key::Left && inWaitingRoom() && isOwner())
        changeLevel(-1);
    else if (key == Key::Right && inWaitingRoom() && isOwner())
        changeLevel(1);
}

void rtype::GameClient::changeLevel(int delta)
{
    int const count = net::LEVEL_COUNT;
    int const current = shownLevel() - 1;

    _wantLevel = static_cast<std::uint8_t>((current + delta + count) % count + 1);
    _nextLobbyRequest = {};
}

void rtype::GameClient::moveSelection(int delta)
{
    std::size_t const entries = _rooms.size() + 1;

    _selected = (_selected + entries + delta) % entries;
}

void rtype::GameClient::selectEntry()
{
    _leftRoom.reset();
    _banner.clear();
    if (_selected == 0)
        _request = net::encode(net::RoomCreatePacket{static_cast<std::uint8_t>(net::MAX_PLAYERS)});
    else
        _request = net::encode(net::RoomJoinPacket{_rooms[_selected - 1].roomId});
    _nextLobbyRequest = {};
}

void rtype::GameClient::leaveRoom()
{
    if (!_room)
        return;
    _leftRoom = _room->roomId;
    _engine.getModule<rengine::NetworkManager>().send(net::encode(net::PacketType::RoomLeave));
    resetWorld();
    _room.reset();
    _wantReady = false;
    _wantLevel.reset();
    _banner.clear();
    _nextLobbyRequest = {};
    requestScene(MENU_SCENE);
}

void rtype::GameClient::updateMenu()
{
    auto &texts = _engine.getRegistry().getComponents<rengine::Text>();
    std::size_t const entries = _rooms.size() + 1;
    std::size_t const first = _selected >= MENU_ROWS ? _selected - MENU_ROWS + 1 : 0;

    for (std::size_t row = 0; row < MENU_ROWS; ++row) {
        auto &text = *texts[_menuRows[row]];
        std::size_t const index = first + row;
        text.visible = inMenu() && index < entries;
        if (!text.visible)
            continue;
        std::ostringstream line;
        bool joinable = true;
        if (index == 0) {
            line << "Create a room";
        } else {
            auto const &room = _rooms[index - 1];
            bool const full = room.players >= room.maxPlayers;
            joinable = room.phase == net::RoomPhase::Waiting && !full;
            line << "Room " << room.roomId << "   " << int(room.players) << "/"
                 << int(room.maxPlayers) << "   "
                 << (room.phase == net::RoomPhase::InGame ? "in game"
                     : full                               ? "full"
                                                          : "waiting");
        }
        bool const selected = index == _selected;
        text.str = line.str();
        text.color = selected   ? sf::Color::Yellow
                     : joinable ? sf::Color::White
                                : sf::Color(140, 140, 140);
    }
    auto &level = *texts[_levelRow];
    auto &levelHint = *texts[_levelHintRow];
    level.visible = inWaitingRoom();
    levelHint.visible = inWaitingRoom();
    if (inWaitingRoom()) {
        level.str = "level " + std::to_string(shownLevel());
        level.color = isOwner() ? sf::Color::Yellow : sf::Color::White;
        levelHint.str =
            isOwner() ? "left and right to change the level" : "the room owner chooses the level";
    }
    auto &status = *texts[_statusRow];
    status.visible = !isPlaying();
    status.str = statusText();
}

void rtype::GameClient::cycleColorblindMode()
{
    using Mode = rengine::ColorBlindMode;
    auto &graphics = _engine.getModule<rengine::GraphicsManager>();
    Mode next = Mode::None;

    switch (graphics.getColorblindMode()) {
    case Mode::None:
        next = Mode::PROTANOPIA;
        break;
    case Mode::PROTANOPIA:
        next = Mode::DEUTERANOPIA;
        break;
    case Mode::DEUTERANOPIA:
        next = Mode::TRITANOPIA;
        break;
    case Mode::TRITANOPIA:
        next = Mode::None;
        break;
    }
    graphics.setColorblindMode(next);
    printColorblindMode();
}

void rtype::GameClient::printColorblindMode()
{
    using Mode = rengine::ColorBlindMode;
    auto const &graphics = _engine.getModule<rengine::GraphicsManager>();
    std::string_view name = "none";

    switch (graphics.getColorblindMode()) {
    case Mode::None:
        name = "none";
        break;
    case Mode::PROTANOPIA:
        name = "protanopia";
        break;
    case Mode::DEUTERANOPIA:
        name = "deuteranopia";
        break;
    case Mode::TRITANOPIA:
        name = "tritanopia";
        break;
    }
    std::cout << "Colorblind filter: " << name << std::endl;
}

void rtype::GameClient::requestScene(std::string const &name)
{
    if (name.empty() || name == _scene)
        return;
    _scene = name;
    _engine.getModule<rengine::SceneManager>().changeScene(name);
}

void rtype::GameClient::onWelcome(std::uint32_t clientId)
{
    if (!_clientId)
        std::cout << "[Client] connected as client " << clientId << std::endl;
    _clientId = clientId;
    touch();
}

void rtype::GameClient::resetConnection()
{
    _connectingSince = Clock::now();
    _connectHintShown = false;
    resetWorld();
    _clientId.reset();
    _room.reset();
    _wantReady = false;
    _wantLevel.reset();
    _rooms.clear();
    _selected = 0;
    _request.reset();
    _leftRoom.reset();
    requestScene(MENU_SCENE);
}

void rtype::GameClient::resetWorld()
{
    if (_localShip)
        killEntity(*_localShip);
    for (auto const &[netId, remote] : _remotes)
        if (remote.entity)
            killEntity(*remote.entity);
    updateBossBar(std::nullopt);
    _localShip.reset();
    _pendingInputs.clear();
    _shipSpeed = SHIP_SPEED;
    _localChargeTicks = 0;
    _remotes.clear();
    _renderTime.reset();
    _localNetId.reset();
    _lastSnapshotTick.reset();
}

void rtype::GameClient::onRoomList(net::RoomListPacket const &list)
{
    if (_room)
        return;
    _rooms = list.rooms;
    _selected = std::min(_selected, _rooms.size());
}

void rtype::GameClient::onRoomState(net::RoomStatePacket const &state)
{
    if (_leftRoom == state.roomId) {
        _engine.getModule<rengine::NetworkManager>().send(net::encode(net::PacketType::RoomLeave));
        return;
    }
    auto const me =
        std::find_if(state.members.begin(), state.members.end(),
                     [this](net::RoomMember const &m) { return m.clientId == _clientId; });
    if (me == state.members.end())
        return;
    bool const wasPlaying = _room && _room->phase == net::RoomPhase::InGame;

    if (!_room)
        _banner.clear();
    _room = state;
    _request.reset();
    if (!isOwner() || _wantLevel == state.level)
        _wantLevel.reset();
    requestScene(state.scene);
    if (state.phase == net::RoomPhase::InGame && me->shipNetId != 0 &&
        _localNetId != me->shipNetId) {
        resetWorld();
        _localNetId = me->shipNetId;
    } else if (state.phase == net::RoomPhase::Waiting && wasPlaying) {
        std::cout << "[Client] game over" << std::endl;
        resetWorld();
        _wantReady = false;
        _wantLevel.reset();
    }
}

void rtype::GameClient::onRoomError(net::RoomErrorPacket const &error)
{
    _request.reset();
    switch (error.code) {
    case net::RoomErrorCode::RoomNotFound:
        _banner = "this room does not exist anymore";
        break;
    case net::RoomErrorCode::RoomFull:
        _banner = "this room is full";
        break;
    case net::RoomErrorCode::GameInProgress:
        _banner = "a game is in progress in this room";
        break;
    case net::RoomErrorCode::TooManyRooms:
        _banner = "the server cannot host more rooms";
        break;
    default:
        _banner = "lobby error";
        break;
    }
}

void rtype::GameClient::toggleReady()
{
    if (!_room || _room->phase != net::RoomPhase::Waiting)
        return;
    _wantReady = !_wantReady;
    _nextLobbyRequest = {};
}

void rtype::GameClient::updateLobby()
{
    auto const now = Clock::now();

    updateTitle();
    updateMenu();
    if (connectingTooLong() && !_connectHintShown) {
        _connectHintShown = true;
        std::cerr << "[Client] no answer from " << serverAddress() << " after "
                  << CONNECT_HINT_DELAY.count() << " s. Check the server address, that UDP port "
                  << _engine.getModule<rengine::NetworkManager>().remoteEndpoint().port()
                  << " is open in the server's firewall, and that the client and the server are "
                     "built from the same version (protocol "
                  << int(net::VERSION) << ")." << std::endl;
    }
    if (!isConnected() || now < _nextLobbyRequest)
        return;
    _nextLobbyRequest = now + LOBBY_RETRY;
    auto &network = _engine.getModule<rengine::NetworkManager>();
    if (!_room && _request)
        network.send(*_request);
    if (inWaitingRoom() && _wantLevel)
        network.send(net::encode(net::SelectLevelPacket{*_wantLevel}));
    if (!_room)
        network.send(net::encode(net::PacketType::RoomListRequest));
    else if (_room->phase == net::RoomPhase::Waiting)
        network.send(net::encode(net::ReadyPacket{_wantReady}));
}

std::string rtype::GameClient::statusText() const
{
    std::ostringstream status;

    if (!isConnected()) {
        if (connectingTooLong())
            status << "no answer from " << serverAddress() << ", see the console";
        else
            status << "connecting to the server...";
    } else if (!_room) {
        status << (_request ? "joining..." : "up and down to choose, enter to select, esc to quit");
    } else if (_room->phase == net::RoomPhase::Waiting) {
        std::size_t ready = 0;
        for (auto const &m : _room->members)
            ready += m.ready;
        status << "room " << _room->roomId << ", " << _room->members.size() << "/"
               << int(_room->maxPlayers) << " players, " << ready << " ready.   enter to "
               << (_wantReady ? "cancel" : "get ready") << ", esc to leave";
    } else {
        status << "in game" << (_localShip ? "" : ", destroyed") << ".   esc to leave";
    }
    if (!_banner.empty())
        status << ".   " << _banner;
    return status.str();
}

void rtype::GameClient::updateTitle()
{
    std::string const title = "R-Type | " + statusText();

    if (title != _title) {
        _title = title;
        _engine.getModule<rengine::GraphicsManager>().setTitle(_title);
    }
}

std::string rtype::GameClient::serverAddress() const
{
    auto const &server = _engine.getModule<rengine::NetworkManager>().remoteEndpoint();

    return server.address().to_string() + " port " + std::to_string(server.port());
}

bool rtype::GameClient::connectingTooLong() const
{
    return !isConnected() && Clock::now() - _connectingSince >= CONNECT_HINT_DELAY;
}

bool rtype::GameClient::shouldSendConnect()
{
    auto const now = Clock::now();

    if (isConnected() || now - _lastConnectAttempt < CONNECT_RETRY)
        return false;
    _lastConnectAttempt = now;
    return true;
}

void rtype::GameClient::applySnapshot(net::SnapshotPacket const &snapshot)
{
    if (!_localNetId)
        return;
    if (_lastSnapshotTick && static_cast<std::int32_t>(snapshot.tick - *_lastSnapshotTick) <= 0)
        return;
    _lastSnapshotTick = snapshot.tick;
    _shipSpeed = snapshot.shipSpeed;

    double const time = snapshot.tick / static_cast<double>(net::TICK_RATE);
    std::unordered_set<std::uint32_t> seen;

    _latestServerTime = time;
    if (!_renderTime || std::abs(*_renderTime - (time - INTERPOLATION_DELAY)) > RENDER_RESYNC)
        _renderTime = time - INTERPOLATION_DELAY;
    for (auto const &state : snapshot.entities) {
        rengine::Vector2f const position{state.x, state.y};
        seen.insert(state.netId);
        if (state.netId == _localNetId) {
            if (!_localShip) {
                _localShip = spawn(state.netId, state.type, position, state.state);
                _predicted = position;
            }
            reconcile(position, snapshot.ackInput);
            continue;
        }
        auto [it, inserted] = _remotes.try_emplace(state.netId, Remote{.type = state.type});
        it->second.samples.push_back({time, position, state.state, state.health});
    }
    if (_localShip && !seen.contains(*_localNetId)) {
        killEntity(*_localShip);
        _localShip.reset();
        _pendingInputs.clear();
    }
    for (auto &[netId, remote] : _remotes)
        if (!remote.despawnAt && !seen.contains(netId))
            remote.despawnAt = time;
}

void rtype::GameClient::predict(std::uint32_t sequence, std::uint8_t keys)
{
    if (!_localShip)
        return;
    _pendingInputs.emplace_back(sequence, keys);
    if (_pendingInputs.size() > MAX_PENDING_INPUTS)
        _pendingInputs.pop_front();
    _predicted = applyMove(_predicted, keys, area(), _shipSpeed);
    moveEntity(*_localShip, _predicted);
    // Charge is shown from local input so the glow reacts without waiting for the server.
    _localChargeTicks =
        (keys & net::Shoot) ? std::min(_localChargeTicks + 1, charge::FULL_TICKS) : 0;
    setChargeLevel(*_localShip, charge::levelFor(_localChargeTicks));
}

void rtype::GameClient::reconcile(rengine::Vector2f server, std::uint32_t ackInput)
{
    while (!_pendingInputs.empty() &&
           static_cast<std::int32_t>(_pendingInputs.front().first - ackInput) <= 0)
        _pendingInputs.pop_front();
    for (auto const &[sequence, keys] : _pendingInputs)
        server = applyMove(server, keys, area(), _shipSpeed);
    if (server == _predicted)
        return;
    _predicted = server;
    moveEntity(*_localShip, server);
}

void rtype::GameClient::updateRemotes(float dt)
{
    if (!_renderTime)
        return;
    double &now = *_renderTime;
    std::optional<std::uint8_t> bossHealth;
    now += dt;
    now += (_latestServerTime - INTERPOLATION_DELAY - now) * RENDER_DRIFT_CORRECTION;

    for (auto it = _remotes.begin(); it != _remotes.end();) {
        auto &remote = it->second;
        auto &samples = remote.samples;
        if (remote.despawnAt && now >= *remote.despawnAt) {
            if (remote.entity)
                killEntity(*remote.entity);
            it = _remotes.erase(it);
            continue;
        }
        while (samples.size() >= 2 && samples[1].time <= now)
            samples.pop_front();
        if (samples.empty() || samples.front().time > now) {
            ++it;
            continue;
        }
        rengine::Vector2f position = samples.front().position;
        if (samples.size() >= 2) {
            auto const &from = samples[0];
            auto const &to = samples[1];
            position =
                from.position + (to.position - from.position) *
                                    static_cast<float>((now - from.time) / (to.time - from.time));
        }
        if (remote.entity)
            moveEntity(*remote.entity, position);
        else
            remote.entity = spawn(it->first, remote.type, position, samples.front().state);
        applyState(*remote.entity, samples.front());
        if ((remote.type == net::EntityType::Boss || remote.type == net::EntityType::BioBoss ||
             remote.type == net::EntityType::Warship) &&
            samples.front().health > 0)
            bossHealth = std::max(bossHealth.value_or(0), samples.front().health);
        ++it;
    }
    updateBossBar(bossHealth);
}

void rtype::GameClient::applyState(std::size_t entity, Sample const &sample)
{
    auto &r = _engine.getRegistry();
    auto &visuals = r.getComponents<BossVisual>();
    auto &flashes = r.getComponents<HitFlash>();
    auto &stateAnimations = r.getComponents<StateAnimation>();

    if (entity < visuals.size() && visuals[entity])
        visuals[entity]->state = sample.state;
    if (entity < stateAnimations.size() && stateAnimations[entity])
        stateAnimations[entity]->state = sample.state;
    if (entity < flashes.size() && flashes[entity])
        flashes[entity]->onHealth(sample.health);
    setChargeLevel(entity, sample.state);
}

void rtype::GameClient::setChargeLevel(std::size_t entity, std::uint8_t level)
{
    auto &levels = _engine.getRegistry().getComponents<ChargeLevel>();

    if (entity < levels.size() && levels[entity])
        levels[entity]->level = level;
}

void rtype::GameClient::updateBossBar(std::optional<std::uint8_t> health)
{
    auto &r = _engine.getRegistry();

    if (!health) {
        if (_bossBar)
            killEntity(*_bossBar);
        _bossBar.reset();
        return;
    }
    if (!_bossBar) {
        rengine::entity_t bar = r.spawnEntity();
        r.addComponent(bar, rengine::Transform((area().x - BOSS_BAR_WIDTH) / 2.f, 8.f));
        r.addComponent(bar, rengine::Sprite(_effectsTexture, 1, 41, BOSS_BAR_SOURCE_WIDTH, 4, 100));
        _bossBar = bar;
    }
    auto &transforms = r.getComponents<rengine::Transform>();
    if (*_bossBar < transforms.size() && transforms[*_bossBar])
        transforms[*_bossBar]->scale = {BOSS_BAR_WIDTH * (*health / 100.f) / BOSS_BAR_SOURCE_WIDTH,
                                        2.f};
}

rengine::Vector2f rtype::GameClient::area() const
{
    return _engine.getConfig().worldSize;
}

void rtype::GameClient::moveEntity(std::size_t entity, rengine::Vector2f position)
{
    auto &interpolations = _engine.getRegistry().getComponents<rengine::Interpolation>();

    if (entity >= interpolations.size() || !interpolations[entity])
        return;
    interpolations[entity]->from = interpolations[entity]->to;
    interpolations[entity]->to = position;
}

void rtype::GameClient::killEntity(std::size_t entity)
{
    auto &r = _engine.getRegistry();
    r.killEntity(r.entityFromIndex(entity));
}

std::size_t rtype::GameClient::spawn(std::uint32_t netId, net::EntityType type,
                                     rengine::Vector2f position, std::uint8_t state)
{
    auto &r = _engine.getRegistry();
    rengine::entity_t e = r.spawnEntity();

    r.addComponent(e, rengine::NetworkIdentity(netId, static_cast<std::uint8_t>(type)));
    r.addComponent(e, rengine::Transform(position.x, position.y));
    r.addComponent(e, rengine::Interpolation(position, 0.f));
    switch (type) {
    case net::EntityType::Player:
        r.addComponent(e, rengine::Sprite(_playerTexture));
        r.addComponent(e,
                       rengine::Animation(_shipAnimations[state % _shipAnimations.size()], "idle"));
        r.addComponent(e, PlayerShip{});
        r.addComponent(e, ChargeLevel{});
        break;
    case net::EntityType::Enemy:
        r.addComponent(e, rengine::Sprite(_enemyTexture));
        r.addComponent(e, rengine::Animation(_enemyAnimations, "fly"));
        r.addComponent(e, HitFlash{});
        break;
    case net::EntityType::PlayerMissile:
        r.addComponent(e, rengine::Sprite(_missileTexture));
        _engine.getModule<rengine::SoundManager>().play(
            {.sound = _shootSound, .volume = 20.f, .pitch = 1.2f});
        break;
    case net::EntityType::ChargedMissile:
        r.addComponent(e, rengine::Sprite(_chargeTexture, 3));
        r.addComponent(e, rengine::Animation(_beamAnimations, ChargeVisualSystem::beamClip(1)));
        r.addComponent(e, ChargeLevel{});
        _engine.getModule<rengine::SoundManager>().play(
            {.sound = _shootSound, .volume = 40.f, .pitch = 0.75f});
        break;
    case net::EntityType::EnemyMissile:
        r.addComponent(e, rengine::Sprite(_missileTexture));
        break;
    case net::EntityType::Boss:
        r.getComponents<rengine::Transform>()[e]->scale = {BOSS_SCALE, BOSS_SCALE};
        r.addComponent(e, rengine::Sprite(_bossTexture));
        r.addComponent(e, rengine::Animation(_bossAnimations, "idle"));
        r.addComponent(e, HitFlash{});
        break;
    case net::EntityType::BossMissile:
        r.getComponents<rengine::Transform>()[e]->scale = {BOSS_MISSILE_SCALE, BOSS_MISSILE_SCALE};
        r.addComponent(e, rengine::Sprite(_bossMissileTexture));
        r.addComponent(e, rengine::Animation(_bossMissileAnimations, "spin"));
        break;
    case net::EntityType::BioBoss:
        r.addComponent(e, rengine::Sprite(_bioBossTexture, 1));
        r.addComponent(e, rengine::Animation(_bioBossAnimations, "idle"));
        r.addComponent(e, BossVisual{});
        break;
    case net::EntityType::BioBossFireball:
        r.addComponent(e, rengine::Sprite(_bioBossTexture, 544, 2000, 16, 15, 2));
        break;
    case net::EntityType::BioBossOrb:
        r.addComponent(e, rengine::Sprite(_bioBossTexture, 2));
        r.addComponent(e, rengine::Animation(_orbAnimations, "spin"));
        break;
    case net::EntityType::BioBossSpinner:
        r.addComponent(e, rengine::Sprite(_bioBossTexture, 2));
        r.addComponent(e, rengine::Animation(_spinnerAnimations, "spin"));
        break;
    case net::EntityType::Explosion:
    case net::EntityType::BigExplosion: {
        bool const big = type == net::EntityType::BigExplosion;
        r.addComponent(e, rengine::Sprite(_explosionTexture, 5));
        r.addComponent(
            e, rengine::Animation(big ? _bigExplosionAnimations : _explosionAnimations, "blast"));
        _engine.getModule<rengine::SoundManager>().play(
            {.sound = _shootSound, .volume = big ? 45.f : 30.f, .pitch = big ? 0.45f : 0.7f});
        break;
    }
    default: {
        auto const visual = _visuals.find(type);
        if (visual == _visuals.end()) {
            r.addComponent(e, rengine::Sprite(rengine::ResourceManager::DEFAULT_TEXTURE));
            break;
        }
        Visual const &v = visual->second;
        r.getComponents<rengine::Transform>()[e]->scale = {v.scale, v.scale};
        r.addComponent(e, rengine::Sprite(v.texture, v.zIndex));
        r.addComponent(e, rengine::Animation(v.animations, v.clip));
        if (v.stateClips)
            r.addComponent(e, StateAnimation{.clips = v.stateClips});
        if (v.hitFlash)
            r.addComponent(e, HitFlash{});
        break;
    }
    }
    return e;
}
