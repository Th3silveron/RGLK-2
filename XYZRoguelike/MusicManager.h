#pragma once
#include <SFML/Audio.hpp>
#include <memory>
#include <string>

namespace XYZRoguelike
{
    // Music manager using sf::SoundBuffer + sf::Sound instead of sf::Music
    // This is more stable than sf::Music streaming for background music
    class MusicManager
    {
    public:
        static MusicManager& Instance()
        {
            static MusicManager instance;
            return instance;
        }

        // Load music tracks (only once each, into memory)
        void LoadMenuMusic(const std::string& filepath);
        void LoadGameMusic(const std::string& filepath);
        
        // Control playback
        void PlayMenuMusic();
        void PlayGameMusic();
        void StopGameMusic(); // Stop only game music
        void StopAllMusic();
        void PauseAllMusic();
        
        // Volume control
        void SetVolume(float volume); // 0-100
        float GetVolume() const;
        
        // Status
        bool IsPlaying() const;

    private:
        MusicManager() = default;
        ~MusicManager() = default;
        
        MusicManager(const MusicManager&) = delete;
        MusicManager& operator=(const MusicManager&) = delete;

        // Use SoundBuffer + Sound instead of Music for stability
        std::unique_ptr<sf::SoundBuffer> menuMusicBuffer;
        std::unique_ptr<sf::Sound> menuSound;
        
        std::unique_ptr<sf::SoundBuffer> gameMusicBuffer;
        std::unique_ptr<sf::Sound> gameSound;
        
        float currentVolume = 100.f;
    };
}

