#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/time.h>
#include <stdbool.h>

struct Deck {
  char *cards[52];
};

struct DeckStack {
  char *cards[416];
};

struct Deck createDeck() {  
  struct Deck deck;
  const char *suits[] = {"♥", "♦", "♣", "♠"};

  for (int i = 0; i < 52; i++) {
    int suit = i / 13;
    int rank = i % 13 + 1;
    deck.cards[i] = malloc(sizeof(char) * 10);
    if(rank == 11) sprintf(deck.cards[i], "%sJ", suits[suit]);
    else if(rank == 12) sprintf(deck.cards[i], "%sQ", suits[suit]);
    else if(rank == 13) sprintf(deck.cards[i], "%sK", suits[suit]);
    else if(rank == 1) sprintf(deck.cards[i], "%sA", suits[suit]);
    else sprintf(deck.cards[i], "%s%d", suits[suit], rank);
  }
  return deck;
}

struct Deck shuffleDeck(struct Deck deck) {
  for (int i = 51; i > 0; i--) {
    int j = rand() % (i + 1);
    char *temp = deck.cards[i];
    deck.cards[i] = deck.cards[j];
    deck.cards[j] = temp;
  }
  return deck;
}

struct DeckStack stackRandomDecks() {
  struct DeckStack stack;
  int index = 0;
  
  for(int i = 0; i < 8; i++) {
    struct Deck tempDeck = createDeck();
    tempDeck = shuffleDeck(tempDeck);
    for (int j = 0; j < 52; j++) {
      stack.cards[index] = malloc(sizeof(char) * 10);
      strcpy(stack.cards[index], tempDeck.cards[j]);
      index++;
    }
    for (int j = 0; j < 52; j++) {
      free(tempDeck.cards[j]);
    }
  } 
  return stack;
}

void freeDeckStack(struct DeckStack *stack) {
  for (int i = 0; i < 416; i++) {
    if (stack->cards[i]) {
      free(stack->cards[i]);
      stack->cards[i] = NULL;
    }
  }
}

char *drawCard(struct DeckStack *stack, int *currentIndex) {
  if (*currentIndex >= 416) {
    return NULL;
  }
  char *card = stack->cards[*currentIndex];
  (*currentIndex)++;
  return card;
}

int scoreHand(const char *hand) {
  int score = 0;
  int aceCount = 0;
  
  char *handCopy = malloc(strlen(hand) + 1);
  if (!handCopy) return 0;
  strcpy(handCopy, hand);

  char *token = strtok(handCopy, " ");
  while (token != NULL) {
    char rank[3];
    if (sscanf(token, "%*[^0-9JKQA]%2s", rank) == 1) {
      if (strcmp(rank, "J") == 0 || strcmp(rank, "Q") == 0 || strcmp(rank, "K") == 0) {
        score += 10;
      } else if (strcmp(rank, "A") == 0) {
        aceCount++;
        score += 11;
      } else {
        score += atoi(rank);
      }
    }
    
    token = strtok(NULL, " ");
  }
  
  free(handCopy);
  
  while (score > 21 && aceCount > 0) {
    score -= 10;
    aceCount--;
  }
  
  return score;
}

void playForDealer(struct DeckStack *stack, int *currentIndex, char *dealerHand) {
  while(scoreHand(dealerHand) < 17) {
    char *newCard = drawCard(stack, currentIndex);
    if (!newCard) break;
    strcat(dealerHand, " ");
    strcat(dealerHand, newCard);
  }
}

int main() {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  srand(tv.tv_usec);
  
  struct DeckStack stackedDeck = stackRandomDecks();
  int currentIndex = 0;
  int playerWins = 0;
  int dealerWins = 0;
  
  char *playerHand = malloc(256);
  char *dealerHand = malloc(256);
  if (!playerHand || !dealerHand) {
    if (playerHand) free(playerHand);
    if (dealerHand) free(dealerHand);
    freeDeckStack(&stackedDeck);
    return 1;
  }
  
  printf("Welcome to Blackjack!\n");
  printf("Reshuffling occurs every 2 decks (104 cards).\n\n");

  while(1) {
    if (currentIndex >= 104) {
      printf("\n--- Card threshold reached. Reshuffling shoe... ---\n\n");
      freeDeckStack(&stackedDeck);
      stackedDeck = stackRandomDecks();
      currentIndex = 0;
    }

    playerHand[0] = '\0';
    dealerHand[0] = '\0';

    char *c1 = drawCard(&stackedDeck, &currentIndex);
    char *c2 = drawCard(&stackedDeck, &currentIndex);
    char *c3 = drawCard(&stackedDeck, &currentIndex);
    char *c4 = drawCard(&stackedDeck, &currentIndex);

    if (!c1 || !c2 || !c3 || !c4) {
        printf("Out of cards unexpectedly!\n");
        break;
    }

    strcat(playerHand, c1);
    strcat(dealerHand, c2);
    strcat(playerHand, " ");
    strcat(playerHand, c3);
    strcat(dealerHand, " ");
    strcat(dealerHand, c4);

    char initialDealerShow[50];
    strcpy(initialDealerShow, dealerHand);
    char *firstSpace = strchr(initialDealerShow, ' ');
    if (firstSpace) *firstSpace = '\0';
    printf("----------------------------------\n");
    printf("Dealer's hand: %s ??\n", initialDealerShow);
    printf("Player's hand: %s\n", playerHand);

    bool playerBust = false;
    bool playerStands = false;
    bool playerWonAt21 = false;

    if (scoreHand(playerHand) == 21) {
        printf("Blackjack! Player gets 21 and wins automatically!\n");
        playerWonAt21 = true;
    }

    while(!playerWonAt21 && !playerStands && !playerBust) {
      printf("Enter your move (hit/stand): ");
      char choice[20];
      if (scanf("%19s", choice) != 1) {
        printf("\nExiting game...\n");
        goto final_cleanup;
      }
      
      if(strcmp(choice, "hit") == 0) {
        char *newCard = drawCard(&stackedDeck, &currentIndex);
        if (newCard) {
          strcat(playerHand, " ");
          strcat(playerHand, newCard);
        }
        printf("Player's hand: %s\n", playerHand);
        int currentScore = scoreHand(playerHand);
        if(currentScore > 21) playerBust = true;
        else if(currentScore == 21) {
            printf("Player gets 21 and wins automatically!\n");
            playerWonAt21 = true;
        }
      } else if(strcmp(choice, "stand") == 0) {
        playerStands = true;
      } else {
        printf("Invalid choice. Please enter 'hit' or 'stand':\n");
      }
    }

    if (!playerBust && !playerWonAt21) {
      playForDealer(&stackedDeck, &currentIndex, dealerHand);
    }

    int playerScore = scoreHand(playerHand);
    int dealerScore = scoreHand(dealerHand);

    printf("\n--- Results ---\n");
    printf("Dealer's hand: %s (Score: %d)\n", dealerHand, dealerScore);
    printf("Player's hand: %s (Score: %d)\n", playerHand, playerScore);

    if (playerWonAt21) {
      printf("Player wins with 21!\n");
      playerWins++;
    } else if (playerBust) {
      printf("Player busts! Dealer wins.\n");
      dealerWins++;
    } else if (dealerScore > 21) {
      printf("Dealer busts! Player wins.\n");
      playerWins++;
    } else if (playerScore > dealerScore) {
      printf("Player wins!\n");
      playerWins++;
    } else if (dealerScore > playerScore) {
      printf("Dealer wins!\n");
      dealerWins++;
    } else {
      printf("It's a tie!\n");
    }
    printf("Wins - Player: %d, Dealer: %d\n", playerWins, dealerWins);
    printf("----------------------------------\n\n");
  }

final_cleanup:
  free(playerHand);
  free(dealerHand);
  freeDeckStack(&stackedDeck);
  return 0;
}
