#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include <string.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <linux/limits.h>


/*
need to find paths in order from /usr/local/bin" -> "/usr/bin" -> "/bin
iterate throguth the array and search at the index 

*/
char* find_command_path(char* cmd) {
    // searching throguh the paths in order, marking last index NULL 
    char* search_paths[] = {"/usr/local/bin", "/usr/bin", "/bin", NULL};
    
    // takes the cmd passed in and looks for the first /
    if (strchr(cmd, '/')) {
        // if we can access the command w/o error we return a copy 
            // used strdup because we only need the cmd copy temporarily   
        if (access(cmd, X_OK) == 0) {
            return strdup(cmd);
        }
        return NULL;
    }
    
    /*
    searching for the commands in each of the paths one by one until we hit null (end of arr)
    and we return the full path of what the user is looking for 
    */
    for (int i = 0; search_paths[i] != NULL; i++) {
        char full_path[PATH_MAX];
        snprintf(full_path, sizeof(full_path), "%s/%s", search_paths[i], cmd);
        if (access(full_path, X_OK) == 0) {
            return strdup(full_path);
        }
    }
    return NULL;
}

int main(int argc, char *argv[]) {
    // Buffer to store user input
    char input[100];  
    char buffer[PATH_MAX];
    // flag for command status 0 = successful 1 = failure 
    int last_cmd_status = 0; 
    int input_fd = STDIN_FILENO;  // Default to stdin
    int interactive = isatty(STDIN_FILENO);

    // If a file argument is provided, open it
    if (argc > 1) {
        input_fd = open(argv[1], O_RDONLY);
        if (input_fd == -1) {
            perror("Failed to open file");
            exit(1);
        }
        // Force batch mode when reading from file
        interactive = 0;  
    }

    if (interactive == 1){
        printf("Welcome to my shell :)\n");
    }

    // Infinite loop until exit
    while (1) {  
        
        // interactive mode prompt 
        if (interactive == 1){
            printf("mysh> ");
            fflush(stdout);
        }
        
        // reading the users input 
        ssize_t bytes_read = read(0, input, sizeof(input) - 1);
        if (bytes_read <= 0) {
            if (bytes_read == 0) {
                break;
            } else {
                // returning error if it cannot be read 
                perror("read");
                break;
            }
        }
        input[bytes_read] = '\0';

        // case for when user presses enter 
        if (bytes_read == 1 && input[0] == '\n') {
           continue;
        }
        
        // Remove newline character
        input[strcspn(input, "\n")] = 0;
        
    /*
    isatty(fd): checks if file descriptor is connected to a terminal
    Returns: 1 if terminal, 0 if file/pipe

    isatty(0): When the user needs to type something 
    isatty(1): When the terminal wants to print something 
    isatty(2): Check if errors are to terminal (user can see)
    */

        char **input_arr = malloc(100 * sizeof(char*));
        // using strtok to isolate the words in the users input, taking in the input and looking to seperate the empty spaces " "
        char *test = strtok(input, " ");
        int i = 0;

        while (test != NULL){

            // adding each word into the array and incremeneting 
            input_arr[i] = test;
            i++;
            // since theres a %s test will return the entire string not just the char 
            test = strtok(NULL, " ");
        }
        // Handling comments 
        for (int j = 0; input_arr[j] != NULL; j++) {
            if (input_arr[j][0] == '#') {
                // set the first # as null 
                input_arr[j] = NULL;  
                break;
            }
        }

        if (input_arr[0] == NULL) {
            free(input_arr);
            // skipping empty cmds
            continue;  
        }
        input_arr[i] = NULL;  // Mark end of array

        // handling comments 
        if (input_arr[0] != NULL && input_arr[0][0] == '#') {
        free(input_arr);
        continue;
        }

        /* Dealing with and or conditionals 
            foo and bar | runs bar only if foo worked 
            foo or bar | runs bar if foo failed 
        */
        /*
        Digging through the users input until the end of the array to find 
        and runs if last_cmd_status 1 
        or runs if last_cmd_status is 0
        */
        if (strcmp(input_arr[0], "and") == 0){
            // and only runs if the previous command worked 
            if (last_cmd_status == 0){
                // shifting every index back to the users commands work now (removing the and from 1st index)
                for (int i = 0;input_arr[i] != NULL; i++){
                    input_arr[i] = input_arr[i + 1];
                }
            } 
        } 

        if (strcmp(input_arr[0], "or") == 0){
            // or only runs if the previous command failed 
            if (last_cmd_status == 1){
                // shifting every index back to the users commands work now (removing the and from 1st index)
                for (int i = 0;input_arr[i] != NULL; i++){
                    input_arr[i] = input_arr[i + 1];
                }   
                // since the array for the users input is in the right order the file will continue on with the rest of the commands
                // 1 : ["or", "foo", NULL]
                // 2 : ["foo", NULL] # now it will exec foo 
            }
        } 


        // tracking the input and output file 
        char *output_file = NULL;
        char *input_file = NULL;
        // since the users command doesnt need to be 1 word like the file it needs an array
        char *user_cmd[50];


        for (int i = 0; input_arr[i] != NULL; i++) {
            // searching for the write into file symbol
            if (strcmp(input_arr[i], ">") == 0) {
                // note down the index of the symbol 
                int symbol_idx = i;
                // since we can have multiple redirections i need to not all the locations where redirections are used 
                for (int j = 0; j < symbol_idx; j++) {
                    user_cmd[j] = input_arr[j];
                }
                // last element in symbol index as NULL so we can track it easier 
                user_cmd[symbol_idx] = NULL;
                // finding the output file since the output file is only one string right after the redirection 
                output_file = input_arr[symbol_idx + 1];
                break;
            }
            // searching for the read from file symbol
            if (strcmp(input_arr[i], "<") == 0) {
                int symbol_idx = i;
                for (int j = 0; j < symbol_idx; j++) {
                    user_cmd[j] = input_arr[j];
                }
                user_cmd[symbol_idx] = NULL;
                input_file = input_arr[symbol_idx + 1];
                break;
            }
        }


        /*
        we need n pipes and n + 1 processes 
        security : check if each pipe has a word index before and after since we cannot do ||
        */

        // tracks pipes found 
        int pipe_count = 0;
        // tracks pipe indexes 
        int pipe_idx[50]; 
        
        // searching through the array for all the pupes 
        for (int i = 0; input_arr[i] != NULL; i++){
            if (strcmp(input_arr[i], "|") == 0 ){
                // increase the pipe count when pipe is found 
                pipe_count++;
                // since arr is 0 idx we can save the index at pipe_count - 1
                pipe_idx[pipe_count - 1] = i;
            }
        }

        // checking if theres a pipe before entering this loop
        if (pipe_count > 0) {
            // looking throguh each pipe location 
            for (int j=0; j < pipe_count; j++){
                int idx = pipe_idx[j];
                // checking word to the left of the pipe
                int check_left_pipe = (strcmp(input_arr[idx - 1], "|") == 0);
                // checking word to the right of the pipe
                int check_right_pipe = (strcmp(input_arr[idx + 1], "|") == 0);
                // if there are n pipes and processes 
                if (check_left_pipe || check_right_pipe){
                    printf("There are the same number of pipes as processes.\n");
                    printf("Hint: There should be a process to the left and right of every pipe.\n");
                    continue;
                } else {
                    // create fd for pipe (0 : read, 1 : write, 2 : \0)
                    int pipefd[2];
                    // checking for error 
                    if (pipe(pipefd) == -1) {
                        perror("pipe failed");
                        continue;
                    }

                    /*
                    we need 2 forks 
                    since pipe is a virtual memory bridge for processes we need to pull the process from the left of the pipe and the right
                    */

                    pid_t pid1 = fork();

                    // child case 
                    if (pid1 == 0) {
                        // close the reading fd 
                        close(pipefd[0]);
                        // write into writing fd then close 
                        dup2(pipefd[1], STDOUT_FILENO);
                        close(pipefd[1]);
                        
                        // finding index of the command based based on the location of the pipe 
                        char *cmd1[50];
                        int cmd1_idx = 0;
                        // finding the idx of the users command based on the pip location(s)
                        for (int k = 0; k < idx; k++) {
                            cmd1[cmd1_idx++] = input_arr[k];
                        }
                        // setting last inde to NULL for easier tracking 
                        cmd1[cmd1_idx] = NULL;

                        char* cmd_path1 = find_command_path(cmd1[0]);
                        // if theres a command we execute it and free 
                        if (cmd_path1 != NULL) {
                            execv(cmd_path1, cmd1);
                            free(cmd_path1);  
                        } else {
                            perror("exec failed");
                            exit(1);
                        }
                    }

                    pid_t pid2 = fork();
                    if (pid2 == 0) {
                        close(pipefd[1]);
                        dup2(pipefd[0], STDIN_FILENO);
                        close(pipefd[0]);
                        
                        char *cmd2[50];
                        int cmd2_idx = 0;
                        for (int k = idx + 1; input_arr[k] != NULL; k++) {
                            cmd2[cmd2_idx++] = input_arr[k];
                        }
                        cmd2[cmd2_idx] = NULL;
                        
                        char* cmd_path2 = find_command_path(cmd2[0]);
                        if (cmd_path2 != NULL) {
                            execv(cmd_path2, cmd2);
                            free(cmd_path2);  
                        } else {
                            perror("exec failed");
                            exit(1);
                        }
                    }

                    close(pipefd[0]);
                    close(pipefd[1]);
                    waitpid(pid1, NULL, 0);
                    waitpid(pid2, NULL, 0);
                }
            }
            continue;
        }
        // checking if we at least have an output or input file 
        else if (output_file != NULL || input_file != NULL) {
            /* 
            if so we fork and in the child we check which one(s) we have 
            so we can write/read into the file depending on the files cmd placement
            */
            pid_t pid = fork();

            //child 
            if (pid == 0) {
                if (output_file != NULL) {
                    // wrtie
                    int fd = open(output_file, O_WRONLY|O_CREAT|O_TRUNC, 0640);
                    dup2(fd, 1);
                    close(fd);
                }

                if (input_file != NULL) {
                    // read
                    int fd = open(input_file, O_RDONLY);
                    dup2(fd, 0);
                    close(fd);
                }
                
                // assigning and finding the cmd path via cmd path function 
                char* cmd_path = find_command_path(user_cmd[0]);
                // since the last element is NULL if we have no elements its null othersise there are values
                if (cmd_path != NULL) {
                    // executing the cmd path + users cmd 
                    execv(cmd_path, user_cmd);
                    free(cmd_path);
                } else {
                    perror("exec failed");
                    exit(1);
                }
            } else {
                waitpid(pid, NULL, 0);
            }
        }
        else {
            // handling external commands like ls
                pid_t pid = fork();
                
                // fork child since id is always 0 
                if (pid == 0) {
                    char* cmd_path = find_command_path(input_arr[0]);
                    if (cmd_path != NULL) {
                    execv(cmd_path, input_arr);
                    free(cmd_path);
                } else {
                    printf("Command not found: %s\n", input_arr[0]);
                    exit(1);
                }
                } else {
                    // parent waits for child 
                    int status;
                    waitpid(pid, &status, 0);
                    last_cmd_status = WEXITSTATUS(status);
            }
            continue;
        }

        if (input_arr[0] != NULL) {
            if (strcmp(input_arr[0], "pwd") == 0 || 
                strcmp(input_arr[0], "cd") == 0 || 
                strcmp(input_arr[0], "which") == 0 ||
                strcmp(input_arr[0], "echo") == 0 ||
                strcmp(input_arr[0], "exit") == 0 ||
                strcmp(input_arr[0], "die") == 0) {

                if (strcmp(input_arr[0], "pwd") == 0){
                    if (input_arr[1] != NULL){
                        // failure 
                        last_cmd_status = 1;
                        printf("pwd has too many arguments.\n");
                    }else {
                        // success
                        if (getcwd(buffer,sizeof(buffer))){
                            last_cmd_status = 0;
                            printf("%s\n", buffer); 
                        }
                    }
                }
                
                if (strcmp(input_arr[0], "exit") == 0){  // FIXED: was input, now input_arr[0]
                    if (input_arr[1] != NULL){
                        // failure 
                        last_cmd_status = 1;
                        printf("exit has too many arguments.\n");
                    } else {
                        last_cmd_status = 0;
                        break;
                    }
                }

                if (strcmp(input_arr[0], "die") == 0){
                    // storing count for last index 
                    int count; 
                    // checking if next word is empty since the array ends in NULL & (since the document doesnt specify looking for quotes I can jump to the err msg)
                    if (input_arr[1] == NULL){
                        last_cmd_status = 1;
                        printf("die command has no error message. ");
                    }
                    
                    // if there is an argument i want to get that argument from the die cmd
                    
                    for (int i = 0;input_arr[i] != NULL; i++){
                        count = i;
                    }
                    
                    // printing block 
                    for (int j = 0; j<count; j++){
                        printf("%s ", input_arr[j+1]);
                    }
                    // Newline after the complete message
                    printf("\n");  
                    // termination with failure
                    exit(1);
                }

                if (strcmp(input_arr[0], "cd") == 0){
                    // 0 = no error 1 = error | reprompts the user after the failure instead of exiting 
                    int error = 0; 
                    // checking for too many arguments 
                    if (input_arr[2] != NULL) {
                            last_cmd_status = 1;
                            printf("Incorrect Syntax: cd should only have one argument.");
                            error = 1; 
                        }
                    // checking if there is a another word because the array ends in NULL 
                    if (input_arr[1] != NULL && error == 0){
                        // chdir returns 0 (works) -1 (fails)
                        if (chdir(input_arr[1]) == 0){
                            last_cmd_status = 0;
                            // works
                    } else {
                            last_cmd_status = 1;
                            printf("The file or directory does no exist.\n");
                            }
                    }else {
                        last_cmd_status = 1;
                        printf("Incorrect Syntax: cd should have an argument\n");
                    }
                }

                if (strcmp(input_arr[0], "echo") == 0){
                    int count; 
                    
                    // Count tokens 
                    for (int i = 0; input_arr[i] != NULL; i++){
                        count = i;
                    }
                    
                    // Print all arguments 
                    for (int j = 0; j < count; j++){
                        last_cmd_status = 0;
                        printf("%s ", input_arr[j+1]);  
                    }
                    printf("\n");  
                }

                if (strcmp(input_arr[0], "which") == 0){
                    // error handling | 0 = success 1 = fail
                    int error = 0; 
                    // found path flag 
                    int found = 0;
                    // checking for no arguments or too many arguments
                    if (input_arr[1] == NULL || input_arr[2] != NULL){
                        // return error message | raise the flag
                        last_cmd_status = 1;
                        error = 1;
                        printf("Syntax Error : which only takes one argument (the path your looking for)\n");
                    }
                    if (input_arr[1] != NULL && error == 0){
                        
                        char buffer[128];
                        // "/usr/local/bin/userfile"
                        //hardcode the paths and append the users desired path at the end 
                        snprintf(buffer, sizeof(buffer), "/usr/local/bin/%s", input_arr[1]);
                        // snprintf returns an int that we dont need but buffer holds the path we need 
                        // using F_OK since it checks if the file exists 
                        if (access(buffer, F_OK) == 0 && found == 0){
                            // printing path if found 
                            found = 1;
                            printf("%s\n", buffer);
                        }
                        // "/usr/bin/userfile" 
                        snprintf(buffer, sizeof(buffer), "/usr/bin/%s", input_arr[1]);
                        if (access(buffer, F_OK) == 0 && found == 0){
                            found = 1;
                            printf("%s\n", buffer);
                        }
                        // "/bin/userfile"
                        snprintf(buffer, sizeof(buffer), "/bin/%s", input_arr[1]);
                        if (access(buffer, F_OK) == 0 && found == 0){
                            found = 1;
                            printf("%s\n", buffer);
                        }
                        if (found) {
                            last_cmd_status = 0;  
                        } else {
                            last_cmd_status = 1;  
                        }
                    } 
                }
                continue;
            }
        }
        free(input_arr);
    }
    
    if (interactive) {
        printf("\nSee you later! \n");
    }
    return 0;
}