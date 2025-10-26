#include "GameStatePause.h"
#include "Application.h"
#include "Game.h"
#include "MusicManager.h"
#include "../XYZEngine/ResourceSystem.h"
#include "../XYZEngine/Logger.h"

namespace XYZRoguelike
{
    void GameStatePauseData::Init()
    {
        // Initialize volume tracking from current settings
        auto& game = Application::Instance().GetGame();
        
        // Get music volume
        if (!game.IsEnableOptions(GameOptions::Music))
        {
            musicVolume = 0.f;
        }
        else
        {
            musicVolume = MusicManager::Instance().GetVolume();
        }
        
        // Sound volume
        if (!game.IsEnableOptions(GameOptions::Sound))
        {
            soundVolume = 0.f;
        }
        // If sound is enabled, keep the current soundVolume value (defaults to 100)
        
        // Load font
        if (!font.loadFromFile("Resources/Fonts/Orbitron.ttf"))
        {
            if (!font.loadFromFile("Resources/Fonts/Roboto-Regular.ttf"))
            {
                // Continue without font
            }
        }

        // Create menu items
        MenuItem resumeItem;
        resumeItem.text.setString("RESUME");
        ApplyTextStyle(resumeItem.text, 48);
        resumeItem.onPressCallback = [](MenuItem&) {
            Application::Instance().GetGame().PopState(); // Close pause menu
        };

        // === OPTIONS SUBMENU ===
        
        // Music volume control
        MenuItem musicVolumeItem;
        // Set initial text based on current settings
        if (musicVolume <= 5.f) // OFF
        {
            musicVolumeItem.text.setString("MUSIC: OFF");
        }
        else if (musicVolume <= 55.f) // 50% with some tolerance
        {
            musicVolumeItem.text.setString("MUSIC: 50%");
        }
        else
        {
            musicVolumeItem.text.setString("MUSIC: 100%");
        }
        ApplyTextStyle(musicVolumeItem.text, 40);
        musicVolumeItem.onPressCallback = [this](MenuItem& item) {
            // Toggle music volume: 100% -> 50% -> 0% -> 100%
            auto& game = Application::Instance().GetGame();
            PlaySound("switch_sound");
            
            if (musicVolume >= 95.f) {
                // 100% -> 50%
                musicVolume = 50.f;
                item.text.setString("MUSIC: 50%");
                MusicManager::Instance().SetVolume(50.f);
            } else if (musicVolume >= 45.f) {
                // 50% -> OFF
                musicVolume = 0.f;
                item.text.setString("MUSIC: OFF");
                game.SetOption(GameOptions::Music, false);
                UpdateMusicVolume();
            } else {
                // OFF -> 100%
                musicVolume = 100.f;
                item.text.setString("MUSIC: 100%");
                game.SetOption(GameOptions::Music, true);
                MusicManager::Instance().SetVolume(100.f);
                UpdateMusicVolume();
            }
        };

        // Sound volume control
        MenuItem soundVolumeItem;
        // Set initial text based on current settings
        if (soundVolume <= 5.f) // OFF
        {
            soundVolumeItem.text.setString("SOUND: OFF");
        }
        else if (soundVolume <= 55.f) // 50% with some tolerance
        {
            soundVolumeItem.text.setString("SOUND: 50%");
        }
        else
        {
            soundVolumeItem.text.setString("SOUND: 100%");
        }
        ApplyTextStyle(soundVolumeItem.text, 40);
        soundVolumeItem.onPressCallback = [this](MenuItem& item) {
            // Toggle sound volume: 100% -> 50% -> 0% -> 100%
            auto& game = Application::Instance().GetGame();
            PlaySound("switch_sound");
            
            if (soundVolume >= 95.f) {
                // 100% -> 50%
                soundVolume = 50.f;
                item.text.setString("SOUND: 50%");
            } else if (soundVolume >= 45.f) {
                // 50% -> OFF
                soundVolume = 0.f;
                item.text.setString("SOUND: OFF");
                game.SetOption(GameOptions::Sound, false);
            } else {
                // OFF -> 100%
                soundVolume = 100.f;
                item.text.setString("SOUND: 100%");
                game.SetOption(GameOptions::Sound, true);
            }
        };

        // Back button for options
        MenuItem optionsBack;
        optionsBack.text.setString("BACK");
        ApplyTextStyle(optionsBack.text, 40);
        optionsBack.onPressCallback = [this](MenuItem&) {
            PlaySound("ESC"); // Play sound before action
            menu.GoBack();
        };

        // Options menu item
        MenuItem optionsItem;
        optionsItem.text.setString("OPTIONS");
        ApplyTextStyle(optionsItem.text, 48);
        optionsItem.hintText.setString("SETTINGS");
        ApplyTextStyle(optionsItem.hintText, 96, true); // Title style
        optionsItem.childrenOrientation = Orientation::Vertical;
        optionsItem.childrenAlignment = Alignment::Middle;
        optionsItem.childrenSpacing = 20.f;
        optionsItem.childrens.push_back(musicVolumeItem);
        optionsItem.childrens.push_back(soundVolumeItem);
        optionsItem.childrens.push_back(optionsBack);

        MenuItem exitToMenuItem;
        exitToMenuItem.text.setString("EXIT TO MENU");
        ApplyTextStyle(exitToMenuItem.text, 48);
        exitToMenuItem.onPressCallback = [](MenuItem&) {
            Application::Instance().GetGame().ExitGame(); // Return to main menu
        };

        MenuItem pauseMenu;
        pauseMenu.hintText.setString("PAUSED");
        ApplyTextStyle(pauseMenu.hintText, 96, true); // Big title
        pauseMenu.childrenOrientation = Orientation::Vertical;
        pauseMenu.childrenAlignment = Alignment::Middle;
        pauseMenu.childrenSpacing = 30.f;
        pauseMenu.childrens.push_back(resumeItem);
        pauseMenu.childrens.push_back(optionsItem);
        pauseMenu.childrens.push_back(exitToMenuItem);

        menu.Init(pauseMenu);

        // Create semi-transparent overlay
        overlay.setSize(sf::Vector2f(800.f, 600.f));
        overlay.setFillColor(sf::Color(0, 0, 0, 100)); // Semi-transparent overlay (even lighter)
        
        // Load sound effects
        auto resourceSystem = XYZEngine::ResourceSystem::Instance();
        resourceSystem->LoadSoundBuffer("switch_sound", "Resources/Sounds/switch_sound.wav");
        resourceSystem->LoadSoundBuffer("ESC", "Resources/Sounds/ESC.wav");
        XYZEngine::LOG_INFO("Pause menu sound effects loaded", "AUDIO");
        
        // Initialize previous selected item text for mouse hover sound
        UpdateSelectedItemText();
    }

    void GameStatePauseData::Shutdown()
    {
        // Nothing to clean up
    }

    void GameStatePauseData::ApplyTextStyle(sf::Text& text, unsigned int size, bool isTitle)
    {
        text.setCharacterSize(size);
        
        if (font.getInfo().family != "")
        {
            text.setFont(font);
        }
        
        text.setFillColor(sf::Color::White);
        text.setOutlineColor(sf::Color::Black);
        
        if (isTitle)
        {
            text.setOutlineThickness(4.f);
        }
        else
        {
            text.setOutlineThickness(2.f);
        }
    }

    void GameStatePauseData::HandleWindowEvent(const sf::Event& event)
    {
        // Keyboard input
        if (event.type == sf::Event::KeyPressed)
        {
            if (event.key.code == sf::Keyboard::Escape)
            {
                // Check if we're in a submenu by looking at the title
                std::string currentTitle = menu.GetCurrentContext().hintText.getString();
                if (currentTitle == "SETTINGS")
                {
                    // In OPTIONS submenu - go back to main pause menu
                    menu.GoBack();
                }
                else
                {
                    // In main pause menu - resume game
                    Application::Instance().GetGame().PopState();
                }
            }
            else if (event.key.code == sf::Keyboard::Enter)
            {
                PlaySound("ESC"); // Play sound BEFORE action
                menu.PressOnSelectedItem();
            }
            
            Orientation orientation = menu.GetCurrentContext().childrenOrientation;
            if (orientation == Orientation::Vertical && event.key.code == sf::Keyboard::Up ||
                orientation == Orientation::Horizontal && event.key.code == sf::Keyboard::Left)
            {
                PlaySound("switch_sound");
                menu.SwitchToPreviousMenuItem();
                UpdateSelectedItemText();
            }
            else if (orientation == Orientation::Vertical && event.key.code == sf::Keyboard::Down ||
                     orientation == Orientation::Horizontal && event.key.code == sf::Keyboard::Right)
            {
                PlaySound("switch_sound");
                menu.SwitchToNextMenuItem();
                UpdateSelectedItemText();
            }
        }
        // Mouse input
        else if (event.type == sf::Event::MouseMoved)
        {
            sf::Vector2f mousePos(static_cast<float>(event.mouseMove.x), 
                                  static_cast<float>(event.mouseMove.y));
            
            // Store text of currently selected item before trying to select
            std::string beforeText = previousSelectedItemText;
            
            menu.TrySelectMenuItemAtPosition(mousePos);
            
            // Check if selection actually changed by finding the currently selected item
            std::string currentSelectedText = "";
            for (const auto& child : menu.GetCurrentContext().childrens)
            {
                if (child.text.getScale().x > 1.0f) // This is the selected item
                {
                    currentSelectedText = child.text.getString();
                    break;
                }
            }
            
            // Play sound only if selection changed to a different item
            if (!currentSelectedText.empty() && currentSelectedText != beforeText)
            {
                PlaySound("switch_sound");
                previousSelectedItemText = currentSelectedText;
            }
        }
        else if (event.type == sf::Event::MouseButtonPressed)
        {
            if (event.mouseButton.button == sf::Mouse::Left)
            {
                sf::Vector2f mousePos(static_cast<float>(event.mouseButton.x), 
                                      static_cast<float>(event.mouseButton.y));
                if (menu.TrySelectMenuItemAtPosition(mousePos))
                {
                    PlaySound("ESC"); // Play sound BEFORE action
                    menu.PressOnSelectedItem();
                }
            }
        }
    }

    void GameStatePauseData::Update(float timeDelta)
    {
        // Pause state doesn't need updates
    }

    void GameStatePauseData::Draw(sf::RenderWindow& window)
    {
        // Reset to default view
        window.setView(window.getDefaultView());
        sf::Vector2f viewSize = (sf::Vector2f)window.getView().getSize();

        // Draw semi-transparent overlay
        overlay.setSize(viewSize);
        window.draw(overlay);

        // Draw title
        sf::Text* hintText = &menu.GetCurrentContext().hintText;
        hintText->setOrigin(GetTextOrigin(*hintText, { 0.5f, 0.f }));
        hintText->setPosition(viewSize.x / 2.f, 150.f);
        window.draw(*hintText);

        // Draw menu items
        menu.Draw(window, viewSize / 2.f, { 0.5f, 0.f });
    }
    
    void GameStatePauseData::UpdateMusicVolume()
    {
        auto& game = Application::Instance().GetGame();
        
        if (game.IsEnableOptions(GameOptions::Music))
        {
            // Music ON - set volume and play
            MusicManager::Instance().SetVolume(musicVolume);
            MusicManager::Instance().PlayGameMusic(); // Resume game music
        }
        else
        {
            // Music OFF - pause all
            MusicManager::Instance().PauseAllMusic();
        }
    }
    
    void GameStatePauseData::PlaySound(const std::string& soundName)
    {
        // Check if sound is enabled
        if (!Application::Instance().GetGame().IsEnableOptions(GameOptions::Sound))
        {
            return; // Sound disabled
        }
        
        // Get sound buffer from resource system
        auto rs = XYZEngine::ResourceSystem::Instance();
        const sf::SoundBuffer* buffer = rs->GetSoundBufferShared(soundName);
        
        if (buffer)
        {
            soundEffect.setBuffer(*buffer);
            soundEffect.setVolume(soundVolume); // Apply volume
            soundEffect.play();
            XYZEngine::LOG_DEBUG("Playing pause menu sound: " + soundName + " at volume " + std::to_string(soundVolume), "AUDIO");
        }
        else
        {
            XYZEngine::LOG_WARNING("Pause menu sound not found: " + soundName, "AUDIO");
        }
    }
    
    void GameStatePauseData::UpdateSelectedItemText()
    {
        for (const auto& child : menu.GetCurrentContext().childrens)
        {
            if (child.text.getScale().x > 1.0f) // Selected item has scale > 1
            {
                previousSelectedItemText = child.text.getString();
                break;
            }
        }
    }
}

