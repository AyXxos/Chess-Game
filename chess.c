#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <SDL3_image/SDL_image.h>
#include <math.h>

// Compilation :
// gcc.exe chess.c -o Chess -IC:\libs\SDL3\include -LC:\libs\SDL3\lib -lSDL3 -IC:\libs\SDL3_TTF\include -LC:\libs\SDL3_TTF\lib -lSDL3_ttf -IC:\libs\SDL3_IMAGE\include -LC:\libs\SDL3_IMAGE\lib -lSDL3_image -mwindows

typedef enum
{
    PAWN,
    ROOK,
    KNIGHT,
    BISHOP,
    QUEEN,
    KING
} PieceType;

typedef struct
{
    int x, y;
    bool isWhite;
    PieceType type;
    bool firstMove;
    bool isAlive;
    int numPiece;
    bool enPassantVulnerable;
} Piece;

typedef struct
{
    int x, y; // case de destination
} Move;

Move possibleMoves[64];
int nbMoves = 0;
bool castleBlancGauche = false;
bool castleBlancDroite = false;
bool castleNoirGauche = false;
bool castleNoirDroite = false;
int nbPieces = 0;
bool player = false; // true pour blanc, false pour noir

static void fill_circle(SDL_Renderer *renderer, int cx, int cy, int radius)
{
    for (int dy = -radius; dy <= radius; ++dy)
    {
        int dx = (int)floor(sqrt((double)radius * radius - (double)dy * dy));
        SDL_RenderLine(renderer, (float)(cx - dx), (float)(cy + dy), (float)(cx + dx), (float)(cy + dy));
    }
}

Piece* selectRook(Piece *pieces, bool white, bool gauche)
{
    bool gaucheMaybe;
    for (int i = 0; i < nbPieces; i++)
    {
        gaucheMaybe = pieces[i].numPiece%2 == 1 ? true : false;
        if (pieces[i].type == ROOK && pieces[i].isWhite == white && pieces[i].isAlive == true && gaucheMaybe == gauche)
        {
            return &pieces[i];
        }
    }
    return NULL;
}

void drawChessboard(SDL_Renderer *renderer)
{
    int tileSize = 80;
    for (int row = 0; row < 8; row++)
    {
        for (int col = 0; col < 8; col++)
        {
            SDL_FRect tile = {col * tileSize, row * tileSize, tileSize, tileSize};
            if ((row + col) % 2 == 0)
            {
                SDL_SetRenderDrawColor(renderer, 252, 252, 252, 255); // Blanc
            }
            else
            {
                SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255); // Noir
            }
            SDL_RenderFillRect(renderer, &tile);
        }
    }
}

bool isOccupiedByRookDroite(int x, int y, Piece *pieces)
{
    for (int i = 0; i < nbPieces; i++)
    {
        if (!pieces[i].isAlive)
            continue;
        if (pieces[i].x == 7 && pieces[i].y == y && pieces[i].type == ROOK)
            return true;
    }
    return false;
}

bool isOccupiedByRookGauche(int x, int y, Piece *pieces)
{
    for (int i = 0; i < nbPieces; i++)
    {
        if (!pieces[i].isAlive)
            continue;
        if (pieces[i].x == 0 && pieces[i].y == y && pieces[i].type == ROOK)
            return true;
    }
    return false;
}

bool isOccupied(int x, int y, Piece *pieces)
{
    for (int i = 0; i < nbPieces; i++)
    {
        if (!pieces[i].isAlive)
            continue;
        if (pieces[i].x == x && pieces[i].y == y)
            return true;
    }
    return false;
}

bool isOccupiedByOtherColor(int x, int y, Piece *pieces, bool isWhite)
{
    for (int i = 0; i < nbPieces; i++)
    {
        if (!pieces[i].isAlive)
            continue;
        if (pieces[i].x == x && pieces[i].y == y && pieces[i].isWhite != isWhite)
            return true;
    }
    return false;
}

int generateMoves(Piece *piece, Piece *pieces, Move *movesBuffer, int maxMoves)
{
    int count = 0;
    if (!piece->isAlive)
        return 0;

    if (piece->type == PAWN)
    {
        if (piece->isWhite)
        {
            if (piece->y + 1 < 8 && !isOccupied(piece->x, piece->y + 1, pieces) && count < maxMoves)
                movesBuffer[count++] = (Move){piece->x, piece->y + 1};
            if (piece->firstMove && piece->y + 2 < 8 &&
                !isOccupied(piece->x, piece->y + 1, pieces) &&
                !isOccupied(piece->x, piece->y + 2, pieces) &&
                count < maxMoves)
                movesBuffer[count++] = (Move){piece->x, piece->y + 2};
            if (piece->x > 0 && piece->y + 1 < 8 && isOccupiedByOtherColor(piece->x - 1, piece->y + 1, pieces, piece->isWhite) && count < maxMoves)
                movesBuffer[count++] = (Move){piece->x - 1, piece->y + 1};
            if (piece->x < 7 && piece->y + 1 < 8 && isOccupiedByOtherColor(piece->x + 1, piece->y + 1, pieces, piece->isWhite) && count < maxMoves)
                movesBuffer[count++] = (Move){piece->x + 1, piece->y + 1};
        }
        else
        {
            if (piece->y - 1 >= 0 && !isOccupied(piece->x, piece->y - 1, pieces) && count < maxMoves)
                movesBuffer[count++] = (Move){piece->x, piece->y - 1};
            if (piece->firstMove && piece->y - 2 >= 0 &&
                !isOccupied(piece->x, piece->y - 1, pieces) &&
                !isOccupied(piece->x, piece->y - 2, pieces) &&
                count < maxMoves)
                movesBuffer[count++] = (Move){piece->x, piece->y - 2};
            if (piece->x > 0 && piece->y - 1 >= 0 && isOccupiedByOtherColor(piece->x - 1, piece->y - 1, pieces, piece->isWhite) && count < maxMoves)
                movesBuffer[count++] = (Move){piece->x - 1, piece->y - 1};
            if (piece->x < 7 && piece->y - 1 >= 0 && isOccupiedByOtherColor(piece->x + 1, piece->y - 1, pieces, piece->isWhite) && count < maxMoves)
                movesBuffer[count++] = (Move){piece->x + 1, piece->y - 1};
        }
        if (piece->isWhite && piece->y == 4) {
            if (piece->x > 0) {
                for (int i = 0; i < nbPieces; i++) {
                    if (pieces[i].x == piece->x - 1 && pieces[i].y == 4 && pieces[i].type == PAWN &&
                        !pieces[i].isWhite && pieces[i].enPassantVulnerable) {
                        movesBuffer[count++] = (Move){piece->x - 1, 5};
                    }
                }
            }
            if (piece->x < 7) {
                for (int i = 0; i < nbPieces; i++) {
                    if (pieces[i].x == piece->x + 1 && pieces[i].y == 4 && pieces[i].type == PAWN &&
                        !pieces[i].isWhite && pieces[i].enPassantVulnerable) {
                        movesBuffer[count++] = (Move){piece->x + 1, 5};
                    }
                }
            }
        }
        else if (!piece->isWhite && piece->y == 3) {

            if (piece->x > 0) {
                for (int i = 0; i < nbPieces; i++) {
                    if (pieces[i].x == piece->x - 1 && pieces[i].y == 3 && pieces[i].type == PAWN &&
                        pieces[i].isWhite && pieces[i].enPassantVulnerable) {
                        movesBuffer[count++] = (Move){piece->x - 1, 2};
                    }
                }
            }
            // droite
            if (piece->x < 7) {
                for (int i = 0; i < nbPieces; i++) {
                    if (pieces[i].x == piece->x + 1 && pieces[i].y == 3 && pieces[i].type == PAWN &&
                        pieces[i].isWhite && pieces[i].enPassantVulnerable) {
                        movesBuffer[count++] = (Move){piece->x + 1, 2};
                    }
                }
            }
        }
    }
    else if (piece->type == KNIGHT)
    {
        int knightMoves[8][2] = {{2, 1}, {1, 2}, {-1, 2}, {-2, 1}, {-2, -1}, {-1, -2}, {1, -2}, {2, -1}};
        for (int i = 0; i < 8; i++)
        {
            int nx = piece->x + knightMoves[i][0];
            int ny = piece->y + knightMoves[i][1];
            if (nx >= 0 && nx < 8 && ny >= 0 && ny < 8)
            {
                if (!isOccupied(nx, ny, pieces) || isOccupiedByOtherColor(nx, ny, pieces, piece->isWhite))
                {
                    if (count < maxMoves)
                        movesBuffer[count++] = (Move){nx, ny};
                }
            }
        }
    }
    else if (piece->type == BISHOP)
    {
        for (int dx = -1; dx <= 1; dx += 2)
        {
            for (int dy = -1; dy <= 1; dy += 2)
            {
                int x = piece->x + dx;
                int y = piece->y + dy;
                while (x >= 0 && x < 8 && y >= 0 && y < 8)
                {
                    if (isOccupied(x, y, pieces))
                    {
                        if (isOccupiedByOtherColor(x, y, pieces, piece->isWhite))
                        {
                            if (count < maxMoves)
                                movesBuffer[count++] = (Move){x, y};
                        }
                        break;
                    }
                    if (count < maxMoves)
                        movesBuffer[count++] = (Move){x, y};
                    x += dx;
                    y += dy;
                }
            }
        }
    }
    else if (piece->type == ROOK)
    {
        // up/down
        for (int dy = -1; dy <= 1; dy += 2)
        {
            int y = piece->y + dy;
            while (y >= 0 && y < 8)
            {
                if (isOccupied(piece->x, y, pieces))
                {
                    if (isOccupiedByOtherColor(piece->x, y, pieces, piece->isWhite))
                    {
                        if (count < maxMoves)
                            movesBuffer[count++] = (Move){piece->x, y};
                    }
                    break;
                }
                if (count < maxMoves)
                    movesBuffer[count++] = (Move){piece->x, y};
                y += dy;
            }
        }
        // left/right
        for (int dx = -1; dx <= 1; dx += 2)
        {
            int x = piece->x + dx;
            while (x >= 0 && x < 8)
            {
                if (isOccupied(x, piece->y, pieces))
                {
                    if (isOccupiedByOtherColor(x, piece->y, pieces, piece->isWhite))
                    {
                        if (count < maxMoves)
                            movesBuffer[count++] = (Move){x, piece->y};
                    }
                    break;
                }
                if (count < maxMoves)
                    movesBuffer[count++] = (Move){x, piece->y};
                x += dx;
            }
        }
    }
    else if (piece->type == QUEEN)
    {
        for (int i = -1; i <= 1; i++)
        {
            for (int j = -1; j <= 1; j++)
            {
                if (i == 0 && j == 0)
                    continue;
                int x = piece->x + i;
                int y = piece->y + j;
                while (x >= 0 && x < 8 && y >= 0 && y < 8)
                {
                    if (isOccupied(x, y, pieces))
                    {
                        if (isOccupiedByOtherColor(x, y, pieces, piece->isWhite))
                        {
                            if (count < maxMoves)
                                movesBuffer[count++] = (Move){x, y};
                        }
                        break;
                    }
                    if (count < maxMoves)
                        movesBuffer[count++] = (Move){x, y};
                    x += i;
                    y += j;
                }
            }
        }
    }
    else if (piece->type == KING)
    {
        for (int dx = -1; dx <= 1; dx++)
        {
            for (int dy = -1; dy <= 1; dy++)
            {
                if (dx == 0 && dy == 0)
                    continue;
                int nx = piece->x + dx;
                int ny = piece->y + dy;
                if (nx >= 0 && nx < 8 && ny >= 0 && ny < 8)
                {
                    if (!isOccupied(nx, ny, pieces) || isOccupiedByOtherColor(nx, ny, pieces, piece->isWhite))
                    {
                        if (count < maxMoves)
                            movesBuffer[count++] = (Move){nx, ny};
                    }
                }
            }
        }
        if (piece->firstMove && piece->isWhite)
        {
            for (int dx = 4; dx < 8; dx++)
            {
                if (!isOccupied(dx, 0, pieces))
                {
                    
                    if (isOccupiedByRookDroite(dx, 0, pieces))
                    {
                        
                        movesBuffer[count++] = (Move){dx, 0};

                    }
                }
            }
            for (int dx = 3; dx > -1; dx--)
            {
                if (!isOccupied(dx, 0, pieces))
                {
                    
                    if (isOccupiedByRookGauche(dx, 0, pieces))
                    {
                        
                        if(dx+1 != piece->x){

                            movesBuffer[count++] = (Move){dx + 1, 0};
                        }
                    }  
                }
                else{
                    break;
                }
            }
        }
        if (piece->firstMove && piece->isWhite == false)
        {
            for (int dx = 4; dx < 8; dx++)
            {
                if (!isOccupied(dx, 7, pieces))
                {
                    if (isOccupiedByRookDroite(dx, 7, pieces))
                    {
                        movesBuffer[count++] = (Move){dx, 7};
                    }
                }
            }
            for (int dx = 3; dx > -1; dx--)
            {
                if (!isOccupied(dx, 7, pieces))
                { 
                    if (isOccupiedByRookGauche(dx, 7, pieces))
                    {
                        if(dx+1 != piece->x){

                            movesBuffer[count++] = (Move){dx + 1, 7};
                        }
                    }  
                }
                else{
                    break;
                }
            }
        }
    }
    return count;
}

bool kingIsChecked(Piece *pieces, bool playerIsWhite)
{
    int kingX = -1, kingY = -1;

    // trouver le roi du joueur
    for (int p = 0; p < nbPieces; p++)
    {
        if (pieces[p].type == KING && pieces[p].isWhite == playerIsWhite)
        {
            kingX = pieces[p].x;
            kingY = pieces[p].y;
            break;
        }
    }

    Move buffer[64]; // buffer local pour stocker les coups d’une pièce

    // tester toutes les pièces ennemies
    for (int p = 0; p < nbPieces; p++)
    {
        if (!pieces[p].isAlive || pieces[p].isWhite == playerIsWhite)
            continue;

        int count = generateMoves(&pieces[p], pieces, buffer, 64);
        for (int i = 0; i < count; i++)
        {
            if (buffer[i].x == kingX && buffer[i].y == kingY)
            {
                return true;
            }
        }
    }
    return false;
}

void displayMoves(Piece *piece, Piece *pieces)
{
    nbMoves = 0;

    Move buffer[64];
    int count = generateMoves(piece, pieces, buffer, 64);

    bool kingchecked = kingIsChecked(pieces, player);

    for (int i = 0; i < count; i++)
    {
        possibleMoves[nbMoves++] = buffer[i];
    }
}

bool hasAnyLegalMove(Piece *pieces, bool player)
{
    Move tempBuf[64];
    for (int i = 0; i < nbPieces; i++)
    {
        if (!pieces[i].isAlive || pieces[i].isWhite != player)
            continue;

        int raw = generateMoves(&pieces[i], pieces, tempBuf, 64);

        for (int k = 0; k < raw; k++)
        {
            // Sauvegarde état
            int oldX = pieces[i].x, oldY = pieces[i].y;
            int capIndex = -1, capX = -1, capY = -1;
            for (int j = 0; j < nbPieces; j++)
            {
                if (pieces[j].isAlive && pieces[j].x == tempBuf[k].x && pieces[j].y == tempBuf[k].y)
                {
                    capIndex = j;
                    capX = pieces[j].x;
                    capY = pieces[j].y;
                    break;
                }
            }

            // Simuler coup
            if (capIndex != -1)
            {
                pieces[capIndex].isAlive = false;
                pieces[capIndex].x = -1;
                pieces[capIndex].y = -1;
            }
            pieces[i].x = tempBuf[k].x;
            pieces[i].y = tempBuf[k].y;

            bool kingInCheck = kingIsChecked(pieces, player);

            // Revert
            pieces[i].x = oldX;
            pieces[i].y = oldY;
            if (capIndex != -1)
            {
                pieces[capIndex].isAlive = true;
                pieces[capIndex].x = capX;
                pieces[capIndex].y = capY;
            }

            // Si au moins un coup sauve du mat → return true
            if (!kingInCheck)
            {
                return true;
            }
        }
    }
    return false;
}

void eraseMoves()
{
    nbMoves = 0;
}

void movePiece(Piece *piece, Piece *pieces, int newX, int newY)
{
    // Vérifier en passant avant de déplacer
    if (piece->type == PAWN) {
        if (newX != piece->x && !isOccupied(newX, newY, pieces)) {
            // ⚡ En passant : capture du pion derrière
            int captureY = piece->isWhite ? newY - 1 : newY + 1;
            for (int i = 0; i < 32; i++) {
                if (pieces[i].x == newX && pieces[i].y == captureY && pieces[i].type == PAWN && pieces[i].isAlive) {
                    pieces[i].isAlive = false;
                    pieces[i].x = -1;
                    pieces[i].y = -1;
                    break;
                }
            }
        }
    }

    piece->x = newX;
    piece->y = newY;
    piece->firstMove = false;

    // Promotion
    if (piece->type == PAWN && (newY == 0 || newY == 7)) {
        piece->type = QUEEN;
    }

    // Capture classique
    if (isOccupiedByOtherColor(newX, newY, pieces, piece->isWhite)) {
        for (int i = 0; i < 32; i++) {
            if (pieces[i].x == newX && pieces[i].y == newY && pieces[i].isWhite != piece->isWhite) {
                pieces[i].x = -1;
                pieces[i].y = -1;
                pieces[i].isAlive = false;
                break;
            }
        }
    }

    // ⚡ Gérer enPassantVulnerable
    for (int i = 0; i < 32; i++) {
        pieces[i].enPassantVulnerable = false;
    }
    if (piece->type == PAWN && abs(newY - (piece->isWhite ? 1 : 6)) == 2) {
        piece->enPassantVulnerable = true;
    }
}


void quitLibs()
{
    TTF_Quit();
    SDL_Quit();
}

void destroyPieces(SDL_Texture *whitePawnTexture, SDL_Texture *whiteRookTexture, SDL_Texture *whiteKnightTexture, SDL_Texture *whiteBishopTexture, SDL_Texture *whiteQueenTexture, SDL_Texture *whiteKingTexture)
{
    if (whitePawnTexture && whiteRookTexture && whiteKnightTexture && whiteBishopTexture && whiteQueenTexture && whiteKingTexture)
    {
        SDL_DestroyTexture(whitePawnTexture);
        SDL_DestroyTexture(whiteRookTexture);
        SDL_DestroyTexture(whiteKnightTexture);
        SDL_DestroyTexture(whiteBishopTexture);
        SDL_DestroyTexture(whiteQueenTexture);
        SDL_DestroyTexture(whiteKingTexture);
    }
}

SDL_Texture *loadTexture(SDL_Renderer *renderer, const char *path)
{
    SDL_Surface *surface = IMG_Load(path);
    if (!surface)
    {
        SDL_Log("Erreur chargement image %s : %s", path, SDL_GetError());
        return NULL;
    }
    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);
    return texture;
}

int main(int argc, char *argv[])
{
    
    if (SDL_Init(SDL_INIT_VIDEO) < 0)
    {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }
    if (TTF_Init() < 0)
    {
        SDL_Log("TTF_Init failed: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Window *window = NULL;
    SDL_Renderer *renderer = NULL;
    Piece *selectedPiece = NULL;
    SDL_Surface *icon = SDL_LoadBMP("./assets/icon.bmp");

    TTF_Font *font = TTF_OpenFont("C:/Windows/Fonts/tahoma.ttf", 50);
    SDL_Texture* textureMat = loadTexture(renderer, "./assets/checkmate.png");
    
    SDL_CreateWindowAndRenderer("Chess", 640, 640, 0, &window, &renderer);
    SDL_SetWindowIcon(window, icon);
    
    SDL_Event event;
    bool running = true;

    // Pieces
    Piece pieces[32];

    // Pions blancs
    for (int i = 0; i < 8; i++)
    {
        pieces[nbPieces++] = (Piece){i, 1, true, PAWN, true, true, 20 + i, false};
    }

    // Pions noirs
    for (int i = 0; i < 8; i++)
    {
        pieces[nbPieces++] = (Piece){i, 6, false, PAWN, true, true, 28 + i, false};
    }

    // Tours
    pieces[nbPieces++] = (Piece){0, 0, true, ROOK, true, true, 1, false};
    pieces[nbPieces++] = (Piece){7, 0, true, ROOK, true, true, 2, false};
    pieces[nbPieces++] = (Piece){0, 7, false, ROOK, true, true, 3, false};
    pieces[nbPieces++] = (Piece){7, 7, false, ROOK, true, true, 4, false};

    // Cavaliers
    pieces[nbPieces++] = (Piece){1, 0, true, KNIGHT, false, true, 5, false};
    pieces[nbPieces++] = (Piece){6, 0, true, KNIGHT, false, true, 6, false};
    pieces[nbPieces++] = (Piece){1, 7, false, KNIGHT, false, true, 7, false};
    pieces[nbPieces++] = (Piece){6, 7, false, KNIGHT, false, true, 8, false};

    // Fous
    pieces[nbPieces++] = (Piece){2, 0, true, BISHOP, false, true, 9, false};
    pieces[nbPieces++] = (Piece){5, 0, true, BISHOP, false, true, 10, false};
    pieces[nbPieces++] = (Piece){2, 7, false, BISHOP, false, true, 11, false};
    pieces[nbPieces++] = (Piece){5, 7, false, BISHOP, false, true, 12, false};

    // Dames
    pieces[nbPieces++] = (Piece){3, 0, true, QUEEN, false, true, 13, false};
    pieces[nbPieces++] = (Piece){3, 7, false, QUEEN, false, true, 14, false};

    // Rois
    pieces[nbPieces++] = (Piece){4, 0, true, KING, true, true, 15, false};
    pieces[nbPieces++] = (Piece){4, 7, false, KING, true, true, 16, false};

    SDL_Texture *pieceTextures[2][6];

    pieceTextures[1][PAWN] = loadTexture(renderer, "./assets/pawn1.png");
    pieceTextures[1][ROOK] = loadTexture(renderer, "./assets/rook1.png");
    pieceTextures[1][KNIGHT] = loadTexture(renderer, "./assets/knight1.png");
    pieceTextures[1][BISHOP] = loadTexture(renderer, "./assets/bishop1.png");
    pieceTextures[1][QUEEN] = loadTexture(renderer, "./assets/queen1.png");
    pieceTextures[1][KING] = loadTexture(renderer, "./assets/king1.png");

    pieceTextures[0][PAWN] = loadTexture(renderer, "./assets/pawn0.png");
    pieceTextures[0][ROOK] = loadTexture(renderer, "./assets/rook0.png");
    pieceTextures[0][KNIGHT] = loadTexture(renderer, "./assets/knight0.png");
    pieceTextures[0][BISHOP] = loadTexture(renderer, "./assets/bishop0.png");
    pieceTextures[0][QUEEN] = loadTexture(renderer, "./assets/queen0.png");
    pieceTextures[0][KING] = loadTexture(renderer, "./assets/king0.png");

    while (running)
    {
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT)
            {
                running = false;
            }
            if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN)
            {
                int mouseX = event.button.x;
                int mouseY = event.button.y;
                int col = mouseX / 80;
                int row = mouseY / 80;

                if (selectedPiece == NULL)
                {
                    // Premier clic → sélectionner une pièce
                    for (int i = 0; i < nbPieces; i++)
                    {
                        if (pieces[i].x == col && pieces[i].y == row &&
                            pieces[i].isWhite == player && pieces[i].isAlive)
                        {

                            selectedPiece = &pieces[i];

                            Move tempBuf[64];
                            int raw = generateMoves(selectedPiece, pieces, tempBuf, 64);
                            nbMoves = 0;

                            for (int k = 0; k < raw; k++)
                            {
                                // Sauvegarde état
                                int oldX = selectedPiece->x, oldY = selectedPiece->y;
                                int capIndex = -1, capX = -1, capY = -1;
                                for (int j = 0; j < nbPieces; j++)
                                {
                                    if (pieces[j].isAlive &&
                                        pieces[j].x == tempBuf[k].x &&
                                        pieces[j].y == tempBuf[k].y)
                                    {
                                        capIndex = j;
                                        capX = pieces[j].x;
                                        capY = pieces[j].y;
                                        break;
                                    }
                                }

                                // Simuler le coup
                                if (capIndex != -1)
                                {
                                    pieces[capIndex].isAlive = false;
                                    pieces[capIndex].x = -1;
                                    pieces[capIndex].y = -1;
                                }
                                selectedPiece->x = tempBuf[k].x;
                                selectedPiece->y = tempBuf[k].y;

                                bool leavesKingInCheck = kingIsChecked(pieces, selectedPiece->isWhite);

                                // Revert
                                selectedPiece->x = oldX;
                                selectedPiece->y = oldY;
                                if (capIndex != -1)
                                {
                                    pieces[capIndex].isAlive = true;
                                    pieces[capIndex].x = capX;
                                    pieces[capIndex].y = capY;
                                }

                                if (!leavesKingInCheck)
                                {
                                    possibleMoves[nbMoves++] = tempBuf[k];
                                }
                            }

                            break;
                        }
                    }
                }
                else
                {
                    // Deuxième clic → déplacer la pièce si le mouvement est valide
                    bool validMove = false;
                    for (int i = 0; i < nbMoves; i++)
                    {
                        if (possibleMoves[i].x == col && possibleMoves[i].y == row)
                        {
                            validMove = true;
                            break;
                        }
                    }

                    if (validMove)
                    {
                        if (selectedPiece->type == KING && selectedPiece->isWhite && col == 2 && row == 0) {
                            castleBlancGauche = true;
                        }
                        // Vérifier si le roi fait un roque à droite
                        if (selectedPiece->type == KING && selectedPiece->isWhite && col == 6 && row == 0) {
                            castleBlancDroite = true;
                        }
                        if (selectedPiece->type == KING && !selectedPiece->isWhite && col == 2 && row == 7) {
                            castleNoirGauche = true;
                        }
                        // Vérifier si le roi fait un roque à droite
                        if (selectedPiece->type == KING && !selectedPiece->isWhite && col == 6 && row == 7) {
                            castleNoirDroite = true;
                        }
                        movePiece(selectedPiece, pieces, col, row);
                        if (castleBlancGauche)
                        {
                            Piece* rook = selectRook(pieces, true, true);
                            if(rook) movePiece(rook, pieces, 3, 0);

                        }
                        if(castleBlancDroite){
                            Piece* rook = selectRook(pieces, true, false);
                            if(rook) movePiece(rook, pieces, 5, 0);
                        }
                        if (castleNoirGauche)
                        {
                            Piece* rook = selectRook(pieces, false, true);
                            if(rook) movePiece(rook, pieces, 3, 7);

                        }
                        if(castleNoirDroite){
                            Piece* rook = selectRook(pieces, false, false);
                            if(rook) movePiece(rook, pieces, 5, 7);
                        }
                        castleBlancGauche = false;
                        castleBlancDroite = false;
                        castleNoirDroite = false;
                        castleNoirGauche = false;

                        player = !player; // Changer de joueur

                        // ⚡ Forcer le rendu pour montrer la pièce déplacée
                        SDL_SetRenderDrawColor(renderer, 50, 200, 125, 255);
                        SDL_RenderClear(renderer);
                        drawChessboard(renderer);

                        for (int i = 0; i < nbPieces; i++)
                        {
                            Piece p = pieces[i];
                            SDL_FRect dst = {p.x * 80, p.y * 80, 80, 80};
                            SDL_RenderTexture(renderer, pieceTextures[p.isWhite ? 1 : 0][p.type], NULL, &dst);
                        }
                        
                        
                        SDL_RenderPresent(renderer);
                        
                    }

                    selectedPiece = NULL;
                    eraseMoves();
                }
            }
        }

        // Rendu normal (si pas de delay spécial)
        SDL_SetRenderDrawColor(renderer, 50, 200, 125, 255);
        SDL_RenderClear(renderer);
        drawChessboard(renderer);
        if (selectedPiece)
        {
            SDL_FRect highlight = {selectedPiece->x * 80, selectedPiece->y * 80, 80, 80};
            SDL_SetRenderDrawColor(renderer, 200, 0, 0, 20);
            SDL_RenderFillRect(renderer, &highlight);
        }
        bool kingInCheck = kingIsChecked(pieces, player);
        bool anyMove = hasAnyLegalMove(pieces, player);
        bool checkmateScreen = false;
        static Uint32 checkmateStart = 0;
        if (kingInCheck && !anyMove)
        {
            checkmateScreen = true;
            checkmateStart = SDL_GetTicks();
        }

        if (checkmateScreen)
        {
            

            SDL_FRect rect = {70, 50, 512, 512};
            SDL_Texture* texture = loadTexture(renderer, "./assets/checkmate.png");
            SDL_RenderTexture(renderer, texture, NULL, &rect);
            SDL_DestroyTexture(texture);

            SDL_Color color = {214, 98, 52, 255};
            const char *text = "Checkmate!";
            char *winner = !player ? "Black won" : "White won";
            SDL_Surface *winner_surface = TTF_RenderText_Blended(font, winner, strlen(winner), color);
            if (winner_surface) {
                SDL_Texture *winner_texture = SDL_CreateTextureFromSurface(renderer, winner_surface);
                SDL_FRect winner_rect = {210, 350, (float)winner_surface->w, (float)winner_surface->h};
                SDL_RenderTexture(renderer, winner_texture, NULL, &winner_rect);
            }
            SDL_Surface *text_surface = TTF_RenderText_Blended(font, text, strlen(text), color);
            if (text_surface) {
                SDL_Texture *text_texture = SDL_CreateTextureFromSurface(renderer, text_surface);
                SDL_FRect rectFloat = {200, 270, (float)text_surface->w, (float)text_surface->h};
                SDL_RenderTexture(renderer, text_texture, NULL, &rectFloat);
                SDL_DestroySurface(text_surface);
                SDL_DestroyTexture(text_texture);
            }
            SDL_RenderPresent(renderer);

            if (SDL_GetTicks() - checkmateStart > 2000) {
                running = false;
            }
            continue;
        }
        

        for (int i = 0; i < nbPieces; i++)
        {
            Piece p = pieces[i];
            SDL_FRect dst = {p.x * 80, p.y * 80, 80, 80};
            SDL_RenderTexture(renderer, pieceTextures[p.isWhite ? 1 : 0][p.type], NULL, &dst);
        }

        for (int i = 0; i < nbMoves; i++)
        {
            int cx = possibleMoves[i].x * 80 + 40;
            int cy = possibleMoves[i].y * 80 + 40;
            SDL_SetRenderDrawColor(renderer, 200, 0, 0, 100);
            fill_circle(renderer, cx, cy, 20);
        }

        SDL_RenderPresent(renderer);
    }
    SDL_DestroyTexture(textureMat);
    destroyPieces(pieceTextures[0][PAWN], pieceTextures[0][ROOK], pieceTextures[0][KNIGHT], pieceTextures[0][BISHOP], pieceTextures[0][QUEEN], pieceTextures[0][KING]);
    destroyPieces(pieceTextures[1][PAWN], pieceTextures[1][ROOK], pieceTextures[1][KNIGHT], pieceTextures[1][BISHOP], pieceTextures[1][QUEEN], pieceTextures[1][KING]);
    TTF_CloseFont(font);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    quitLibs();
    return 0;
}