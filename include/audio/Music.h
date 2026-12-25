//claude: music
#pragma once
#include <string>
#include <SFML/Graphics.hpp> // sf::Time (the web stand-in only has the umbrella headers)

// Background music: one looping song at a time, plus short jingles that play once over it.
// A song id is a file name without ".mp3": assets/audio/music/<id>.mp3 on the computer,
// music/<id>.mp3 next to the page in the browser (streamed by the browser when it is needed).
// Which song each map plays is in data/music.txt.
namespace music {
    void play(const std::string& id);     // fade over to this looping song; nothing if it is already the song
    void playNow(const std::string& id);  // cut straight to this song (a trainer spots Marte, a battle starts)
    void jingle(const std::string& id);   // pause the song, play this once, then the song goes on
    void update(sf::Time dt);             // once per frame, from main.cpp
    std::string songForMap(const std::string& map_path); // from data/music.txt; "" = the map has none (keep what plays)
}
//claude: music done
