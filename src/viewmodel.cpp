#include <viewmodel.h>
#include <iostream>
#include <chessbot.h>
#include <thread>
#include <random>

View::Viewmodel::Viewmodel()
    : mainWindow({ WINDOW_WIDTH, WINDOW_HEIGHT }, "Hex Chess",
		sf::Style::Close, sf::ContextSettings(0, 0, 8))
    , menuBackground({MENU_WIDTH, WINDOW_HEIGHT})
    , currentPlayerColorButton({ BUTTON_WIDTH, BUTTON_HEIGHT }, sf::Color::White,
        "Current player", font, sf::Color::Black)
    , newGameButton({ BUTTON_WIDTH, BUTTON_HEIGHT }, BUTTON_BG_COLOR,
        "New game", font, sf::Color::White)
    , saveGameButton({ BUTTON_WIDTH, BUTTON_HEIGHT }, BUTTON_BG_COLOR,
        "Save game", font, sf::Color::White)
    , loadGameButton({ BUTTON_WIDTH, BUTTON_HEIGHT }, BUTTON_BG_COLOR,
        "Load Game", font, sf::Color::White)
    , quitGameButton({ BUTTON_WIDTH, BUTTON_HEIGHT }, BUTTON_BG_COLOR,
        "Quit Game", font, sf::Color::White)
    , roundCounter("Round: 1", font, 20)
    , lastMoveText("No moves made", font, 20)
    , moveGenerator(boardModel)
    , board(91)
    , pieceLayer(91)
    , playerColor(Model::EMPTY)
    , playerColorButton({ BUTTON_WIDTH, BUTTON_HEIGHT }, BUTTON_BG_COLOR,
        "Your color", font, sf::Color::White)
    , singleplayerButton({ BUTTON_WIDTH, BUTTON_HEIGHT }, BUTTON_BG_COLOR,
        "Singleplayer", font, sf::Color::White)
    , multiplayerButton({ BUTTON_WIDTH, BUTTON_HEIGHT }, BUTTON_BG_COLOR,
        "Multiplayer", font, sf::Color::White)
    , helpButton({ BUTTON_WIDTH, BUTTON_HEIGHT }, BUTTON_BG_COLOR,
        "Open help", font, sf::Color::White)
    , exitButton({ BUTTON_WIDTH, BUTTON_HEIGHT }, BUTTON_BG_COLOR,
        "Exit Game", font, sf::Color::White)
    , saveButton({ 100, 60 }, sf::Color::Cyan,
        "Save", font, sf::Color::Red)
    , loadButton({ 100, 60 }, sf::Color::Cyan,
        "Load", font, sf::Color::Red)
    , deleteButton({ 120, 60 }, sf::Color::Cyan,
        "Delete", font, sf::Color::Red)
    , cancelButton({ 100, 60 }, sf::Color::Cyan,
        "Cancel", font, sf::Color::Red)
    , saveNameContainer{{ 400, 75 }}
    , helpBackButton{{ BUTTON_WIDTH, BUTTON_HEIGHT }, BUTTON_BG_COLOR,
        "Back", font, sf::Color::White}
{
    setupAssets();
    setupBoard();
    setupMainMenu();
    setupFollowMousePiece();
    setupEventHandlers();
    setupGameMenu();
    setupHelp();
    setupPromotionPieces();
    setupSaveLoadMenu();
    setupColorBoxes();
}

void View::Viewmodel::mainMenu()
{
    while (mainWindow.isOpen())
    {
        mainWindow.clear();

        drawGame();

        mainWindow.draw(menuBackground);

        for (auto* d : mainMenuItems)
            mainWindow.draw(*d);

        mainWindow.display();

        sf::Event event;

        if (mainWindow.waitEvent(event))
        {
            switch (event.type)
            {
            case sf::Event::Closed: mainWindow.close(); break;

            case sf::Event::MouseMoved:
            {
                int moveX = static_cast<float>(event.mouseMove.x);
                int moveY = static_cast<float>(event.mouseMove.y);

                singleplayerButton.detectHover(moveX, moveY);
                multiplayerButton.detectHover(moveX, moveY);
                helpButton.detectHover(moveX, moveY);
                exitButton.detectHover(moveX, moveY);
            }   break;

            case sf::Event::MouseButtonPressed:
            {
                int clickX = static_cast<float>(event.mouseButton.x);
                int clickY = static_cast<float>(event.mouseButton.y);

                if (singleplayerButton.getGlobalBounds().contains(clickX, clickY))
                {
                    singleplayer();
                }
                if (multiplayerButton.getGlobalBounds().contains(clickX, clickY))
                {
                    multiplayer();
                }
                if (helpButton.getGlobalBounds().contains(clickX, clickY))
                {
                    help();
                }
                if (exitButton.getGlobalBounds().contains(clickX, clickY))
                {
                    mainWindow.close();
                }
            }   break;
            
            default:
                break;
            }
        }
    }
}

void View::Viewmodel::singleplayer()
{
    boardModel.emptyBoard();
    AI::Chessbot bot(boardModel);

    std::string prevTitle = "Hex Chess";
    mainWindow.setTitle("Hex Chess Singleplayer");

    playerColorButton.setPosition({LEFT_PADDING + MENU_LEFT + MENU_LEFT_PAD, 550});

    int prevIndex = -1;
    bool dragging = false;
    bool playersTurn = true;
    bool startedGame = false;
    bool threadActive = false;

    const sf::Texture* draggedPieceTexture = &transparent;
    sf::Color draggedPieceColor;
    std::set<int> indices;

    while (mainWindow.isOpen())
    {
        mainWindow.clear();

        if (ended)
        {
            ended = false;
            enablePieceDragging = false;
            drawEndGame(moveGenerator.winnerColor().value());
        }

        drawGame();
        mainWindow.draw(playerColorButton);

        mainWindow.display();

        if (playerColor == Model::EMPTY && startedGame)
        {
            playerColor = chooseColor();
            if (playerColor == Model::WHITE)
            {
                bot.setColor(Model::BLACK);
                playerColorButton.setTextColor(sf::Color::Black);
                playerColorButton.setBackgroundColor(sf::Color::White);
                playersTurn = true;
            }
            if (playerColor == Model::BLACK)
            {
                bot.setColor(Model::WHITE);
                playerColorButton.setTextColor(sf::Color::White);
                playerColorButton.setBackgroundColor(sf::Color::Black);
                playersTurn = false;
            }
        }

        if (!playersTurn && !threadActive && startedGame)
        {
            threadActive = true;
            // Running a seperate thread, so that the user doesn't experience 
            // the blocking of the program
            std::thread botMove([&bot, &playersTurn, &threadActive]()
            {
                bot.makeBestMove();
                playersTurn = true;
                threadActive = false;
            });
            
            botMove.detach();
        }

        sf::Event event;
        if (mainWindow.pollEvent(event))
        {
            // Only allow closing the window
            if (event.type == sf::Event::Closed)
                mainWindow.close();

            if (!playersTurn)
                continue;

            switch (event.type)
            {
            case sf::Event::TextEntered:
                if (event.text.unicode == 'z')
                {
                    boardModel.unMakeMove();
                    boardModel.unMakeMove();
                }
                break;
            
            case sf::Event::MouseButtonPressed: 
            {
                if (event.mouseButton.button == sf::Mouse::Left)
                {
                    const int clickX = event.mouseButton.x;
                    const int clickY = event.mouseButton.y;

                    if (newGameButton.getGlobalBounds().contains(clickX, clickY))
                    {
                        boardModel.newGame();
                        playerColor = Model::EMPTY;
                        startedGame = true;
                    }

                    if (saveGameButton.getGlobalBounds().contains(clickX, clickY))
                    {
                        saveGame();
                    }

                    if (loadGameButton.getGlobalBounds().contains(clickX, clickY))
                    {
                        loadGame();
                        playerColor = Model::EMPTY;
                        startedGame = true;
                    }

                    if (quitGameButton.getGlobalBounds().contains(clickX, clickY))
                    {
                        mainWindow.setTitle(prevTitle);
                        playerColor = Model::EMPTY;
                        boardModel.emptyBoard();
                        return;
                    }

                    if (enablePieceDragging)
                    {
                        const std::optional<int> indexHolder = getClosestShapeIndex(clickX, clickY);
                        if (indexHolder.has_value() && boardModel.getCurrentColor() == boardModel.colorOfIndex(indexHolder.value()))
                        {
                            dragging = true;
                            const int index = indexHolder.value();
                            
                            prevIndex = index;
                            draggedPieceTexture = pieceLayer[index].getTexture();
                            draggedPieceColor = board[index].getFillColor();
                            mousePiece.setTexture(*draggedPieceTexture);
                            pieceLayer[index].setTexture(transparent);

                            indices = std::set<int>();
                            board[prevIndex].setFillColor(sf::Color::Yellow);
                            for (const auto& m : moveGenerator.getForIndex(prevIndex))
                            {
                                indices.insert(m.targetIndex);
                                board[m.targetIndex].setFillColor(moveBgColor.at(m.targetIndex));
                            }
                        }
                    }
                }
            } break;
            case sf::Event::MouseButtonReleased: 
            {
                if (event.mouseButton.button == sf::Mouse::Left)
                {
                    const int releaseX = event.mouseButton.x;
                    const int releaseY = event.mouseButton.y;

                    if (enablePieceDragging && dragging)
                    {
                        dragging = false;
                        std::set<Model::Move> selectedMoves;
                        std::optional<int> indexHolder = getClosestShapeIndex(releaseX, releaseY);
                        if (indexHolder.has_value())
                        {
                            pieceLayer[prevIndex].setTexture(*draggedPieceTexture);
                            board[prevIndex].setFillColor(draggedPieceColor);
                            for (const auto& m : moveGenerator.getMoves())
                            {
                                if (m.sourceIndex == prevIndex && m.targetIndex == indexHolder.value())
                                {
                                    selectedMoves.insert(m);
                                }
                            }

                            // Promotion
                            if (selectedMoves.size() > 1)
                            {
                                promotePawn(selectedMoves);
                                playersTurn = false;
                            }
                            // Normal move
                            if (selectedMoves.size() == 1)
                            {
                                boardModel.makeMove(*selectedMoves.begin());
                                playersTurn = false;
                            }

                            const int source = selectedMoves.begin()->sourceIndex;
                            const int target = selectedMoves.begin()->targetIndex;
                            board[source].setFillColor(bgColorMap.at(source));
                            board[target].setFillColor(bgColorMap.at(target));
                        }
                    }

                    prevIndex = -1;
                    mousePiece.setTexture(transparent);
                    draggedPieceTexture = &transparent;

                    for (const auto& i : indices)
                    {
                        board[i].setFillColor(bgColorMap.at(i));
                    }
                }
            } break;
            case sf::Event::MouseMoved:
            {
                const float movedX = static_cast<float>(event.mouseMove.x);
                const float movedY = static_cast<float>(event.mouseMove.y);

                newGameButton.detectHover(movedX, movedY);
                saveGameButton.detectHover(movedX, movedY);
                loadGameButton.detectHover(movedX, movedY);
                quitGameButton.detectHover(movedX, movedY);

                mousePiece.setPosition({movedX, movedY});
            } break;
            default:
                break;
            }
        }
    }
}

void View::Viewmodel::multiplayer()
{
    boardModel.newGame();

    std::string prevTitle = "Hex Chess";
    mainWindow.setTitle("Hex Chess Multiplayer");

    int prevIndex = -1;
    bool dragging = false;
    const sf::Texture* draggedPieceTexture = &transparent;
    sf::Color draggedPieceColor;
    std::set<int> indices;

    while (mainWindow.isOpen())
    {
        mainWindow.clear();

        if (ended)
        {
            ended = false;
            enablePieceDragging = false;
            drawEndGame(moveGenerator.winnerColor().value());
        }

        drawGame();

        mainWindow.display();

        sf::Event event;
        if (mainWindow.waitEvent(event))
        {
            switch (event.type)
            {
            case sf::Event::Closed: mainWindow.close(); 
                break;

            case sf::Event::TextEntered:
                if (event.text.unicode == 'z')
                {
                    boardModel.unMakeMove();
                }
                break;
            
            case sf::Event::MouseButtonPressed: 
            {
                if (event.mouseButton.button == sf::Mouse::Left)
                {
                    const int clickX = event.mouseButton.x;
                    const int clickY = event.mouseButton.y;

                    if (newGameButton.getGlobalBounds().contains(clickX, clickY))
                    {
                        boardModel.newGame();
                    }

                    if (saveGameButton.getGlobalBounds().contains(clickX, clickY))
                    {
                        saveGame();
                    }

                    if (loadGameButton.getGlobalBounds().contains(clickX, clickY))
                    {
                        loadGame();
                    }

                    if (quitGameButton.getGlobalBounds().contains(clickX, clickY))
                    {
                        mainWindow.setTitle(prevTitle);
                        boardModel.emptyBoard();
                        return;
                    }

                    if (enablePieceDragging)
                    {
                        const std::optional<int> indexHolder = getClosestShapeIndex(clickX, clickY);
                        if (indexHolder.has_value() && boardModel.getCurrentColor() == boardModel.colorOfIndex(indexHolder.value()))
                        {
                            dragging = true;
                            const int index = indexHolder.value();
                            
                            prevIndex = index;
                            draggedPieceTexture = pieceLayer[index].getTexture();
                            draggedPieceColor = board[index].getFillColor();
                            mousePiece.setTexture(*draggedPieceTexture);
                            pieceLayer[index].setTexture(transparent);

                            indices = std::set<int>();
                            board[prevIndex].setFillColor(sf::Color::Yellow);
                            for (const auto& m : moveGenerator.getForIndex(prevIndex))
                            {
                                indices.insert(m.targetIndex);
                                board[m.targetIndex].setFillColor(moveBgColor.at(m.targetIndex));
                            }
                        }
                    }
                }
            } break;
            case sf::Event::MouseButtonReleased: 
            {
                if (event.mouseButton.button == sf::Mouse::Left)
                {
                    const int releaseX = event.mouseButton.x;
                    const int releaseY = event.mouseButton.y;

                    if (enablePieceDragging && dragging)
                    {
                        dragging = false;
                        std::set<Model::Move> selectedMoves;
                        std::optional<int> indexHolder = getClosestShapeIndex(releaseX, releaseY);
                        if (indexHolder.has_value())
                        {
                            pieceLayer[prevIndex].setTexture(*draggedPieceTexture);
                            board[prevIndex].setFillColor(draggedPieceColor);
                            for (const auto& m : moveGenerator.getMoves())
                            {
                                if (m.sourceIndex == prevIndex && m.targetIndex == indexHolder.value())
                                {
                                    selectedMoves.insert(m);
                                }
                            }

                            // Promotion
                            if (selectedMoves.size() > 1)
                            {
                                const int source = selectedMoves.begin()->sourceIndex;
                                const int target = selectedMoves.begin()->targetIndex;

                                promotePawn(selectedMoves);
                                board[source].setFillColor(bgColorMap.at(source));
                                board[target].setFillColor(bgColorMap.at(target));
                            }
                            // Normal move
                            if (selectedMoves.size() == 1)
                            {
                                const int source = selectedMoves.begin()->sourceIndex;
                                const int target = selectedMoves.begin()->targetIndex;
                                
                                boardModel.makeMove(*selectedMoves.begin());
                                board[source].setFillColor(bgColorMap.at(source));
                                board[target].setFillColor(bgColorMap.at(target));
                            }
                        }
                    }

                    prevIndex = -1;
                    mousePiece.setTexture(transparent);
                    draggedPieceTexture = &transparent;

                    for (const auto& i : indices)
                    {
                        board[i].setFillColor(bgColorMap.at(i));
                    }
                }
            } break;
            case sf::Event::MouseMoved:
            {
                const float movedX = static_cast<float>(event.mouseMove.x);
                const float movedY = static_cast<float>(event.mouseMove.y);

                newGameButton.detectHover(movedX, movedY);
                saveGameButton.detectHover(movedX, movedY);
                loadGameButton.detectHover(movedX, movedY);
                quitGameButton.detectHover(movedX, movedY);

                mousePiece.setPosition({movedX, movedY});
            } break;
            default:
                break;
            }
        }
    }
}

void View::Viewmodel::saveGame()
{
    boardModel.generateSaveFileNames();

    auto buttons = generateSaveGames();
    unsigned int height = static_cast<unsigned int>(buttons.size()) * 40;
    
	const std::string extension = ".csf";
	const std::string path = "../saves";

    sf::RenderWindow saveGameWindow {
        { 400, height + 175 },
        "Save game", 
        sf::Style::Close, 
        sf::ContextSettings(0, 0, 8)};

    int counter = 1;
    for (auto& button : buttons)
    {
        std::string comp = "Save game ";
        comp.append(std::to_string(counter));
        if (button.getString().compare(comp) == 0)
        {
            ++counter;
        }
    }

    sf::String defaultSaveName = "Save game "; // TODO + std::to_string(counter) and const
    sf::String saveNameString = "";
    defaultSaveName.insert(defaultSaveName.getSize(), std::to_string(counter));
    saveName.setString(defaultSaveName);

    saveName.setPosition({20, static_cast<float>(height) + 120});
    saveNameContainer.setPosition({0, static_cast<float>(height) + 100});
    saveButton.setPosition({280, static_cast<float>(height) + 20});
    deleteButton.setPosition({140, static_cast<float>(height) + 20});
    cancelButton.setPosition({20, static_cast<float>(height) + 20});

    sf::Button* selectedSave = nullptr;
    sf::Color defaultColor;
    while (saveGameWindow.isOpen())
    {
        saveGameWindow.draw(saveButton);
        saveGameWindow.draw(deleteButton);
        saveGameWindow.draw(cancelButton);
        for (const auto& button : buttons)
            saveGameWindow.draw(button);
        saveGameWindow.draw(saveNameContainer);
        saveGameWindow.draw(saveName);

        saveGameWindow.display();

        sf::Event event;
        if (saveGameWindow.waitEvent(event))
        {
            switch (event.type)
            {
            case sf::Event::Closed:
                saveGameWindow.close();
                break;
            case sf::Event::TextEntered:
                switch(event.text.unicode)
                {
                case 8:
                    if  (saveNameString.isEmpty())
                        break;
                    
                    saveNameString.erase(saveNameString.getSize() - 1, 1);
                    if (saveNameString.isEmpty())
                    {
                        saveName.setString(defaultSaveName);
                    }
                    else
                    {
                        saveName.setString(saveNameString);
                    }
                    break;
                default:
                    if (event.text.unicode <= 7
                    ||  (9 <= event.text.unicode && event.text.unicode <= 31)
                    ||  (127 <= event.text.unicode && event.text.unicode <= 159)) // range case is not standard
                    {
                        break;
                    }
                    if (saveNameString.getSize() < 20)
                    {
                        saveNameString += event.text.unicode;
                        if (saveNameString.isEmpty())
                        {
                            saveName.setString(defaultSaveName);
                        }
                        else
                        {
                            saveName.setString(saveNameString);
                        }
                    }
                    break;
                }
                break;
            case sf::Event::MouseLeft:
                for (auto& button : buttons)
                {
                    button.detectHover();
                }
                saveButton.detectHover();
                deleteButton.detectHover();
                cancelButton.detectHover();
                break;
            case sf::Event::MouseMoved:
            {
                float moveX = static_cast<float>(event.mouseMove.x);
                float moveY = static_cast<float>(event.mouseMove.y);
                for (auto& button : buttons)
                {
                    if (&button != selectedSave)
                    {
                        button.detectHover(moveX, moveY);
                    }
                }
                saveButton.detectHover(moveX, moveY);
                deleteButton.detectHover(moveX, moveY);
                cancelButton.detectHover(moveX, moveY);
            } break;
            
            case sf::Event::MouseButtonPressed:
                switch (event.mouseButton.button)
                {
                case sf::Mouse::Left:
                {
                    float clickX = static_cast<float>(event.mouseButton.x);
                    float clickY = static_cast<float>(event.mouseButton.y);

                    for (std::vector<sf::Button>::size_type i = 0; i < buttons.size(); ++i)
                    {
                        if (buttons[i].getGlobalBounds().contains(clickX, clickY))
                        {
                            defaultColor = buttons[i].getBackgroundColor();
                            buttons[i].setBackgroundColor(sf::Color::Green);
                            selectedSave = &buttons[i];
                        } else {
                            switch (i % 3)
                            {
                            case 0: buttons[i].setBackgroundColor(BG_DARK);  break;
                            case 1: buttons[i].setBackgroundColor(BG_MID);   break;
                            case 2: buttons[i].setBackgroundColor(BG_LIGHT); break;
                            }
                        }
                    }

                    if (saveNameContainer.getGlobalBounds().contains(clickX, clickY))
                    {
                        if (selectedSave != nullptr)
                        {
                            selectedSave->setBackgroundColor(defaultColor);
                            selectedSave = nullptr;
                        }
                    }

                    if (saveButton.getGlobalBounds().contains(clickX, clickY))
                    {
                        saveGameWindow.close();
                        if (selectedSave != nullptr)
                        {
                            boardModel.saveGame(selectedSave->getString() + extension, path);
                        } else 
                        {
                            if (!saveNameString.isEmpty())
                                boardModel.saveGame(saveNameString.toAnsiString() + extension, path);
                            else
                                boardModel.saveGame(defaultSaveName + extension, path);
                        }
                    }

                    if (deleteButton.getGlobalBounds().contains(clickX, clickY)
                    &&  selectedSave != nullptr)
                    {
                        boardModel.deleteGame(selectedSave->getString(), path);

                        boardModel.generateSaveFileNames();
                        buttons = generateSaveGames();
                        buttons = generateSaveGames();
                        height = static_cast<unsigned int>(buttons.size()) * 40.0f;
                        saveGameWindow.setSize({400, height + 175});
                        sf::FloatRect visible_area{0.0f, 0.0f, 400.0f, static_cast<float>(height) + 175.0f};
                        saveGameWindow.setView(sf::View(visible_area));

                        saveName.setPosition({20, static_cast<float>(height) + 120});
                        saveNameContainer.setPosition({0, static_cast<float>(height) + 100});
                        saveButton.setPosition({280.0f, static_cast<float>(height) + 20.0f});
                        deleteButton.setPosition({140.0f, static_cast<float>(height) + 20.0f});
                        cancelButton.setPosition({20.0f, static_cast<float>(height) + 20.0f});
                    }

                    if (cancelButton.getGlobalBounds().contains(clickX, clickY))
                    {
                        saveGameWindow.close();
                    }
                } break;
                default:
                    break;
                }
                break;
            default:
                break;
            }
        }
        saveGameWindow.clear();
    }
}

void View::Viewmodel::loadGame()
{
    boardModel.generateSaveFileNames();

    auto buttons = generateSaveGames();
    unsigned int height = static_cast<unsigned int>(buttons.size()) * 40;
    
	const std::string extension = ".csf";
	const std::string path = "../saves";

    sf::RenderWindow loadGameWindow{
        { 400, height + 100 },
        "Load game", 
        sf::Style::Close, 
        sf::ContextSettings(0, 0, 8)
    };

    loadButton.setPosition({280.0f, static_cast<float>(height) + 20.0f});
    deleteButton.setPosition({140.0f, static_cast<float>(height) + 20.0f});
    cancelButton.setPosition({20.0f, static_cast<float>(height) + 20.0f});

    sf::Button* selectedSave;
    while (loadGameWindow.isOpen())
    {
        loadGameWindow.draw(loadButton);
        loadGameWindow.draw(cancelButton);
        for (auto& button : buttons)
            loadGameWindow.draw(button);
        loadGameWindow.draw(deleteButton);
        loadGameWindow.display();

        sf::Event event;
        if (loadGameWindow.waitEvent(event))
        {
            switch (event.type)
            {
            case sf::Event::Closed:
                loadGameWindow.close();
                break;
            case sf::Event::MouseLeft:
                for (auto& button : buttons)
                {
                    button.detectHover();
                }
                loadButton.detectHover();
                deleteButton.detectHover();
                cancelButton.detectHover();
                break;
            case sf::Event::MouseMoved:
            {
                float moveX = static_cast<float>(event.mouseMove.x);
                float moveY = static_cast<float>(event.mouseMove.y);
                for (auto& button : buttons)
                {
                    if (&button != selectedSave)
                    {
                        button.detectHover(moveX, moveY);
                    }
                }
                loadButton.detectHover(moveX, moveY);
                deleteButton.detectHover(moveX, moveY);
                cancelButton.detectHover(moveX, moveY);
            } break;
            
            case sf::Event::MouseButtonPressed:
                switch (event.mouseButton.button)
                {
                case sf::Mouse::Left:
                {
                    float clickX = static_cast<float>(event.mouseButton.x);
                    float clickY = static_cast<float>(event.mouseButton.y);

                    for (std::vector<sf::Button>::size_type i = 0; i < buttons.size(); ++i)
                    {
                        if (buttons[i].getGlobalBounds().contains(clickX, clickY))
                        {
                            buttons[i].setBackgroundColor(sf::Color::Green);
                            selectedSave = &buttons[i];
                        } else {
                            switch (i % 3)
                            {
                            case 0: buttons[i].setBackgroundColor(BG_DARK);  break;
                            case 1: buttons[i].setBackgroundColor(BG_MID);   break;
                            case 2: buttons[i].setBackgroundColor(BG_LIGHT); break;
                            }
                        }
                    }

                    if (loadButton.getGlobalBounds().contains(clickX, clickY) 
                    &&  selectedSave != nullptr)
                    {
                        loadGameWindow.close();
                        boardModel.loadGame(selectedSave->getString() + extension, path);
                    }

                    if (deleteButton.getGlobalBounds().contains(clickX, clickY)
                    &&  selectedSave != nullptr)
                    {
                        boardModel.deleteGame(selectedSave->getString(), path);
                        
                        boardModel.generateSaveFileNames();
                        buttons = generateSaveGames();
                        height = static_cast<unsigned int>(buttons.size()) * 40.0f;
                        loadGameWindow.setSize({400, height + 100});
                        sf::FloatRect visible_area{0.0f, 0.0f, 400.0f, static_cast<float>(height) + 100.0f};
                        loadGameWindow.setView(sf::View(visible_area));

                        loadButton.setPosition({280.0f, static_cast<float>(height) + 20.0f});
                        deleteButton.setPosition({140.0f, static_cast<float>(height) + 20.0f});
                        cancelButton.setPosition({20.0f, static_cast<float>(height) + 20.0f});
                    }

                    if (cancelButton.getGlobalBounds().contains(clickX, clickY))
                    {
                        loadGameWindow.close();
                    }
                } break;
                default:
                    break;
                }
                break;
            default:
                break;
            }
        }
        loadGameWindow.clear();
    }
}

void View::Viewmodel::help()
{
    while (mainWindow.isOpen())
    {
        mainWindow.clear();

        drawHelp();

        mainWindow.display();

        sf::Event event;
        if (mainWindow.waitEvent(event))
        {
            switch (event.type)
            {
            case sf::Event::Closed: mainWindow.close(); break;
            case sf::Event::MouseButtonPressed:
            {
                const int clickX = event.mouseButton.x;
                const int clickY = event.mouseButton.y;

                if (event.mouseButton.button == sf::Mouse::Left)
                {
                    if (helpMenuKingBackground.getGlobalBounds().contains(clickX, clickY))
                    {
                        helpBoard.setTexture(helpKingBoard);
                    }
                    if (helpMenuPawnBackground.getGlobalBounds().contains(clickX, clickY))
                    {
                        helpBoard.setTexture(helpPawnBoard);
                    }
                    if (helpMenuKnightBackground.getGlobalBounds().contains(clickX, clickY))
                    {
                        helpBoard.setTexture(helpKnightBoard);
                    }
                    if (helpMenuBishopBackground.getGlobalBounds().contains(clickX, clickY))
                    {
                        helpBoard.setTexture(helpBishopBoard);
                    }
                    if (helpMenuRookBackground.getGlobalBounds().contains(clickX, clickY))
                    {
                        helpBoard.setTexture(helpRookBoard);
                    }
                    if (helpMenuQueenBackground.getGlobalBounds().contains(clickX, clickY))
                    {
                        helpBoard.setTexture(helpQueenBoard);
                    }
                    if (helpBackButton.getGlobalBounds().contains(clickX, clickY))
                    {
                        return;
                    }
                }
            }   break;
            case sf::Event::MouseMoved:
            {
                float moveX = static_cast<float>(event.mouseMove.x);
                float moveY = static_cast<float>(event.mouseMove.y);

                for (auto& bg : helpPieceBackgrounds)
                {
                    if (bg.getGlobalBounds().contains(moveX, moveY))
                    {
                        bg.setOutlineThickness(2);
                    }
                    else
                    {
                        bg.setOutlineThickness(0);
                    }
                }

                helpBackButton.detectHover(moveX, moveY);
            }   break;
            default:
                break;
            }
        }
    }
}

#pragma region Utility functions

Model::Color View::Viewmodel::chooseColor()
{
    sf::RenderWindow selectColorWindow({ 400, 150 }, "Choose your color!", 
        sf::Style::Titlebar, sf::ContextSettings(0, 0, 8));

    selectColorBackground.setSize({ 400.0f, 150.0f });
    selectColorBackground.setFillColor(BG_MID);

    while (selectColorWindow.isOpen())
    {
        selectColorWindow.clear();

        selectColorWindow.draw(selectColorBackground);
        selectColorWindow.draw(whiteColorBox);
        selectColorWindow.draw(randomColorBox);
        selectColorWindow.draw(blackColorBox);

        selectColorWindow.display();

        sf::Event event;
        if (selectColorWindow.waitEvent(event))
        {
        switch(event.type)
        {
        case sf::Event::Closed: selectColorWindow.close(); break;
        case sf::Event::MouseButtonPressed:
            if (event.mouseButton.button == sf::Mouse::Left)
            {
                float clickX = static_cast<float>(event.mouseButton.x);
                float clickY = static_cast<float>(event.mouseButton.y);

                if (whiteColorBox.getGlobalBounds().contains(clickX, clickY))
                {
                    return Model::Color::WHITE;
                }
                if (blackColorBox.getGlobalBounds().contains(clickX, clickY))
                {
                    return Model::Color::BLACK;
                }
                if (randomColorBox.getGlobalBounds().contains(clickX, clickY))
                {
                    return rand() % 2 == 0 ? Model::Color::WHITE : Model::Color::BLACK;
                }
            }
            break;
        case sf::Event::MouseMoved:
        {
            float moveX = static_cast<float>(event.mouseMove.x);
            float moveY = static_cast<float>(event.mouseMove.y);

            if (whiteColorBox.getGlobalBounds().contains(moveX, moveY))
                whiteColorBox.setOutlineThickness(2);
            else 
                whiteColorBox.setOutlineThickness(0);

            if (blackColorBox.getGlobalBounds().contains(moveX, moveY))
                blackColorBox.setOutlineThickness(2);
            else 
                blackColorBox.setOutlineThickness(0);

            if (randomColorBox.getGlobalBounds().contains(moveX, moveY))
                randomColorBox.setOutlineThickness(2);
            else 
                randomColorBox.setOutlineThickness(0);

        }   break;
        default:
            break;
        }
        }
    }

    // This should never be reached
    return Model::EMPTY;
}

void View::Viewmodel::drawEndGame(Model::Color winnerColor)
{
    std::string winner;
    switch (winnerColor)
    {
    case Model::Color::WHITE: winner = "white"; break;
    case Model::Color::BLACK: winner = "black"; break;
    case Model::Color::EMPTY: winner = "stalemate"; break;
    }
    sf::RenderWindow endGameWindow({ 300, 150 }, "Game ended!",
		sf::Style::Close, sf::ContextSettings(0, 0, 8));

    sf::RectangleShape endGameWindowBackground({300, 150});

    sf::Text endGameMessage("The winner is " + winner + "!", font);
    if (winnerColor == Model::Color::EMPTY)
        endGameMessage.setString("Stalemate!\n");
    endGameMessage.setFillColor(sf::Color::Black);
    endGameMessage.setPosition(
        (endGameWindow.getSize().x - endGameMessage.getGlobalBounds().width) / 2,
        (endGameWindow.getSize().y - endGameMessage.getGlobalBounds().height) / 2);
    
    while (endGameWindow.isOpen())
    {
        mainWindow.clear();
        endGameWindow.clear();

        drawGame();

        endGameWindow.draw(endGameWindowBackground);
        endGameWindow.draw(endGameMessage);

        mainWindow.display();
        endGameWindow.display();

        sf::Event event;
        if (endGameWindow.waitEvent(event))
        {
            switch(event.type)
            {
            case sf::Event::Closed: endGameWindow.close(); break;
            default:
                break;
            }
        }
    }
}

std::vector<sf::Button> View::Viewmodel::generateSaveGames()
{
    auto saves = boardModel.generateSaveFileNames();
    std::vector<sf::Button> buttons;
    for (std::vector<sf::Button>::size_type i = 0; i < saves.size(); ++i)
    {
        const sf::Color* bg;
        switch (i % 3)
        {
        case 0: bg = &BG_DARK;  break;
        case 1: bg = &BG_MID;   break;
        case 2: bg = &BG_LIGHT; break;
        }
        sf::Button button{
            { 400, 40 },
            *bg,
            saves[i],
            font,
            sf::Color::Black};
        button.setPosition({ 0, static_cast<float>(i) * 40 });
        buttons.push_back(button);
    }
    return buttons;
}

void View::Viewmodel::drawGame()
{
    for (const sf::CircleShape& s : board)
            mainWindow.draw(s);
    for (const sf::Sprite& p : pieceLayer)
        mainWindow.draw(p);
    for (const sf::Drawable* d : gameMenuItems)
        mainWindow.draw(*d);
    for (const sf::Text& t : coordinateSystem)
        mainWindow.draw(t);
    mainWindow.draw(mousePiece);
}

std::optional<int> View::Viewmodel::getClosestShapeIndex(
	const int x, const int y) const
{
    int minIndex = 0;
    int index = 0;
    double min = 100000.;
    double current = 0.;
    for (sf::Sprite piece : pieceLayer)
    {
        current = distance(x, y, piece);
        if (min > current) {
            min = current;
            minIndex = index;
        }
        ++index;
    }

    if (min > HEXA_R)
        return std::optional<int>();

    return std::make_optional<int>(minIndex);
}

const Model::Move* View::Viewmodel::promotePawn(const std::set<Model::Move>& moves)
{
    int from = moves.begin()->sourceIndex;
    int to = moves.begin()->targetIndex;
    auto& pos = pieceLayer[from].getPosition();

    float srcX = pos.x;
    float srcY = pos.y;

    knightBox.setPosition(srcX - 75.0f, srcY - 50.0f);
    bishopBox.setPosition(srcX - 25.0f, srcY - 50.0f);
    rookBox.setPosition(srcX + 25.0f, srcY - 50.0f);
    queenBox.setPosition(srcX + 75.0f, srcY - 50.0f);

    knightSprite.setPosition(srcX - 75.0f, srcY - 50.0f);
    bishopSprite.setPosition(srcX - 25.0f, srcY - 50.0f);
    rookSprite.setPosition(srcX + 25.0f, srcY - 50.0f);
    queenSprite.setPosition(srcX + 75.0f, srcY - 50.0f);

    switch (boardModel.colorOfIndex(from))
    {
    case Model::Color::WHITE:
        knightSprite.setTexture(whiteKnightTexture);
        bishopSprite.setTexture(whiteBishopTexture);
        rookSprite.setTexture(whiteRookTexture);
        queenSprite.setTexture(whiteQueenTexture);
        break;
    case Model::Color::BLACK:
        knightSprite.setTexture(blackKnightTexture);
        bishopSprite.setTexture(blackBishopTexture);
        rookSprite.setTexture(blackRookTexture);
        queenSprite.setTexture(blackQueenTexture);
        break;
    default:
        break;
    }

    std::optional<const Model::Move*> chosenMove;
    while (!chosenMove.has_value())
    {
        // drawGame();
        for (const auto* d : promotionPieces)
            mainWindow.draw(*d);
        mainWindow.display();

        sf::Event event;
        if (mainWindow.waitEvent(event))
        {
            switch (event.type)
            {
            case sf::Event::MouseButtonPressed:
                switch (event.mouseButton.button)
                {
                case sf::Mouse::Left:
                {
                    float clickX = static_cast<float>(event.mouseButton.x);
                    float clickY = static_cast<float>(event.mouseButton.y);
                    if (knightBox.getGlobalBounds().contains(clickX, clickY))
                    {
                        chosenMove.emplace(&(*moves.find({from, to, Model::Move::Flag::PROMOTE_TO_KNIGHT})));
                    }
                    if (bishopBox.getGlobalBounds().contains(clickX, clickY))
                    {
                        chosenMove.emplace(&(*moves.find({from, to, Model::Move::Flag::PROMOTE_TO_BISHOP})));
                    }
                    if (rookBox.getGlobalBounds().contains(clickX, clickY))
                    {
                        chosenMove.emplace(&(*moves.find({from, to, Model::Move::Flag::PROMOTE_TO_ROOK})));
                    }
                    if (queenBox.getGlobalBounds().contains(clickX, clickY))
                    {
                        chosenMove.emplace(&(*moves.find({from, to, Model::Move::Flag::PROMOTE_TO_QUEEN})));
                    }
                }   break;
                default:
                    break;
                }
                break;
            case sf::Event::MouseMoved:
            {
                float moveX = static_cast<float>(event.mouseMove.x);
                float moveY = static_cast<float>(event.mouseMove.y);
                if (knightBox.getGlobalBounds().contains(moveX, moveY))
                {
                    knightBox.setFillColor(sf::Color::Green);
                }
                else
                {
                    knightBox.setFillColor(sf::Color::Cyan);
                }
                if (bishopBox.getGlobalBounds().contains(moveX, moveY))
                {
                    bishopBox.setFillColor(sf::Color::Green);
                }
                else
                {
                    bishopBox.setFillColor(sf::Color::Cyan);
                }
                if (rookBox.getGlobalBounds().contains(moveX, moveY))
                {
                    rookBox.setFillColor(sf::Color::Green);
                }
                else
                {
                    rookBox.setFillColor(sf::Color::Cyan);
                }
                if (queenBox.getGlobalBounds().contains(moveX, moveY))
                {
                    queenBox.setFillColor(sf::Color::Green);
                }
                else
                {
                    queenBox.setFillColor(sf::Color::Cyan);
                }
            }   break;
            default:
                break;
            }
        }
    }
    boardModel.makeMove(*chosenMove.value());

    return chosenMove.value();
}

void View::Viewmodel::drawHelp()
{
    mainWindow.draw(helpMenuBackground);
    for (const auto& d : helpPieceBackgrounds)
        mainWindow.draw(d);
    for (const auto& d : helpPieces)
        mainWindow.draw(d);
    mainWindow.draw(helpBoard);
    mainWindow.draw(helpBackButton);
}

void View::Viewmodel::highlightCheckedKing()
{
    int whiteKingIndex = boardModel.getWhiteKingIndex();
    int blackKingIndex = boardModel.getBlackKingIndex();

    if (moveGenerator.isMyKingInCheck())
    {
        switch (boardModel.getCurrentColor())
        {
        case Model::WHITE: board[whiteKingIndex].setFillColor(sf::Color::Red); break;
        case Model::BLACK: board[blackKingIndex].setFillColor(sf::Color::Red); break;
        default:
			break;
        }
    }
}

void View::Viewmodel::updateLastMove()
{
    if (!boardModel.getMoveHistory().empty())
    {
        lastMoveText.setString("Last move:\n" + boardModel.madeMoveToString(*--boardModel.getMoveHistory().end()));
    }
    else
    {
        lastMoveText.setString("No moves made");
    }
}

#pragma endregion

#pragma region Event Handlers
void View::Viewmodel::mirrorModelState()
{
    ended = false;
    enablePieceDragging = true;
    for (int ind = 0; ind < 91; ++ind)
    {
        mirrorModelCell(ind);
    }
}

void View::Viewmodel::mirrorModelCell(const int ind)
{
    // Empty field
	if (boardModel.typeOfIndex(ind) == Model::PieceType::NONE)
		pieceLayer[ind].setTexture(transparent);

	switch (boardModel.colorOfIndex(ind)) 
	{
	case Model::Color::WHITE:
		switch (boardModel.typeOfIndex(ind))
		{
		case Model::PieceType::KING:   pieceLayer[ind].setTexture(whiteKingTexture);   break;
		case Model::PieceType::PAWN:   pieceLayer[ind].setTexture(whitePawnTexture);   break;
		case Model::PieceType::KNIGHT: pieceLayer[ind].setTexture(whiteKnightTexture); break;
		case Model::PieceType::BISHOP: pieceLayer[ind].setTexture(whiteBishopTexture); break;
		case Model::PieceType::ROOK:   pieceLayer[ind].setTexture(whiteRookTexture);   break;
		case Model::PieceType::QUEEN:  pieceLayer[ind].setTexture(whiteQueenTexture);  break;
        case Model::PieceType::NONE:   pieceLayer[ind].setTexture(transparent);        break;
		}
		break;
	case Model::Color::BLACK:
		switch (boardModel.typeOfIndex(ind))
		{
		case Model::PieceType::KING:   pieceLayer[ind].setTexture(blackKingTexture);   break;
		case Model::PieceType::PAWN:   pieceLayer[ind].setTexture(blackPawnTexture);   break;
		case Model::PieceType::KNIGHT: pieceLayer[ind].setTexture(blackKnightTexture); break;
		case Model::PieceType::BISHOP: pieceLayer[ind].setTexture(blackBishopTexture); break;
		case Model::PieceType::ROOK:   pieceLayer[ind].setTexture(blackRookTexture);   break;
		case Model::PieceType::QUEEN:  pieceLayer[ind].setTexture(blackQueenTexture);  break;
        case Model::PieceType::NONE:   pieceLayer[ind].setTexture(transparent);        break;
		}
		break;
    default:
        break;
	}
}

void View::Viewmodel::mirrorCurrentPlayer(bool whiteToMove)
{
    if (whiteToMove)
    {
        currentPlayerColorButton.setBackgroundColor(sf::Color::White);
        currentPlayerColorButton.setTextColor(sf::Color::Black);
    }
    else
    {
        currentPlayerColorButton.setBackgroundColor(sf::Color::Black);
        currentPlayerColorButton.setTextColor(sf::Color::White);
    }
}

void View::Viewmodel::boardInfoChangedHandler()
{
    moveGenerator.generateMoves(false);
    updateLastMove();
    for (int i = 0; i < 91; ++i)
    {
        board[i].setFillColor(bgColorMap.at(i));
    }
    highlightCheckedKing();
    if (moveGenerator.winnerColor().has_value())
    {
        ended = true;
    }
}

void View::Viewmodel::roundChangedHandler(int round)
{
    roundCounter.setString("Round: " + std::to_string(round));
}

#pragma endregion

#pragma region Setup Functions
void View::Viewmodel::setupHelp()
{
    const std::string relPath = "../assets/";
    const std::string piecePrefix =  "Chess_";
    const std::string piecePostfix = "lt45.png";
    const std::string boardPostfix = "_moves.png";

    helpKingTexture.loadFromFile(relPath + piecePrefix + "k" + piecePostfix);
    helpPawnTexture.loadFromFile(relPath + piecePrefix + "p" + piecePostfix);
    helpKnightTexture.loadFromFile(relPath + piecePrefix + "n" + piecePostfix);
    helpBishopTexture.loadFromFile(relPath + piecePrefix + "b" + piecePostfix);
    helpRookTexture.loadFromFile(relPath + piecePrefix + "r" + piecePostfix);
    helpQueenTexture.loadFromFile(relPath + piecePrefix + "q" + piecePostfix);
    helpKingBoard.loadFromFile(relPath + "king" + boardPostfix);
    helpPawnBoard.loadFromFile(relPath + "pawn" + boardPostfix);
    helpKnightBoard.loadFromFile(relPath + "knight" + boardPostfix);
    helpBishopBoard.loadFromFile(relPath + "bishop" + boardPostfix);
    helpRookBoard.loadFromFile(relPath + "rook" + boardPostfix);
    helpQueenBoard.loadFromFile(relPath + "queen" + boardPostfix);

    helpKingTexture.setSmooth(true);
    helpPawnTexture.setSmooth(true);
    helpKnightTexture.setSmooth(true);
    helpBishopTexture.setSmooth(true);
    helpRookTexture.setSmooth(true);
    helpQueenTexture.setSmooth(true);
    helpKingBoard.setSmooth(true);
    helpPawnBoard.setSmooth(true);
    helpKnightBoard.setSmooth(true);
    helpBishopBoard.setSmooth(true);
    helpRookBoard.setSmooth(true);
    helpQueenBoard.setSmooth(true);

    helpKingSprite.setTexture(helpKingTexture);
    helpPawnSprite.setTexture(helpPawnTexture);
    helpKnightSprite.setTexture(helpKnightTexture);
    helpBishopSprite.setTexture(helpBishopTexture);
    helpRookSprite.setTexture(helpRookTexture);
    helpQueenSprite.setTexture(helpQueenTexture);

    helpKingSprite.setOrigin(TEXTURE_SIZE / 2, TEXTURE_SIZE / 2);
    helpPawnSprite.setOrigin(TEXTURE_SIZE / 2, TEXTURE_SIZE / 2);
    helpKnightSprite.setOrigin(TEXTURE_SIZE / 2, TEXTURE_SIZE / 2);
    helpBishopSprite.setOrigin(TEXTURE_SIZE / 2, TEXTURE_SIZE / 2);
    helpRookSprite.setOrigin(TEXTURE_SIZE / 2, TEXTURE_SIZE / 2);
    helpQueenSprite.setOrigin(TEXTURE_SIZE / 2, TEXTURE_SIZE / 2);

    helpBoard.setScale({600.0f / 667.0f, 600.0f / 667.0f});
    helpBoard.setTexture(helpKingBoard);

    helpMenuBackground.setFillColor(BG_MID);
    helpMenuBackground.setPosition({600.0f, 0.0f});
    helpMenuBackground.setSize({200.0f, WINDOW_HEIGHT});

    helpMenuKingBackground.setSize({60.0f, 60.0f});
    helpMenuPawnBackground.setSize({60.0f, 60.0f});
    helpMenuKnightBackground.setSize({60.0f, 60.0f});
    helpMenuBishopBackground.setSize({60.0f, 60.0f});
    helpMenuRookBackground.setSize({60.0f, 60.0f});
    helpMenuQueenBackground.setSize({60.0f, 60.0f});

    helpMenuKingBackground.setPosition({630.0f, 30.0f});
    helpMenuPawnBackground.setPosition({710.0f, 30.0f});
    helpMenuKnightBackground.setPosition({630.0f, 110.0f});
    helpMenuBishopBackground.setPosition({710.0f, 110.0f});
    helpMenuRookBackground.setPosition({630.0f, 190.0f});
    helpMenuQueenBackground.setPosition({710.0f, 190.0f});

    helpKingSprite.setPosition({660.0f, 60.0f});
    helpPawnSprite.setPosition({740.0f, 60.0f});
    helpKnightSprite.setPosition({660.0f, 140.0f});
    helpBishopSprite.setPosition({740.0f, 140.0f});
    helpRookSprite.setPosition({660.0f, 220.0f});
    helpQueenSprite.setPosition({740.0f, 220.0f});

    helpMenuKingBackground.setFillColor(BG_DARK);
    helpMenuPawnBackground.setFillColor(BG_DARK);
    helpMenuKnightBackground.setFillColor(BG_DARK);
    helpMenuBishopBackground.setFillColor(BG_DARK);
    helpMenuRookBackground.setFillColor(BG_DARK);
    helpMenuQueenBackground.setFillColor(BG_DARK);

    helpMenuKingBackground.setOutlineColor(sf::Color::Blue);
    helpMenuPawnBackground.setOutlineColor(sf::Color::Blue);
    helpMenuKnightBackground.setOutlineColor(sf::Color::Blue);
    helpMenuBishopBackground.setOutlineColor(sf::Color::Blue);
    helpMenuRookBackground.setOutlineColor(sf::Color::Blue);
    helpMenuQueenBackground.setOutlineColor(sf::Color::Blue);

    helpBoard.setPosition({0.0f, 0.0f});
    helpBackButton.setPosition({625.0f, 605.0f});

    helpPieces.push_back(helpKingSprite);
    helpPieces.push_back(helpPawnSprite);
    helpPieces.push_back(helpKnightSprite);
    helpPieces.push_back(helpBishopSprite);
    helpPieces.push_back(helpRookSprite);
    helpPieces.push_back(helpQueenSprite);

    helpPieceBackgrounds.push_back(helpMenuKingBackground);
    helpPieceBackgrounds.push_back(helpMenuPawnBackground);
    helpPieceBackgrounds.push_back(helpMenuKnightBackground);
    helpPieceBackgrounds.push_back(helpMenuBishopBackground);
    helpPieceBackgrounds.push_back(helpMenuRookBackground);
    helpPieceBackgrounds.push_back(helpMenuQueenBackground);
}

void View::Viewmodel::setupColorBoxes()
{
    whiteColorBox.setSize({100.0f, 100.0f});
    randomColorBox.setSize({100.0f, 100.0f});
    blackColorBox.setSize({100.0f, 100.0f});

    whiteColorBox.setPosition({25.0f, 25.0f});
    randomColorBox.setPosition({150.0f, 25.0f});
    blackColorBox.setPosition({275.0f, 25.0f});

    whiteColorBox.setOutlineColor(sf::Color::Blue);
    randomColorBox.setOutlineColor(sf::Color::Blue);
    blackColorBox.setOutlineColor(sf::Color::Blue);

    whiteColorBox.setTexture(&whiteBackground);
    randomColorBox.setTexture(&randomBackground);
    blackColorBox.setTexture(&blackBackground);
}

void View::Viewmodel::setupAssets()
{
    const std::string relPath = "../assets/";
    const std::string prefix =   "Chess_";
    const std::string postfix =  "t45.png";

    transparent       .loadFromFile(relPath + "transparent.png");
    blackPawnTexture  .loadFromFile(relPath + prefix + "pd" + postfix); blackPawnTexture  .setSmooth(true);
    whitePawnTexture  .loadFromFile(relPath + prefix + "pl" + postfix); whitePawnTexture  .setSmooth(true);
    blackKnightTexture.loadFromFile(relPath + prefix + "nd" + postfix); blackKnightTexture.setSmooth(true);
    whiteKnightTexture.loadFromFile(relPath + prefix + "nl" + postfix); whiteKnightTexture.setSmooth(true);
    blackBishopTexture.loadFromFile(relPath + prefix + "bd" + postfix); blackBishopTexture.setSmooth(true);
    whiteBishopTexture.loadFromFile(relPath + prefix + "bl" + postfix); whiteBishopTexture.setSmooth(true);
    blackRookTexture  .loadFromFile(relPath + prefix + "rd" + postfix); blackRookTexture  .setSmooth(true);
    whiteRookTexture  .loadFromFile(relPath + prefix + "rl" + postfix); whiteRookTexture  .setSmooth(true);
    blackKingTexture  .loadFromFile(relPath + prefix + "kd" + postfix); blackKingTexture  .setSmooth(true);
    whiteKingTexture  .loadFromFile(relPath + prefix + "kl" + postfix); whiteKingTexture  .setSmooth(true);
    blackQueenTexture .loadFromFile(relPath + prefix + "qd" + postfix); blackQueenTexture .setSmooth(true);
    whiteQueenTexture .loadFromFile(relPath + prefix + "ql" + postfix); whiteQueenTexture .setSmooth(true);
    font              .loadFromFile(relPath + "arial.ttf");             font              .setSmooth(true);
    whiteBackground   .loadFromFile(relPath + "white_background.png");  whiteBackground   .setSmooth(true);
    randomBackground  .loadFromFile(relPath + "random_background.png"); randomBackground  .setSmooth(true);
    blackBackground   .loadFromFile(relPath + "black_background.png");  blackBackground   .setSmooth(true);

    icon.loadFromFile(relPath + prefix + "nl" + postfix);

    mainWindow.setIcon(whiteKnightTexture.getSize().x, whiteKnightTexture.getSize().y, icon.getPixelsPtr());
}

void View::Viewmodel::setupBoard()
{
    // Draw board
    int ind = 0;
	for (int col = 1; col <= 11; ++col) {
		int counter = Model::Board::fileLengths[col - 1];
		for (int row = -Model::Board::fileLengths[col - 1] / 2 + (col % 2 == 1 ? 0 : -1);
			row < Model::Board::fileLengths[col - 1] / 2;
			++row, ++counter, ++ind)
		{
			sf::CircleShape back_layer(HEXA_R, 6);
			back_layer.setOrigin(HEXA_R, HEXA_R);
			back_layer.rotate(30);

			switch (counter % 3) {
			case 0:
                bgColorMap.insert({ind, BG_LIGHT});
                moveBgColor.insert({ind, MOVE_BG_LIGHT});
                back_layer.setFillColor(BG_LIGHT); 
                break;
			case 1:
                bgColorMap.insert({ind, BG_MID});
                moveBgColor.insert({ind, MOVE_BG_MID});
                back_layer.setFillColor(BG_MID); 
                break;
			case 2:
                bgColorMap.insert({ind, BG_DARK});
                moveBgColor.insert({ind, MOVE_BG_DARK});
                back_layer.setFillColor(BG_DARK); 
                break;
			}
			back_layer.setPosition(1.5f * HEXA_R * col + LEFT_PADDING,
				TOP_PADDING + HEXA_R * 11.0f + HEXA_R * sqrt(3.0f) * row +
				(col % 2 == 1 ? 0.0f : HEXA_R * sqrt(3.0f) / 2.0f));
			board[ind] = back_layer;

			sf::Sprite piecegon;
			piecegon.setOrigin(TEXTURE_SIZE / 2, TEXTURE_SIZE / 2);
			piecegon.setPosition(1.5f * HEXA_R * col + LEFT_PADDING,
				TOP_PADDING + HEXA_R * 11.0f + HEXA_R * sqrt(3.0f) * row +
				(col % 2 == 1 ? 0.0f : HEXA_R * sqrt(3.0f) / 2.0f));
			pieceLayer[ind] = piecegon;
		}
	}

    // Draw the letter number system
    // Numbers 6-11
    for (float i = 6; i <= 11; ++i)
    {
        sf::Text t1{std::to_string(static_cast<int>(i)), font, 23};
        t1.setOrigin({ t1.getGlobalBounds().width, 0 });
        t1.setPosition({ 35 + (i-6) * HEXA_R * 1.5f, 159 - (i-6) * HEXA_R * (sqrt(3.0f) / 2) });
        coordinateSystem.push_back(t1);

        sf::Text t2{std::to_string(static_cast<int>(i)), font, 23};
        t2.setOrigin({ 0, 0 });
        t2.setPosition({ 550 - (i-6) * HEXA_R * 1.5f, 159 - (i-6) * HEXA_R * (sqrt(3.0f) / 2) });
        coordinateSystem.push_back(t2);
    }

    // Numbers 1-5
    for (float i = 1; i <= 5; ++i)
    {
        sf::Text t1{ std::to_string(static_cast<int>(i)), font, 23 };
        t1.setOrigin({ 0, 0 });
        t1.setPosition({ 23, 159 - (i-6) * HEXA_R * sqrt(3.0f) });
        coordinateSystem.push_back(t1);

        sf::Text t2{ std::to_string(static_cast<int>(i)), font, 23 };
        t2.setOrigin({ 0, 0 });
        t2.setPosition({ 550, 159 - (i-6) * HEXA_R * sqrt(3.0f) });
        coordinateSystem.push_back(t2);
    }

    // letters a-f
    // 'a' unicode is 97
    for (char i = 'a'; i <= 'f'; ++i)
    {
        sf::Text t{ i, font, 23 };
        t.setOrigin({ t.getGlobalBounds().width, t.getGlobalBounds().height });
        t.setPosition({ 72 + (i-'a') * HEXA_R * 1.5f, 505 + (i-'a') * HEXA_R * (sqrt(3.0f) / 2) });
        coordinateSystem.push_back(t);
    }

    // letters g-l
    // 'g' unicode is 103
    for (char i = 'g'; i <= 'l'; ++i)
    {
        if (i == 'j')
            ++i;

        sf::Text t{ i, font, 23 };
        t.setOrigin({ t.getGlobalBounds().width, t.getGlobalBounds().height });
        if (i > 'j')
        {
            t.setPosition({ 342 + (i-'h') * HEXA_R * 1.5f, 609 - (i-'h') * HEXA_R * (sqrt(3.0f) / 2) });
        }
        if (i < 'j')
        {
            t.setPosition({ 342 + (i-'g') * HEXA_R * 1.5f, 609 - (i-'g') * HEXA_R * (sqrt(3.0f) / 2) });
        }
        coordinateSystem.push_back(t);
    }
}

void View::Viewmodel::setupFollowMousePiece()
{
    mousePiece.setPosition({0, 0});
    mousePiece.setOrigin(TEXTURE_SIZE / 2, TEXTURE_SIZE / 2);
}

void View::Viewmodel::setupEventHandlers()
{
    boardModel.boardChangedAtEvent.addHandler([this](int ind){ mirrorModelCell(ind); });
    boardModel.newGameEvent.addHandler([this]() { mirrorModelState(); });
    boardModel.turnChangedEvent.addHandler([this](bool whiteToMove) { mirrorCurrentPlayer(whiteToMove); });
    boardModel.roundChangedEvent.addHandler([this](int r) { roundChangedHandler(r); });
    boardModel.boardInfoChangedEvent.addHandler([this]() { boardInfoChangedHandler(); });
}

void View::Viewmodel::setupMainMenu()
{
    singleplayerButton.setPosition({LEFT_PADDING + MENU_LEFT + MENU_LEFT_PAD, TOP_PADDING + 75});
    multiplayerButton.setPosition({LEFT_PADDING + MENU_LEFT + MENU_LEFT_PAD, TOP_PADDING + 150});
    helpButton.setPosition({LEFT_PADDING + MENU_LEFT + MENU_LEFT_PAD, TOP_PADDING + 225});
    exitButton.setPosition({LEFT_PADDING + MENU_LEFT + MENU_LEFT_PAD, TOP_PADDING + 300});

    mainMenuItems.push_back(&singleplayerButton);
    mainMenuItems.push_back(&multiplayerButton);
    mainMenuItems.push_back(&helpButton);
    mainMenuItems.push_back(&exitButton);
}

void View::Viewmodel::setupGameMenu()
{
    menuBackground.setPosition(LEFT_PADDING + MENU_LEFT, 0);
    menuBackground.setFillColor(BG_MID);
    roundCounter.setFillColor(sf::Color::Black);
    lastMoveText.setFillColor(sf::Color::Black);

    currentPlayerColorButton.setPosition({ LEFT_PADDING + MENU_LEFT + MENU_LEFT_PAD, TOP_PADDING });
    newGameButton.setPosition({ LEFT_PADDING + MENU_LEFT + MENU_LEFT_PAD, TOP_PADDING + 75 });
    saveGameButton.setPosition({ LEFT_PADDING + MENU_LEFT + MENU_LEFT_PAD, TOP_PADDING + 150 });
    loadGameButton.setPosition({ LEFT_PADDING + MENU_LEFT + MENU_LEFT_PAD, TOP_PADDING + 225 });
    quitGameButton.setPosition({ LEFT_PADDING + MENU_LEFT + MENU_LEFT_PAD, TOP_PADDING + 300 });
    roundCounter.setPosition({ LEFT_PADDING + MENU_LEFT + MENU_LEFT_PAD, TOP_PADDING + 375 });
    lastMoveText.setPosition({ LEFT_PADDING + MENU_LEFT + MENU_LEFT_PAD, TOP_PADDING + 400 });

    gameMenuItems.push_back(&menuBackground);
    gameMenuItems.push_back(&currentPlayerColorButton);
    gameMenuItems.push_back(&roundCounter);
    gameMenuItems.push_back(&lastMoveText);
    gameMenuItems.push_back(&newGameButton);
    gameMenuItems.push_back(&saveGameButton);
    gameMenuItems.push_back(&loadGameButton);
    gameMenuItems.push_back(&quitGameButton);
}

void View::Viewmodel::setupPromotionPieces()
{
    knightBox.setFillColor(sf::Color::Cyan);
    bishopBox.setFillColor(sf::Color::Cyan);
    rookBox.setFillColor(sf::Color::Cyan);
    queenBox.setFillColor(sf::Color::Cyan);

    knightBox.setSize({TEXTURE_SIZE, TEXTURE_SIZE});
    bishopBox.setSize({TEXTURE_SIZE, TEXTURE_SIZE});
    rookBox.setSize({TEXTURE_SIZE, TEXTURE_SIZE});
    queenBox.setSize({TEXTURE_SIZE, TEXTURE_SIZE});

    knightBox.setOrigin({TEXTURE_SIZE / 2, TEXTURE_SIZE / 2});
    bishopBox.setOrigin({TEXTURE_SIZE / 2, TEXTURE_SIZE / 2});
    rookBox.setOrigin({TEXTURE_SIZE / 2, TEXTURE_SIZE / 2});
    queenBox.setOrigin({TEXTURE_SIZE / 2, TEXTURE_SIZE / 2});

    knightBox.setOutlineThickness(5.0f);
    bishopBox.setOutlineThickness(5.0f);
    rookBox.setOutlineThickness(5.0f);
    queenBox.setOutlineThickness(5.0f);

    knightBox.setOutlineColor(sf::Color::Blue);
    bishopBox.setOutlineColor(sf::Color::Blue);
    rookBox.setOutlineColor(sf::Color::Blue);
    queenBox.setOutlineColor(sf::Color::Blue);

    knightSprite.setOrigin({TEXTURE_SIZE / 2, TEXTURE_SIZE / 2});
    bishopSprite.setOrigin({TEXTURE_SIZE / 2, TEXTURE_SIZE / 2});
    rookSprite.setOrigin({TEXTURE_SIZE / 2, TEXTURE_SIZE / 2});
    queenSprite.setOrigin({TEXTURE_SIZE / 2, TEXTURE_SIZE / 2});

    promotionPieces.push_back(&knightBox);
    promotionPieces.push_back(&bishopBox);
    promotionPieces.push_back(&rookBox);
    promotionPieces.push_back(&queenBox);

    promotionPieces.push_back(&knightSprite);
    promotionPieces.push_back(&bishopSprite);
    promotionPieces.push_back(&rookSprite);
    promotionPieces.push_back(&queenSprite);
}

void View::Viewmodel::setupSaveLoadMenu()
{
    saveNameContainer.setFillColor(sf::Color::White);
    saveName.setFont(font);
    saveName.setFillColor(sf::Color::Black);
}
#pragma endregion