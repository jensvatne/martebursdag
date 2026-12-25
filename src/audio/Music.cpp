//claude: music
#include "audio/Music.h"
#include <fstream>
#include <iostream>
#include <map>

// Two players ("slots"): 0 = the looping song, 1 = a jingle.
// On the computer they are sf::Music; in the browser they are the page's own <audio> elements
// (the SDL stand-in for SFML has no sound); the native test build of the stand-in is silent.
#if defined(__EMSCRIPTEN__)
#include <emscripten.h>

//claude: hidden tab (the music pauses while the tab is hidden, so two open tabs never play over each other)
EM_JS(void, js_music_start, (int slot, const char* url, int loop, double volume), {
    var m = Module.marteMusic;
    if (!m) {
        m = Module.marteMusic = { slots: [null, null] };
        document.addEventListener('visibilitychange', function () {
            m.slots.forEach(function (a) {
                if (!a) return;
                if (document.hidden) { if (!a.paused) { a.marteHidden = true; a.pause(); } }
                else if (a.marteHidden) { a.marteHidden = false; if (!a.marteHeld) a.play().catch(function () {}); }
            });
        });
    }
    var old = m.slots[slot];
    if (old) { old.marteHeld = true; old.pause(); old.removeAttribute('src'); old.load(); }
    var a = new Audio(UTF8ToString(url));
    a.loop = !!loop;
    a.volume = volume;
    a.onerror = function () { a.marteFailed = true; console.warn('Fant ikke musikken', a.src); };
    m.slots[slot] = a;
    var start = function () {
        a.play().catch(function (e) {
            if (!e || e.name !== 'NotAllowedError') return;
            // the browser only allows sound after a key press or a click: try again on the first one
            var retry = function () {
                window.removeEventListener('keydown', retry, true);
                window.removeEventListener('pointerdown', retry, true);
                if (m.slots[slot] === a && !a.marteHeld) start();
            };
            window.addEventListener('keydown', retry, true);
            window.addEventListener('pointerdown', retry, true);
        });
    };
    start();
});
//claude: hidden tab done
EM_JS(void, js_music_stop, (int slot), {
    var m = Module.marteMusic; var a = m && m.slots[slot];
    if (a) { a.marteHeld = true; a.pause(); a.removeAttribute('src'); a.load(); m.slots[slot] = null; }
});
EM_JS(void, js_music_pause, (int slot), {
    var m = Module.marteMusic; var a = m && m.slots[slot];
    if (a) { a.marteHeld = true; a.pause(); }
});
EM_JS(void, js_music_resume, (int slot), {
    var m = Module.marteMusic; var a = m && m.slots[slot];
    if (a) { a.marteHeld = false; a.play().catch(function () {}); }
});
EM_JS(void, js_music_volume, (int slot, double volume), {
    var m = Module.marteMusic; var a = m && m.slots[slot];
    if (a) a.volume = volume;
});
EM_JS(int, js_music_finished, (int slot), {
    var m = Module.marteMusic; var a = m && m.slots[slot];
    return (!a || a.ended || a.marteFailed) ? 1 : 0;
});

namespace {
    void backendStart(int slot, const std::string& id, bool loop, float volume) {
        js_music_start(slot, ("music/" + id + ".mp3").c_str(), loop ? 1 : 0, volume);
    }
    void backendStop(int slot) { js_music_stop(slot); }
    void backendPause(int slot) { js_music_pause(slot); }
    void backendResume(int slot) { js_music_resume(slot); }
    void backendVolume(int slot, float volume) { js_music_volume(slot, volume); }
    bool backendFinished(int slot) { return js_music_finished(slot) != 0; }
}

#elif !defined(MARTE_SFML_SHIM)
#include <SFML/Audio/Music.hpp>

namespace {
    // never deleted: sf::Music must not outlive SFML's audio device at program exit
    sf::Music* const slots = new sf::Music[2];
    bool failed[2] = {false, false};

    void backendStart(int slot, const std::string& id, bool loop, float volume) {
        sf::Music& music = slots[slot];
        music.stop();
        failed[slot] = !music.openFromFile("assets/audio/music/" + id + ".mp3");
        if (failed[slot]) { std::cerr << "music: can't open assets/audio/music/" << id << ".mp3\n"; return; }
        music.setLooping(loop);
        music.setVolume(volume * 100.f);
        music.play();
    }
    void backendStop(int slot) { slots[slot].stop(); }
    void backendPause(int slot) { slots[slot].pause(); }
    void backendResume(int slot) { if (!failed[slot]) slots[slot].play(); }
    void backendVolume(int slot, float volume) { slots[slot].setVolume(volume * 100.f); }
    bool backendFinished(int slot) { return failed[slot] || slots[slot].getStatus() == sf::SoundSource::Status::Stopped; }
}

#else
namespace {
    void backendStart(int, const std::string&, bool, float) {}
    void backendStop(int) {}
    void backendPause(int) {}
    void backendResume(int) {}
    void backendVolume(int, float) {}
    bool backendFinished(int) { return true; }
}
#endif

namespace {
    constexpr int song_slot = 0;
    constexpr int jingle_slot = 1;
    constexpr float master_volume = 0.6f;   // 0..1
    constexpr float fade_out_time = 0.5f;   // seconds for the old song to fade out before the new one starts

    std::string current;        // the song loaded in the song slot ("" = none)
    std::string wanted;         // the song that should play; update() fades over to it
    float fade = 1.f;           // volume factor of the current song while it fades out
    bool jingle_playing = false;

    void startSong(const std::string& id) {
        backendStop(song_slot);
        current = id;
        fade = 1.f;
        if (!id.empty()) backendStart(song_slot, id, true, master_volume);
    }
}

namespace music {

void play(const std::string& id) {
    wanted = id;
}

void playNow(const std::string& id) {
    wanted = id;
    if (jingle_playing) {
        backendStop(jingle_slot);
        jingle_playing = false;
        if (id == current) backendResume(song_slot);
    }
    if (id != current) startSong(id);
    else if (fade < 1.f) { fade = 1.f; backendVolume(song_slot, master_volume); }
}

void jingle(const std::string& id) {
    if (!current.empty()) backendPause(song_slot);
    backendStart(jingle_slot, id, false, master_volume);
    jingle_playing = true;
}

void update(sf::Time dt) {
    if (jingle_playing) {
        if (!backendFinished(jingle_slot)) return;
        jingle_playing = false;
        // the song goes on where it was; if another song was asked for meanwhile, that one starts
        if (wanted == current) { fade = 1.f; backendVolume(song_slot, master_volume); backendResume(song_slot); }
        else startSong(wanted);
        return;
    }

    if (wanted == current) {
        if (fade < 1.f) { fade = 1.f; backendVolume(song_slot, master_volume); } // asked back before it faded out
        return;
    }
    if (current.empty()) { startSong(wanted); return; }

    fade -= dt.asSeconds() / fade_out_time;
    if (fade <= 0.f) startSong(wanted);
    else backendVolume(song_slot, fade * master_volume);
}

std::string songForMap(const std::string& map_path) {
    // data/music.txt: "map_name = song_id" (map_name = the .tmx file name without folder and ending)
    static const std::map<std::string, std::string> table = [] {
        std::map<std::string, std::string> songs;
        std::ifstream file("data/music.txt");
        if (!file) std::cerr << "music: can't open data/music.txt\n";
        auto trim = [](std::string s) {
            const auto start = s.find_first_not_of(" \t\r");
            if (start == std::string::npos) return std::string{};
            return s.substr(start, s.find_last_not_of(" \t\r") - start + 1);
        };
        std::string line;
        while (std::getline(file, line)) {
            line = trim(line);
            const auto equals = line.find('=');
            if (line.empty() || line[0] == '#' || equals == std::string::npos) continue;
            songs[trim(line.substr(0, equals))] = trim(line.substr(equals + 1));
        }
        return songs;
    }();

    std::string name = map_path.substr(map_path.find_last_of('/') + 1);
    if (name.size() > 4 && name.ends_with(".tmx")) name.resize(name.size() - 4);
    const auto found = table.find(name);
    return found == table.end() ? std::string{} : found->second;
}

}
//claude: music done
