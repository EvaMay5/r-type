/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** GameClient
*/

#ifndef GAMECLIENT_HPP_
#define GAMECLIENT_HPP_

#include <array>
#include <chrono>
#include <cstdint>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include <SFML/Window/Keyboard.hpp>
#include "Engine.hpp"
#include "Animation.hpp"
#include "Vector2.hpp"
#include "ResourceId.hpp"
#include "Protocol.hpp"
#include "Movement.hpp"

namespace rtype {
    class GameClient
    {
    public:
        using Clock = std::chrono::steady_clock;
        static constexpr auto CONNECT_RETRY = std::chrono::milliseconds(500);
        static constexpr auto CONNECT_HINT_DELAY = std::chrono::seconds(5);
        static constexpr auto SERVER_TIMEOUT = std::chrono::seconds(5);
        static constexpr auto LOBBY_RETRY = std::chrono::milliseconds(500);
        static constexpr double INTERPOLATION_DELAY = 0.1;
        static constexpr double RENDER_RESYNC = 0.25;
        static constexpr auto MENU_SCENE = "menu";
        static constexpr std::size_t MENU_ROWS = 9;

        explicit GameClient(rengine::Engine &engine);

        bool isConnected() const { return _clientId.has_value(); }
        bool isPlaying() const { return _localNetId.has_value(); }
        std::optional<std::uint32_t> localNetId() const { return _localNetId; }
        void onWelcome(std::uint32_t clientId);
        void resetConnection();
        void requestScene(std::string const &name);

        void onRoomList(net::RoomListPacket const &list);
        void onRoomState(net::RoomStatePacket const &state);
        void onRoomError(net::RoomErrorPacket const &error);
        void toggleReady();
        void leaveRoom();
        void updateLobby();

        bool shouldSendConnect();
        std::uint32_t nextInputSequence() { return ++_inputSequence; }
        void touch() { _lastPacket = Clock::now(); }
        bool hasTimedOut() const
        {
            return isConnected() && Clock::now() - _lastPacket > SERVER_TIMEOUT;
        }

        void applySnapshot(net::SnapshotPacket const &snapshot);
        void predict(std::uint32_t sequence, std::uint8_t keys);
        void updateRemotes(float dt);

        rengine::TextureId chargeTexture() const { return _chargeTexture; }
        std::shared_ptr<const rengine::AnimationSet> chargeGlowAnimations() const
        {
            return _chargeGlowAnimations;
        }

    private:
        void cycleColorblindMode();
        void printColorblindMode();

        struct Sample
        {
            double time;
            rengine::Vector2f position;
            std::uint8_t state;
            std::uint8_t health;
        };

        // How a data-driven entity type looks: its sheet, clips and the clip of each state.
        struct Visual
        {
            rengine::TextureId texture;
            std::shared_ptr<const rengine::AnimationSet> animations;
            std::string clip;
            std::shared_ptr<const std::vector<std::string>> stateClips = nullptr;
            float scale = 1.f;
            int zIndex = 0;
            bool hitFlash = false;
        };

        struct Remote
        {
            net::EntityType type;
            std::deque<Sample> samples;
            std::optional<std::size_t> entity;
            std::optional<double> despawnAt;
        };

        rengine::Engine &_engine;
        std::optional<std::uint32_t> _clientId;
        std::optional<net::RoomStatePacket> _room;
        bool _wantReady = false;
        std::optional<std::uint8_t> _wantLevel;
        Clock::time_point _nextLobbyRequest{};
        std::vector<net::RoomInfo> _rooms;
        std::size_t _selected = 0;
        std::optional<std::vector<std::uint8_t>> _request;
        std::optional<std::uint16_t> _leftRoom;
        std::vector<std::size_t> _menuRows;
        std::size_t _statusRow = 0;
        std::size_t _levelRow = 0;
        std::size_t _levelHintRow = 0;
        std::string _banner;
        std::string _title;
        std::string _scene;
        std::optional<std::uint32_t> _localNetId;
        std::optional<std::uint32_t> _lastSnapshotTick;
        std::uint32_t _inputSequence = 0;
        Clock::time_point _lastConnectAttempt{};
        Clock::time_point _connectingSince = Clock::now();
        bool _connectHintShown = false;
        Clock::time_point _lastPacket{};

        std::optional<std::size_t> _localShip;
        rengine::Vector2f _predicted;
        float _shipSpeed = SHIP_SPEED;
        std::deque<std::pair<std::uint32_t, std::uint8_t>> _pendingInputs;
        unsigned int _localChargeTicks = 0;

        std::unordered_map<std::uint32_t, Remote> _remotes;
        std::optional<double> _renderTime;
        double _latestServerTime = 0;

        rengine::TextureId _playerTexture;
        rengine::TextureId _enemyTexture;
        rengine::TextureId _missileTexture;
        rengine::TextureId _bossTexture;
        rengine::TextureId _bossMissileTexture;
        rengine::TextureId _bioBossTexture;
        rengine::TextureId _explosionTexture;
        rengine::TextureId _effectsTexture;
        rengine::TextureId _chargeTexture;
        rengine::SoundId _shootSound;
        rengine::FontId _font;
        std::array<std::shared_ptr<const rengine::AnimationSet>, net::MAX_PLAYERS> _shipAnimations;
        std::shared_ptr<const rengine::AnimationSet> _enemyAnimations;
        std::shared_ptr<const rengine::AnimationSet> _bossAnimations;
        std::shared_ptr<const rengine::AnimationSet> _bossMissileAnimations;
        std::shared_ptr<const rengine::AnimationSet> _bioBossAnimations;
        std::shared_ptr<const rengine::AnimationSet> _orbAnimations;
        std::shared_ptr<const rengine::AnimationSet> _spinnerAnimations;
        std::shared_ptr<const rengine::AnimationSet> _explosionAnimations;
        std::shared_ptr<const rengine::AnimationSet> _bigExplosionAnimations;
        std::shared_ptr<const rengine::AnimationSet> _chargeGlowAnimations;
        std::shared_ptr<const rengine::AnimationSet> _beamAnimations;
        std::unordered_map<net::EntityType, Visual> _visuals;
        std::optional<std::size_t> _bossBar;

        rengine::Vector2f area() const;
        void resetWorld();
        void updateTitle();
        void updateMenu();
        void onKey(sf::Keyboard::Key key);
        void moveSelection(int delta);
        void changeLevel(int delta);
        bool isOwner() const { return _room && _clientId == _room->ownerClientId; }
        bool inWaitingRoom() const { return _room && _room->phase == net::RoomPhase::Waiting; }
        std::uint8_t shownLevel() const { return _wantLevel.value_or(_room ? _room->level : 1); }
        void selectEntry();
        bool inMenu() const { return isConnected() && !_room; }
        std::string statusText() const;
        std::string serverAddress() const;
        bool connectingTooLong() const;
        std::size_t spawnText(float y, int size);
        void reconcile(rengine::Vector2f server, std::uint32_t ackInput);
        void moveEntity(std::size_t entity, rengine::Vector2f position);
        void killEntity(std::size_t entity);
        void applyState(std::size_t entity, Sample const &sample);
        void setChargeLevel(std::size_t entity, std::uint8_t level);
        void updateBossBar(std::optional<std::uint8_t> health);
        std::size_t spawn(std::uint32_t netId, net::EntityType type, rengine::Vector2f position,
                          std::uint8_t state = 0);
        void loadEnemyVisuals();
        std::size_t spawn(std::uint32_t netId, net::EntityType type, rengine::Vector2f position);
    };
}

#endif /* !GAMECLIENT_HPP_ */
