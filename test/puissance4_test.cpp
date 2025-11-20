#include <gtest/gtest.h>
#include <algorithm>  // For std::any_of



class Puissance4 {
    public:
        static constexpr int ROWS = 6;
        static constexpr int COLS = 7;
    
        static constexpr int VIDE      = 0;
        static constexpr int JAUNE     = 1;
        static constexpr int ROUGE     = 2;
    
        // Résultats de winner()
        static constexpr int NO_WINNER = 0; // partie en cours, aucun gagnant
        static constexpr int DRAW      = 3; // partie nulle (grille pleine, pas de 4 alignés)
    
        Puissance4() {
            resetGame();
        }
    
        void resetGame() {
            for (auto &row : grid) {
                row.fill(VIDE);
            }
        }
    /*bool isEmpty() const {
            for (const auto &row : grid) {
                for (int cell : row) {
                    if (cell != VIDE) {
                        return false;
                    }
                }
            }
            return true;
        }*/

        bool isEmpty() const {
            return std::none_of(grid.begin(), grid.end(), [](const auto& row) {
                return std::any_of(row.begin(), row.end(), [](int cell) {
                    return cell != VIDE;
                });
            });
        }
        
    
        int getCellStatus(int row, int col) const {
            // indices 1-based vers 0-based
            return grid[row - 1][col - 1];
        }
    
        bool isColumnFull(int col) const {
            int c = col - 1;
            return grid[0][c] != VIDE;
        }
    
        void dropToken(int color, int col) {
            if (isColumnFull(col)) {
                return;
            }
    
            int c = col - 1;
            for (int r = ROWS - 1; r >= 0; --r) {
                if (grid[r][c] == VIDE) {
                    grid[r][c] = color;
                    break;
                }
            }
        }
    
        // Renvoie :
        // - JAUNE ou ROUGE si un joueur a gagné
        // - DRAW si la grille est pleine sans gagnant
        // - NO_WINNER si la partie est en cours sans gagnant
        int winner() const {
            // Horizontal →
            int result = walkDirection(0, 1);
            if (result != VIDE) return result;
    
            // Vertical ↓
            result = walkDirection(1, 0);
            if (result != VIDE) return result;
    
            // Diagonale descendante ↘
            result = walkDirection(1, 1);
            if (result != VIDE) return result;
    
            // Diagonale montante ↗
            result = walkDirection(-1, 1);
            if (result != VIDE) return result;
    
            // Pas de gagnant : grille pleine -> partie nulle, sinon partie en cours
            return isBoardFull() ? DRAW : NO_WINNER;
        }
    
    private:
        std::array<std::array<int, COLS>, ROWS> grid{};
    
        int walkDirection(int dlig, int dcol) const {
            for (int r = 0; r < ROWS; ++r) {
                for (int c = 0; c < COLS; ++c) {
                    int endRow = r + 3 * dlig;
                    int endCol = c + 3 * dcol;
    
                    if (endRow < 0 || endRow >= ROWS ||
                        endCol < 0 || endCol >= COLS) {
                        continue;
                    }
    
                    int v = grid[r][c];
                    if (v == VIDE) {
                        continue;
                    }
    
                    bool fourInARow = true;
                    for (int step = 1; step < 4; ++step) {
                        int rr = r + step * dlig;
                        int cc = c + step * dcol;
                        if (grid[rr][cc] != v) {
                            fourInARow = false;
                            break;
                        }
                    }
    
                    if (fourInARow) {
                        return v;
                    }
                }
            }
            return VIDE;
        }
    
        bool isBoardFull() const {
            // Le plateau est plein si toutes les colonnes sont pleines
            for (int col = 1; col <= COLS; ++col) {
                if (!isColumnFull(col)) {
                    return false;
                }
            }
            return true;
        }
    };


TEST( puissance4_suite , createP4 ) {
     Puissance4 p4;
     ASSERT_TRUE( p4.isEmpty());
}

TEST( puissance4_suite , createGrid ) {
    Puissance4 p4;
    int VIDE = 0;
    ASSERT_EQ( p4.getCellStatus(1,1) , VIDE );
}

TEST( puissance4_suite , dropToken ) {
    Puissance4 p4;
    p4.dropToken( Puissance4::ROUGE , 1  );
    ASSERT_EQ( p4.getCellStatus(6,1) , Puissance4::ROUGE);
}

TEST( puissance4_suite , fullColumn ) {
    Puissance4 p4;
    for( int i=0; i<6; i++) {
         p4.dropToken( Puissance4::ROUGE , 1  );
    }
    ASSERT_TRUE( p4.isColumnFull(1));
}

TEST( puissance4_suite , redWins ) {
    Puissance4 p4;
    p4.dropToken( Puissance4::ROUGE, 1 );
    p4.dropToken( Puissance4::JAUNE, 1 );
    p4.dropToken( Puissance4::ROUGE, 2 );
    p4.dropToken( Puissance4::JAUNE, 1 );
    p4.dropToken( Puissance4::ROUGE, 3 );
    p4.dropToken( Puissance4::JAUNE, 1 );
    p4.dropToken( Puissance4::ROUGE, 4 );
    ASSERT_EQ( p4.winner() , Puissance4::ROUGE );
}

TEST( puissance4_suite , yellowWins ) {
    Puissance4 p4;
    p4.dropToken( Puissance4::ROUGE, 1 );
    p4.dropToken( Puissance4::JAUNE, 1 );
    p4.dropToken( Puissance4::ROUGE, 2 );
    p4.dropToken( Puissance4::JAUNE, 1 );
    p4.dropToken( Puissance4::ROUGE, 3 );
    p4.dropToken( Puissance4::JAUNE, 1 );
    p4.dropToken( Puissance4::ROUGE, 6 );
    p4.dropToken( Puissance4::JAUNE, 1 );

    ASSERT_EQ( p4.winner() , Puissance4::JAUNE);
}

TEST( puissance4_suite , drawGame ) {
    Puissance4 p4;

    // Petit alias pour alléger l’écriture
    auto drop = [&](int color, int col) {
        p4.dropToken(color, col);
    };

    // Colonne 1
    drop(Puissance4::JAUNE, 1);
    drop(Puissance4::JAUNE, 1);
    drop(Puissance4::ROUGE, 1);
    drop(Puissance4::ROUGE, 1);
    drop(Puissance4::ROUGE, 1);
    drop(Puissance4::JAUNE, 1);

    // Colonne 2
    drop(Puissance4::ROUGE, 2);
    drop(Puissance4::ROUGE, 2);
    drop(Puissance4::ROUGE, 2);
    drop(Puissance4::JAUNE, 2);
    drop(Puissance4::JAUNE, 2);
    drop(Puissance4::JAUNE, 2);

    // Colonne 3
    drop(Puissance4::ROUGE, 3);
    drop(Puissance4::JAUNE, 3);
    drop(Puissance4::ROUGE, 3);
    drop(Puissance4::ROUGE, 3);
    drop(Puissance4::JAUNE, 3);
    drop(Puissance4::JAUNE, 3);

    // Colonne 4
    drop(Puissance4::JAUNE, 4);
    drop(Puissance4::ROUGE, 4);
    drop(Puissance4::JAUNE, 4);
    drop(Puissance4::JAUNE, 4);
    drop(Puissance4::ROUGE, 4);
    drop(Puissance4::ROUGE, 4);

    // Colonne 5
    drop(Puissance4::ROUGE, 5);
    drop(Puissance4::ROUGE, 5);
    drop(Puissance4::ROUGE, 5);
    drop(Puissance4::JAUNE, 5);
    drop(Puissance4::JAUNE, 5);
    drop(Puissance4::JAUNE, 5);

    // Colonne 6
    drop(Puissance4::ROUGE, 6);
    drop(Puissance4::JAUNE, 6);
    drop(Puissance4::ROUGE, 6);
    drop(Puissance4::JAUNE, 6);
    drop(Puissance4::ROUGE, 6);
    drop(Puissance4::JAUNE, 6);

    // Colonne 7
    drop(Puissance4::ROUGE, 7);
    drop(Puissance4::ROUGE, 7);
    drop(Puissance4::JAUNE, 7);
    drop(Puissance4::ROUGE, 7);
    drop(Puissance4::JAUNE, 7);
    drop(Puissance4::JAUNE, 7);

    // À ce stade :
    // - la grille est pleine (42 coups)
    // - aucun alignement de 4 pions de même couleur n’existe
    // On s’attend donc à une partie nulle.
    ASSERT_EQ(p4.winner(), Puissance4::DRAW);
}


int main( int argc, char** argv ) {
    ::testing::InitGoogleTest( &argc, argv );
    return RUN_ALL_TESTS();
}