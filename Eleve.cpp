#pragma warning( disable : 4996 ) 

 
#include <cstdlib>
#include <vector>
#include <iostream>
#include <string>
#include "G2D.h"
using namespace std;

// Retourne la valeur du temps en seconde
static double time()
{
	return G2D::elapsedTimeFromStartSeconds();
}

// Constantes permettant d'évaluer l'état de la partie
const string INGAME = "ingame";
const string LOST = "lost";
const string WON = "won";

// Touche ESC : ferme la fenêtre et quitte le jeu

struct GameData
{
	int					idFrame = 0;

	const double		GameSize = 600; // Taille de la partie "jouable" de la fenêtre
	const int			MatrixSize = 15; // Taille de la matrice de la partie "jouable" de la fenêtre
	const double		CaseSize = GameSize / MatrixSize; // Taille d'une case du jeu
	const V2			WindowSize = V2(GameSize + 3 * CaseSize, GameSize); // Taille de la fenêtre

	string				GameStatut = INGAME; // Statut de la partie
	int					Coins = 100; // Monnaie détenue par le joueur
	bool				Buying = false; // Désigne si le joueur est en train de faire un achat

	const V2			FirstCase = V2(3, MatrixSize - 1); // Première case empreintée par les enemies
	const V2			LastCase = V2(12, 10); // Dernière case empreintée par les enemies
	const V2			BaseCase = V2(13, 10); // Case de la base

	const V2			TowerShapeSize = V2(20, 30); // Taille d'une tour

	const double		BaseFullLife = 30.0; // Pleine vie de la base
	double				BaseLife = BaseFullLife; // Vie de la base
	double				LastBaseSprite = time(); // Dernier changement de sprite de la base
	int					BaseSpriteID = 0; // Sprite actuel de la base

	int					NextEnemyID = 0; // ID du prochain ennemi créé
	double				LastEnemy = time() - 10000.0; // Dernière apparition d'un ennemi
	vector<vector<int>> Waves = {{4, 1, 0},   // Conteneur des vagues d'ennemis
								 {10, 3, 0},  // Chaque vague contient le nombre de
								 {13, 2, 1}}; // chaque type d'ennemi
	int					WaveID = 0; // ID de la vague en cours

	vector<int>			WaySprites; // Conteneur des sprites du chemin des enemies
	vector<int>			BaseSprites; // Conteneur des sprites de la base
	vector<vector<int>>	EnemiesSprites; // Conteneur des sprites des 3 types d'enemies
	vector<vector<int>> TextureMatrix; // Conteneur des sprites d'herbe de chaque case
	int					TowerSprite; // Conteneur du sprite de la tour
	int					CursorTexture; // Conteneur du sprite du curseur
	int					ClickerTexture; // Conteneur du sprite du clicker

	// Matrice du jeu
	// T : terrain
	// C : chemin
	// B : base
	const string Matrix =
		"TTTCTTTTTTTTTTT"
		"TTTCTTTTTTTTTTT"
		"TTTCCCTTTTTTTTT"
		"TTTTTCTTTTTTTTT"
		"TTTCCCTCCCCCCBT"
		"TTTCTTTCTTTTTTT"
		"TTTCTTTCTTTTTTT"
		"TTTCTTTCCCCTTTT"
		"TTTCTTTTTTCTTTT"
		"TTTCCCCCTTCTTTT"
		"TTTTTTTCTTCCTTT"
		"TTTTCCCCTTTCTTT"
		"TTTTCTTTTTTCTTT"
		"TTTTCCCCCCCCTTT"
		"TTTTTTTTTTTTTTT";

	// Retourne le contenu d'une case (T, C, B)
	char getCaseState(int x, int y)
	{
		return Matrix[(MatrixSize - y - 1) * MatrixSize + x];
	}

	// Retourne la présence de a dans vec
	bool vectorContains(V2& a, vector<V2>& vec)
	{
		for (V2 b : vec)
			if (a.equals(b))
				return true;
		return false;
	}

	// Retourne la case correspondante à une position
	V2 getCaseFromPos(V2 Pos)
	{
		int caseX = static_cast<int>(Pos.x * MatrixSize / (float)GameSize);
		int caseY = static_cast<int>(Pos.y * MatrixSize / (float)GameSize);

		if (caseX >= MatrixSize) caseX = MatrixSize - 1;
		if (caseY >= MatrixSize) caseY = MatrixSize - 1;
		if (caseX < 0) caseX = 0;
		if (caseY < 0) caseY = 0;

		return V2(caseX, caseY);
	}

	// Retourne la position du centre d'une case
	V2 getCenterOfCase(V2 Case)
	{
		return Case * CaseSize + V2(CaseSize, CaseSize) / 2;
	}

	// Retourne la présence de la souris sur le
	// bouton pour acheter une tour
	bool isMouseInBuyZone(int& MouseX, int& MouseY)
	{
		return (MouseX > GameSize + 15
			&& MouseX < GameSize + 75
			&& MouseY > WindowSize.y - 345
			&& MouseY < WindowSize.y - 315);
	}

	// Retourne la présence de la souris dans la
	// zone de jeu
	bool isMouseInGameZone(int& MouseX, int& MouseY)
	{
		return (MouseX > 0
			&& MouseX < GameSize
			&& MouseY > 0
			&& MouseY < GameSize);
	}

	// Retourne la validité de la case pointée par
	// la souris pour y ajouter une tour
	bool isTowerCaseValid(int& MouseX, int& MouseY)
	{
		V2 Case = getCaseFromPos(V2(MouseX, MouseY));
		// Si la case appartient déjà à une tour
		for (Tower& T : Towers)
			if (Case.equals(T.Case))
				return false;
		// Si la case est à côté du chemin des ennemis
		return find(TowerCases.begin(), TowerCases.end(), Case) != TowerCases.end();
	}

	// Retourne l'état de la distribution
	// de la vague en cours
	bool isWaveDistributed()
	{
		for (int i = 0; i < (int)Waves[WaveID].size(); i++)
			if (Waves[WaveID][i] != 0)
				return false;
		return true;
	}

	// Retourne le conteneur des cases
	// du chemin des enemies dans l'ordre
	// construit dynamiquement
	vector<V2> constructEnemiesWay()
	{
		vector<V2> Way = {FirstCase};
		V2 Case = Way[0];
		while (!Case.equals(LastCase))
		{
			// Conteneur des 4 voisins de la case actuelle
			V2 CoordsValues[4] = {V2(Case.x - 1, Case.y),
								V2(Case.x, Case.y + 1),
								V2(Case.x + 1, Case.y),
								V2(Case.x, Case.y - 1) };
			for (V2 coords : CoordsValues)
			{
				if (0 <= coords.x && coords.x < MatrixSize &&
					0 <= coords.y && coords.y < MatrixSize &&
					!vectorContains(coords, Way))
					if (getCaseState(coords.x, coords.y) == 'C' || getCaseState(coords.x, coords.y) == 'B')
					{
						Way.push_back(coords);
						Case = coords;
						break;
					}
			}
		}
		return Way;
	}

	vector<V2> EnemiesWay = constructEnemiesWay(); // Conteneur des cases du chemin des enemies

	// Retourne le conteneur des cases
	// disponibles pour y mettre une
	// tour construit dynamiquement
	vector<V2> constructTowerCases()
	{
		vector<V2> TowerCases;
		for (V2 WayCase: EnemiesWay)
			for (int x = -1; x <= 1; x++)
				for (int y = -1; y <= 1; y++)
				{
					V2 Case = WayCase + V2(x, y);
					if ((x != 0 || y != 0)
							&& find(EnemiesWay.begin(), EnemiesWay.end(), Case) == EnemiesWay.end()
							&& !vectorContains(Case, TowerCases))
						TowerCases.push_back(Case);
				}
		return TowerCases;
	}

	vector<V2> TowerCases = constructTowerCases(); // Conteneur des cases disponibles pour y mettre une tour

	// Construit dynamiquement le conteneur
	// des sprites du chemin des enemies
	void constructWaySprites()
	{
		for (int i = 0; i < EnemiesWay.size(); i++)
		{
			string Str = "way_";
			if (EnemiesWay[i].equals(FirstCase))
				Str += "up_to_down";
			else if (EnemiesWay[i].equals(LastCase))
				Str += "end";
			else
			{
				V2 Previous = EnemiesWay[i - 1] - EnemiesWay[i];
				V2 Next = EnemiesWay[i + 1] - EnemiesWay[i];
				if (Previous.equals(V2(0, -1)))
					Str += "down";
				else if (Previous.equals(V2(-1, 0)))
					Str += "left";
				else if (Previous.equals(V2(0, 1)))
					Str += "up";
				else if (Previous.equals(V2(1, 0)))
					Str += "right";
				Str += "_to_";
				if (Next.equals(V2(0, -1)))
					Str += "down";
				else if (Next.equals(V2(-1, 0)))
					Str += "left";
				else if (Next.equals(V2(0, 1)))
					Str += "up";
				else if (Next.equals(V2(1, 0)))
					Str += "right";
			}
			WaySprites.push_back(G2D::ExtractTextureFromPNG("images/way/" + Str + ".png", Transparency::None));
		}
	}

	// Construit dynamiquement le conteneur
	// des sprites d'herbe de chaque case
	void constructGroundImagesMatrix()
	{
		for (int x = 0; x < MatrixSize + 3; x++)
		{
			vector<int> temp;
			for (int y = 0; y < MatrixSize; y++)
			{
				int RandInt = rand() % 3; // entier entre 0, 1 ou 2
				temp.push_back(G2D::ExtractTextureFromPNG("images/grass/grass_" + std::to_string(RandInt) + ".png", Transparency::None));
			}
			TextureMatrix.push_back(temp);
		}
	}

	// Construit dynamiquement le conteneur
	// des sprites de la base
	void constructBaseSprites()
	{
		for (int i = 0; i <= 2; i++)
			BaseSprites.push_back(G2D::ExtractTextureFromPNG("images/base/base_" + std::to_string(i) + ".png", Transparency::UpperLeft));
	}

	// Construit dynamiquement le conteneur
	// des sprites des 3 types d'enemies
	void constructEnemiesSprites()
	{
		for (int type = 0; type < 3; type++)
		{
			vector<int> temp;
			for (int frame = 0; frame <= 3; frame++)
				temp.push_back(G2D::ExtractTextureFromPNG("images/enemy/enemy_" + to_string(type) + "_" + to_string(frame) + ".png", Transparency::None));
			EnemiesSprites.push_back(temp);
		}
		// Ajout des sprites des enemies touchés
		vector<int> temp;
		for (int frame = 0; frame <= 3; frame++)
		{
			temp.push_back(G2D::ExtractTextureFromPNG("images/enemy/enemy_hit_" + to_string(frame) + ".png", Transparency::None));
		}
		EnemiesSprites.push_back(temp);
	}

	// Structure d'ennemi
	struct Enemy
	{
		Enemy() : Type(0), CurrentCaseID(0), Pos(V2(0, 0)), Direction(V2(0, 0)) {}

		Enemy(int pType, int pIDCurrentCase, V2 pPos, V2 pMovement, V2 pRandomShift) :
			Type(pType), CurrentCaseID(pIDCurrentCase), Pos(pPos), Direction(pMovement), RandomShift(pRandomShift) { }
		int				Type; // Type d'ennemi parmis 0, 1, 2
		int				CurrentCaseID; // Case de l'ennemi
		V2				Pos; // Position de l'ennemi
		V2				Direction; // Direction de l'ennemi
		V2				RandomShift; // Décalage aléatoire de la position de l'ennemi pour limiter les superpositions (visuel uniquement)
		double			LastShot = time() - 10000.0; // Dernier coup reçu
		double			FullLife; // Pleine vie d'un ennemi
		double			Life; // Vie de l'ennemi
		bool			Attack = false; // Désigne si l'ennemi attaque
		double			AttackPower; // Puissance de l'attaque de l'ennemi
		double			LastAttack = time() - 10000.0; // Dernière attaque infligée
		double			LoadingTime; // Temps de recharge d'un coup d'un ennemi
		double			LastSprite = time(); // Dernier changement de sprite de l'ennemi
		int				Frame = 0; // Sprite actuel de l'ennemi
		V2				ShapeSize; // Taille de l'ennemi

		// Initialise les attributs de l'ennemi
		// en fonction de son type
		void set()
		{
			if (Type == 0)
			{
				FullLife = 3.0;
				AttackPower = 1.0;
				LoadingTime = 1.5;
				ShapeSize = V2(20.0, (9.0/16.0) * 20.0);
			}
			else if (Type == 1)
			{
				FullLife = 5.0;
				AttackPower = 3.0;
				LoadingTime = 2.0;
				ShapeSize = V2(30.0, (9.0/16.0) * 30.0);
			}
			else if (Type == 2)
			{
				FullLife = 10.0;
				AttackPower = 5.0;
				LoadingTime = 3.0;
				ShapeSize = V2(40.0, (9.0/16.0) * 40.0);
			}
			Life = FullLife;
		}

		// Met à jour la direction de l'ennemi
		void updateDirection(GameData& G)
		{
			// Fonctionnement normal
			if (CurrentCaseID < G.EnemiesWay.size() - 1)
			{
				V2 direction = G.getCenterOfCase(G.EnemiesWay[CurrentCaseID + 1]) - Pos;
				direction.normalize();
				Direction = direction;
			}
			// Si l'ennemi est sur la dernière case
			// et qu'il n'y a pas de case suivante
			// pour se référer
			else if (CurrentCaseID == G.EnemiesWay.size() - 1
				&& Pos.x <= G.getCenterOfCase(G.EnemiesWay[CurrentCaseID]).x)
			{
				Direction = V2(1, 0);
			}
			// Si l'ennemi a fini sa course
			else
				Direction = V2(0, 0);
		}

		// Met à jour la position de l'ennemi
		void updatePos(GameData& G)
		{
			Pos = Pos + Direction/1.5;
			V2 NewCase = G.getCaseFromPos(Pos);
			// Si l'ennemi a changé de case
			if (CurrentCaseID < (int)G.EnemiesWay.size() - 1
					&& !NewCase.equals(G.EnemiesWay[CurrentCaseID]))
				CurrentCaseID++;
		}

		// Met à jour la direction et la position de l'ennemi
		void updateMovement(GameData& G)
		{
			updatePos(G);
			updateDirection(G);
		}
	};

	map<int, Enemy>		Enemies = {}; // Conteneur des enemies associés à leur ID

	// Créé un ennemi
	void addEnemy(int Type)
	{
		int ID = NextEnemyID++;
		V2 RandomShift = V2(rand() * pow(-1, rand()), rand() * pow(-1, rand())) % (int(CaseSize) / 3 + 1);
		Enemies[ID] = Enemy(Type, 0, getCenterOfCase(EnemiesWay[0]) + RandomShift, V2(0, -1), RandomShift);
		Enemies[ID].set();
	}

	// Tue un ennemi
	void killEnemy(int EnemyID)
	{
		Enemies.erase(EnemyID);
	}

	// Structure de tour de défense
	struct Tower
	{
		Tower(V2 pCase, V2 pOrientation) :
			Case(pCase), Orientation(pOrientation) {}
		V2			Case; // Case de la tour
		V2			Orientation; // Orientation du canon de la tour
		const int	Radius = 60; // Rayon de la surface couverte par la tour
		double		LastShot = time() - 10000; // Dernier tir de la tour
		double		LoadingTime = 1.0; // Temps de rechargement de l'attaque de la tour
		int			EnemyShotID = -1; // ID de l'ennemi visé (-1 s'il n'y en a pas)

		// Fait tirer la tour
		void shoot(GameData& G, int EnemyID)
		{
			G.Enemies.at(EnemyID).Life--;
			if (G.Enemies.at(EnemyID).Life == 0)
			{
				G.killEnemy(EnemyID);
				G.Coins += 5;
				EnemyShotID = -1;
			}
			else G.Enemies.at(EnemyID).LastShot = time();
			LastShot = time();
		}

		// Détecte un ennemi dans la zone couverte par la tour
		void detectEnemies(GameData& G)
		{
			bool DetectedEnemy = false;
			for (auto& a : G.Enemies)
			{
				int ID = a.first;
				Enemy& E = a.second;
				V2 TowerToEnemy = G.Enemies.at(ID).Pos - G.getCenterOfCase(Case);
				if (TowerToEnemy.norm() <= Radius)
				{
					DetectedEnemy = true;
					EnemyShotID = ID;
					TowerToEnemy.normalize();
					Orientation = TowerToEnemy;
					if (time() - LastShot >= LoadingTime)
						shoot(G, EnemyShotID);
					break; // La boucle s'arrête au premier ennemi détecté
				}
			}
			if (!DetectedEnemy)
				EnemyShotID = -1;
		}
	};

	vector<Tower>		Towers = {}; // Conteneur des tours de défense

	// Ajoute une tour
	void addTower(V2 Case)
	{
		Towers.push_back(Tower(Case, V2(1, 0)));
	}

	// Procède à l'achat d'une tour
	void buyTower()
	{
		if (Coins >= 50)
		{
			Buying = true;
			Coins -= 50;
		}
	}
};

void render(GameData& G)
{
	// Affichage de l'herbe
	for (int x = 0; x < G.MatrixSize + 3; x++)
		for (int y = 0; y < G.MatrixSize; y++)
		{
			G2D::drawRectWithTexture(G.TextureMatrix[x][y],
				G.getCenterOfCase(V2(x, y)) - V2(G.CaseSize / 2, G.CaseSize / 2),
				V2(G.CaseSize, G.CaseSize));
		}
	// Affichage du chemin des ennemis
	for (int i = 0; i < G.WaySprites.size(); i++)
	{
		G2D::drawRectWithTexture(G.WaySprites[i],
			G.getCenterOfCase(G.EnemiesWay[i]) - V2(G.CaseSize / 2, G.CaseSize / 2),
			V2(G.CaseSize, G.CaseSize));
	}

	// Affichage des ennemis
	for (auto& a : G.Enemies)
	{
		// Affichage du corps de l'ennemi
		int ID = a.first;
		GameData::Enemy& E = a.second;
		double dt = time() - E.LastShot;
		// Clignottement de l'ennemi s'il est touché
		if (dt < 0.4 && (dt < 0.1 || dt > 0.3))
			G2D::drawRectWithTexture(G.EnemiesSprites[3][E.Frame],
				E.Pos + E.RandomShift - E.ShapeSize / 2,
				E.ShapeSize);
		// Sinon
		else
			G2D::drawRectWithTexture(G.EnemiesSprites[E.Type][E.Frame],
				E.Pos + E.RandomShift - E.ShapeSize / 2,
				E.ShapeSize);
		// Affichage de la barre de vie de l'ennemi
		if (E.Life < E.FullLife)
		{
			G2D::drawLine(E.Pos + E.RandomShift + V2(-E.ShapeSize.x/2, E.ShapeSize.y / 1.5),
				E.Pos + E.RandomShift + V2(-E.ShapeSize.x / 2 + E.ShapeSize.x, E.ShapeSize.y / 1.5), Color::Black);
			G2D::drawLine(E.Pos + E.RandomShift + V2(-E.ShapeSize.x/2, E.ShapeSize.y / 1.5),
				E.Pos + E.RandomShift + V2(-E.ShapeSize.x / 2 + (E.Life / E.FullLife) * E.ShapeSize.x, E.ShapeSize.y / 1.5), Color::Green);
		}
	}

	// Affichage des tours
	for (GameData::Tower& T : G.Towers)
	{
		double dt = time() - T.LastShot;
		// Affichage du corps de la tour
		G2D::drawCircle(G.getCenterOfCase(T.Case), T.Radius, Color::Black, false);
		G2D::drawRectWithTexture(G.TowerSprite,
			G.getCenterOfCase(T.Case) - G.TowerShapeSize / 2,
			G.TowerShapeSize);
		// Affichage du canon de la tour
		for (int i = -1; i <= 2; i++)
		{
			V2 ecart = V2(T.Orientation.y, -T.Orientation.x) * i;
			G2D::drawLine(G.getCenterOfCase(T.Case) + ecart + V2(0, 10),
				G.getCenterOfCase(T.Case) + (T.Orientation * 20) + ecart + V2(0, 10), Color::Black);
		}
		// Affichage du coup de feu de la tour si nécéssaire
		if (dt < 0.2 && T.EnemyShotID != -1 && G.Enemies.count(T.EnemyShotID))
		{
			for (int i = -1; i <= 2; i++)
			{
				V2 ecart = V2(T.Orientation.y, -T.Orientation.x) * i;
				G2D::drawLine(G.getCenterOfCase(T.Case) + (T.Orientation * 20) + ecart + V2(0, 10),
					G.Enemies.at(T.EnemyShotID).Pos + ecart + V2(0, 10), Color::Yellow);
			}
		}
		// Affichage de la barre de rechargement de la tour
		if (dt < T.LoadingTime)
		{
			G2D::drawLine(G.getCenterOfCase(T.Case) + V2(-G.TowerShapeSize.x / 2, G.TowerShapeSize.y / 1.5),
				G.getCenterOfCase(T.Case) + V2(G.TowerShapeSize.x / 2, G.TowerShapeSize.y / 1.5), Color::Black);
			G2D::drawLine(G.getCenterOfCase(T.Case) + V2(-G.TowerShapeSize.x / 2, G.TowerShapeSize.y / 1.5),
				G.getCenterOfCase(T.Case) + V2(-G.TowerShapeSize.x / 2 + (dt / T.LoadingTime) * G.TowerShapeSize.x, G.TowerShapeSize.y / 1.5), Color::Yellow);
		}
	}

	// Affichage de la base
		// Affichage du corps de la base
	if (time() - G.LastBaseSprite > 0.25)
	{
		G.LastBaseSprite = time();
		if (G.BaseSpriteID == 2) G.BaseSpriteID = 0;
		else G.BaseSpriteID++;
	}
	G2D::drawRectWithTexture(G.BaseSprites[G.BaseSpriteID],
		G.getCenterOfCase(G.BaseCase) - V2(G.CaseSize / 2, G.CaseSize / 2),
		V2(G.CaseSize * 2, G.CaseSize * 1.8));
		// Affichage de la barre de vie de la base
	G2D::drawLine(G.getCenterOfCase(G.BaseCase) + V2(-G.CaseSize / 3, G.CaseSize * 1.7),
		G.getCenterOfCase(G.BaseCase) + V2(G.CaseSize * 4/3, G.CaseSize * 1.7), Color::Black);
	G2D::drawLine(G.getCenterOfCase(G.BaseCase) + V2(-G.CaseSize / 3, G.CaseSize * 1.7),
		G.getCenterOfCase(G.BaseCase) + V2(-G.CaseSize / 3 + (G.BaseLife / G.BaseFullLife) * G.CaseSize * 5 / 3, G.CaseSize * 1.7), Color::Green);

	// Affichage du menu de droite
		// Affichage du titre
	G2D::drawRectangle(V2(G.GameSize + 20, G.WindowSize.y - 45) - V2(10, 10), V2(100, 45), Color::Black, true);
	G2D::drawStringFontMono(V2(G.GameSize + 20, G.WindowSize.y - 30), string("Tower"), 17, 2, Color::White);
	G2D::drawStringFontMono(V2(G.GameSize + 20, G.WindowSize.y - 45), string("Defense"), 17, 2, Color::White);
		// Affichage du portefeuille du joueur
	G2D::drawRectangle(V2(G.GameSize + 20, G.WindowSize.y - 195) - V2(10, 10), V2(85, 50), Color::Black, true);
	G2D::drawStringFontMono(V2(G.GameSize + 20, G.WindowSize.y - 175), string("Coins:"), 17, 2, Color::White);
	G2D::drawStringFontMono(V2(G.GameSize + 30, G.WindowSize.y - 195), std::to_string(G.Coins), 17, 2, Color::White);
		// Affichage du menu achat de tour
	G2D::drawRectangle(V2(G.GameSize + 20, G.WindowSize.y - 345) - V2(10, 10), V2(80, 90), Color::Black, true);
	G2D::drawRectWithTexture(G.TowerSprite,
		V2(G.GameSize + 20, G.WindowSize.y - 305),
		G.TowerShapeSize);
	G2D::drawStringFontMono(V2(G.GameSize + 20 + G.TowerShapeSize.x, G.WindowSize.y - 305), string(":50"), 17, 2, Color::White);
	G2D::drawStringFontMono(V2(G.GameSize + 30, G.WindowSize.y - 335), string("Buy"), 17, 2, Color::White);
	G2D::drawRectangle(V2(G.GameSize + 20, G.WindowSize.y - 345), V2(55, 30), Color::White);

	// Affichage si la partie est perdue
	if (G.GameStatut == LOST)
	{
		G2D::drawStringFontMono(G.WindowSize / 2 - V2(150, 0), string("Perdu"), 60, 2, Color::Red);
	}
	// Affichage si la partie est gagnée
	else if (G.GameStatut == WON)
	{
		G2D::drawStringFontMono(G.WindowSize / 2 - V2(150, 0), string("Bravo !"), 60, 2, Color::Green);
	}

	// Récupération de la position de la souris
	int MouseX, MouseY;
	G2D::getMousePos(MouseX, MouseY);
	// Affichage particulier pour l'achat d'une tour
	if (G.Buying)
	{
		// Affichage de la validité de la case pointée par la souris
		if (G.isTowerCaseValid(MouseX, MouseY))
		{
			V2 CaseCenter = G.getCenterOfCase(G.getCaseFromPos(V2(MouseX, MouseY)));
			G2D::drawRectangle(CaseCenter - V2(G.CaseSize, G.CaseSize) / 2, V2(G.CaseSize, G.CaseSize), Color(0, 1, 0, 0.7), true);
		}
		else if (G.isMouseInGameZone(MouseX, MouseY))
		{
			V2 CaseCenter = G.getCenterOfCase(G.getCaseFromPos(V2(MouseX, MouseY)));
			G2D::drawRectangle(CaseCenter - V2(G.CaseSize, G.CaseSize) / 2, V2(G.CaseSize, G.CaseSize), Color(1, 0, 0, 0.7), true);
		}
		// Affichage d'une tour à la place de la souris
		G2D::drawRectWithTexture(G.TowerSprite, V2(MouseX, MouseY) - G.TowerShapeSize / 2, G.TowerShapeSize);
		// Affichage d'un quadrillage du jeu
		for (int x = 0; x < G.MatrixSize + 1; x++)
			G2D::drawLine(V2(x, 0) * G.GameSize / G.MatrixSize, V2(x, G.MatrixSize) * G.GameSize / G.MatrixSize, Color::Black);
		for (int y = 0; y < G.MatrixSize + 1; y++)
			G2D::drawLine(V2(0, y) * G.GameSize / G.MatrixSize, V2(G.MatrixSize, y) * G.GameSize / G.MatrixSize, Color::Black);
	}
	// Affichage du clicker si nécéssaire
	else if (G.isMouseInBuyZone(MouseX, MouseY))
		G2D::drawRectWithTexture(G.ClickerTexture, V2(MouseX - 7.5, MouseY - 15), V2(20, 20));
	// Affichage du curseur si nécéssaire
	else
		G2D::drawRectWithTexture(G.CursorTexture, V2(MouseX, MouseY - 15), V2(20, 20));

	// Envoie les tracés à l'écran
	G2D::Show();
}

void Logic(GameData& G) // Appelé 20 fois par seconde
{
	G.idFrame += 1;
	// Fonctionnement normal
	if (G.GameStatut == INGAME)
	{
		// Apparition d'un nouvel ennemi si nécéssaire
		if (time() - G.LastEnemy > 2.0 && !G.isWaveDistributed())
		{
			G.LastEnemy = time();
			int EnemyType = 0;
			// Sélection du nouvel ennemi à faire apparaître
			// par ordre de type d'ennemi
			while (EnemyType < (int)G.Waves[G.WaveID].size() && G.Waves[G.WaveID][EnemyType] == 0)
				EnemyType++;
			G.addEnemy(EnemyType);
			G.Waves[G.WaveID][EnemyType]--;
		}

		// Mise à jour des tours
		for (GameData::Tower& T : G.Towers)
			T.detectEnemies(G);

		// Mise à jour des ennemis
		for (auto& a : G.Enemies)
		{
			GameData::Enemy& E = a.second;
			E.updateMovement(G);
			// Changement de sprite si nécéssaire
			if (time() - E.LastSprite > 0.25)
			{
				E.LastSprite = time();
				if (E.Frame == 3) E.Frame = 0;
				else E.Frame++;
			}
			// Attaque sur la base si possibilité
			if (E.Attack && time() - E.LastAttack >= E.LoadingTime)
			{
				E.LastAttack = time();
				G.BaseLife -= E.AttackPower;
			}
			// Activation du mode attaque si possibilité
			else if (G.EnemiesWay[E.CurrentCaseID].equals(G.LastCase))
				E.Attack = true;
		}

		// Processus d'achat d'une tour
		int MouseX, MouseY;
		G2D::getMousePos(MouseX, MouseY);
		// Ajout d'une tour si nécéssaire
		if (G.Buying && G.isTowerCaseValid(MouseX, MouseY) && G2D::detectLeftClick())
			{
				G.Buying = false;
				V2 Case = G.getCaseFromPos(V2(MouseX, MouseY));
				G.addTower(Case);
			}
		// Lancement du processus d'achat de tour si nécéssaire
		else if (!G.Buying && G.isMouseInBuyZone(MouseX, MouseY) && G2D::detectLeftClick())
			G.buyTower();

		// Si une partie est perdue
		if (G.BaseLife <= 0)
			G.GameStatut = LOST;

		// Si une partie est gagnée
		if (G.isWaveDistributed() && G.Enemies.size() == 0)
		{
			if (G.WaveID == 2)
				G.GameStatut = WON;
			else
				G.WaveID++;
		}
	}
}

int main(int argc, char* argv[])
{
	GameData G;   // Instanciation de l'unique objet GameData qui sera passé aux fonctions render et logic
	G2D::initWindow(V2(G.WindowSize.x, G.WindowSize.y), V2(300, 0), string("Tower Defense"));
	
	// Chargement de toutes les textures
	G.CursorTexture = G2D::ExtractTextureFromPNG("images/mouse/cursor.png", Transparency::None);
	G.ClickerTexture = G2D::ExtractTextureFromPNG("images/mouse/clicker.png", Transparency::None);
	G.constructGroundImagesMatrix();
	G.constructWaySprites();
	G.constructBaseSprites();
	G.constructEnemiesSprites();
	G.TowerSprite = G2D::ExtractTextureFromPNG("images/tower/tower.png", Transparency::None);

	int callToLogicPerSec = 50;  // Si vous réduisez cette valeur => ralentit le jeu

	G2D::Run(Logic, render, G, callToLogicPerSec, true);
}