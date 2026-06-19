#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#define LIBRARY_SIZE 20888 // number of books in the Excel (therefore also the number of books to read out)
#define RENTALS_SIZE 20 // decided for a maximum of 20 books that can be rented
#define LEN_ISBN 14
#define MAXRESULTS 20
#define BOOKFILE "books.csv" // current file location; !!! please remember change if necessary
#define RENTALFILE "Rentals.txt" // file to save the rentals in

// Structure for each book to keep the book bundle simple and the isbn and the title of each book together
struct Book {
  char isbn[LEN_ISBN];
  char title[256];
};

// Structure for renting the books; Within it a pointer to the book rented (keeping the book's data in the original book structure) and the exact time of the rental (time in seconds since the unix epoch January 1, 1970)
struct Rental {
  struct Book* pRentedBooks;
  time_t rentDate; // C data type for time
};

// creating an array of struct Book and Rental pointer with a counter for each in order to access both later
struct Book* pBooks[LIBRARY_SIZE];
int bookCounter = 0;

struct Rental* pRentals[RENTALS_SIZE]; 
int rentalCounter = 0;


// inicialise program; load book and rental files
void init();

// functions to search for books by isbn and title; parameters to limit the amount of results and define where to save them
void nachTitelSuchen(char* isbn, char results[][LEN_ISBN], int maxResults);
void nachIsbnSuchen(char* title, char results[][LEN_ISBN], int maxResults);

// add books with rent date to Rental structure array
int buchAusleihen(char* isbn);

// display rental information
int kontoAnzeigen();

// return Books; remove them from Rental struct array
int buchZurueckgeben(char* isbn);

void interface(); // general interface to access all user commands from the console
void importRentals(); // import rented books structures and implement them
void printBook(int i); // print book i out of pBooks
char* toLowCase(char str[]); // function to turn any big letter in a string into a small one
void endProgram(); // free allocated memory from head and save rentals into external .txt file

int main(){
  interface(); // general run (if this runs, anything below wont)

  // test.c run
  init();

  char results[MAXRESULTS][LEN_ISBN];
  kontoAnzeigen();
  nachTitelSuchen("Science", results, MAXRESULTS);
  buchAusleihen(results[0]);
  buchAusleihen(results[1]);
  kontoAnzeigen();
  buchZurueckgeben(results[0]);
  kontoAnzeigen();

  endProgram();

  return 0;
}

void init(){
  // opening file and checking for errors
  FILE* file = fopen(BOOKFILE, "r");
  if (file == NULL){
    perror("Error opening file"); // perror prints error and message given as parameter
    return;
  }

  char line[512]; // longest entry in Excel is around 400 characters long (i hope)

  fgets(line, sizeof(line), file); // skipping the first line by saving it into line without using it

  // while there is a next line in the file, we create a new strict and add it to the corresponding struct array
  while (fgets(line, sizeof(line), file)) {
    struct Book* pBook = (struct Book*)malloc(sizeof(struct Book));
    if (pBook == NULL) {
      perror("Error allocating memory");
      return;
    }

    char* pCell = strtok(line, "\""); // '"' as first delimiters -> "isbn","title" -> returns isbn perfectly
    if (pCell == NULL) continue;
    strcpy(pBook->isbn, pCell);

    // in order to catch the full title including quoting marks following algorithm
    // Safe cell in title -> check next cell for ',' -> if yes end / if no -> append '"' to title -> go back to "safe cell in title"
    strtok(NULL, "\""); // skip the ',' inbetween
    char* fullTitle = strtok(NULL, "\""); // save first part of title 
    if (fullTitle == NULL) continue;

    // if full title has quoting marks go through explained algorithm
    while (1){
      pCell = strtok(NULL, "\"");
      if (pCell == NULL) continue;
      if (strcmp(pCell, ",") == 0) break;
      strcat(fullTitle, "\"");
      strcat(fullTitle, pCell);
    }
    strcpy(pBook->title, fullTitle);

    pBooks[bookCounter++] = pBook;
  }
  fclose(file);
  importRentals();
}

void nachTitelSuchen(char* searchTitle, char results[][LEN_ISBN], int maxResults) {
  int startMax = maxResults;
  char lowSearchTitle[256];
  strcpy(lowSearchTitle, toLowCase(searchTitle));
  
  // going through entire book array, print fitting results and add it to results array 
  for (int i = 0; i < bookCounter; i++) {
    if (strstr(toLowCase(pBooks[i]->title), lowSearchTitle) != NULL){ //strstr() returns NULL if second parameter array isn't found within the first
      printBook(i);
      printf("Row %d in Excel.\n\n", i + 2);
      strcpy(results[startMax - maxResults ], pBooks[i]->isbn);
      maxResults--;
    }
    if (maxResults == 0) return;
  }
  if (startMax == maxResults) printf("No results found.\n\n");
}

void nachIsbnSuchen(char* searchIsbn, char results[][LEN_ISBN], int maxResults){
  int startMax = maxResults; // if unchanged, no books were found

  // going through entire book array, print fitting results and add it to results array 
  for (int i = 0; i < bookCounter; i++){
    if (strcmp(pBooks[i]->isbn, searchIsbn) == 0){
      printBook(i);
      //printf("Row %d in Excel.\n\n", i + 2);
      strcpy(results[startMax-maxResults], pBooks[i]->isbn);
      maxResults--;
    }
    if (maxResults == 0) return;
  }
  if (startMax == maxResults) printf("No results found.\n\n");
}

int buchAusleihen(char* rentIsbn){
  if (rentalCounter == RENTALS_SIZE){
    printf("Maximum amount of rented books reached.\n\n");
    return 0;
  }
  // saving pointer to book to rent and date of rental allocated heap memory; adding the pointer to this saved structure to Rental struct array
  struct Rental* pRental = (struct Rental*)malloc(sizeof(struct Rental));
  if (pRental == NULL) {
    perror("Error allocating memory");
    return 0;
  }
  pRentals[rentalCounter] = pRental;
  pRentals[rentalCounter]->rentDate = time(NULL); // time(NULL) returns a long int with the value of time in seconds since the Unix epoch (January 1, 1970, 00:00:00 UTC).
  for (int i = 0; i < bookCounter; i++){
    if (strcmp(pBooks[i]->isbn, rentIsbn) == 0){
      pRentals[rentalCounter++]->pRentedBooks = pBooks[i];
      printf("Booktitle \"%s\" rented.\n\n", pBooks[i]->title);
      return 1;
    }
  }
  printf("Booktitle couldn't be added to rental account.\n\n");
  free(pRental); // Free the allocated memory if the book is not found
  return 0;
}

int kontoAnzeigen(){
  if (rentalCounter == 0) {
    printf("No rented books.\n\n");
    return 0;
  }
  printf("Rental Account:\n\n");
  for (int i = 0; i < rentalCounter; i++){
    printf("Booktitle: %s\n", pRentals[i]->pRentedBooks->title);
    printf("ISBN: %s\n", pRentals[i]->pRentedBooks->isbn);

    int timeLeft = 28-(time(NULL)-pRentals[i]->rentDate)/(60*60*24); // calculating remaining loan time by subtracting the date time with the maximum 28 days loan time 
    if (timeLeft > 0) printf("Remaining loan period: %d days\n\n", timeLeft);
    else if (timeLeft <= 0) printf("Book return is open since %d days.\n\n", -timeLeft); // if maximum loan time is over (timeLeft turned negative) print hint 
  }
  return 1;
}

int buchZurueckgeben(char* returnIsbn){
  // go through all rentals and replace the according rental struct in the rental struct array by the latest struct
  for (int i = 0; i < rentalCounter; i++){
    if (strcmp(pRentals[i]->pRentedBooks->isbn, returnIsbn) == 0){
      rentalCounter--; // counts the amount of structs; if used to access a specific struct it must be decreased by one due to the position in the array; since one struct is going to be removed, decreasing it here saves the operation when addressing the structures
      pRentals[i]->pRentedBooks = pRentals[rentalCounter]->pRentedBooks; // replace struct to remove by latest struct
      printf("Booktitle \"%s\" returned.\n\n", pRentals[i]->pRentedBooks->title);
      free(pRentals[rentalCounter]); // free data of latest struct since it exists twice now
      return 1;
    }
  }
  printf("Book couldn't be returned.\n\n");
  return 0;
}
 
void interface(){
  init();

  int choice;
  char input[256];
  char results[MAXRESULTS][LEN_ISBN];

  while (1){
    printf("Menu:\n");
    printf("1. Search by ISBN\n");
    printf("2. Search by Title\n");
    printf("3. Rent a Book\n");
    printf("4. Return a Book\n");
    printf("5. Show Rentals\n");
    printf("6. Exit\n");
    printf("Enter your choice: ");
    scanf("%d", &choice);
    getchar(); // Consume newline character

    switch (choice) {
      case 1:
        printf("Enter ISBN to search: ");
        fgets(input, sizeof(input), stdin); // fgets instead of scanf to be able to receive more inputs with spaces inbetween; stdin is a FILE pointer that predefined points to 
        input[strcspn(input, "\n")] = 0; // Remove newline character
        nachIsbnSuchen(input, results, MAXRESULTS);
        break;
      case 2:
        printf("Enter Title to search: ");
        fgets(input, sizeof(input), stdin);
        input[strcspn(input, "\n")] = 0; // Remove newline character
        nachTitelSuchen(input, results, MAXRESULTS);
        break;
      case 3:
        printf("Enter ISBN to rent: ");
        fgets(input, sizeof(input), stdin);
        input[strcspn(input, "\n")] = 0; // Remove newline character
        buchAusleihen(input);
        break;
      case 4:
        printf("Enter ISBN to return: ");
        fgets(input, sizeof(input), stdin);
        input[strcspn(input, "\n")] = 0; // Remove newline character
        buchZurueckgeben(input);
        break;
      case 5:
        kontoAnzeigen();
        break;
      case 6:
        endProgram();
        exit(0);
      default:
        printf("Invalid choice. Please try again.\n");
    }
  }
}

void importRentals(){
  // opening file and checking for errors
  FILE* rentalFile = fopen(RENTALFILE, "r");
  if(rentalFile == NULL){
    perror("Error opening 'Rentals.txt'. May occure if file doesn't exist yet");
    return;
  }
  char line[512];
  // basically same algorithm as in init()
  while (fgets(line, sizeof(line), rentalFile)) {
    struct Rental* pRental = (struct Rental*)malloc(sizeof(struct Rental));
    if (pRental == NULL) {
      perror("Error allocating memory");
      return;
    }

    char* pCell = strtok(line, "\t");
    if (pCell == NULL) continue;
    int isbnTypo = rentalCounter;
    buchAusleihen(pCell);

    // check if adding the book from the rental file worked, if not go to next line
    if (rentalCounter == isbnTypo){
      printf("Error importing the information of one rental.\n");
      continue;
    }

    pCell = strtok(NULL, "\t");
    if (pCell == NULL) continue;
    pRentals[rentalCounter - 1]->rentDate = (time_t)atol(pCell); // converting the char* strtok returned into a long integer and the casting it to a time_t type 
  }
  fclose(rentalFile);
}

void printBook(int i){
  printf("\nBooktitle: %s\n", pBooks[i]->title);
  printf("ISBN: %s\n", pBooks[i]->isbn);
}

char* toLowCase(char str[]){
  static char strLow[256]; // saved in buffer (available outside of this function this way); gets overwritten at next function call
  int i = 0;
  // goes through every character in given string
  for (i; str[i] != '\0'; i++) strLow[i] = tolower((unsigned char)str[i]); // tolower() returns small letter if given char is a big letter, otherwise the char stays unchanged
  strLow[i] = '\0';
  return strLow;
}

void endProgram(){
  // open file and check for errors
  FILE* rentalFile = fopen(RENTALFILE, "w");
  if(rentalFile == NULL){
    perror("Error opening file");
    return;
  }
  // printing the isbn and the rent date with a tab as a delimiter into the rental account file
  for (int i = 0; i < rentalCounter; i++){
    fprintf(rentalFile, "%s\t%ld\n", pRentals[i]->pRentedBooks->isbn, (long)pRentals[i]->rentDate);
  }
  fclose(rentalFile);
  for (int i = 0; i < bookCounter; i++) free(pBooks[i]);
  for (int i = 0; i < rentalCounter; i++) free(pRentals[i]);
}
