#ifndef VIEWMODEL_H
#define VIEWMODEL_H

#include <SFML/Graphics.hpp>
#include <optional>
#include <math.h>
#include <button.h>
#include <board.h>
#include <move.h>
#include <board.h>
#include <moveGen.h>

namespace View
{
class Viewmodel
{
private:
    #pragma region Constants
    static constexpr int HEXA_R = 30;
    static constexpr int WINDOW_WIDTH = 800;
    static constexpr int WINDOW_HEIGHT = 680;
	static constexpr float TEXTURE_SIZE = 45.0f;
	static constexpr float LEFT_PADDING = 25.0f;
	static constexpr float TOP_PADDING = 25.0f;
    static constexpr float MENU_LEFT = 575.0f;
    static constexpr float MENU_LEFT_PAD = 25.0f;
    static constexpr float BUTTON_WIDTH = 150.0f;
    static constexpr float BUTTON_HEIGHT = 50.0f;
    static constexpr float MENU_WIDTH = 200.0f;

    const sf::Color BG_DARK{ 210, 140, 70 };
	const sf::Color BG_MID{ 233, 173, 113 };
	const sf::Color BG_LIGHT{ 255, 207, 159 };
    const sf::Color MOVE_BG_DARK{ 139, 219, 43 };
	const sf::Color MOVE_BG_MID{ 155, 227, 73 };
	const sf::Color MOVE_BG_LIGHT{ 170, 237, 104 };
    const sf::Color BUTTON_HOVER_COLOR{ 141, 79, 215 };
    const sf::Color BUTTON_BG_COLOR{ 66, 66, 66 };
    #pragma endregion
    
    #pragma region Assets
    sf::Texture transparent;
    sf::Texture whiteKingTexture;
    sf::Texture whitePawnTexture;
    sf::Texture whiteKnightTexture;
    sf::Texture whiteBishopTexture;
    sf::Texture whiteRookTexture;
    sf::Texture whiteQueenTexture;
    sf::Texture blackKingTexture;
    sf::Texture blackPawnTexture;
    sf::Texture blackKnightTexture;
    sf::Texture blackBishopTexture;
    sf::Texture blackRookTexture;
    sf::Texture blackQueenTexture;
    sf::Texture whiteBackground;
    sf::Texture blackBackground;
    sf::Texture randomBackground;
    sf::Font font;
    sf::Image icon;
    void setupAssets();
    #pragma endregion

    #pragma region Game
    bool ended;
    bool enablePieceDragging;
    sf::RenderWindow mainWindow;
    std::map<int, const sf::Color&> bgColorMap;
    std::map<int, const sf::Color&> moveBgColor;
    sf::Sprite mousePiece;
    sf::RectangleShape menuBackground;
    sf::Button currentPlayerColorButton;
    sf::Button newGameButton;
    sf::Button saveGameButton;
    sf::Button loadGameButton;
    sf::Button quitGameButton;
    sf::Text roundCounter;
    sf::Text lastMoveText;
    Model::Board boardModel;
    Model::MoveGenerator moveGenerator;
    std::vector<sf::CircleShape> board;
    std::vector<sf::Sprite> pieceLayer;
    std::vector<sf::Text> coordinateSystem;
    std::vector<sf::Drawable*> gameMenuItems;
    void singleplayer();
    void multiplayer();
    void drawGame();
    void drawEndGame(Model::Color winnerColor);
    void setupBoard();
    void setupFollowMousePiece();
    void setupEventHandlers();
    void setupGameMenu();
    const Model::Move* promotePawn(const std::set<Model::Move>& moves);
    #pragma endregion
    
    #pragma region Singleplayer specific
    Model::Color playerColor;
    sf::RectangleShape selectColorBackground;
    sf::RectangleShape whiteColorBox;
    sf::RectangleShape blackColorBox;
    sf::RectangleShape randomColorBox;
    sf::Button playerColorButton;
    Model::Color chooseColor();
    void setupColorBoxes();
    #pragma endregion

    #pragma region Promotion extras
    sf::RectangleShape knightBox;
    sf::RectangleShape bishopBox;
    sf::RectangleShape rookBox;
    sf::RectangleShape queenBox;
    sf::Sprite knightSprite;
    sf::Sprite bishopSprite;
    sf::Sprite rookSprite;
    sf::Sprite queenSprite;
    std::vector<sf::Drawable*> promotionPieces;
    void setupPromotionPieces();
    #pragma endregion

    #pragma region Main menu
    sf::Button singleplayerButton;
    sf::Button multiplayerButton;
    sf::Button helpButton;
    sf::Button exitButton;
    std::vector<sf::Drawable*> mainMenuItems;
    void saveGame();
    void loadGame();
    void help();
    void setupMainMenu();
    std::vector<sf::Button> generateSaveGames();
    #pragma endregion

    #pragma region Save and load
    sf::Button saveButton;
    sf::Button loadButton;
    sf::Button deleteButton;
    sf::Button cancelButton;
    sf::Text saveName;
    sf::RectangleShape saveNameContainer;
    void setupSaveLoadMenu();
    #pragma endregion

    #pragma region Help
    sf::Texture helpKingTexture;
    sf::Texture helpPawnTexture;
    sf::Texture helpKnightTexture;
    sf::Texture helpBishopTexture;
    sf::Texture helpRookTexture;
    sf::Texture helpQueenTexture;
    sf::Texture helpKingBoard;
    sf::Texture helpPawnBoard;
    sf::Texture helpKnightBoard;
    sf::Texture helpBishopBoard;
    sf::Texture helpRookBoard;
    sf::Texture helpQueenBoard;
    sf::Sprite helpKingSprite;
    sf::Sprite helpPawnSprite;
    sf::Sprite helpKnightSprite;
    sf::Sprite helpBishopSprite;
    sf::Sprite helpRookSprite;
    sf::Sprite helpQueenSprite;
    sf::Sprite helpBoard;
    sf::RectangleShape helpMenuBackground;
    sf::RectangleShape helpMenuKingBackground;
    sf::RectangleShape helpMenuPawnBackground;
    sf::RectangleShape helpMenuKnightBackground;
    sf::RectangleShape helpMenuBishopBackground;
    sf::RectangleShape helpMenuRookBackground;
    sf::RectangleShape helpMenuQueenBackground;
    std::vector<sf::Sprite> helpPieces;
    std::vector<sf::RectangleShape> helpPieceBackgrounds;
    sf::Button helpBackButton;
    void setupHelp();
    void drawHelp();
    #pragma endregion

    #pragma region Board event handlers
    void mirrorModelState();
    void mirrorModelCell(const int ind);
    void mirrorCurrentPlayer(bool color);
    void roundChangedHandler(int round);
    void boardInfoChangedHandler();
    #pragma endregion

    #pragma region Utility functions
    void updateLastMove();
    void highlightCheckedKing();
    std::optional<int> getClosestShapeIndex(const int x, const int y) const;
    inline double distance(const int x, const int y, const sf::Sprite& shape) const
    {
        return sqrt(
            pow(shape.getPosition().x - x, 2) +
            pow(shape.getPosition().y - y, 2));
    }
    #pragma endregion
public:
    Viewmodel();
    void mainMenu();
};
}

#endif // VIEWMODEL_H