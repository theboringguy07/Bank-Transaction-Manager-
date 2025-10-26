#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_DESC_LEN 200

typedef enum {
    DEPOSIT,
    WITHDRAWAL
} TransactionType;

//Linked List to Store Transaction History
typedef struct Transaction {
    TransactionType type;
    double amount;
    char description[MAX_DESC_LEN];
    struct Transaction* next;
} Transaction;


//Stack to UNDO / REDO last Action.
typedef struct Action {
    TransactionType type;
    double amount;
    struct Action* next;
} Action;


Transaction* transactionHistoryHead = NULL;
Action* undoStack = NULL;
Action* redoStack = NULL;
double currentBalance = 0.0;

void clearInputBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void pushAction(Action** stackTop, TransactionType type, double amount) {
    Action* newAction = (Action*)malloc(sizeof(Action));
    if (newAction == NULL) {
        printf("Error: Memory allocation failed!\n");
        return;
    }
    newAction->type = type;
    newAction->amount = amount;
    newAction->next = *stackTop;
    *stackTop = newAction;
}

Action* popAction(Action** stackTop) {
    if (*stackTop == NULL) {
        return NULL;
    }
    Action* popped = *stackTop;
    *stackTop = (*stackTop)->next;
    popped->next = NULL;
    return popped;
}

void clearStack(Action** stackTop) {
    Action* current = *stackTop;
    while (current != NULL) {
        Action* temp = current;
        current = current->next;
        free(temp);
    }
    *stackTop = NULL;
}

//Adds to History
void addTransactionToHistory(Transaction** head, TransactionType type, double amount, const char* description) {
    Transaction* newTrans = (Transaction*)malloc(sizeof(Transaction));
    if (newTrans == NULL) {
        printf("Error: Memory allocation failed!\n");
        return;
    }
    newTrans->type = type;
    newTrans->amount = amount;
    snprintf(newTrans->description, MAX_DESC_LEN, "%s", description);
    newTrans->next = *head;
    *head = newTrans;
}

//UI Function 
void viewHistory() {
    printf("\n============================================\n");
    printf("       TRANSACTION HISTORY\n");
    printf("============================================\n");
    printf("Current Balance: $%.2f\n", currentBalance);
    printf("============================================\n");
    
    Transaction* current = transactionHistoryHead;
    if (current == NULL) {
        printf("No transactions found.\n");
    } else {
        int count = 1;
        while (current != NULL) {
            const char* typeStr = (current->type == DEPOSIT) ? "DEPOSIT" : "WITHDRAWAL";
            char sign = (current->type == DEPOSIT) ? '+' : '-';
            
            if (strstr(current->description, "UNDO") || strstr(current->description, "REDO")) {
                sign = ' ';
            }
            
            printf("%d. [%s] %c$%.2f\n", count, typeStr, sign, current->amount);
            printf("   Description: %s\n\n", current->description);
            
            current = current->next;
            count++;
        }
    }
    printf("============================================\n");
}

void doDeposit() {
    double amount;
    printf("\nEnter amount to deposit: $");
    
    if (scanf_s("%lf", &amount) != 1) {
        printf("Invalid input. Please enter a valid number.\n");
        clearInputBuffer();
        return;
    }
    
    if (amount <= 0) {
        printf("Error: Deposit amount must be positive.\n");
        return;
    }
    
    currentBalance += amount;
    addTransactionToHistory(&transactionHistoryHead, DEPOSIT, amount, "Deposit");
    pushAction(&undoStack, DEPOSIT, amount);
    clearStack(&redoStack);
    
    printf("Success! Deposited $%.2f\n", amount);
    printf("New Balance: $%.2f\n", currentBalance);
}

void doWithdraw() {
    double amount;
    printf("\nEnter amount to withdraw: $");
    
    if (scanf_s("%lf", &amount) != 1) {
        printf("Invalid input. Please enter a valid number.\n");
        clearInputBuffer();
        return;
    }
    
    if (amount <= 0) {
        printf("Error: Withdrawal amount must be positive.\n");
        return;
    }
    
    if (amount > currentBalance) {
        printf("Error: Insufficient funds.\n");
        printf("Available balance: $%.2f\n", currentBalance);
        return;
    }
    
    currentBalance -= amount;
    addTransactionToHistory(&transactionHistoryHead, WITHDRAWAL, amount, "Withdrawal");
    pushAction(&undoStack, WITHDRAWAL, amount);
    clearStack(&redoStack);
    
    printf("Success! Withdrew $%.2f\n", amount);
    printf("New Balance: $%.2f\n", currentBalance);
}

void doUndo() {
    printf("\nAttempting to UNDO last action...\n");
    
    Action* actionToUndo = popAction(&undoStack);
    
    if (actionToUndo == NULL) {
        printf("Nothing to undo.\n");
        return;
    }
    
    char desc[MAX_DESC_LEN];
    
    if (actionToUndo->type == DEPOSIT) {
        printf("Undoing a DEPOSIT of $%.2f\n", actionToUndo->amount);
        currentBalance -= actionToUndo->amount;
        snprintf(desc, MAX_DESC_LEN, "UNDO Deposit of $%.2f", actionToUndo->amount);
        addTransactionToHistory(&transactionHistoryHead, WITHDRAWAL, actionToUndo->amount, desc);
    } else if (actionToUndo->type == WITHDRAWAL) {
        printf("Undoing a WITHDRAWAL of $%.2f\n", actionToUndo->amount);
        currentBalance += actionToUndo->amount;
        snprintf(desc, MAX_DESC_LEN, "UNDO Withdrawal of $%.2f", actionToUndo->amount);
        addTransactionToHistory(&transactionHistoryHead, DEPOSIT, actionToUndo->amount, desc);
    }
    
    pushAction(&redoStack, actionToUndo->type, actionToUndo->amount);
    free(actionToUndo);
    
    printf("UNDO Complete! New balance: $%.2f\n", currentBalance);
}

void doRedo() {
    printf("\nAttempting to REDO last action...\n");
    
    Action* actionToRedo = popAction(&redoStack);
    
    if (actionToRedo == NULL) {
        printf("Nothing to redo.\n");
        return;
    }
    
    char desc[MAX_DESC_LEN];
    
    if (actionToRedo->type == DEPOSIT) {
        printf("Redoing a DEPOSIT of $%.2f\n", actionToRedo->amount);
        currentBalance += actionToRedo->amount;
        snprintf(desc, MAX_DESC_LEN, "REDO Deposit of $%.2f", actionToRedo->amount);
        addTransactionToHistory(&transactionHistoryHead, DEPOSIT, actionToRedo->amount, desc);
    } else if (actionToRedo->type == WITHDRAWAL) {
        printf("Redoing a WITHDRAWAL of $%.2f\n", actionToRedo->amount);
        if (actionToRedo->amount > currentBalance) {
            printf("Error: Insufficient funds to redo withdrawal.\n");
            printf("Available balance: $%.2f\n", currentBalance);
            pushAction(&redoStack, actionToRedo->type, actionToRedo->amount);
            free(actionToRedo);
            return;
        }
        currentBalance -= actionToRedo->amount;
        snprintf(desc, MAX_DESC_LEN, "REDO Withdrawal of $%.2f", actionToRedo->amount);
        addTransactionToHistory(&transactionHistoryHead, WITHDRAWAL, actionToRedo->amount, desc);
    }
    
    pushAction(&undoStack, actionToRedo->type, actionToRedo->amount);
    free(actionToRedo);
    
    printf("REDO Complete! New balance: $%.2f\n", currentBalance);
}

//Exit Call
void cleanup() {
    printf("\nCleaning up and freeing all memory...\n");
    
    Transaction* currentTrans = transactionHistoryHead;
    while (currentTrans != NULL) {
        Transaction* next = currentTrans->next;
        free(currentTrans);
        currentTrans = next;
    }
    
    clearStack(&undoStack);
    clearStack(&redoStack);
    
    printf("Cleanup complete. Goodbye!\n");
}

void printMenu() {
    printf("\n============================================\n");
    printf("   BANK TRANSACTION MANAGER\n");
    printf("============================================\n");
    printf("Current Balance: $%.2f\n", currentBalance);
    printf("============================================\n");
    printf("1. Deposit Funds\n");
    printf("2. Withdraw Funds\n");
    printf("3. View Transaction History\n");
    printf("4. Undo Last Action\n");
    printf("5. Redo Last Action\n");
    printf("6. Exit\n");
    printf("============================================\n");
    printf("Enter your choice (1-6): ");
}

int main() {
    int choice = 0;
    
    printf("Welcome to Bank Transaction Manager!\n");
    printf("This program helps you manage your transactions.\n");
    
    while (choice != 6) {
        printMenu();
        
        if (scanf_s("%d", &choice) != 1) {
            printf("Invalid input. Please enter a number between 1 and 6.\n");
            clearInputBuffer();
            continue;
        }
        
        clearInputBuffer();
        
        switch (choice) {
        case 1:
            doDeposit();
            break;
        case 2:
            doWithdraw();
            break;
        case 3:
            viewHistory();
            break;
        case 4:
            doUndo();
            break;
        case 5:
            doRedo();
            break;
        case 6:
            cleanup();
            break;
        default:
            printf("Invalid choice. Please enter a number between 1 and 6.\n");
        }
    }
    
    return 0;
}