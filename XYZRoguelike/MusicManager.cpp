#include "MusicManager.h"
#include "../XYZEngine/Logger.h"

namespace XYZRoguelike
{
    void MusicManager::LoadMenuMusic(const std::string& filepath)
    {
        if (menuMusicBuffer)
        {
            XYZEngine::LOG_INFO("Menu music already loaded", "MUSIC");
            return;
        }

        try
        {
            // Load music into memory (SoundBuffer instead of Music streaming)
            menuMusicBuffer = std::make_unique<sf::SoundBuffer>();
            
            if (menuMusicBuffer->loadFromFile(filepath))
            {
                // Create Sound object
                menuSound = std::make_unique<sf::Sound>();
                menuSound->setBuffer(*menuMusicBuffer);
                menuSound->setLoop(true); // Loop background music
                menuSound->setVolume(currentVolume);
                
                XYZEngine::LOG_INFO("Menu music loaded successfully (SoundBuffer): " + filepath, "MUSIC");
            }
            else
            {
                XYZEngine::LOG_ERROR("Failed to load menu music: " + filepath, "MUSIC");
                menuMusicBuffer.reset();
                menuSound.reset();
            }
        }
        catch (...)
        {
            XYZEngine::LOG_ERROR("OpenAL failed to initialize - audio disabled", "MUSIC");
            menuMusicBuffer.reset();
            menuSound.reset();
        }
    }

    void MusicManager::PlayMenuMusic()
    {
        try
        {
            // Stop game music first
            if (gameSound && gameSound->getStatus() != sf::Sound::Stopped)
            {
                gameSound->stop();
                XYZEngine::LOG_INFO("Game music stopped (switching to menu)", "MUSIC");
            }
        }
        catch (...)
        {
            // Ignore errors when stopping game music
        }
        
        if (!menuSound)
        {
            // Music not loaded (probably OpenAL failed) - just continue without music
            return;
        }

        try
        {
            if (menuSound->getStatus() != sf::Sound::Playing)
            {
                menuSound->play();
                XYZEngine::LOG_INFO("Menu music started", "MUSIC");
            }
        }
        catch (...)
        {
            XYZEngine::LOG_ERROR("Failed to play menu music - continuing without audio", "MUSIC");
        }
    }

    void MusicManager::LoadGameMusic(const std::string& filepath)
    {
        if (gameMusicBuffer)
        {
            XYZEngine::LOG_INFO("Game music already loaded", "MUSIC");
            return;
        }

        try
        {
            // Load game music into memory
            gameMusicBuffer = std::make_unique<sf::SoundBuffer>();
            
            if (gameMusicBuffer->loadFromFile(filepath))
            {
                // Create Sound object
                gameSound = std::make_unique<sf::Sound>();
                gameSound->setBuffer(*gameMusicBuffer);
                gameSound->setLoop(true); // Loop background music
                gameSound->setVolume(currentVolume);
                
                XYZEngine::LOG_INFO("Game music loaded successfully (SoundBuffer): " + filepath, "MUSIC");
            }
            else
            {
                XYZEngine::LOG_ERROR("Failed to load game music: " + filepath, "MUSIC");
                gameMusicBuffer.reset();
                gameSound.reset();
            }
        }
        catch (...)
        {
            XYZEngine::LOG_ERROR("OpenAL failed - game audio disabled", "MUSIC");
            gameMusicBuffer.reset();
            gameSound.reset();
        }
    }

    void MusicManager::PlayGameMusic()
    {
        try
        {
            // Stop menu music first
            if (menuSound && menuSound->getStatus() != sf::Sound::Stopped)
            {
                menuSound->stop();
                XYZEngine::LOG_INFO("Menu music stopped (switching to game)", "MUSIC");
            }
        }
        catch (...)
        {
            // Ignore errors when stopping menu music
        }
        
        // Play game music
        if (!gameSound)
        {
            // Music not loaded (probably OpenAL failed) - just continue without music
            return;
        }

        try
        {
            if (gameSound->getStatus() != sf::Sound::Playing)
            {
                gameSound->play();
                XYZEngine::LOG_INFO("Game music started", "MUSIC");
            }
        }
        catch (...)
        {
            XYZEngine::LOG_ERROR("Failed to play game music - continuing without audio", "MUSIC");
        }
    }

    void MusicManager::StopGameMusic()
    {
        try
        {
            if (gameSound && gameSound->getStatus() != sf::Sound::Stopped)
            {
                gameSound->stop();
                XYZEngine::LOG_INFO("Game music stopped", "MUSIC");
            }
        }
        catch (...)
        {
            // Ignore errors - audio may not be available
        }
    }
    
    void MusicManager::StopAllMusic()
    {
        try
        {
            if (menuSound && menuSound->getStatus() != sf::Sound::Stopped)
            {
                menuSound->stop();
            }
            
            if (gameSound && gameSound->getStatus() != sf::Sound::Stopped)
            {
                gameSound->stop();
            }
            
            XYZEngine::LOG_INFO("All music stopped", "MUSIC");
        }
        catch (...)
        {
            // Ignore errors - audio may not be available
        }
    }

    void MusicManager::PauseAllMusic()
    {
        try
        {
            if (menuSound && menuSound->getStatus() == sf::Sound::Playing)
            {
                menuSound->pause();
            }
            
            if (gameSound && gameSound->getStatus() == sf::Sound::Playing)
            {
                gameSound->pause();
            }
            
            XYZEngine::LOG_INFO("All music paused", "MUSIC");
        }
        catch (...)
        {
            // Ignore errors - audio may not be available
        }
    }

    void MusicManager::SetVolume(float volume)
    {
        currentVolume = volume;
        
        try
        {
            if (menuSound)
            {
                menuSound->setVolume(volume);
            }
            
            if (gameSound)
            {
                gameSound->setVolume(volume);
            }
        }
        catch (...)
        {
            // Ignore errors
        }
    }

    float MusicManager::GetVolume() const
    {
        return currentVolume;
    }

    bool MusicManager::IsPlaying() const
    {
        try
        {
            bool menuPlaying = (menuSound && menuSound->getStatus() == sf::Sound::Playing);
            bool gamePlaying = (gameSound && gameSound->getStatus() == sf::Sound::Playing);
            
            return menuPlaying || gamePlaying;
        }
        catch (...)
        {
            return false;
        }
    }
}

