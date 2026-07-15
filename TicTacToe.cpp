/*
    Tic-Tac-Toe (SFML)
    ------------------
    Two players take turns marking a 3x3 grid with X and O.
    First to get three in a row (horizontal, vertical, or diagonal) wins.

    Controls:
      - Left-click a cell to place your mark.
      - After the game ends, click anywhere to play again.

    Required files in the working directory:
      - arial.ttf   (font, required)
      - win.wav     (optional sound played when someone wins — game still
                      runs fine if this file is missing)
*/

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <iostream>
#include <array>

enum class Player { None, X, O };

class TicTacToe {
public:
    TicTacToe() {
        window.create(sf::VideoMode(300, 300), "Tic-Tac-Toe");
        window.setFramerateLimit(60);

        if (!font.loadFromFile("arial.ttf")) {
            std::cerr << "Warning: could not load arial.ttf. "
                         "Make sure it's in the working directory.\n";
        }

        // Win sound is optional; don't fail the game if it's missing.
        hasWinSound = winBuffer.loadFromFile("win.wav");
        if (hasWinSound) winSound.setBuffer(winBuffer);

        resetBoard();
        setupGridLines();
        setupStatusText();
    }

    void run() {
        while (window.isOpen()) {
            handleEvents();
            render();
        }
    }

private:
    sf::RenderWindow window;
    sf::RectangleShape gridLines[4];
    sf::Font font;

    std::array<std::array<Player, 3>, 3> board;
    Player currentPlayer = Player::X;

    bool gameOver = false;
    std::string resultMessage;
    std::array<sf::Vector2i, 3> winCells; // cell coords that form the win line
    bool hasWinLine = false;

    sf::SoundBuffer winBuffer;
    sf::Sound winSound;
    bool hasWinSound = false;

    sf::Text statusText;

    //----------------------------------------------------------
    void resetBoard() {
        for (auto& row : board)
            row.fill(Player::None);
        currentPlayer = Player::X;
        gameOver = false;
        hasWinLine = false;
        resultMessage.clear();
    }

    void setupGridLines() {
        for (int i = 0; i < 4; ++i) {
            gridLines[i].setFillColor(sf::Color::Black);
            if (i < 3) {
                gridLines[i].setSize(sf::Vector2f(300.f, 6.f));
                gridLines[i].setPosition(0.f, 100.f * i);
            } else {
                gridLines[i].setSize(sf::Vector2f(6.f, 300.f));
                gridLines[i].setPosition(100.f, 0.f);
            }
        }
    }

    void setupStatusText() {
        statusText.setFont(font);
        statusText.setCharacterSize(22);
        statusText.setFillColor(sf::Color::White);
        statusText.setPosition(15.f, 120.f);
    }

    //----------------------------------------------------------
    void handleEvents() {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            }

            if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left) {

                if (gameOver) {
                    resetBoard();
                    continue;
                }

                int col = event.mouseButton.x / 100;
                int row = event.mouseButton.y / 100;

                if (row < 0 || row > 2 || col < 0 || col > 2)
                    continue;

                if (board[row][col] == Player::None) {
                    board[row][col] = currentPlayer;

                    if (checkWin()) {
                        resultMessage = (currentPlayer == Player::X ? "X wins!" : "O wins!");
                        gameOver = true;
                        if (hasWinSound) winSound.play();
                        std::cout << resultMessage << std::endl;
                    } else if (checkDraw()) {
                        resultMessage = "It's a draw!";
                        gameOver = true;
                        std::cout << resultMessage << std::endl;
                    } else {
                        currentPlayer = (currentPlayer == Player::X) ? Player::O : Player::X;
                    }
                }
            }
        }
    }

    //----------------------------------------------------------
    void render() {
        window.clear(sf::Color(245, 245, 245));

        for (auto& line : gridLines)
            window.draw(line);

        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                if (board[row][col] == Player::X)
                    drawMark("X", row, col, sf::Color::Red);
                else if (board[row][col] == Player::O)
                    drawMark("O", row, col, sf::Color::Blue);
            }
        }

        if (hasWinLine)
            drawWinLine();

        if (gameOver) {
            // Semi-transparent banner behind the message so it's readable
            // over the board.
            sf::RectangleShape banner(sf::Vector2f(300.f, 40.f));
            banner.setPosition(0.f, 120.f);
            banner.setFillColor(sf::Color(0, 0, 0, 160));
            window.draw(banner);

            statusText.setString(resultMessage + "  (click to restart)");
            statusText.setCharacterSize(16);
            statusText.setPosition(10.f, 128.f);
            window.draw(statusText);
        }

        window.display();
    }

    void drawMark(const std::string& symbol, int row, int col, sf::Color color) {
        sf::Text text(symbol, font, 80);
        text.setFillColor(color);
        text.setStyle(sf::Text::Bold);

        // Center the glyph within its cell using its actual bounds.
        sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin(bounds.left + bounds.width / 2.f,
                        bounds.top + bounds.height / 2.f);
        text.setPosition(col * 100.f + 50.f, row * 100.f + 50.f);

        window.draw(text);
    }

    void drawWinLine() {
        sf::Vector2f start(winCells[0].x * 100.f + 50.f, winCells[0].y * 100.f + 50.f);
        sf::Vector2f end(winCells[2].x * 100.f + 50.f, winCells[2].y * 100.f + 50.f);

        sf::Vector2f dir = end - start;
        float length = std::sqrt(dir.x * dir.x + dir.y * dir.y);

        sf::RectangleShape line(sf::Vector2f(length, 6.f));
        line.setFillColor(sf::Color(0, 180, 0, 200));
        line.setOrigin(0.f, 3.f);
        line.setPosition(start);
        line.setRotation(std::atan2(dir.y, dir.x) * 180.f / 3.14159265f);

        window.draw(line);
    }

    //----------------------------------------------------------
    bool checkWin() {
        // Rows and columns
        for (int i = 0; i < 3; ++i) {
            if (board[i][0] != Player::None &&
                board[i][0] == board[i][1] && board[i][1] == board[i][2]) {
                setWinCells({0,i}, {1,i}, {2,i});
                return true;
            }
            if (board[0][i] != Player::None &&
                board[0][i] == board[1][i] && board[1][i] == board[2][i]) {
                setWinCells({i,0}, {i,1}, {i,2});
                return true;
            }
        }
        // Diagonals
        if (board[0][0] != Player::None &&
            board[0][0] == board[1][1] && board[1][1] == board[2][2]) {
            setWinCells({0,0}, {1,1}, {2,2});
            return true;
        }
        if (board[0][2] != Player::None &&
            board[0][2] == board[1][1] && board[1][1] == board[2][0]) {
            setWinCells({2,0}, {1,1}, {0,2});
            return true;
        }
        return false;
    }

    void setWinCells(sf::Vector2i a, sf::Vector2i b, sf::Vector2i c) {
        winCells = { a, b, c };
        hasWinLine = true;
    }

    bool checkDraw() {
        for (auto& row : board)
            for (auto& cell : row)
                if (cell == Player::None)
                    return false;
        return true;
    }
};

int main() {
    TicTacToe game;
    game.run();
    return 0;
}
