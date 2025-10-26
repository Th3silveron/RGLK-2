#include "GameStateGameOver.h"
#include "GameStatePlay.h"
#include "Application.h"
#include "Game.h"
#include "MusicManager.h"
#include "../XYZEngine/ResourceSystem.h"

namespace XYZRoguelike
{
    GameStateGameOver::GameStateGameOver()
    {
    }

    GameStateGameOver::~GameStateGameOver()
    {
    }

    void GameStateGameOver::Init()
    {
        // Stop level music (game music)
        MusicManager::Instance().StopGameMusic();
        
        // Load sound effects
        auto resourceSystem = XYZEngine::ResourceSystem::Instance();
        resourceSystem->LoadSoundBuffer("switch_sound", "Resources/Sounds/switch_sound.wav");
        resourceSystem->LoadSoundBuffer("ESC", "Resources/Sounds/ESC.wav");
        resourceSystem->LoadSoundBuffer("LOSE", "Resources/Sounds/LOSE.wav");
        
        // Play LOSE sound if sound is enabled (plays once, no loop)
        if (Application::Instance().GetGame().IsEnableOptions(GameOptions::Sound))
        {
            const sf::SoundBuffer* loseBuffer = resourceSystem->GetSoundBufferShared("LOSE");
            if (loseBuffer)
            {
                loseSound.setBuffer(*loseBuffer);
                loseSound.setVolume(100.f);
                loseSound.setLoop(false); // Play once, don't repeat
                loseSound.play();
            }
        }
        
        // Load background image
        if (backgroundTexture.loadFromFile("Resources/Textures/Backgrounds/LOSE.png"))
        {
            backgroundSprite.setTexture(backgroundTexture);
        }
        
        // Load font
        if (!font.loadFromFile("Resources/Fonts/Orbitron.ttf"))
        {
            font.loadFromFile("Resources/Fonts/Roboto-Regular.ttf");
        }

        // Setup title
        titleText.setString("YOU DIED");
        ApplyTextStyle(titleText, 96, true);
        titleText.setFillColor(sf::Color::Red);

        // Setup stats
        statsText.setString("The Emperor's Champion has fallen...\nYou must start from the beginning.");
        ApplyTextStyle(statsText, 32);

        // Create menu items
        MenuItem restartItem;
        restartItem.text.setString("RESTART");
        ApplyTextStyle(restartItem.text, 48);
        restartItem.onPressCallback = [](MenuItem&) {
            // Reset ALL game progress
            GameStatePlay::savedLevel = 1;
            GameStatePlay::savedHp = 100;
            GameStatePlay::savedMaxHp = 100;
            GameStatePlay::savedInventory.clear();
            GameStatePlay::savedPlayerLevel = 1;
            GameStatePlay::savedPlayerExp = 0;
            GameStatePlay::savedPlayerDamage = 25;
            GameStatePlay::savedPlayerMaxArmor = 3;
            GameStatePlay::savedPlayerArmor = 0;
            Application::Instance().GetGame().StartGame();
        };

        MenuItem exitToMenuItem;
        exitToMenuItem.text.setString("EXIT TO MENU");
        ApplyTextStyle(exitToMenuItem.text, 48);
        exitToMenuItem.onPressCallback = [](MenuItem&) {
            // Reset progress when going back to menu
            GameStatePlay::savedLevel = 1;
            GameStatePlay::savedHp = 100;
            GameStatePlay::savedMaxHp = 100;
            GameStatePlay::savedInventory.clear();
            GameStatePlay::savedPlayerLevel = 1;
            GameStatePlay::savedPlayerExp = 0;
            GameStatePlay::savedPlayerDamage = 25;
            GameStatePlay::savedPlayerMaxArmor = 3;
            GameStatePlay::savedPlayerArmor = 0;
            Application::Instance().GetGame().ExitGame();
        };

        MenuItem mainMenu;
        mainMenu.childrenOrientation = Orientation::Vertical;
        mainMenu.childrenAlignment = Alignment::Middle;
        mainMenu.childrenSpacing = 30.f;
        mainMenu.childrens.push_back(restartItem);
        mainMenu.childrens.push_back(exitToMenuItem);

        menu.Init(mainMenu);
        
        // Initialize previous selected item text for mouse hover sound
        UpdateSelectedItemText();
    }

    void GameStateGameOver::Shutdown()
    {
    }

    void GameStateGameOver::HandleWindowEvent(const sf::Event& event)
    {
        if (event.type == sf::Event::KeyPressed)
        {
            if (event.key.code == sf::Keyboard::Enter)
            {
                PlaySound("ESC"); // Play sound BEFORE switching state
                menu.PressOnSelectedItem();
            }
            else if (event.key.code == sf::Keyboard::Up)
            {
                PlaySound("switch_sound");
                menu.SwitchToPreviousMenuItem();
                UpdateSelectedItemText();
            }
            else if (event.key.code == sf::Keyboard::Down)
            {
                PlaySound("switch_sound");
                menu.SwitchToNextMenuItem();
                UpdateSelectedItemText();
            }
        }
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
                    PlaySound("ESC"); // Play sound BEFORE switching state
                    menu.PressOnSelectedItem();
                }
            }
        }
    }

    void GameStateGameOver::Update(float timeDelta)
    {
    }

    void GameStateGameOver::Draw(sf::RenderWindow& window)
    {
        // Reset to default view to avoid camera issues from GameStatePlay
        window.setView(window.getDefaultView());
        sf::Vector2f viewSize = (sf::Vector2f)window.getView().getSize();

        // Dark background
        window.clear(sf::Color(20, 20, 20));
        
        // Draw background image if loaded
        if (backgroundTexture.getSize().x > 0)
        {
            // Scale background to fit window
            sf::Vector2u texSize = backgroundTexture.getSize();
            float scaleX = viewSize.x / texSize.x;
            float scaleY = viewSize.y / texSize.y;
            backgroundSprite.setScale(scaleX, scaleY);
            backgroundSprite.setPosition(0, 0);
            window.draw(backgroundSprite);
        }

        // Draw title
        titleText.setOrigin(GetTextOrigin(titleText, { 0.5f, 0.f }));
        titleText.setPosition(viewSize.x / 2.f, 150.f);
        window.draw(titleText);

        // Draw stats
        statsText.setOrigin(GetTextOrigin(statsText, { 0.5f, 0.f }));
        statsText.setPosition(viewSize.x / 2.f, 280.f);
        window.draw(statsText);

        // Draw menu
        menu.Draw(window, sf::Vector2f(viewSize.x / 2.f, 400.f), { 0.5f, 0.f });
    }

    void GameStateGameOver::ApplyTextStyle(sf::Text& text, unsigned int size, bool isTitle)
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

    sf::Vector2f GameStateGameOver::GetTextOrigin(const sf::Text& text, sf::Vector2f anchor)
    {
        sf::FloatRect bounds = text.getLocalBounds();
        return sf::Vector2f(bounds.left + bounds.width * anchor.x, bounds.top + bounds.height * anchor.y);
    }
    
    void GameStateGameOver::PlaySound(const std::string& soundName)
    {
        // Check if sound is enabled
        if (!Application::Instance().GetGame().IsEnableOptions(GameOptions::Sound))
        {
            return; // Sound disabled
        }
        
        // Use static sound object that persists even when state is destroyed
        static sf::Sound staticSoundEffect;
        
        auto rs = XYZEngine::ResourceSystem::Instance();
        const sf::SoundBuffer* buffer = rs->GetSoundBufferShared(soundName);
        
        if (buffer)
        {
            staticSoundEffect.setBuffer(*buffer);
            staticSoundEffect.setVolume(100.f);
            staticSoundEffect.play();
        }
    }
    
    void GameStateGameOver::UpdateSelectedItemText()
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

