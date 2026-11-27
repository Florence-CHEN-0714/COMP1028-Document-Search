#include <stdio.h>

int main()
{
    int choice;

    while (1)
    {
        printf("\n");
        printf("====================================\n");
        printf("       DOCUMENT SEARCH ENGINE       \n");
        printf("====================================\n");

        printf("\n");
        printf("1. Load Documents\n");
        printf("2. Build Inverted Index\n");
        printf("3. Search Documents\n");
        printf("4. Display Search Results\n");
        printf("5. Show Statistics\n");
        printf("6. Save Results\n");
        printf("7. Exit\n");

        printf("\nEnter your choice: ");
        scanf("%d", &choice);

        switch (choice)
        {
            case 1:
                printf("Loading documents...\n");
                break;

            case 2:
                printf("Building inverted index...\n");
                break;

            case 3:
                printf("Searching documents...\n");
                break;

            case 4:
                printf("Displaying search results...\n");
                break;

            case 5:
                printf("Showing statistics...\n");
                break;

            case 6:
                printf("Saving results...\n");
                break;

            case 7:
                printf("Thank you for using the program!\n");
                return 0;

            default:
                printf("Invalid choice! Please try again.\n");
        }
    }

    return 0;
}