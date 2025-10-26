#include "GameStateMainMenu.h"
#include "Application.h"
#include "Game.h"
#include "MusicManager.h"
#include "../XYZEngine/ResourceSystem.h"
#include "../XYZEngine/Logger.h"
#include <assert.h>

namespace XYZRoguelike
{
	void GameStateMainMenuData::Init()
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
		
		// Sound volume (we'll track it ourselves since Sound doesn't have global volume)
		if (!game.IsEnableOptions(GameOptions::Sound))
		{
			soundVolume = 0.f;
		}
		// If sound is enabled, keep the current soundVolume value (defaults to 100)
		
		// Try to load Orbitron font first (Space Marines tech style)
		if (!font.loadFromFile("Resources/Fonts/Orbitron.ttf")) {
			// Fallback to Roboto if Orbitron not found
			if (!font.loadFromFile(SETTINGS.RESOURCES_PATH + "Fonts/Roboto-Regular.ttf")) {
				if (!font.loadFromFile("Resources/Fonts/Roboto-Regular.ttf")) {
					// If still fails, continue without font - game should still work
				}
			}
		}

	MenuItem startGame;
	startGame.text.setString("START GAME");
	ApplyTextStyle(startGame.text, 48);
	startGame.onPressCallback = [](MenuItem&) {
		Application::Instance().GetGame().StartGame();
		};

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

		MenuItem yesItem;
	yesItem.text.setString("YES");
	ApplyTextStyle(yesItem.text, 40);
	yesItem.onPressCallback = [this](MenuItem&) {
		PlaySound("ESC"); // Play sound before action
		Application::Instance().GetGame().QuitGame();
		};

		MenuItem noItem;
	noItem.text.setString("NO");
	ApplyTextStyle(noItem.text, 40);
	noItem.onPressCallback = [this](MenuItem&) {
		PlaySound("ESC"); // Play sound before action
		menu.GoBack();
		};

		MenuItem exitGameItem;
		exitGameItem.text.setString("EXIT GAME");
		ApplyTextStyle(exitGameItem.text, 48);
		exitGameItem.hintText.setString("ARE YOU SURE?");
		ApplyTextStyle(exitGameItem.hintText, 96, true); // Title style
		exitGameItem.childrenOrientation = Orientation::Horizontal;
		exitGameItem.childrenAlignment = Alignment::Middle;
		exitGameItem.childrenSpacing = 40.f;
		exitGameItem.childrens.push_back(yesItem);
		exitGameItem.childrens.push_back(noItem);

		MenuItem mainMenu;
		mainMenu.hintText.setString("WARHAMMER");
		ApplyTextStyle(mainMenu.hintText, 96, true); // Big title
		mainMenu.childrenOrientation = Orientation::Vertical;
		mainMenu.childrenAlignment = Alignment::Middle;
		mainMenu.childrenSpacing = 30.f;
		mainMenu.childrens.push_back(startGame);
		mainMenu.childrens.push_back(optionsItem);
		mainMenu.childrens.push_back(exitGameItem);

		menu.Init(mainMenu);

		// Initialize controls hint text at the bottom
		controlsText.setString("ARROW KEYS: NAVIGATE  |  ENTER: SELECT  |  ESC: BACK  |  MOUSE: CLICK");
		ApplyTextStyle(controlsText, 24);
		controlsText.setFillColor(sf::Color(200, 200, 200)); // Light gray

		// Load and setup background
		auto resourceSystem = XYZEngine::ResourceSystem::Instance();
		resourceSystem->LoadTexture("menu_background", "Resources/Textures/Backgrounds/menu_background.png", true);
		const sf::Texture* bgTexture = resourceSystem->GetTextureShared("menu_background");
		if (bgTexture)
		{
			backgroundSprite.setTexture(*bgTexture);
			// Scale background to fit the window
			sf::Vector2u textureSize = bgTexture->getSize();
			float scaleX = static_cast<float>(SETTINGS.SCREEN_WIDTH) / textureSize.x;
			float scaleY = static_cast<float>(SETTINGS.SCREEN_HEIGHT) / textureSize.y;
			backgroundSprite.setScale(scaleX, scaleY);
		}

        // Load menu music using MusicManager (loads only once)
        MusicManager::Instance().LoadMenuMusic("Resources/Sounds/main_menu.wav");
        
        // Start playing if music is enabled
        if (Application::Instance().GetGame().IsEnableOptions(GameOptions::Music))
        {
            MusicManager::Instance().PlayMenuMusic();
        }
        
        // Load sound effects
        resourceSystem->LoadSoundBuffer("switch_sound", "Resources/Sounds/switch_sound.wav");
        resourceSystem->LoadSoundBuffer("ESC", "Resources/Sounds/ESC.wav");
        XYZEngine::LOG_INFO("Menu sound effects loaded", "AUDIO");
    }

	void GameStateMainMenuData::Shutdown()
	{
		// Don't stop music - it will be replaced by game music automatically
		// Music continues to play until PlayGameMusic() is called
	}

	void GameStateMainMenuData::UpdateMusicVolume()
	{
		auto& game = Application::Instance().GetGame();
		
		if (game.IsEnableOptions(GameOptions::Music))
		{
			// Music ON - set volume and play
			MusicManager::Instance().SetVolume(100.f);
			MusicManager::Instance().PlayMenuMusic();
		}
		else
		{
			// Music OFF - pause all
			MusicManager::Instance().PauseAllMusic();
		}
	}

    void GameStateMainMenuData::ApplyTextStyle(sf::Text& text, unsigned int size, bool isTitle)
    {
        text.setCharacterSize(size);
        
        if (font.getInfo().family != "") {
            text.setFont(font);
        }
        
        // Modern WH40k style: White text with black outline
        text.setFillColor(sf::Color::White);
        text.setOutlineColor(sf::Color::Black);
        
        if (isTitle)
        {
            // Title: Thicker outline
            text.setOutlineThickness(4.f);
        }
        else
        {
            // Menu items: Normal outline
            text.setOutlineThickness(2.f);
        }
    }
    
    void GameStateMainMenuData::PlaySound(const std::string& soundName)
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
            XYZEngine::LOG_DEBUG("Playing menu sound: " + soundName + " at volume " + std::to_string(soundVolume), "AUDIO");
        }
        else
        {
            XYZEngine::LOG_WARNING("Menu sound not found: " + soundName, "AUDIO");
        }
    }
    
    void GameStateMainMenuData::UpdateSelectedItemText()
    {
        // Find currently selected item (the one with larger scale)
        MenuItem& context = menu.GetCurrentContext();
        for (auto& child : context.childrens)
        {
            sf::Vector2f scale = child.text.getScale();
            if (scale.x > 1.05f) // Selected items are scaled up
            {
                previousSelectedItemText = child.text.getString();
                break;
            }
        }
    }

	void GameStateMainMenuData::HandleWindowEvent(const sf::Event& event)
	{
		// Keyboard input
		if (event.type == sf::Event::KeyPressed)
		{
			if (event.key.code == sf::Keyboard::Escape)
			{
				menu.GoBack();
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
				// Update previousSelectedItemText after navigation
				UpdateSelectedItemText();
			}
			else if (orientation == Orientation::Vertical && event.key.code == sf::Keyboard::Down ||
						orientation == Orientation::Horizontal && event.key.code == sf::Keyboard::Right)
			{
				PlaySound("switch_sound");
				menu.SwitchToNextMenuItem();
				// Update previousSelectedItemText after navigation
				UpdateSelectedItemText();
			}
		}
		// Mouse input
		else if (event.type == sf::Event::MouseMoved)
		{
			// Highlight menu item on hover
			sf::Vector2f mousePos(static_cast<float>(event.mouseMove.x), 
			                      static_cast<float>(event.mouseMove.y));
			
			// Check which item was selected before
			MenuItem& context = menu.GetCurrentContext();
			std::string beforeText = previousSelectedItemText;
			
			// Try to select item at mouse position
			if (menu.TrySelectMenuItemAtPosition(mousePos))
			{
				// Find which child is now selected (has larger scale)
				for (auto& child : context.childrens)
				{
					sf::Vector2f scale = child.text.getScale();
					if (scale.x > 1.05f) // Selected items are scaled up
					{
						std::string currentText = child.text.getString();
						// Play sound only if selection changed
						if (currentText != beforeText)
						{
							PlaySound("switch_sound");
							previousSelectedItemText = currentText;
						}
						break;
					}
				}
			}
		}
		else if (event.type == sf::Event::MouseButtonPressed)
		{
			if (event.mouseButton.button == sf::Mouse::Left)
			{
				// Click on menu item to activate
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

	void GameStateMainMenuData::Update(float timeDelta)
	{

	}

	void GameStateMainMenuData::Draw(sf::RenderWindow& window)
	{
		// Reset to default view to avoid camera issues from GameStatePlay
		window.setView(window.getDefaultView());
		sf::Vector2f viewSize = (sf::Vector2f)window.getView().getSize();

		// Draw background
		window.draw(backgroundSprite);

		// Draw title (center of right half)
		sf::Text* hintText = &menu.GetCurrentContext().hintText;
		hintText->setOrigin(GetTextOrigin(*hintText, { 0.5f, 0.f }));
		hintText->setPosition(viewSize.x * 0.75f, 100.f); // Right half center
		window.draw(*hintText);

		// Draw menu items (center of right half)
		menu.Draw(window, sf::Vector2f(viewSize.x * 0.75f, viewSize.y / 2.f), { 0.5f, 0.f });

		// Draw controls hint at the bottom
		controlsText.setOrigin(GetTextOrigin(controlsText, { 0.5f, 1.0f }));
		controlsText.setPosition(viewSize.x / 2.f, viewSize.y - 30.f);
		window.draw(controlsText);
	}

}
