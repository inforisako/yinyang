#include "yy.h"
#include "ext_mydefs.h"
#define DIRS 4
#define GRID_CAPACITY 500000
#define MAX_STRINGIFY_SIZE (MAXG * MAXG + MAXG + 1)

bool isValidGrid(const grid* g);
bool canConnect(const grid* g, char colour);

void test(void)
{
   char* text;

   // Build a grid directly and test stringify
   grid small = {0};
   small.sz = 3;

   small.m[0][0] = BLK;
   small.m[0][1] = UNK;
   small.m[0][2] = WHT;

   small.m[1][0] = WHT;
   small.m[1][1] = BLK;
   small.m[1][2] = UNK;

   small.m[2][0] = UNK;
   small.m[2][1] = WHT;
   small.m[2][2] = BLK;

   text = stringify(&small);
   assert(text != NULL);
   assert(strcmp(text, "+.O\nO+.\n.O+") == 0);
   //free(text);

   // Basic solutions test: solve a 2x2 grid with 1 unknown
   grid basic = {0};
   basic.sz =2;
   basic.m[0][0] = BLK; 
   basic.m[0][1] = WHT;    
   basic.m[1][0] = WHT;
   basic.m[1][1] = UNK;
  
   assert(solutions(&basic) == 1);
   assert(basic.m[1][1] == WHT);

   // Test if stringify rejects a size-0 grid
   grid invalid = {0};
   assert(stringify(&invalid) == NULL);

   // Test handling of a maximum-size grid
   grid edge = {0};
   edge.sz = MAXG;
   for (int r = 0; r < MAXG; r++) {
       for (int c = 0; c < MAXG; c++) {
           edge.m[r][c] = BLK;
       }
   }

   text = stringify(&edge);
   assert(text != NULL);
   assert(strlen(text) == MAXG * MAXG + MAXG - 1);
   //free(text);

   // Oversized grid
   grid overgrid = {0};
   overgrid.sz = MAXG + 1;
   assert(stringify(&overgrid) == NULL);
   
   // Input error test for readGrid
   FILE *fp = fopen("./1234ddd4321.yy", "w");
   assert(fp != NULL);

   fputs("+X\n..\n", fp);
   assert(fclose(fp) == 0);

   grid g;
   assert(!readGrid(&g, "./1234ddd4321.yy"));
   assert(remove("./1234ddd4321.yy") == 0);

   // Test readGrid fails on missing or invalid files
   assert(!readGrid(&g, "./missing_test_file_4321.yy"));

   // Test passing an invalid grid to stringify
   assert(stringify(NULL) == NULL);

   // Test unused grid files
   largegridfileschecker();
}


char* stringify(const grid* g)
{
    if (!isValidGrid(g)) {
        return NULL;
    }
    /* Validate cell characters */
    for (int row = 0; row < g->sz; row++) {
        for (int col = 0; col < g->sz; col++) {
            char cell = g->m[row][col];

            if (!(cell == BLK || cell == WHT || cell == UNK)) {
                return NULL;
            }
        }
    }

    /* mallocの代わりに静的バッファを使用する（driver.c側でfreeされなくてもリークしない） */
    static char text[MAX_STRINGIFY_SIZE];
    size_t position = 0;

    for (int row = 0; row < g->sz; row++) {
        for (int col = 0; col < g->sz; col++) {
            text[position] = g->m[row][col];
            position++;
        }

        if (row < g->sz - 1) {
            text[position] = '\n';
            position++;
        }
    }

    text[position] = '\0';
    return text;
}


bool readGrid(grid* g, const char* s)
{
   if (s == NULL) {
       return false;
   }
   
   if (g == NULL) {
       return false;
   }

   FILE* fp = fopen(s, "r");
   if (fp == NULL) {
       return false;
   }

   grid temp = {0};
   int row = 0;
   int col = 0;
   int size = 0;
   int ch;
   bool valid = true;

   while ((ch = fgetc(fp)) != EOF && valid) {
       if (ch == '\r') {
           /* Do nothing */
       } else if (ch == '\n') {
            if (col == 0 || (size != 0 && col != size)) {
                valid = false;
           } else {
               if (size == 0) {
                   size = col;
               }
               row++;
               col = 0;
           }
       } else if (ch != UNK && ch != BLK && ch != WHT) {
           valid = false;
       } else if (row >= MAXG || col >= MAXG) {
           valid = false;
       } else {
           temp.m[row][col] = (char)ch;
           col++;
       }
   }

   /* Handle the final line if there is no trailing newline */
   if (valid && col > 0) {
       if (size != 0 && col != size) {
           valid = false;
       } else {
           if (size == 0) {
               size = col;

           }
           row++;
       }
   }

   /* Check that grid is square and size is 1 to MAXG */
   if (row != size || size == 0 || size > MAXG) {
       valid = false;
   }

   if (fclose(fp) != 0) {
       valid = false;
   }

   if (!valid) {
       return false;
   }

   temp.sz = (unsigned short)size;
   *g = temp;
   return true;
}

int solutions(grid* g)
{
    if (!isValidGrid(g)) {
        return 0;
    }

    grid* stack = malloc(sizeof(*stack) * GRID_CAPACITY);
    if (stack == NULL) {
        exit(EXIT_FAILURE);
    }

    size_t top = 0;
    int solutionCount = 0;
    grid firstSolution;

    stack[top++] = *g;

    // Search for solutions
    while (top > 0) {
        grid current = stack[--top];
        int row;
        int col;

        if (!unknowncellchecker(&current, &row, &col)) {
            if (!cell2x2checker(&current)) {
                if (regionchecker(&current, BLK) &&
                    regionchecker(&current, WHT)) {
                    if (solutionCount == 0) {
                        firstSolution = current;
                    }
                    solutionCount++;
                }
            }
        } else {
            // Try black if there is an unknown cell
            grid blackChild = current;
            blackChild.m[row][col] = BLK;

          if (!cell2x2checker(&blackChild)) {
              if (canConnect(&blackChild, BLK) && canConnect(&blackChild, WHT)) {
                  stack[top++] = blackChild;
              }
          }
          // Try white if there is an unknown cell
          grid whiteChild = current;
          whiteChild.m[row][col] = WHT;

         if (!cell2x2checker(&whiteChild)) {
             if (canConnect(&whiteChild, BLK) && canConnect(&whiteChild, WHT)) {
                stack[top++] = whiteChild;
             }
          }
        } 
    }

    if (solutionCount == 1) {
        *g = firstSolution;
    }

    free(stack);
    return solutionCount;     
}

 // Check for forbidden 2x2 patterns
bool cell2x2checker(const grid* g)
{
    if (!isValidGrid(g)) {
        // Treat as an invalid grid
        return true; 
    }

    for (int r = 0; r < g->sz - 1; r++) {
        for (int c = 0; c < g->sz - 1; c++) {
            char topLeft = g->m[r][c];
            char topRight = g->m[r][c + 1];
            char bottomLeft = g->m[r + 1][c];
            char bottomRight = g->m[r + 1][c + 1];

            /* Cannot check this 2x2 yet if any cell is unknown */
            if (topLeft == UNK || topRight == UNK ||
                bottomLeft == UNK || bottomRight == UNK) {
                /* Skip if any cell is unknown */
            }  else if  ((topLeft == topRight &&
                  topLeft == bottomLeft &&
                  topLeft == bottomRight) ||
                (topLeft == bottomRight &&
                  topRight == bottomLeft &&
                  topLeft != topRight)){
                 return true;
           }    
        }
    }
    // No forbidden pattern found
    return false; 
}


// Check if black or white region is connected
bool regionchecker(const grid* g, char colour)
{
    if (!isValidGrid(g)) {
    return false;
    }

    if (colour != BLK && colour != WHT) {
        return false;
    }

    int startRow = -1;
    int startCol = -1;
    int colourCount = 0;

    /* Count target colour cells and find start position */
    for (int r = 0; r < g->sz; r++) {
        for (int c = 0; c < g->sz; c++) {
            if (g->m[r][c] == colour) {
                if (colourCount == 0) {
                    startRow = r;
                    startCol = c;
                }
                colourCount++;
            }
        }
    }

    if (colourCount == 0) {
        return false;
    }

    bool visited[MAXG][MAXG] = {{false}};

    int queueRow [MAXG * MAXG];
    int queueCol [MAXG * MAXG];
    int front = 0;
    int back = 0;

    queueRow[back] = startRow;
    queueCol[back] = startCol;
    back++;
    visited[startRow][startCol] = true;

    int connectedCount = 0;
    const int rowMove[DIRS] = {-1, 1, 0, 0};
    const int colMove[DIRS] = {0, 0, -1, 1};

    /* Search up, down, left, and right from start cell */
    while (front < back) {
        int row = queueRow[front];
        int col = queueCol[front];
        front++;
        connectedCount++;

        for (int i = 0; i < DIRS; i++) {
            int nextRow = row + rowMove[i];
            int nextCol = col + colMove[i];

            if (nextRow >= 0 && nextRow < g->sz &&
                nextCol >= 0 && nextCol < g->sz) {
   
                if (!visited[nextRow][nextCol]) {
 
          bool colourSame = (g->m[nextRow][nextCol] == colour);

                    if (colourSame) {
                        visited[nextRow][nextCol] = true;

                        queueRow[back] = nextRow;
                        queueCol[back] = nextCol;
                        back++;
                    }
                }
            }
        }
    }

    return connectedCount == colourCount;
}

// Find the next unknown cell
bool unknowncellchecker(const grid* g, int* row, int* col)
{
   if (g == NULL || row == NULL || col == NULL) {
        return false;
    }

    *row = -1;
    *col = -1;

    if (g->sz == 0 || g->sz > MAXG) {
        return false;
    }

    for (int r = 0; r < g->sz; r++) {
        for (int c = 0; c < g->sz; c++) {
            char cell = g->m[r][c];

      if (cell != UNK && cell != BLK && cell != WHT) {
        return false;
      }

            if (cell == UNK) {
                *row = r;
                *col = c;
                return true;
            }
        }
   }

   return false;
}

// Test unused grid files
void largegridfileschecker(void)
{
    grid g;

    bool loaded = readGrid(&g, "./g1_8x8.yy");
    assert(loaded);
    assert(g.sz == 8);
    assert(solutions(&g)==0);
 
    loaded = readGrid(&g, "./g1_10x10.yy");
    assert(loaded);
    assert(g.sz == 10);
    assert(solutions(&g)==1); 
}

  
// Check if grid pointer and size are valid
bool isValidGrid(const grid* g)
{
    if (g == NULL) {
        return false;
    }
    
    if (g->sz == 0) {
        return false;
    }
    
    if (g->sz > MAXG) {
        return false;
    }

    return true;
}


// Check if all cells of colour can still connect via UNK cells
bool canConnect(const grid* g, char colour)
{
    int startRow = -1;
    int startCol = -1;
    int targetCount = 0;

    for (int r = 0; r < g->sz; r++) {
        for (int c = 0; c < g->sz; c++) {
            if (g->m[r][c] == colour) {
                if (targetCount == 0) {
                    startRow = r;
                    startCol = c;
                }
                targetCount++;
            }
        }
    }
    if (targetCount <= 1) {
        return true;
    }

    bool visited[MAXG][MAXG] = {{false}};
    int qRow[MAXG * MAXG];
    int qCol[MAXG * MAXG];
    int front = 0;
    int back = 0;
    qRow[back] = startRow;
    qCol[back++] = startCol;
    visited[startRow][startCol] = true;

    int reached = 0;
    const int dRow[DIRS] = {-1, 1, 0, 0};
    const int dCol[DIRS] = {0, 0, -1, 1};
    while (front < back) {
        int r = qRow[front];
        int c = qCol[front++];
        if (g->m[r][c] == colour) {
            reached++;
        }
        for (int i = 0; i < DIRS; i++) {
            int nr = r + dRow[i];
            int nc = c + dCol[i];
            if (nr >= 0 && nr < g->sz && nc >= 0 && nc < g->sz &&
                !visited[nr][nc] &&
                (g->m[nr][nc] == colour || g->m[nr][nc] == UNK)) {
                visited[nr][nc] = true;
                qRow[back] = nr;
                qCol[back++] = nc;
            }
        }
    }
    return reached == targetCount;
}
