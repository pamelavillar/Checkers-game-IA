#include <iostream>
#include <vector>
#include <tuple>
#include <unordered_map>
using namespace std;



enum Resultado{
	whiteWin,
	blackWin,
	empate
};
class Tablero;
class Ficha{
    public:
	bool color; // 0 white, 1 black
	bool alive;
	int x, y;
	Ficha(bool c, int _x, int _y){
		 color = c;
		 x = _x;
		 alive = true;
		 y = _y;
	}
	vector<tuple<int,int,int>> posiblesMovimientos(Tablero& tab);
	//Square ubicacion;
	
	//bool validarMovimiento(Tablero& tab, int x, int y);
	//void mover(Tablero& tab , int x, int y);
	 // devolver todas las jugadas legales en esa posicion
};

class Player{
    public:
	bool color; // 0 white, 1 black
	Player(bool c): color(c){}
};
class Square{
    public:
	int x; 
	int y;
	int tam;
	bool color;
	Ficha* ocupante;
	Square(bool co){
		color = co;
	} 
};
class Tablero{
    public:
	Ficha* board[8][8];
	vector<Ficha*> whites;
	vector<Ficha*> blacks;
	unordered_map<Ficha*, Ficha*> fichaMap;
	Tablero(){ 
	for (int i=0; i<8; i++){ 
		for (int j=0; j<8; j++){
			board[i][j] = nullptr;
			}
		}
	}

    Tablero(const Tablero& other) {
        for (int i = 0; i < 8; i++) {
            for (int j = 0; j < 8; j++) {
                board[i][j] = nullptr;
            }
        }

        for (auto* f : other.whites) {
            if (!f->alive) continue;
            Ficha* nf = new Ficha(*f);
            whites.push_back(nf);
            board[nf->x][nf->y] = nf;
            fichaMap[f] = nf;
        }

        for (auto* f : other.blacks) {
            if (!f->alive) continue;
            Ficha* nf = new Ficha(*f);
            blacks.push_back(nf);
            board[nf->x][nf->y] = nf;
            fichaMap[f] = nf;
        }
    }
	bool juegoTerminado(bool color) { // FALTA IMPLEMENTAR
	    // Se determina si aun tiene movimientos
	    auto movimientos = generarMovimientos(color);
	    if (movimientos.empty()) return true;
	    return false;
	}

	void inicializar() {
	    for (int i = 0; i < 8; i++) {
	        for (int j = 0; j < 8; j++) {
	            if ((i + j) % 2 == 1) {
	                if (i < 3) {
	                    Ficha* f = new Ficha(0, i, j);//white
	                    board[i][j] = f;
	                    whites.push_back(f);
	                } else if (i > 4) {
	                    Ficha* f = new Ficha(1, i, j);//black
	                    board[i][j] = f;
	                    blacks.push_back(f);
	                }
	            }
	        }
	    }
	}
	void aplicarMovimiento(Ficha* ficha, int x, int y, int tipo) {
	    int ox = ficha->x;
	    int oy = ficha->y;

	    //Capturar
	    if (tipo == 1 ) {
	        int mx = (ox + x) / 2; 
	        int my = (oy + y) / 2;
	        Ficha* capturada = board[mx][my];
	        if (capturada) {
	            capturada->alive = false;
	            board[mx][my] = nullptr;
	        }
	    }

	    board[ox][oy] = nullptr;
	    board[x][y] = ficha;
	    ficha->x = x;
	    ficha->y = y;
	}
	int contarFichas(bool color){
		vector<Ficha*>& turno = color ? blacks : whites;
		return turno.size();
	}
	vector<tuple<Ficha*, int, int, int>> generarMovimientos(bool color) {
	    vector<tuple<Ficha*, int, int, int>> movimientos;
	    vector<Ficha*>& turno = color ? blacks : whites; 

	    for (auto* ficha : turno) {
	        if (!ficha->alive) continue;

	        auto movimientos_ficha = ficha->posiblesMovimientos(*this);
	        for (auto[nx, ny, tipo] : movimientos_ficha) {
	            movimientos.push_back({ficha, nx, ny, tipo});
	        }
	    }
	    return movimientos;
	}
	bool validarMovimiento(int x, int y, int x1, int y1, bool color, int& tipo1, Ficha*& ficha_select){

		vector<Ficha*>& turno = color ? blacks : whites; 

		for (auto* ficha : turno) {
	        if (ficha->x != x && ficha->y != y) continue;

			ficha_select = ficha;
	        auto movimientos_ficha = ficha->posiblesMovimientos(*this);
	        for (auto[nx, ny, tipo] : movimientos_ficha) {
				if(nx!=x1 || ny!=y1) continue;
				tipo1 = tipo;
	            return true;
	        }
	    }
		return false;
	}
	void mostrar() {
	    cout << "  0 1 2 3 4 5 6 7" << endl;
	    for (int i = 0; i < 8; i++) {
	        cout << i << " ";
	        for (int j = 0; j < 8; j++) {
	            if (board[i][j] == nullptr) cout << ". ";
	            else if (board[i][j]->color == 0) cout << "w ";
	            else cout << "b ";
	        }
	        cout << endl;
	    }
	    cout << endl;
	}
	
};


vector<tuple<int,int,int>> Ficha::posiblesMovimientos(Tablero& tab) {
    vector<tuple<int,int,int>> posibles;
    int dir = (color ? -1 : 1); // negras bajan, blancas suben

    int nx = x + dir;
    int ny1 = y - 1;
    int ny2 = y + 1;

    //  izquierda
    if(nx >= 0 && nx < 8 && ny1 >= 0 && ny1 < 8 && !tab.board[nx][ny1]) {
        posibles.push_back({nx, ny1, 0}); // 0, movimiento normal
    }

    //  derecha
    if(nx >= 0 && nx < 8 && ny2 >= 0 && ny2 < 8 && !tab.board[nx][ny2]) {
        posibles.push_back({nx, ny2, 0});
    }

    // Captura izquierda
    int cx = x + 2*dir;
    int cy1 = y - 2;
    if(cx >= 0 && cx < 8 && cy1 >= 0 && cy1 < 8) {
        if(tab.board[nx][ny1] && tab.board[nx][ny1]->color != color && !tab.board[cx][cy1]) {
            posibles.push_back({cx, cy1, 1}); // 1,captura izquierda
        }
    }

    // Captura derecha
    int cy2 = y + 2;
    if(cx >= 0 && cx < 8 && cy2 >= 0 && cy2 < 8) {
        if(tab.board[nx][ny2] && tab.board[nx][ny2]->color != color && !tab.board[cx][cy2]) {
            posibles.push_back({cx, cy2, 1}); // 2, captura derecha
        }
    }

    return posibles;
}
class AI{
	public:
		bool color;
		int profundidadMax;
		
		AI(bool c, int d): color(c), profundidadMax(d){}
		
		tuple<Ficha*, int, int, int> mejorMovimiento(Tablero& tab) {
		    auto movimientos = tab.generarMovimientos(color);
		    tuple<Ficha*, int, int, int> mejor;
		    int mejorValor = -1e9;
		    for (auto& mov : movimientos) {
		        Tablero copia = tab;
		        Ficha* fichaClon = copia.fichaMap[get<0>(mov)];
		        copia.aplicarMovimiento(fichaClon, get<1>(mov), get<2>(mov), get<3>(mov));
		        int eval = minimax(copia, profundidadMax - 1, -1e9, 1e9, false, !color);
		        if (eval > mejorValor) {
		            mejorValor = eval;
		            mejor = mov;
		        }
		    }
		    return mejor;
		}
		int minimax(Tablero& tab, int profundidad, int alpha, int beta, bool esMaximizador, bool color) {
			// Caso base
			if (profundidad == 0 || tab.juegoTerminado(color)) {
				return evaluar(tab); 
			}

			if (esMaximizador) {
				int maxEval = -1e9;

				// todos los posibles movimientos para el jugador 
				auto movimientos = tab.generarMovimientos(color);

				for (auto& mov : movimientos) {
					Tablero copia = tab;
					Ficha* fichaClon = copia.fichaMap[get<0>(mov)];
					copia.aplicarMovimiento(fichaClon, get<1>(mov), get<2>(mov), get<3>(mov));

					// minimax recursivo
					int eval = minimax(copia, profundidad - 1, alpha, beta, false, !color);
					maxEval = std::max(maxEval, eval);

					alpha = std::max(alpha, eval);
					if (beta <= alpha) break; 
				}
				return maxEval;
			} 
			else { 
				int minEval = 1e9;

				auto movimientos = tab.generarMovimientos(color);

				for (auto& mov : movimientos) {
					Tablero copia = tab;
					Ficha* fichaClon = copia.fichaMap[get<0>(mov)];
					copia.aplicarMovimiento(fichaClon, get<1>(mov), get<2>(mov), get<3>(mov));

					int eval = minimax(copia, profundidad - 1, alpha, beta, true, !color);
					minEval = std::min(minEval, eval);

					beta = std::min(beta, eval);
					if (beta <= alpha) break; 
				}
				return minEval;
			}
		}

		int evaluar(Tablero& tab) {
			int fichas_yo = tab.contarFichas(color);
			int fichas_oponente = tab.contarFichas(!color);

			if (fichas_yo == 0) {
				return -1000000; // me quedé sin fichas
			}
			if (fichas_oponente == 0) {
				return 1000000; // oponente sin fichas
			}

			int movimientos_yo = tab.generarMovimientos(color).size();
			int movimientos_oponente = tab.generarMovimientos(!color).size();

			if (movimientos_yo == 0) {
				return -1000000; // no tengo que mover
			}
			if (movimientos_oponente == 0) {
				return 1000000; // oponente no puede mover
			}

			// ev 1 canidad fichas
			int ev1 = fichas_yo - fichas_oponente;

			// ev 2 movilidad
			int ev2 = movimientos_yo - movimientos_oponente;

			// ev 3  avance promedio 
			int avance_yo = 0, avance_oponente = 0;
			int total_yo = 0, total_oponente = 0;

			vector<Ficha*>& turno = color ? tab.blacks : tab.whites;
			vector<Ficha*>& rival = color ? tab.whites : tab.blacks;

			for (auto* ficha : turno) {
				if (!ficha->alive) continue;
				int progreso = (color == 0) ? ficha->x : (7 - ficha->x);
				avance_yo += progreso;
				total_yo++;
			}

			for (auto* ficha : rival) {
				if (!ficha->alive) continue;
				int progreso = (color == 1) ? ficha->x : (7 - ficha->x);
				avance_oponente += progreso;
				total_oponente++;
			}

			int prom_yo = (total_yo > 0) ? avance_yo / total_yo : 0;
			int prom_oponente = (total_oponente > 0) ? avance_oponente / total_oponente : 0;
			int ev3 = prom_yo - prom_oponente;

			//  final
			int evaluacion = (5 * ev1) + (3 * ev2) + (2 * ev3);

			return evaluacion;
		}

};


class DamasGame{
    public:
	Tablero tablero;  
	Player players[2] = {Player(0), Player(1)};
	bool turn; // 0 white, 1 black
	Resultado result; // 
	
	void start(int profundidad, bool blancasIA) {
		tablero.inicializar();
		turn = 0; // siempre empiezan white
		while (!juegoTerminado()) {
		    if (turn == 0) { // turno white
		        if (blancasIA) {
		            AI ia(0, profundidad);
		            auto mov = ia.mejorMovimiento(tablero);
		            tablero.aplicarMovimiento(get<0>(mov), get<1>(mov), get<2>(mov), get<3>(mov));
		        } else {
		            int x, y, x1, y1;
		            cout << "Indique las coordenadas de la ficha que desea mover. " << endl;
		            cout << "x:"; cin >> x;
		            cout << "y:"; cin >> y;
		            cout << "Indique hacia donde desea mover. " << endl;
		            cout << "x:"; cin >> x1;
		            cout << "y:"; cin >> y1;

		            Ficha* ficha_select = nullptr;
		            int tipo_movimiento;
		            if (tablero.validarMovimiento(x,y,x1,y1,turn,tipo_movimiento,ficha_select)) {
		                tablero.aplicarMovimiento(ficha_select,x1,y1,tipo_movimiento);
		            }
		        }
		    } else { // turno black
		        if (!blancasIA) {
		            AI ia(1, profundidad);
		            auto mov = ia.mejorMovimiento(tablero);
		            tablero.aplicarMovimiento(get<0>(mov), get<1>(mov), get<2>(mov), get<3>(mov));
		        } else {
		            int x, y, x1, y1;
		            cout << "Indique las coordenadas de la ficha que desea mover. " << endl;
		            cout << "x:"; cin >> x;
		            cout << "y:"; cin >> y;
		            cout << "Indique hacia donde desea mover. " << endl;
		            cout << "x:"; cin >> x1;
		            cout << "y:"; cin >> y1;

		            Ficha* ficha_select = nullptr;
		            int tipo_movimiento;
		            if (tablero.validarMovimiento(x,y,x1,y1,turn,tipo_movimiento,ficha_select)) {
		                tablero.aplicarMovimiento(ficha_select,x1,y1,tipo_movimiento);
		            }
		        }
		    }
		    tablero.mostrar();
		    turn = !turn;
		}
		result = determinarGanador();
	}
	//void addMove(Player& player, Ficha* ficha, int x, int y);// gestiona si es desplazamiento o captura
	bool juegoTerminado() {
	    // si alguno ya no puede mover, termina
	    if (tablero.juegoTerminado(0) || tablero.juegoTerminado(1)) {
	        return true;
	    }
	    return false;
	}
	Resultado determinarGanador() {
	    int blancas = 0;
	    int negras = 0;
		for (int i = 0; i < 8; i++) {
	        for (int j = 0; j < 8; j++) {
				if(tablero.board[i][j]){
					if(tablero.board[i][j]->color){
						negras++;
					}
					else{
						blancas++;
					}
				}
	        }
	    }
	    if (blancas > negras) return whiteWin;
	    else if (negras > blancas) return blackWin;
	    else return empate;
	}
};

/*
int main() {
    DamasGame juego;
	int profundidad = 3;
	bool blancasIA; // true = IA controla blancas, false = Jugador controla blancas
	cout << "[nota:fichas blancas siempre inician] ¿Quién jugará primero? 0 - Jugador, 1 - IA: ";
	cin >> blancasIA;

    juego.start(profundidad, blancasIA);
    if (juego.result == whiteWin) {
        cout << "Resultado final: Ganan blancas!" << endl;
    } else if (juego.result == blackWin) {
        cout << "Resultado final: Ganan negras!" << endl;
    } else {
        cout << "Resultado final: Empate!" << endl;
    }
    return 0;
}
*/