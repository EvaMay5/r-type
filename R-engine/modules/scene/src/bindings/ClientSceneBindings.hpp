/*
** EPITECH PROJECT, 2026
** rtype
** File description:
** ClientSceneBindings
*/

#ifndef CLIENTSCENEBINDINGS_HPP_
#define CLIENTSCENEBINDINGS_HPP_

#include "SceneManager.hpp"

namespace rengine {
    class Engine;

    // Scene readers of the SFML modules (needs ResourceManager and SoundManager added):
    //   "Sprite": { "texture": "x.png", "z": 0, "rect": [x, y, w, h], "repeated": false }
    //   "ScrollingBackground": { "frameDuration": 50 }
    //   behavior { "type": "music", "file": "music.wav", "volume": 50 }
    //     sets the music: it keeps playing across scenes until a scene sets another
    //     file, or { "type": "music", "stop": true }.
    void registerClientSceneBindings(SceneManager &scenes, Engine &engine);
}

#endif /* !CLIENTSCENEBINDINGS_HPP_ */
