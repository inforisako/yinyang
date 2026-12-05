
//Check for forbidden 2x2 patterns
bool cell2x2checker(const grid* g);

//Check if black or white region is connected
bool regionchecker(const grid* g, char colour);

//Find the next unknown cell
bool unknowncellchecker(const grid* g, int* row, int* col);

//Test unused grid files
void largegridfileschecker(void);

//Downsize
bool isValidGrid(const grid* g);

// Check if remaining cells of a given colour can still connect
bool canConnect(const grid* g, char colour);
