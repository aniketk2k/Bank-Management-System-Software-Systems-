#include <sys/socket.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/sem.h>
#include <netinet/ip.h>
#include <signal.h>
#include <fcntl.h>
#include <unistd.h>
#include <crypt.h>
#include <time.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <errno.h>
#include <wait.h>
#include <semaphore.h>



#define EMPPATH "employees.txt"
#define CUSPATH "customers.txt"
#define LOANPATH "loanDetails.txt"
#define COUNTERPATH "loanCounter.txt"
#define HISTORYPATH "trans_hist.txt"
#define FEEDPATH "feedback.txt"
#define HASHKEY "$6$saltsalt$"



#define MAINMENU "\n--- Select Login Type ---\n1. Customer Login\t2. Employee Login\n3. Manager Login\t4. Admin Login\n5. Exit Program\nEnter option: "
#define CUSMENU "\n--- Customer Panel ---\n1. Deposit Money\t2. Withdraw Money\n3. Check Balance\t4. Apply for Loan\n5. Transfer Funds\t6. Change Account Password\n7. View Transaction History\t8. Provide Feedback\n9. Logout\t10. Exit\nEnter option: "
#define ADMINMENU "\n--- Admin Console ---\n1. Register New Employee\t2. Update Customer/Employee Info\n3. Manage Roles and Permissions\t4. Logout\nEnter option: "
#define EMPMENU "\n--- Employee Dashboard ---\n1. Register New Customer\t2. Edit Customer Information\n3. Review/Approve Loan Requests\t4. View Assigned Loan Tasks\n5. Review Customer Transactions\t6. Change Password\n7. Logout\t8. Exit\nEnter option: "
#define MNGMENU "\n--- Manager Section ---\n1. Enable/Disable Customer Accounts\t2. Assign Loan Applications to Employees\n3. View Customer Feedback\n4. Update Your Password\n5. Logout\t6. Exit\nEnter option: "


sem_t *sema;
char semName[50];

void employeeMenu(int connection_fd);
void managerMenu(int connection_fd);
void adminMenu(int connection_fd);
void connectionHandler(int connection_fd);
void exitClient(int connection_fd, int id);
void cleanupSemaphore(int signum);
void setupSignalHandlers();
sem_t *initializeSemaphore(int accountNumber);


#include "bank_fun.h"
#include "customer_functions.h"
#include "admin_functions.h"
#include "employee_functions.h"
#include "manager_functions.h"


void exitClient(int connection_fd, int id){
    snprintf(semName, 50, "/sem_%d", id);

    sem_t *sema = sem_open(semName, 0);
    if (sema != SEM_FAILED) {
        sem_post(sema);
        sem_close(sema); 
        sem_unlink(semName);    
    }

    bzero(write_buf, sizeof(write_buf));
    strcpy(write_buf, "Client logging out...\n");
    write(connection_fd, write_buf, sizeof(write_buf));
    read(connection_fd, readBuffer, sizeof(readBuffer));
}


void cleanupSemaphore(int signum) {
    if (sema != NULL) {
        sem_post(sema);
        sem_close(sema);
        sem_unlink(semName); 
    }
    printf("Program interrupted. Semaphore cleaned.\n");
    _exit(signum);
}

sem_t *initializeSemaphore(int id) {
    snprintf(semName, 50, "/sem_%d", id);
    return sem_open(semName, O_CREAT, 0644, 1);  
}

void setupSignalHandlers() {
    signal(SIGINT, cleanupSemaphore); 
    signal(SIGTERM, cleanupSemaphore); 
    signal(SIGSEGV, cleanupSemaphore);
    signal(SIGHUP, cleanupSemaphore);  
    signal(SIGQUIT, cleanupSemaphore);
}

int main(){
    int socket_fd, connection_fd;
    int isBind, isListen;
    int clientSize;

    struct sockaddr_in address, client;
    
    // Creating Socket
    socket_fd = socket(AF_INET, SOCK_STREAM, 0);
    if(socket_fd == -1){
        perror("Socket creation failed");
        exit(-1);
    }
    printf("Server Created\n");

    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_family = AF_INET;
    address.sin_port = htons(8080);

    // Binding Socket
    isBind = bind(socket_fd, (struct sockaddr *)&address, sizeof(address));
    if (isBind == -1){
        perror("Binding failed");
        exit(-1);
    }
    printf("Binding successful!\n");

    // Listening for connection
    isListen = listen(socket_fd, 2);
    if (isListen == -1){
        perror("Error");
        exit(-1);
    }
    printf("LServer listening for connections...\n");

    while(1){
        clientSize = sizeof(client);
        connection_fd = accept(socket_fd, (struct sockaddr *) &client, &clientSize);
    
        if (connection_fd == -1)
            perror("Accept Failed!");
        else{
            if(fork() == 0){
                // Handling client connection
                connectionHandler(connection_fd);
            }
        }
    }
    close(socket_fd);
    
    return 0;
}

// Handling client connection
void connectionHandler(int connection_fd){
    char readBuffer[4096], write_buf[4096];
    int readBytes, writeBytes, choice;

    while(1){
        // bzero(writeBuffer, sizeof(writeBuffer));
        // strcpy(writeBuffer, "\n--- Select Login Type ---\n1. Customer Login\t2. Employee Login\n3. Manager Login\t4. Admin Login\n5. Exit Program\nEnter option: ");
        
        writeBytes = write(connection_fd, MAINMENU, sizeof(MAINMENU));
        if(writeBytes == -1)
            printf("Unable to send data\n");
        else{   
            bzero(readBuffer, sizeof(readBuffer));
            readBytes = read(connection_fd, readBuffer, sizeof(readBuffer));
            if(readBytes == -1){
                printf("Unable to read data from client\n");
            }
            else if(readBytes == 0){
                printf("No data was sent to the server\n");
            }
            else{
                choice = atoi(readBuffer);
                printf("Client entered: %d\n", choice);
                switch (choice) {
                    case 1:
                        customerMenu(connection_fd);
                        break;
                    case 3:
                        managerMenu(connection_fd);
                        break;
                    case 2:
                        employeeMenu(connection_fd);
                        break;
                    case 4:
                        adminMenu(connection_fd);
                        break;
                    case 5:
                        exitClient(connection_fd, 0);
                        return;
                    default:
                        bzero(readBuffer, sizeof(readBuffer));
                        printf("Invalid input received in main menu\n");
                        write(connection_fd, "Invalid Choice for Login menu^", sizeof("Invalid Choice for Login menu^"));
                        read(connection_fd, readBuffer, sizeof(readBuffer));                                
                }
            }
        }
    }
}


