#include<iostream>
#include<vector>
#include<string>
#include<cstdlib>
#include<ctime>
#include<iomanip>
#include<algorithm>
#include<cctype>

int n = 0;          //number of players (4-8), asked at the start of the game
int pTurn = 0;      //which players turn is it
bool gameOver = false;
int lastDiceTotal = 0;
bool lastRollDouble = false; //was the last roll a double?
int doublesInRow = 0;        //how many doubles in a row this turn
int dieRoll();
int updtPosition(int& position);
enum eType { property, tax, comminty_chest, railroad, utility, chance, go, jail, go_to_jail, free_parking };
class Player { //class name with capital 'P'
public:
	int id;
	Player(int n = 0) :id(n) {} //id 0 = Bank
	std::string name;
	int pos = 0;//position
	int cash = 1500; //cash
	int debt = 0;
	int creditorID = -1;
	bool inJail = false;
	int jailTurns = 0;
	int jailFreeCards = 0;
	bool bankrupt = false;

	void turn() {
		int oldPos = pos;
		pos = updtPosition(pos);
		if (pos < oldPos) { //crossed GO
			cash += 200;
			std::cout << name << " passed GO and collected $200.\n";
		}
	}
};
std::vector<Player> players; //players[0] = Bank, players[1..n] = the real players

class Place {
public:
	std::string title;
	eType type;
	int price = 0;
	std::string color = "None";
	int rent = 0; //for tax squares this is the tax amount

	Player owner = Player(0);  // id 0 = Bank owns unpurchased properties

	int houses = 0;
	bool hotel = false;
	bool mortgaged = false;

	// Rent values:
	// [0] = No houses
	// [1] = 1 house
	// [2] = 2 houses
	// [3] = 3 houses
	// [4] = 4 houses
	// [5] = Hotel

	int rentSchedule[6] = {};
};

// ---------- Console / input helpers ----------
void clearScreen();
void pressEnterToContinue(const std::string& message);
std::string readLine();
int getInt();
int getIntInRange(int low, int high);
bool getYesNo(const std::string& question);

// ---------- Money helpers ----------
void payPlayer(Player& payer, int creditorID, int amount);
void payBank(Player& player, int amount);
void collectFromBank(Player& player, int amount);
void movePlayerTo(Player& player, int target);
int nearestSquare(Place board[], int from, eType type);

// ---------- Display ----------
void showStatus(std::vector<Player>& players, Place board[]);
void showProperties(Player& player, Place board[]);
void showBoard(std::vector<Player>& players, Place board[]);

// Property setup
void setupPropertyData(Place board[]);

void setStreet(Place board[], int pos, int price,
	std::string color, int r0, int r1,
	int r2, int r3, int r4, int rh);

// Property handling
bool isPurchasable(Place& place);

void propHandle(Player& player, Place& place,
	std::vector<Player>& players, Place board[], int playerIndex,
	int diceTotal);

void buyProperty(Player& player, Place& place,
	std::vector<Player>& players);

// Rent
int countRailroads(Place board[], int ownerID);
int countUtilities(Place board[], int ownerID);

bool ownsFullColorGroup(Place board[], int ownerID,
	std::string color);

int calculateRent(Place board[], int pos,
	int diceTotal);

void payRent(Player& player, Place& place,
	std::vector<Player>& players, Place board[], int diceTotal);

// Auction
void auctionProperty(Place& place, std::vector<Player>& players);

// Mortgage
void mortgageProperty(Player& player, Place board[],
	int playerIndex);

void unmortgageProperty(Player& player, Place board[],
	int playerIndex);

// Houses and hotels
int houseCost(const std::string& color);
int buildingLevel(const Place& place);
int groupMinLevel(Place board[], const std::string& color);
int groupMaxLevel(Place board[], const std::string& color);
bool groupHasMortgage(Place board[], const std::string& color);
void buildOnProperty(Player& player, Place board[]);
void sellBuilding(Player& player, Place board[]);

// Trading
void tradeProperties(Player& player, std::vector<Player>& players,
	Place board[], int playerIndex);

// Property management menu
void propertyManagementMenu(Player& player, std::vector<Player>& players,
	Place board[], int playerIndex);

// Cards
void drawChanceCard(Player& player, Place board[], std::vector<Player>& allPlayers);
void drawCommunityChestCard(Player& player, Place board[], std::vector<Player>& allPlayers);

// Bankruptcy
void settleDebt(Player& player, Place board[], std::vector<Player>& players);
void declareBankruptcy(Player& player, Place board[], std::vector<Player>& players);
int countActivePlayers(std::vector<Player>& players);

// Turn / movement / jail
void sendToJail(Player& player);
int jailTurn(Player& player);
void landOnSquare(Player& player, Place board[], std::vector<Player>& allPlayers, int playerIndex);
void action(Player& player, Place board[], std::vector<Player>& allPlayers, int playerIndex);

int main() {
	std::srand(static_cast<unsigned int>(time(0)));//seeding srand
	clearScreen();
	std::cout << "======== <<< Monopoly Game >>> ========.\n";
	std::cout << "How many players (4-8) : ";
	n = getIntInRange(4, 8);

	players.resize(n + 1);
	players[0] = Player(0);
	players[0].name = "Bank";
	players[0].cash = 1000000;//the bank never runs out of money

	for (int i = 1;i <= n;i++) {//making objects for each player
		players[i] = Player(i);
		std::cout << "Enter name of player " << i << " : ";
		std::string nm = readLine();
		if (nm.find_first_not_of(" \t") == std::string::npos)
			nm = "Player " + std::to_string(i);
		players[i].name = nm;
	}
	Place place[40]{
		{"GO",eType::go},
		{"MEDITERRANEAN AVENUE",eType::property,60,"Brown"},
		{"COMMUNITY CHEST",eType::comminty_chest},
		{"BALTIC AVENUE",eType::property,60,"Brown"},
		{"INCOME TAX",eType::tax,0,"None",200},
		{"READING RAILROAD",eType::railroad,200},
		{"ORIENTAL AVENUE",eType::property,100,"Light Blue"},
		{"CHANCE",eType::chance},
		{"VERMONT AVENUE",eType::property,100,"Light Blue"},
		{"CONNECTICUT AVENUE",eType::property,120,"Light Blue"},
		{"JAIL",eType::jail},
		{"ST. CHARLES PLACE",eType::property,140,"Pink"},
		{"ELECTRIC COMPANY",eType::utility,150},
		{"STATES AVENUE",eType::property,140,"Pink"},
		{"VIRGINIA AVENUE",eType::property,160,"Pink"},
		{"PENNSYLVANIA RAILROAD",eType::railroad,200},
		{"ST. JAMES PLACE",eType::property,180,"Orange"},
		{"COMMUNITY CHEST",eType::comminty_chest},
		{"TENNESSEE AVENUE",eType::property,180,"Orange"},
		{"NEW YORK AVENUE",eType::property,200,"Orange"},
		{"FREE PARKING",eType::free_parking},
		{"KENTUCKY AVENUE",eType::property,220,"Red"},
		{"CHANCE",eType::chance},
		{"INDIANA AVENUE",eType::property,220,"Red"},
		{"ILLINOIS AVENUE",eType::property,240,"Red"},
		{"B. & O. RAILROAD",eType::railroad,200},
		{"ATLANTIC AVENUE",eType::property,260,"Yellow"},
		{"VENTNOR AVENUE",eType::property,260,"Yellow"},
		{"WATER WORKS",eType::utility,150},
		{"MARVIN GARDENS",eType::property,280,"Yellow"},
		{"GO TO JAIL",eType::go_to_jail},
		{"PACIFIC AVENUE",eType::property,300,"Green"},
		{"NORTH CAROLINA AVENUE",eType::property,300,"Green"},
		{"COMMUNITY CHEST",eType::comminty_chest},
		{"PENNSYLVANIA AVENUE",eType::property,320,"Green"},
		{"SHORT LINE",eType::railroad,200},
		{"CHANCE",eType::chance},
		{"PARK PLACE",eType::property,350,"Dark Blue"},
		{"LUXURY TAX",eType::tax,0,"None",75},
		{"BOARDWALK",eType::property,400,"Dark Blue"},
	};
	setupPropertyData(place);
	while (!gameOver) //main-loop
	{
		do {
			pTurn = pTurn % n;
			pTurn++;
		} while (players[pTurn].bankrupt);

		clearScreen();
		showStatus(players, place);
		std::cout << "\n\nTurn of " << players[pTurn].name << "\n";
		action(players[pTurn], place, players, pTurn);

		if (gameOver) break;
		if (countActivePlayers(players) <= 1) { //winner detection
			for (int i = 1;i <= n;i++) {
				if (!players[i].bankrupt)
					std::cout << "\n*** " << players[i].name << " is the WINNER! ***\n";
			}
			break;
		}
		pressEnterToContinue("\nPress Enter to pass the turn...");
	}
	std::cout << "\nGame over. Thanks for playing!\n";
}

// =====================================================================
//                      CONSOLE / INPUT HELPERS
// =====================================================================
void clearScreen()
{
#ifdef _WIN32
	std::system("cls");
#else
	std::system("clear");
#endif
}
void pressEnterToContinue(const std::string& message)
{
	std::cout << message;
	readLine();
}
std::string readLine() //reads one whole line, exits cleanly if input is closed
{
	std::string s;
	if (!std::getline(std::cin, s)) {
		std::cout << "\nInput closed. Exiting.\n";
		std::exit(0);
	}
	return s;
}
int getInt() //safe number input (does not break if a letter is typed)
{
	while (true) {
		std::string s = readLine();
		char* end = nullptr;
		long value = std::strtol(s.c_str(), &end, 10);
		if (end != s.c_str()) {
			while (*end == ' ' || *end == '\t' || *end == '\r') end++;
			if (*end == '\0') return static_cast<int>(value);
		}
		std::cout << "Invalid input. Enter a number: ";
	}
}
int getIntInRange(int low, int high)
{
	while (true) {
		int v = getInt();
		if (v >= low && v <= high) return v;
		std::cout << "Please enter a number from " << low << " to " << high << ": ";
	}
}
bool getYesNo(const std::string& question)
{
	while (true) {
		std::cout << question << " (y/n): ";
		std::string s = readLine();
		size_t i = s.find_first_not_of(" \t");
		if (i != std::string::npos) {
			char c = static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])));
			if (c == 'y') return true;
			if (c == 'n') return false;
		}
	}
}

// =====================================================================
//                           MONEY HELPERS
// =====================================================================
void payPlayer(Player& payer, int creditorID, int amount) //creditorID 0 = Bank. Shortfall becomes debt.
{
	int paid = std::min(payer.cash, amount);
	payer.cash -= paid;
	players[creditorID].cash += paid;
	if (paid == amount) {
		std::cout << payer.name << " paid $" << amount << " to " << players[creditorID].name << ".\n";
	}
	else {
		payer.debt += amount - paid;
		payer.creditorID = creditorID;
		std::cout << payer.name << " could not pay in full (paid $" << paid
			<< "). Remaining debt: $" << payer.debt << "\n";
	}
}
void payBank(Player& player, int amount)
{
	payPlayer(player, 0, amount);
}
void collectFromBank(Player& player, int amount)
{
	player.cash += amount;
	players[0].cash -= amount;
	std::cout << player.name << " receives $" << amount << ".\n";
}
void movePlayerTo(Player& player, int target) //moves forward to a square, pays GO salary if GO is passed
{
	if (target < player.pos) {
		player.cash += 200;
		std::cout << player.name << " passed GO and collected $200.\n";
	}
	player.pos = target;
}
int nearestSquare(Place board[], int from, eType type) //next square of that type ahead of 'from'
{
	for (int step = 1; step < 40; step++) {
		int idx = (from + step) % 40;
		if (board[idx].type == type) return idx;
	}
	return from;
}

// =====================================================================
//                              DISPLAY
// =====================================================================
void showStatus(std::vector<Player>& players, Place board[])
{
	std::cout << "================================= PLAYERS =================================\n";
	std::cout << std::left << std::setw(4) << "ID" << std::setw(16) << "Name"
		<< std::setw(10) << "Cash" << std::setw(24) << "Square"
		<< std::setw(7) << "Props" << "Status\n";
	for (int i = 1; i <= n; i++)
	{
		int count = 0;
		for (int k = 0; k < 40; k++)
			if (isPurchasable(board[k]) && board[k].owner.id == i) count++;

		std::string status = "";
		if (players[i].bankrupt) status = "BANKRUPT";
		else if (players[i].inJail) status = "In jail";
		if (players[i].debt > 0 && !players[i].bankrupt) status += " (debt $" + std::to_string(players[i].debt) + ")";

		std::cout << std::left << std::setw(4) << i << std::setw(16) << players[i].name.substr(0, 15)
			<< "$" << std::setw(9) << players[i].cash
			<< std::setw(24) << board[players[i].pos].title.substr(0, 23)
			<< std::setw(7) << count << status << "\n";
	}
	std::cout << "===========================================================================\n";
}
void showProperties(Player& player, Place board[])
{
	std::cout << "\nProperties of " << player.name << ":\n";
	bool any = false;
	for (int i = 0; i < 40; i++)
	{
		if (isPurchasable(board[i]) && board[i].owner.id == player.id)
		{
			any = true;
			std::cout << "  [" << i + 1 << "] " << board[i].title;
			if (board[i].type == eType::property) std::cout << " (" << board[i].color << ")";
			if (board[i].hotel) std::cout << " - HOTEL";
			else if (board[i].houses > 0) std::cout << " - " << board[i].houses << " house(s)";
			if (board[i].mortgaged) std::cout << " (mortgaged)";
			std::cout << "\n";
		}
	}
	if (!any) std::cout << "  (none)\n";
}
void showBoard(std::vector<Player>& players, Place board[])
{
	std::cout << "\n================ BOARD ================\n";
	for (int i = 0; i < 40; i++)
	{
		std::cout << std::right << std::setw(2) << i + 1 << ". " << std::left << std::setw(24) << board[i].title;
		if (isPurchasable(board[i]))
		{
			std::cout << "$" << std::setw(5) << board[i].price << " owner: " << players[board[i].owner.id].name;
			if (board[i].hotel) std::cout << " [hotel]";
			else if (board[i].houses > 0) std::cout << " [" << board[i].houses << " houses]";
			if (board[i].mortgaged) std::cout << " [mortgaged]";
		}
		std::cout << "\n";
	}
}

// =====================================================================
//                     TURN, MOVEMENT AND JAIL
// =====================================================================
int dieRoll() {//rolls two dice, returns the sum, remembers if it was a double
	int d1 = std::rand() % 6 + 1;
	int d2 = std::rand() % 6 + 1;
	std::cout << "Die rolls are : " << d1 << " and : " << d2 << "\n";
	lastRollDouble = (d1 == d2);
	if (lastRollDouble) doublesInRow++;
	else doublesInRow = 0;
	lastDiceTotal = d1 + d2;
	return lastDiceTotal;
}
int updtPosition(int& position) {
	int roll = dieRoll();
	if (doublesInRow == 3) return position; //third double: do not move, action() sends to jail
	return ((position + roll) % 40);
}
void sendToJail(Player& player)
{
	player.pos = 10;
	player.inJail = true;
	player.jailTurns = 0;
	std::cout << player.name << " goes to JAIL!\n";
}
// returns 0 = still in jail, 1 = free and already moved, 2 = free, roll normally
int jailTurn(Player& player)
{
	std::cout << "\n" << player.name << " is in jail (attempt " << player.jailTurns + 1 << " of 3).\n";
	std::cout << "1. Pay $50 fine\n2. Try to roll doubles\n";
	int maxChoice = 2;
	if (player.jailFreeCards > 0)
	{
		std::cout << "3. Use a Get Out of Jail Free card\n";
		maxChoice = 3;
	}
	std::cout << "Choice: ";
	int choice = getIntInRange(1, maxChoice);

	if (choice == 3)
	{
		player.jailFreeCards--;
		player.inJail = false;
		player.jailTurns = 0;
		std::cout << player.name << " used a card and is out of jail.\n";
		return 2;
	}
	if (choice == 1)
	{
		if (player.cash >= 50)
		{
			payBank(player, 50);
			player.inJail = false;
			player.jailTurns = 0;
			std::cout << player.name << " is out of jail.\n";
			return 2;
		}
		std::cout << "You cannot afford the fine. You must try for doubles.\n";
	}

	int roll = dieRoll();
	if (lastRollDouble)
	{
		player.inJail = false;
		player.jailTurns = 0;
		player.pos = (player.pos + roll) % 40;
		std::cout << "Doubles! " << player.name << " is out of jail.\n";
		return 1;
	}

	player.jailTurns++;
	if (player.jailTurns >= 3)
	{
		std::cout << "Third failed attempt. You must pay the $50 fine.\n";
		payBank(player, 50);
		player.inJail = false;
		player.jailTurns = 0;
		player.pos = (player.pos + roll) % 40;
		return 1;
	}
	std::cout << "No doubles. You stay in jail.\n";
	return 0;
}
void landOnSquare(Player& player, Place board[], std::vector<Player>& allPlayers, int playerIndex)
{
	Place& landedPlace = board[player.pos];
	std::cout << "\n" << player.name
		<< " landed on: " << landedPlace.title << "\n";

	if (landedPlace.type == eType::go_to_jail)
	{
		sendToJail(player);
	}
	else if (isPurchasable(landedPlace))
	{
		propHandle(player, landedPlace, allPlayers,
			board, playerIndex, lastDiceTotal);
	}
	else if (landedPlace.type == eType::tax)
	{
		std::cout << "Pay tax of $" << landedPlace.rent << ".\n";
		payBank(player, landedPlace.rent);
	}
	else if (landedPlace.type == eType::chance)
	{
		drawChanceCard(player, board, allPlayers);
	}
	else if (landedPlace.type == eType::comminty_chest)
	{
		drawCommunityChestCard(player, board, allPlayers);
	}
	// GO, Jail (just visiting) and Free Parking: nothing happens
}
void action(Player& player, Place board[], std::vector<Player>& allPlayers, int playerIndex)
{
	doublesInRow = 0;

	if (player.debt > 0) //debt from the previous turn (e.g. a card) must be settled first
	{
		settleDebt(player, board, allPlayers);
		if (player.bankrupt) return;
	}

	if (player.inJail)
	{
		int result = jailTurn(player);
		if (result == 0)
		{
			propertyManagementMenu(player, allPlayers, board, playerIndex);
			settleDebt(player, board, allPlayers);
			return;
		}
		if (result == 1)
		{
			landOnSquare(player, board, allPlayers, playerIndex);
			if (!player.bankrupt) propertyManagementMenu(player, allPlayers, board, playerIndex);
			settleDebt(player, board, allPlayers);
			return;
		}
		// result == 2 : roll normally below
	}

	do
	{
		player.turn();
		if (doublesInRow == 3)
		{
			std::cout << "Three doubles in a row!\n";
			sendToJail(player);
			break;
		}
		landOnSquare(player, board, allPlayers, playerIndex);
		if (player.inJail || player.bankrupt || gameOver) break;
		if (lastRollDouble) std::cout << "Doubles! Roll again.\n";
	} while (lastRollDouble);

	if (!player.bankrupt && !gameOver)
	{
		propertyManagementMenu(player, allPlayers, board, playerIndex);
		settleDebt(player, board, allPlayers);
	}
}

// =====================================================================
//                          BOARD DATA SETUP
// =====================================================================
void setStreet(Place board[], int pos, int price,
	std::string color, int r0, int r1,
	int r2, int r3, int r4, int rh)
{
	board[pos].type = eType::property;
	board[pos].price = price;
	board[pos].color = color;

	board[pos].rent = r0;

	board[pos].rentSchedule[0] = r0;
	board[pos].rentSchedule[1] = r1;
	board[pos].rentSchedule[2] = r2;
	board[pos].rentSchedule[3] = r3;
	board[pos].rentSchedule[4] = r4;
	board[pos].rentSchedule[5] = rh;

	board[pos].owner = players[0];
	board[pos].houses = 0;
	board[pos].hotel = false;
	board[pos].mortgaged = false;
}
void setupPropertyData(Place board[])
{
	// BROWN
	setStreet(board, 1, 60, "Brown",
		2, 10, 30, 90, 160, 250);

	setStreet(board, 3, 60, "Brown",
		4, 20, 60, 180, 320, 450);


	// RAILROAD
	board[5].type = eType::railroad;
	board[5].price = 200;
	board[5].rent = 25;
	board[5].owner = players[0];

	board[15].type = eType::railroad;
	board[15].price = 200;
	board[15].rent = 25;
	board[15].owner = players[0];

	board[25].type = eType::railroad;
	board[25].price = 200;
	board[25].rent = 25;
	board[25].owner = players[0];

	board[35].type = eType::railroad;
	board[35].price = 200;
	board[35].rent = 25;
	board[35].owner = players[0];


	// LIGHT BLUE
	setStreet(board, 6, 100, "Light Blue",
		6, 30, 90, 270, 400, 550);

	setStreet(board, 8, 100, "Light Blue",
		6, 30, 90, 270, 400, 550);

	setStreet(board, 9, 120, "Light Blue",
		8, 40, 100, 300, 450, 600);


	// PINK
	setStreet(board, 11, 140, "Pink",
		10, 50, 150, 450, 625, 750);

	setStreet(board, 13, 140, "Pink",
		10, 50, 150, 450, 625, 750);

	setStreet(board, 14, 160, "Pink",
		12, 60, 180, 500, 700, 900);


	// UTILITIES
	board[12].type = eType::utility;
	board[12].price = 150;
	board[12].rent = 0;
	board[12].owner = players[0];

	board[28].type = eType::utility;
	board[28].price = 150;
	board[28].rent = 0;
	board[28].owner = players[0];


	// ORANGE
	setStreet(board, 16, 180, "Orange",
		14, 70, 200, 550, 750, 950);

	setStreet(board, 18, 180, "Orange",
		14, 70, 200, 550, 750, 950);

	setStreet(board, 19, 200, "Orange",
		16, 80, 220, 600, 800, 1000);


	// RED
	setStreet(board, 21, 220, "Red",
		18, 90, 250, 700, 875, 1050);

	setStreet(board, 23, 220, "Red",
		18, 90, 250, 700, 875, 1050);

	setStreet(board, 24, 240, "Red",
		20, 100, 300, 750, 925, 1100);


	// YELLOW
	setStreet(board, 26, 260, "Yellow",
		22, 110, 330, 800, 975, 1150);

	setStreet(board, 27, 260, "Yellow",
		22, 110, 330, 800, 975, 1150);

	setStreet(board, 29, 280, "Yellow",
		24, 120, 360, 850, 1025, 1200);


	// GREEN
	setStreet(board, 31, 300, "Green",
		26, 130, 390, 900, 1100, 1275);

	setStreet(board, 32, 300, "Green",
		26, 130, 390, 900, 1100, 1275);

	setStreet(board, 34, 320, "Green",
		28, 150, 450, 1000, 1200, 1400);


	// DARK BLUE
	setStreet(board, 37, 350, "Dark Blue",
		35, 175, 500, 1100, 1300, 1500);

	setStreet(board, 39, 400, "Dark Blue",
		50, 200, 600, 1400, 1700, 2000);


	// Reset development and mortgage information
	for (int i = 0; i < 40; i++)
	{
		if (isPurchasable(board[i]))
		{
			board[i].houses = 0;
			board[i].hotel = false;
			board[i].mortgaged = false;
		}
	}
}

// =====================================================================
//             PROPERTY, RENT, AUCTION, MORTGAGE, TRADE
// =====================================================================
bool isPurchasable(Place& place)
{
	return (
		place.type == eType::property ||
		place.type == eType::railroad ||
		place.type == eType::utility
		);
}
void propHandle(Player& player, Place& place, std::vector<Player>& players, Place board[], int playerIndex, int diceTotal)
{
	if (place.owner.id == 0) //nobody owns it
	{
		std::cout << place.title << " is for sale: $" << place.price
			<< " (your cash: $" << player.cash << ")\n";
		if (player.cash >= place.price && getYesNo("Do you want to buy it?"))
		{
			buyProperty(player, place, players);
		}
		else
		{
			auctionProperty(place, players); //declined or cannot afford
		}
	}
	else
	{
		payRent(player, place, players, board, diceTotal);
	}
}
void buyProperty(Player& player, Place& place, std::vector<Player>& players)
{
	if (place.owner.id != 0)
	{
		std::cout << "This property is already owned.\n";
		return;
	}

	if (player.cash < place.price)
	{
		std::cout << "You do not have enough money to buy this property.\n";
		return;
	}

	player.cash -= place.price;
	players[0].cash += place.price;

	place.owner = player;

	std::cout << "\nCongratulations! You purchased "
		<< place.title << " for $" << place.price << ".\n";

	std::cout << "Your remaining cash: $" << player.cash << "\n";
}
int countRailroads(Place board[], int ownerID)
{
	int count = 0;

	for (int i = 0; i < 40; i++)
	{
		if (board[i].type == eType::railroad &&
			board[i].owner.id == ownerID)
		{
			count++;
		}
	}

	return count;
}
int countUtilities(Place board[], int ownerID)
{
	int count = 0;

	for (int i = 0; i < 40; i++)
	{
		if (board[i].type == eType::utility &&
			board[i].owner.id == ownerID)
		{
			count++;
		}
	}

	return count;
}
bool ownsFullColorGroup(Place board[], int ownerID, std::string color)
{
	int totalProperties = 0;
	int ownedProperties = 0;

	for (int i = 0; i < 40; i++)
	{
		if (board[i].type == eType::property &&
			board[i].color == color)
		{
			totalProperties++;

			if (board[i].owner.id == ownerID)
			{
				ownedProperties++;
			}
		}
	}

	return (totalProperties > 0 &&
		totalProperties == ownedProperties);
}
int calculateRent(Place board[], int pos, int diceTotal)
{
	Place& property = board[pos];

	int ownerID = property.owner.id;

	if (ownerID == 0 || property.mortgaged) //unowned or mortgaged: no rent
	{
		return 0;
	}

	// RAILROAD RENT
	if (property.type == eType::railroad)
	{
		int count = countRailroads(board, ownerID);

		if (count == 1) return 25;
		if (count == 2) return 50;
		if (count == 3) return 100;
		if (count == 4) return 200;
	}


	// UTILITY RENT
	if (property.type == eType::utility)
	{
		int count = countUtilities(board, ownerID);

		if (count == 1)
		{
			return diceTotal * 4;
		}

		if (count == 2)
		{
			return diceTotal * 10;
		}
	}


	// STREET PROPERTY RENT
	if (property.type == eType::property)
	{
		int rentAmount = 0;

		if (property.hotel)
		{
			rentAmount = property.rentSchedule[5];
		}
		else
		{
			int houses = property.houses;

			if (houses < 0 || houses > 4)
			{
				return 0;
			}

			rentAmount = property.rentSchedule[houses];
		}

		if (property.houses == 0 &&
			!property.hotel &&
			ownsFullColorGroup(board, ownerID, property.color))
		{
			rentAmount *= 2;
		}

		return rentAmount;
	}

	return 0;
}
void payRent(Player& player, Place& place, std::vector<Player>& players, Place board[], int diceTotal)
{
	int ownerID = place.owner.id;

	if (ownerID == 0)  //bank owns it, no rent
	{
		return;
	}

	if (ownerID == player.id)
	{
		std::cout << "You own this property. No rent required.\n";
		return;
	}

	if (place.mortgaged)
	{
		std::cout << "This property is mortgaged. No rent is due.\n";
		return;
	}

	int rentAmount = calculateRent(
		board, player.pos, diceTotal
	);

	if (rentAmount <= 0)
	{
		return;
	}

	std::cout << "\nRent for " << place.title
		<< " is $" << rentAmount << ".\n";

	payPlayer(player, ownerID, rentAmount);
}
void auctionProperty(Place& place, std::vector<Player>& players)
{
	std::cout << "\n========== PROPERTY AUCTION ==========\n";
	std::cout << "Property: " << place.title << "\n";

	int highestBid = 0;
	int highestBidder = -1;

	std::vector<bool> passed(n + 1, false);
	for (int i = 1; i <= n; i++)
	{
		if (players[i].bankrupt) passed[i] = true;
	}

	while (true)
	{
		bool someoneCanBid = false;

		for (int i = 1; i <= n; i++)
		{
			if (i == highestBidder || passed[i])
			{
				continue;
			}

			someoneCanBid = true;

			std::cout << "\n" << players[i].name
				<< ", your cash: $" << players[i].cash << "\n";

			std::cout << "Current highest bid: $" << highestBid << "\n";
			std::cout << "Enter your bid (0 to pass): ";

			int bid = getInt();

			if (bid == 0)
			{
				passed[i] = true;
			}
			else if (bid > highestBid && bid <= players[i].cash)
			{
				highestBid = bid;
				highestBidder = i;

				std::cout << "New highest bid: $" << highestBid << "\n";
			}
			else
			{
				std::cout << "Invalid bid. You have passed.\n";
				passed[i] = true;
			}
		}

		if (!someoneCanBid)
		{
			break;
		}
	}

	if (highestBidder == -1)
	{
		std::cout << "\nNo player bid for this property.\n";
		std::cout << "The Bank retains ownership.\n";
	}
	else
	{
		players[highestBidder].cash -= highestBid;
		players[0].cash += highestBid;

		place.owner = players[highestBidder];

		std::cout << "\n" << players[highestBidder].name
			<< " won the auction!\n";

		std::cout << "Winning bid: $" << highestBid << "\n";
	}
}
void mortgageProperty(Player& player, Place board[], int playerIndex)
{
	int boardPos;

	showProperties(player, board);
	std::cout << "\nEnter board position to mortgage (1-40, 0 to cancel): ";
	boardPos = getInt();

	if (boardPos == 0) return;
	if (boardPos < 1 || boardPos > 40)
	{
		std::cout << "Invalid board position.\n";
		return;
	}

	boardPos--;

	Place& property = board[boardPos];

	if (!isPurchasable(property) ||
		property.owner.id != player.id)
	{
		std::cout << "You do not own this property.\n";
		return;
	}

	if (property.mortgaged)
	{
		std::cout << "This property is already mortgaged.\n";
		return;
	}

	if (property.type == eType::property)
	{
		for (int i = 0; i < 40; i++)
		{
			if (board[i].type == eType::property &&
				board[i].color == property.color &&
				(board[i].houses > 0 || board[i].hotel))
			{
				std::cout << "You must sell all buildings in this "
					<< "color group before mortgaging.\n";
				return;
			}
		}
	}

	int mortgageValue = property.price / 2;

	property.mortgaged = true;

	player.cash += mortgageValue;
	players[0].cash -= mortgageValue;

	std::cout << property.title << " has been mortgaged.\n";
	std::cout << "You received $" << mortgageValue << ".\n";
}
void unmortgageProperty(Player& player, Place board[], int playerIndex)
{
	int boardPos;

	showProperties(player, board);
	std::cout << "\nEnter board position to unmortgage (1-40, 0 to cancel): ";
	boardPos = getInt();

	if (boardPos == 0) return;
	if (boardPos < 1 || boardPos > 40)
	{
		std::cout << "Invalid board position.\n";
		return;
	}

	boardPos--;

	Place& property = board[boardPos];

	if (!isPurchasable(property) ||
		property.owner.id != player.id)
	{
		std::cout << "You do not own this property.\n";
		return;
	}

	if (!property.mortgaged)
	{
		std::cout << "This property is not mortgaged.\n";
		return;
	}

	int mortgageValue = property.price / 2;

	int payment = (mortgageValue * 11 + 9) / 10;

	if (player.cash < payment)
	{
		std::cout << "You do not have enough money to unmortgage it.\n";
		return;
	}

	player.cash -= payment;
	players[0].cash += payment;

	property.mortgaged = false;

	std::cout << property.title << " is now unmortgaged.\n";
	std::cout << "You paid $" << payment << ".\n";
}
void tradeProperties(Player& player, std::vector<Player>& players, Place board[], int playerIndex)
{
	int otherID;

	std::cout << "\n========== PROPERTY TRADE ==========\n";

	std::cout << "Enter the ID of the player you want to trade with (1-" << n << ", 0 to cancel): ";
	otherID = getInt();

	if (otherID == 0) return;
	if (otherID < 1 || otherID > n || otherID == playerIndex || players[otherID].bankrupt)
	{
		std::cout << "Invalid player selection.\n";
		return;
	}

	Player& otherPlayer = players[otherID];

	std::cout << "\nTrading with " << otherPlayer.name << "\n";

	std::cout << "Your cash: $" << player.cash << "\n";
	std::cout << "Other player's cash: $" << otherPlayer.cash << "\n";

	showProperties(player, board);
	showProperties(otherPlayer, board);

	int myPos, otherPos;

	std::cout << "\nEnter your property board position (1-40). "
		<< "Enter 0 if you are not offering a property: ";
	myPos = getInt();

	std::cout << "Enter the other player's property board position (1-40). "
		<< "Enter 0 if you are not requesting a property: ";
	otherPos = getInt();

	Place* myProperty = nullptr;
	Place* otherProperty = nullptr;

	if (myPos != 0)
	{
		if (myPos < 1 || myPos > 40)
		{
			std::cout << "Invalid board position.\n";
			return;
		}

		myProperty = &board[myPos - 1];

		if (!isPurchasable(*myProperty) ||
			myProperty->owner.id != player.id)
		{
			std::cout << "You do not own that property.\n";
			return;
		}

		if (myProperty->mortgaged ||
			myProperty->houses > 0 ||
			myProperty->hotel)
		{
			std::cout << "You cannot trade a mortgaged property "
				<< "or a property with buildings.\n";
			return;
		}
	}

	if (otherPos != 0)
	{
		if (otherPos < 1 || otherPos > 40)
		{
			std::cout << "Invalid board position.\n";
			return;
		}

		otherProperty = &board[otherPos - 1];

		if (!isPurchasable(*otherProperty) ||
			otherProperty->owner.id != otherPlayer.id)
		{
			std::cout << "The other player does not own that property.\n";
			return;
		}

		if (otherProperty->mortgaged ||
			otherProperty->houses > 0 ||
			otherProperty->hotel)
		{
			std::cout << "You cannot trade a mortgaged property "
				<< "or a property with buildings.\n";
			return;
		}
	}

	if (myProperty == nullptr && otherProperty == nullptr)
	{
		std::cout << "You must include at least one property in the trade.\n";
		return;
	}

	int cashFromMe, cashFromOther;

	std::cout << "\nEnter the amount of cash you will give: $";
	cashFromMe = getInt();

	std::cout << "Enter the amount of cash the other player will give: $";
	cashFromOther = getInt();

	if (cashFromMe < 0 || cashFromOther < 0)
	{
		std::cout << "Invalid cash amount.\n";
		return;
	}

	if (player.cash < cashFromMe ||
		otherPlayer.cash < cashFromOther)
	{
		std::cout << "One of the players does not have enough cash.\n";
		return;
	}

	if (!getYesNo("\n" + player.name + ", confirm this trade?"))
	{
		std::cout << "Trade cancelled.\n";
		return;
	}

	if (!getYesNo(otherPlayer.name + ", do you accept this trade?"))
	{
		std::cout << "Trade declined.\n";
		return;
	}

	player.cash -= cashFromMe;
	otherPlayer.cash += cashFromMe;

	otherPlayer.cash -= cashFromOther;
	player.cash += cashFromOther;

	if (myProperty != nullptr)
	{
		myProperty->owner = otherPlayer;
	}

	if (otherProperty != nullptr)
	{
		otherProperty->owner = player;
	}

	std::cout << "\nTrade completed successfully!\n";
	std::cout << "Your remaining cash: $" << player.cash << "\n";
	std::cout << "Other player's remaining cash: $"
		<< otherPlayer.cash << "\n";
}

// =====================================================================
//                         HOUSES AND HOTELS
// =====================================================================
int houseCost(const std::string& color) //price of one house (a hotel costs the same)
{
	if (color == "Brown" || color == "Light Blue") return 50;
	if (color == "Pink" || color == "Orange") return 100;
	if (color == "Red" || color == "Yellow") return 150;
	return 200; //Green and Dark Blue
}
int buildingLevel(const Place& place) //0..4 houses, 5 = hotel
{
	return place.hotel ? 5 : place.houses;
}
int groupMinLevel(Place board[], const std::string& color)
{
	int lowest = 5;
	for (int i = 0; i < 40; i++)
		if (board[i].type == eType::property && board[i].color == color)
			lowest = std::min(lowest, buildingLevel(board[i]));
	return lowest;
}
int groupMaxLevel(Place board[], const std::string& color)
{
	int highest = 0;
	for (int i = 0; i < 40; i++)
		if (board[i].type == eType::property && board[i].color == color)
			highest = std::max(highest, buildingLevel(board[i]));
	return highest;
}
bool groupHasMortgage(Place board[], const std::string& color)
{
	for (int i = 0; i < 40; i++)
		if (board[i].type == eType::property && board[i].color == color && board[i].mortgaged)
			return true;
	return false;
}
void buildOnProperty(Player& player, Place board[])
{
	showProperties(player, board);
	std::cout << "\nEnter board position to build on (1-40, 0 to cancel): ";
	int boardPos = getInt();
	if (boardPos == 0) return;
	if (boardPos < 1 || boardPos > 40)
	{
		std::cout << "Invalid board position.\n";
		return;
	}
	Place& p = board[boardPos - 1];

	if (p.type != eType::property || p.owner.id != player.id)
	{
		std::cout << "You can only build on streets that you own.\n";
		return;
	}
	if (!ownsFullColorGroup(board, player.id, p.color))
	{
		std::cout << "You must own the whole " << p.color << " color group.\n";
		return;
	}
	if (groupHasMortgage(board, p.color))
	{
		std::cout << "A property in this color group is mortgaged.\n";
		return;
	}
	if (buildingLevel(p) >= 5)
	{
		std::cout << "This street already has a hotel.\n";
		return;
	}
	if (buildingLevel(p) > groupMinLevel(board, p.color))
	{
		std::cout << "You must build evenly. Build on the other streets of this group first.\n";
		return;
	}
	int cost = houseCost(p.color);
	if (player.cash < cost)
	{
		std::cout << "You need $" << cost << " to build here.\n";
		return;
	}

	player.cash -= cost;
	players[0].cash += cost;
	if (p.houses < 4)
	{
		p.houses++;
		std::cout << "You built house number " << p.houses << " on " << p.title << " for $" << cost << ".\n";
	}
	else
	{
		p.houses = 0;
		p.hotel = true;
		std::cout << "You built a HOTEL on " << p.title << " for $" << cost << ".\n";
	}
}
void sellBuilding(Player& player, Place board[])
{
	showProperties(player, board);
	std::cout << "\nEnter board position to sell a house/hotel from (1-40, 0 to cancel): ";
	int boardPos = getInt();
	if (boardPos == 0) return;
	if (boardPos < 1 || boardPos > 40)
	{
		std::cout << "Invalid board position.\n";
		return;
	}
	Place& p = board[boardPos - 1];

	if (p.type != eType::property || p.owner.id != player.id)
	{
		std::cout << "You do not own that street.\n";
		return;
	}
	if (buildingLevel(p) == 0)
	{
		std::cout << "There are no buildings on this street.\n";
		return;
	}
	if (buildingLevel(p) < groupMaxLevel(board, p.color))
	{
		std::cout << "You must sell evenly. Sell from the most developed street first.\n";
		return;
	}
	int refund = houseCost(p.color) / 2;
	if (p.hotel)
	{
		p.hotel = false;
		p.houses = 4;
	}
	else
	{
		p.houses--;
	}
	player.cash += refund;
	players[0].cash -= refund;
	std::cout << "Building sold. You received $" << refund << ".\n";
}

// =====================================================================
//                     CHANCE AND COMMUNITY CHEST
// =====================================================================
void drawChanceCard(Player& player, Place board[], std::vector<Player>& allPlayers)
{
	std::cout << "\n--- CHANCE CARD ---\n";
	bool moved = false;
	switch (std::rand() % 12)
	{
	case 0:
		std::cout << "Advance to GO and collect $200.\n";
		movePlayerTo(player, 0);
		break;
	case 1:
		std::cout << "Advance to Illinois Avenue.\n";
		movePlayerTo(player, 24);
		moved = true;
		break;
	case 2:
		std::cout << "Advance to St. Charles Place.\n";
		movePlayerTo(player, 11);
		moved = true;
		break;
	case 3:
		std::cout << "Advance to the nearest railroad.\n";
		movePlayerTo(player, nearestSquare(board, player.pos, eType::railroad));
		moved = true;
		break;
	case 4:
		std::cout << "Advance to the nearest utility.\n";
		movePlayerTo(player, nearestSquare(board, player.pos, eType::utility));
		moved = true;
		break;
	case 5:
		std::cout << "The bank pays you a dividend.\n";
		collectFromBank(player, 50);
		break;
	case 6:
		std::cout << "Go back 3 spaces.\n";
		player.pos = (player.pos + 37) % 40;
		moved = true;
		break;
	case 7:
		std::cout << "Go directly to jail. Do not pass GO.\n";
		sendToJail(player);
		break;
	case 8:
		std::cout << "Pay a poor tax of $15.\n";
		payBank(player, 15);
		break;
	case 9:
		std::cout << "Get Out of Jail Free! Keep this card until you need it.\n";
		player.jailFreeCards++;
		break;
	case 10:
		std::cout << "Your building loan matures.\n";
		collectFromBank(player, 150);
		break;
	default:
		std::cout << "You are elected chairman. Pay each player $50.\n";
		for (int i = 1; i <= n; i++)
			if (i != player.id && !allPlayers[i].bankrupt)
				payPlayer(player, i, 50);
		break;
	}
	if (moved && !player.inJail)
	{
		landOnSquare(player, board, allPlayers, player.id);
	}
}
void drawCommunityChestCard(Player& player, Place board[], std::vector<Player>& allPlayers)
{
	std::cout << "\n--- COMMUNITY CHEST CARD ---\n";
	switch (std::rand() % 13)
	{
	case 0:
		std::cout << "Advance to GO and collect $200.\n";
		movePlayerTo(player, 0);
		break;
	case 1:
		std::cout << "Bank error in your favor.\n";
		collectFromBank(player, 200);
		break;
	case 2:
		std::cout << "Doctor's fee.\n";
		payBank(player, 50);
		break;
	case 3:
		std::cout << "You sell some stock.\n";
		collectFromBank(player, 50);
		break;
	case 4:
		std::cout << "Get Out of Jail Free! Keep this card until you need it.\n";
		player.jailFreeCards++;
		break;
	case 5:
		std::cout << "Go directly to jail. Do not pass GO.\n";
		sendToJail(player);
		break;
	case 6:
		std::cout << "Holiday fund matures.\n";
		collectFromBank(player, 100);
		break;
	case 7:
		std::cout << "Income tax refund.\n";
		collectFromBank(player, 20);
		break;
	case 8:
		std::cout << "It is your birthday. Every player gives you $10.\n";
		for (int i = 1; i <= n; i++)
			if (i != player.id && !allPlayers[i].bankrupt)
				payPlayer(allPlayers[i], player.id, 10);
		break;
	case 9:
		std::cout << "Hospital fees.\n";
		payBank(player, 100);
		break;
	case 10:
		std::cout << "School fees.\n";
		payBank(player, 50);
		break;
	case 11:
		std::cout << "You inherit money.\n";
		collectFromBank(player, 100);
		break;
	default:
	{
		int total = 0;
		for (int i = 0; i < 40; i++)
		{
			if (board[i].type == eType::property && board[i].owner.id == player.id)
			{
				if (board[i].hotel) total += 100;
				else total += board[i].houses * 25;
			}
		}
		std::cout << "Street repairs: $25 per house, $100 per hotel. You owe $" << total << ".\n";
		if (total > 0) payBank(player, total);
		break;
	}
	}
}

// =====================================================================
//                            BANKRUPTCY
// =====================================================================
int countActivePlayers(std::vector<Player>& players)
{
	int count = 0;
	for (int i = 1; i <= n; i++)
		if (!players[i].bankrupt) count++;
	return count;
}
void settleDebt(Player& player, Place board[], std::vector<Player>& players)
{
	while (player.debt > 0 && !player.bankrupt)
	{
		int pay = std::min(player.cash, player.debt); //first use any cash
		if (pay > 0)
		{
			player.cash -= pay;
			player.debt -= pay;
			int creditor = (player.creditorID > 0) ? player.creditorID : 0;
			players[creditor].cash += pay;
			std::cout << player.name << " pays $" << pay << " of the debt to " << players[creditor].name << ".\n";
		}
		if (player.debt == 0)
		{
			player.creditorID = -1;
			break;
		}

		std::cout << "\n" << player.name << " still owes $" << player.debt << " and has $" << player.cash << ".\n";
		std::cout << "1. Mortgage a property\n2. Sell a house/hotel\n3. Declare bankruptcy\nChoice: ";
		int choice = getIntInRange(1, 3);
		if (choice == 1) mortgageProperty(player, board, player.id);
		else if (choice == 2) sellBuilding(player, board);
		else declareBankruptcy(player, board, players);
	}
}
void declareBankruptcy(Player& player, Place board[], std::vector<Player>& players)
{
	int creditor = (player.creditorID > 0) ? player.creditorID : 0;
	std::cout << "\n" << player.name << " is BANKRUPT!\n";
	for (int i = 0; i < 40; i++)
	{
		if (isPurchasable(board[i]) && board[i].owner.id == player.id)
		{
			board[i].houses = 0;
			board[i].hotel = false;
			board[i].owner = players[creditor];
			if (creditor == 0) board[i].mortgaged = false; //the bank sells them again later
		}
	}
	players[creditor].jailFreeCards += player.jailFreeCards;
	player.jailFreeCards = 0;
	player.cash = 0;
	player.debt = 0;
	player.creditorID = -1;
	player.inJail = false;
	player.bankrupt = true;
	std::cout << "All properties go to " << players[creditor].name << ".\n";
}

// =====================================================================
//                       PROPERTY MANAGEMENT MENU
// =====================================================================
void propertyManagementMenu(Player& player, std::vector<Player>& players, Place board[], int playerIndex)
{
	int choice;

	do
	{
		std::cout << "\n========== PROPERTY MANAGEMENT (" << player.name
			<< ", cash $" << player.cash << ") ==========\n";

		std::cout << "1. Mortgage a property\n";
		std::cout << "2. Unmortgage a property\n";
		std::cout << "3. Trade properties\n";
		std::cout << "4. Build a house/hotel\n";
		std::cout << "5. Sell a house/hotel\n";
		std::cout << "6. Show my properties\n";
		std::cout << "7. Show all players\n";
		std::cout << "8. Show the board\n";
		std::cout << "9. Quit game\n";
		std::cout << "0. End turn\n";

		std::cout << "Enter your choice: ";
		choice = getInt();

		switch (choice)
		{
		case 1:
			mortgageProperty(player, board, playerIndex);
			break;

		case 2:
			unmortgageProperty(player, board, playerIndex);
			break;

		case 3:
			tradeProperties(player, players, board, playerIndex);
			break;

		case 4:
			buildOnProperty(player, board);
			break;

		case 5:
			sellBuilding(player, board);
			break;

		case 6:
			showProperties(player, board);
			break;

		case 7:
			showStatus(players, board);
			break;

		case 8:
			showBoard(players, board);
			break;

		case 9:
			if (getYesNo("Really quit the game?"))
			{
				gameOver = true;
				choice = 0;
			}
			break;

		case 0:
			std::cout << "Turn ended.\n";
			break;

		default:
			std::cout << "Invalid choice. Try again.\n";
		}

	} while (choice != 0);
}
