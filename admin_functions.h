#define ADMINNAME "admin"
#define PASSWORD "admin@123"

int addEmployee(int connection_fd);
void modifyCE(int connection_fd, int modifyChoice);
void manageRole(int connection_fd);

char readBuffer[4096], write_buf[4096];

void adminMenu(int connection_fd)
{
    char password[20];
start:
    bzero(write_buf, sizeof(write_buf));
    strcat(write_buf, "Enter password: ");
    write(connection_fd, write_buf, sizeof(write_buf));

    bzero(readBuffer, sizeof(readBuffer));
    read(connection_fd, readBuffer, sizeof(readBuffer));
    strcpy(password, readBuffer);

    if(strcmp(PASSWORD, password) == 0)
    {
        bzero(write_buf, sizeof(write_buf));
        bzero(readBuffer, sizeof(readBuffer));
        strcpy(write_buf, "\nLogin Successfully^");
        write(connection_fd, write_buf, sizeof(write_buf));
        read(connection_fd, readBuffer, sizeof(readBuffer));
    }
    else
    {
        bzero(write_buf, sizeof(write_buf));
        bzero(readBuffer, sizeof(readBuffer));
        strcpy(write_buf, "\nInvalid credential^");
        write(connection_fd, write_buf, sizeof(write_buf));
        read(connection_fd, readBuffer, sizeof(readBuffer));
        goto start;
    }

    while(1)
    {
        int modifyChoice;
        int choice;

        bzero(write_buf, sizeof(write_buf));
        strcpy(write_buf, ADMINMENU);
        write(connection_fd, write_buf, sizeof(write_buf));

        bzero(readBuffer, sizeof(readBuffer));
        read(connection_fd, readBuffer, sizeof(readBuffer));
        choice = atoi(readBuffer);
        printf("Admin entered: %d\n", choice);

        switch (choice) {
            case 1:
                // Add new bank employee
                if(addEmployee(connection_fd))
                {
                    bzero(write_buf, sizeof(write_buf));
                    bzero(readBuffer, sizeof(readBuffer));
                    strcpy(write_buf, "Employee successfully added\n^");
                    write(connection_fd, write_buf, sizeof(write_buf));
                    read(connection_fd, readBuffer, sizeof(readBuffer));
                }
                break;
            case 2:
                // Modify Customer/Employee details
                bzero(write_buf, sizeof(write_buf));
                strcpy(write_buf, "Enter 1 to Modify Customer\nEnter 2 to Modify Employee: ");
                write(connection_fd, write_buf, sizeof(write_buf));
                
                bzero(readBuffer, sizeof(readBuffer));
                read(connection_fd, readBuffer, sizeof(readBuffer));
                modifyChoice = atoi(readBuffer);

                modifyCE(connection_fd, modifyChoice);
                break;
            case 3:
                // Manage User Roles
                manageRole(connection_fd);
                break;
            case 4:
                // Logout
                return;
            default:
                bzero(write_buf, sizeof(write_buf));
                bzero(readBuffer, sizeof(readBuffer));
                strcpy(write_buf, "Invalid choice! Please try again.^");
                write(connection_fd, write_buf, sizeof(write_buf));
                read(connection_fd, readBuffer, sizeof(readBuffer));
        }
    }    
}

// ================ Add New Bank Employee ================
int addEmployee(int connection_fd)
{
    struct Employee emp;

    // Employee ID
    bzero(write_buf, sizeof(write_buf));
    strcpy(write_buf, "Enter Employee ID: ");
    write(connection_fd, write_buf, sizeof(write_buf));

    bzero(readBuffer, sizeof(readBuffer));
    read(connection_fd, readBuffer, sizeof(readBuffer));
    emp.empID = atoi(readBuffer);
    printf("Admin entered empID: %d\n", emp.empID);

    // Employee FirstName
    bzero(write_buf, sizeof(write_buf));
    strcpy(write_buf, "Enter FirstName: ");
    write(connection_fd, write_buf, sizeof(write_buf));

    bzero(readBuffer, sizeof(readBuffer));
    read(connection_fd, readBuffer, sizeof(readBuffer));
    strcpy(emp.firstName, readBuffer);
    printf("Admin entered firstName: %s\n", emp.firstName);

    // Employee LastName
    bzero(write_buf, sizeof(write_buf));
    strcpy(write_buf, "Enter LastName: ");
    write(connection_fd, write_buf, sizeof(write_buf));

    bzero(readBuffer, sizeof(readBuffer));
    read(connection_fd, readBuffer, sizeof(readBuffer));
    strcpy(emp.lastName, readBuffer);
    printf("Admin entered lastName: %s\n", emp.lastName);

    // Employee Password
    bzero(write_buf, sizeof(write_buf));
    strcpy(write_buf, "Enter Password: ");
    write(connection_fd, write_buf, sizeof(write_buf));

    bzero(readBuffer, sizeof(readBuffer));
    read(connection_fd, readBuffer, sizeof(readBuffer));
    strcpy(emp.password, crypt(readBuffer, HASHKEY));

    emp.role = 1;

    int file = open(EMPPATH, O_CREAT | O_RDWR, 0644);
    if(file == -1)
    {
        printf("Error opening file!\n");
        return 0;
    }
    
    lseek(file, 0, SEEK_END);
    int returnValue = write(file, &emp, sizeof(emp));
    if(returnValue == -1)
    {
        printf("Error in adding employee!\n");
        return 0;
    }
    
    close(file);
    return 1;
}

// ===================== Modify Customer / Employee ==================
void modifyCE(int connection_fd, int modifyChoice)
{
    if(modifyChoice == 1)
    {
        printf("Admin choose 1\n");
        int file = open(CUSPATH, O_CREAT | O_RDWR , 0644);
        if(file == -1)
        {
            printf("Error opening file!\n");
            return ;
        }

        bzero(write_buf, sizeof(write_buf));
        strcpy(write_buf, "Enter Account Number: ");
        write(connection_fd, write_buf, sizeof(write_buf));

        int accNo;
        bzero(readBuffer, sizeof(readBuffer));
        read(connection_fd, readBuffer, sizeof(readBuffer));
        accNo = atoi(readBuffer);
        printf("Admin entered account number: %d\n", accNo);


        struct Customer c;    
        lseek(file, 0, SEEK_SET);

        int srcOffset = -1, sourceFound = 0;

        while (read(file, &c, sizeof(c)) != 0)
        {
            if(c.accountNumber == accNo)
            {
                srcOffset = lseek(file, -sizeof(struct Customer), SEEK_CUR);
                sourceFound = 1;
            }
            if(sourceFound)
                break;
        }

        struct flock fl1 = {F_WRLCK, SEEK_SET, srcOffset, sizeof(struct Customer), getpid()};
        fcntl(file, F_SETLKW, &fl1);

        if(sourceFound)
        {
            char newName[20];
            bzero(write_buf, sizeof(write_buf));
            strcpy(write_buf, "Enter New Name: ");
            write(connection_fd, write_buf, sizeof(write_buf));

            bzero(readBuffer, sizeof(readBuffer));
            read(connection_fd, readBuffer, sizeof(readBuffer));
            strcpy(newName, readBuffer);
            printf("Admin entered new Name: %s\n", newName);

            strcpy(c.customerName, newName);

            write(file, &c, sizeof(c));

            bzero(write_buf, sizeof(write_buf));
            strcpy(write_buf, "^");
            write(connection_fd, write_buf, sizeof(write_buf));

            bzero(readBuffer, sizeof(readBuffer));
            read(connection_fd, readBuffer, sizeof(readBuffer));
        }
        else
        {
            bzero(write_buf, sizeof(write_buf));
            strcpy(write_buf, "Invalid Account Number\n^");
            write(connection_fd, write_buf, sizeof(write_buf));

            bzero(readBuffer, sizeof(readBuffer));
            read(connection_fd, readBuffer, sizeof(readBuffer));

        }
        fl1.l_type = F_UNLCK;
        fl1.l_whence = SEEK_SET;
        fl1.l_start = srcOffset;
        fl1.l_len = sizeof(struct Customer);
        fl1.l_pid = getpid();

        fcntl(file, F_UNLCK, &fl1);
        close(file);
        return ;
    }

    else if(modifyChoice == 2)
    {
        printf("Admin choose 2\n");
        struct Employee emp;
        int file = open(EMPPATH, O_CREAT | O_RDWR, 0644);
        if(file == -1)
        {
            printf("Error opening file!\n");
            return ;
        }

        bzero(write_buf, sizeof(write_buf));
        strcpy(write_buf, "Enter Employee ID: ");
        write(connection_fd, write_buf, sizeof(write_buf));

        int id;
        bzero(readBuffer, sizeof(readBuffer));
        read(connection_fd, readBuffer, sizeof(readBuffer));
        id = atoi(readBuffer);
        printf("Admin entered Employee ID: %d\n", id);

        lseek(file, 0, SEEK_SET);

        int srcOffset = -1, sourceFound = 0;

        while (read(file, &emp, sizeof(emp)) != 0)
        {
            if(emp.empID == id)
            {
                srcOffset = lseek(file, -sizeof(struct Employee), SEEK_CUR);
                sourceFound = 1;
            }
            if(sourceFound)
                break;
        }

        struct flock fl1 = {F_WRLCK, SEEK_SET, srcOffset, sizeof(struct Employee), getpid()};
        fcntl(file, F_SETLKW, &fl1);

        if(sourceFound)
        {
            char newName[20];
            bzero(write_buf, sizeof(write_buf));
            strcpy(write_buf, "Enter New Name: ");
            write(connection_fd, write_buf, sizeof(write_buf));

            bzero(readBuffer, sizeof(readBuffer));
            read(connection_fd, readBuffer, sizeof(readBuffer));
            strcpy(newName, readBuffer);

            strcpy(emp.firstName, newName);
            printf("Admin entered new Name: %s\n", newName);
            printf("Admin changed name of employee: %d\n", id);

            write(file, &emp, sizeof(emp));
        }
        else
        {
            bzero(write_buf, sizeof(write_buf));
            strcpy(write_buf, "Invalid Employee ID^");
            write(connection_fd, write_buf, sizeof(write_buf));

            bzero(readBuffer, sizeof(readBuffer));
            read(connection_fd, readBuffer, sizeof(readBuffer));        
        }
        
        fl1.l_type = F_UNLCK;
        fl1.l_whence = SEEK_SET;
        fl1.l_start = srcOffset;
        fl1.l_len = sizeof(struct Employee);
        fl1.l_pid = getpid();

        fcntl(file, F_UNLCK, &fl1);
        close(file);

        return ;   

    }
}

// ===================== Manager Role ==================
void manageRole(int connection_fd)
{
    int file = open(EMPPATH, O_CREAT | O_RDWR, 0644);
    if(file == -1)
    {
        printf("Error opening file!\n");
        return ;
    }

    bzero(write_buf, sizeof(write_buf));
    strcpy(write_buf, "Enter ID: ");
    write(connection_fd, write_buf, sizeof(write_buf));

    int id;
    bzero(readBuffer, sizeof(readBuffer));
    read(connection_fd, readBuffer, sizeof(readBuffer));
    id = atoi(readBuffer);

 
    struct Employee emp;
    while(read(file, &emp, sizeof(emp)) != 0)
    {
        if(emp.empID == id)
        {
            int choice;
            bzero(write_buf, sizeof(write_buf));
            strcpy(write_buf, "Enter 1 to make manager\nEnter 2 to make employee: ");
            write(connection_fd, write_buf, sizeof(write_buf));

            bzero(readBuffer, sizeof(readBuffer));
            read(connection_fd, readBuffer, sizeof(readBuffer));
            choice = atoi(readBuffer);

            lseek(file,-sizeof(struct Employee), SEEK_CUR);
            
            if(choice == 1)
            {
                printf("Admin made %d manager\n", id);
                emp.role = 0;            
                write(file, &emp, sizeof(emp));
            }
            else if(choice == 2)
            {
                printf("Admin made %d employee\n", id);
                emp.role = 1;
                write(file, &emp, sizeof(emp));
            }
            close(file);
            
            bzero(write_buf, sizeof(write_buf));
            strcpy(write_buf, "^");
            write(connection_fd, write_buf, sizeof(write_buf));

            bzero(readBuffer, sizeof(readBuffer));
            read(connection_fd, readBuffer, sizeof(readBuffer));
            return ;
        }
    }
    bzero(write_buf, sizeof(write_buf));
    strcpy(write_buf, "Invalid ID^");
    write(connection_fd, write_buf, sizeof(write_buf));

    bzero(readBuffer, sizeof(readBuffer));
    read(connection_fd, readBuffer, sizeof(readBuffer));
    return ;
}