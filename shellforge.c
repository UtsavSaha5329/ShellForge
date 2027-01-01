#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <limits.h>
#include <errno.h>
#include <fcntl.h>
typedef struct list //List structure to explain commands and their execution
{
    char *comm[15]; //array of strings to hold command execution order
    char *args[20];//string to hold arguments set
    char exit[3];//string to store conditional execution operators
    struct list *next; //pointer to the next command in the list
}list;
char *argv[20];int argc;
int status=0,freed=0;extern char **environ; //global variables to hold the command and its arguments
int input(char **command,ssize_t *len)
{
    size_t cap=0; //capacity of the command buffer
    (*len)=getline(command,&cap,stdin);//read the command from stdin
    if(*len!=-1) 
    {
        //remove the newline character from the command
        if((*len)>0 && (*command)[(*len)-1]=='\n') (*command)[(*len)-1]='\0'; 
    }
    else return 0; //return 0 if getline fails
    if((*len)<=1) return 0; //return 0 if the command is empty
    freed=0;return 1; //return 1 if the command is read successfully
}
void tokenize(char *line, ssize_t len)
{   
    for(int i=0;i<argc;i++) free(argv[i]); //free previously allocated memory for argv
    for(int i=0;i<20;i++) 
    {
        argv[i]=malloc(4); //allocate memory for argv
        if(!argv[i]) {fprintf(stderr,"Memory allocation failed\n");status=1;return;}//if realloc fails, print error message and exit
    }
    argc=0;
    int k=0,ctr=4,dquote=0,squote=0; 
    for(ssize_t i=0;i<len && argc<19;i++)
    {
        if(line[i]=='"') //check for double quotes
            if(squote) argv[argc][k++]=line[i];//if inside single quotes, treat double quotes as normal character
            else if(dquote) dquote=0;//if inside double quotes, close the double quotes
            else dquote=1;//if not inside any quotes, open double quotes
        else if(line[i]=='\'') //check for single quotes
            if(dquote) argv[argc][k++]=line[i];//if inside double quotes, treat single quotes as normal character
            else if(squote) squote=0;//if inside single quotes, close the single quotes
            else squote=1;//if not inside any quotes, open single quotes
        else if(line[i]=='\\') //check for escape character
            if(squote || line[i+1]=='n' || line[i+1]=='0' || line[i+1]=='t' || line[i+1]=='r' || line[i+1]=='b' || line[i+1]=='a' || line[i+1]=='|' || line[i+1]=='v' || line[i+1]=='f') argv[argc][k++]=line[i];//if inside single quotes, treat escape character as normal character
            else if(i+1<len) argv[argc][k++]=line[++i];//if not inside any quotes, treat the next character as normal character
            else {fprintf(stderr,"Error: Invalid escape sequence\n");status=1;return;}//if escape character is at the end of the line, print error message
        else if(squote || dquote) argv[argc][k++]=line[i];//if inside quotes, treat the character as normal character
        else if(line[i]==' ' || line[i]=='\0')//check for space character
            if(!dquote && !squote && k) {argv[argc][k]='\0';argc++;k=0;ctr=4;}//if not inside quotes and k is not zero, terminate the current argument and move to the next argument
            else if(!k) continue;//if not inside quotes and k is zero, ignore the space character
            else argv[argc][k++]=line[i];//if inside quotes, treat the space character as normal character
        //check for special characters and handle them accordingly
        else if(i+2<len && line[i]=='2' && line[i+1]=='>' && line[i+2]=='>') {if(k) {argv[argc][k]='\0';argc++;k=0;ctr=4;}argv[argc][0]='2';argv[argc][1]='>';argv[argc][2]='>';argv[argc][3]='\0';argc++;k=0;ctr=4;i+=2;}
        else if(i+1<len && line[i]=='&' && line[i+1]=='&') {if(k) {argv[argc][k]='\0';argc++;k=0;ctr=4;}argv[argc][0]='&';argv[argc][1]='&';argv[argc][2]='\0';argc++;k=0;ctr=4;i+=1;}
        else if(i+1<len && line[i]=='|' && line[i+1]=='|') {if(k) {argv[argc][k]='\0';argc++;k=0;ctr=4;}argv[argc][0]='|';argv[argc][1]='|';argv[argc][2]='\0';argc++;k=0;ctr=4;i+=1;}
        else if(i+1<len && line[i]=='>' && line[i+1]=='>') {if(k) {argv[argc][k]='\0';argc++;k=0;ctr=4;}argv[argc][0]='>';argv[argc][1]='>';argv[argc][2]='\0';argc++;k=0;ctr=4;i+=1;}
        else if(i+1<len && line[i]=='2' && line[i+1]=='>') {if(k) {argv[argc][k]='\0';argc++;k=0;ctr=4;}argv[argc][0]='2';argv[argc][1]='>';argv[argc][2]='\0';argc++;k=0;ctr=4;i+=1;}
        else if(line[i]=='&') {if(k) {argv[argc][k]='\0';argc++;k=0;ctr=4;}argv[argc][0]='&';argv[argc][1]='\0';argc++;k=0;ctr=4;}
        else if(line[i]=='<') {if(k) {argv[argc][k]='\0';argc++;k=0;ctr=4;}argv[argc][0]='<';argv[argc][1]='\0';argc++;k=0;ctr=4;}
        else if(line[i]=='>') {if(k) {argv[argc][k]='\0';argc++;k=0;ctr=4;}argv[argc][0]='>';argv[argc][1]='\0';argc++;k=0;ctr=4;}
        else if(line[i]=='|') {if(k) {argv[argc][k]='\0';argc++;k=0;ctr=4;}argv[argc][0]='|';argv[argc][1]='\0';argc++;k=0;ctr=4;}
        else if(line[i]==';') {if(k) {argv[argc][k]='\0';argc++;k=0;ctr=4;}argv[argc][0]=';';argv[argc][1]='\0';argc++;k=0;ctr=4;}
        else argv[argc][k++]=line[i];//if none of the above, treat the character as normal character
        
        if(k+4>=ctr && k) //if k+4 is greater than or equal to ctr and k is not zero, reallocate memory for argv[argc]
        {
            ctr+=ctr-k;//increase ctr by the difference between ctr and k
            char *temp = realloc(argv[argc],ctr);//reallocate memory for argv[argc] with the new size ctr
            if(!temp) {fprintf(stderr,"Memory allocation failed\n");status=1;return;}//if realloc fails, print error message and exit
            argv[argc]=temp;//assign the new memory to argv[argc]
        }
    }
    if(argc<20 && k) {argv[argc][k]='\0';argc++;}//if argc is less than 20 and k is not zero, terminate the current argument and move to the next argument
    if(dquote || squote) {fprintf(stderr,"Error: Unmatched quotes\n");status=1;return;}//if there are unmatched quotes, print error message   
    for(int i=argc;i<20;i++) free(argv[i]);//free the remaining memory allocated for argv
    if(!argc) argv[0]=NULL;
}
list *parse()
{
    list *root=calloc(1,sizeof(list));root->next=NULL;//create a new list node to hold the commands
    root->exit[0]='\0';
    list *ptr=root;//create a pointer to the current list node
    for(int i=0;i<argc;i++)
    {
        if(!strcmp(argv[i],"cd") || !strcmp(argv[i],"exit") || !strcmp(argv[i],"help") || !strcmp(argv[i],"export") || !strcmp(argv[i],"unset") || !strcmp(argv[i],"history") || !strcmp(argv[i],"type") || !strcmp(argv[i],"jobs") || !strcmp(argv[i],"fg") || !strcmp(argv[i],"bg") || !strcmp(argv[i],"alias") || !strcmp(argv[i],"unalias")) 
            ptr->comm[0]="Built-in"; //mark the command as a built-in command
        else ptr->comm[0]="External"; //mark the command as an external command
        ptr->comm[1]=argv[i]; //store the command in the list node
        int k=i;
        while(i+1<argc && strcmp(argv[i+1],";") && strcmp(argv[i+1],"&&") && strcmp(argv[i+1],"||") && strcmp(argv[i+1],"|") && strcmp(argv[i+1],"&") && strcmp(argv[i+1],"<") && strcmp(argv[i+1],">") && strcmp(argv[i+1],">>") && strcmp(argv[i+1],"2>") && strcmp(argv[i+1],"2>>")) i++;
        for(int j=k;j<=i;j++) 
        {
            ptr->args[j-k]=malloc(strlen(argv[j])+1);//allocate memory for each argument
            strcpy(ptr->args[j-k],argv[j]);//copy the argument to ptr->args[j-k]
        }
        ptr->args[i-k+1]=NULL;//terminate the argument list with NULL
        for(int j=++i;j<argc && strcmp(argv[j],";") && strcmp(argv[j],"&&") && strcmp(argv[j],"||") && strcmp(argv[j],"|");j++,i++)
        {
            if(!strcmp(argv[j],"<")) {ptr->comm[3]="input";if(j+1<argc) {ptr->comm[4]=argv[++j];i++;}else fprintf(stderr,"Error: Incomplete Redirection!!");}//if the current argument is an input redirection operator, store the input file in the list node
            if(!strcmp(argv[j],">")) {ptr->comm[5]="output";if(j+1<argc) {ptr->comm[6]=argv[++j];i++;}else {fprintf(stderr,"Error: Incomplete Redirection!!");status=1;return root;}}//if the current argument is an output redirection operator, store the output file in the list node
            if(!strcmp(argv[j],">>")) {ptr->comm[7]="append";if(j+1<argc) {ptr->comm[8]=argv[++j];i++;}else {fprintf(stderr,"Error: Incomplete Redirection!!");status=1;return root;}}//if the current argument is an append redirection operator, store the append file in the list node
            if(!strcmp(argv[j],"2>")) {ptr->comm[9]="error";if(j+1<argc) {ptr->comm[10]=argv[++j];i++;}else {fprintf(stderr,"Error: Incomplete Redirection!!");status=1;return root;}}//if the current argument is an error redirection operator, store the error file in the list node
            if(!strcmp(argv[j],"2>>")) {ptr->comm[11]="error_append";if(j+1<argc) {ptr->comm[12]=argv[++j];i++;}    else {fprintf(stderr,"Error: Incomplete Redirection!!");status=1;return root;}}//if the current argument is an error append redirection operator, store the error append file in the list node
            if(!strcmp(argv[j],"&")) {ptr->comm[13]="background";}//if the current argument is a background operator, mark the command as a background command
        }
        ptr->comm[14]=NULL;//terminate the command list with NULL
        if(i<argc && (!strcmp(argv[i],";") || !strcmp(argv[i],"&&") || !strcmp(argv[i],"||") || !strcmp(argv[i],"|"))) //if the current argument is a command separator, create a new list node
        {
            if(!strcmp(argv[i],"|")) {if(i+1<argc) ptr->comm[2]="pipe";else {fprintf(stderr,"Error: Incomplete Pipe!!");status=1;return root;}}//if the current argument is a pipe operator, mark the command as a pipe command
            else if(i+1==argc) {fprintf(stderr,"Error: Incomplete Command!!");status=1;return root;}
            list *temp=calloc(1,sizeof(list));temp->next=NULL;//create a new list node to hold the next command
            temp->exit[0]='\0';
            if(strcmp(argv[i],"|")) strcpy(ptr->exit,argv[i]);
            ptr->next=temp;//link the current list node to the new list node
            ptr=temp;// move the pointer to the new list node
        }
    }
    return root;//return the head of the list
}
void free_comms(list *head)
{
    for(list *ptr=head;ptr!=NULL;)
    {
        list *temp=ptr->next;
        for(int j=0;j<20 && ptr->args[j]!=NULL;j++) free(ptr->args[j]);
        free(ptr);ptr=temp;
    }
    freed=1;
}
list *execute_ext(list *ptr,pid_t pid)
{
    if(pid==0) //if the process is the child process
    {
        if(ptr->comm[3] && !strcmp(ptr->comm[3],"input"))
            {int fd=open(ptr->comm[4],O_RDONLY);if(fd<0){perror("open");_exit(1);} dup2(fd,0);close(fd);}//if the command has an input redirection operator, redirect the input to the specified file
        if(ptr->comm[5] && !strcmp(ptr->comm[5],"output")) 
            {int fd=open(ptr->comm[6],O_WRONLY|O_CREAT|O_TRUNC,0644);if(fd<0){perror("open");_exit(1);} dup2(fd,1);close(fd);}//if the command has an output redirection operator, redirect the output to the specified file
        if(ptr->comm[7] && !strcmp(ptr->comm[7],"append")) 
            {int fd=open(ptr->comm[8],O_WRONLY|O_CREAT|O_APPEND,0644);if(fd<0){perror("open");_exit(1);} dup2(fd,1);close(fd);}//if the command has an append redirection operator, redirect the output to the specified file
        if(ptr->comm[9] && !strcmp(ptr->comm[9],"error")) 
            {int fd=open(ptr->comm[10],O_WRONLY|O_CREAT|O_TRUNC,0644);if(fd<0){perror("open");_exit(1);} dup2(fd,2);close(fd);}//if the command has an error redirection operator, redirect the error to the specified file
        if(ptr->comm[11] && !strcmp(ptr->comm[11],"error_append")) 
            {int fd=open(ptr->comm[12],O_WRONLY|O_CREAT|O_APPEND,0644);if(fd<0){perror("open");_exit(1);} dup2(fd,2);close(fd);}//if the command has an error append redirection operator, redirect the error to the specified file
        execvp(ptr->comm[1],ptr->args);//execute the external command with the arguments
        perror("execvp");//if execvp fails, print error message
        _exit(1);//exit the child process
    }
    else if(pid>0) //if the process is the parent process
    {
        if(ptr->comm[13] && !strcmp(ptr->comm[13],"background")) return ptr;//if the command is not a background command, wait for the child process to finish
        int wstatus;waitpid(pid,&wstatus,0);
        if(!ptr->exit[0] || (ptr->comm[2] && !strcmp(ptr->comm[2],"pipe"))) return ptr;
        if(WIFEXITED(wstatus)) 
        {
            status=WEXITSTATUS(wstatus);
            if(ptr->exit[0] && !strcmp(ptr->exit,"&&")) if(status==0) return ptr; else return ptr->next;
            else if(!strcmp(ptr->exit,"||")) if(status!=0) return ptr; else return ptr->next; 
            else return ptr;
        }
    }
    else {perror("fork");status=1;return ptr;}//if fork fails, print error message
    return ptr;
}
list *execute_builtin(list *head,list *ptr,FILE *hist)  
{
    int inpfd=dup(STDIN_FILENO),opfd=dup(STDOUT_FILENO),errfd=dup(STDERR_FILENO);
    if(ptr->comm[3] && !strcmp(ptr->comm[3],"input"))
        {int fd=open(ptr->comm[4],O_RDONLY);if(fd<0){perror("open");_exit(1);} dup2(fd,0);close(fd);}//if the command has an input redirection operator, redirect the input to the specified file
    if(ptr->comm[5] && !strcmp(ptr->comm[5],"output")) 
        {int fd=open(ptr->comm[6],O_WRONLY|O_CREAT|O_TRUNC,0644);if(fd<0){perror("open");_exit(1);} dup2(fd,1);close(fd);}//if the command has an output redirection operator, redirect the output to the specified file
    if(ptr->comm[7] && !strcmp(ptr->comm[7],"append")) 
        {int fd=open(ptr->comm[8],O_WRONLY|O_CREAT|O_APPEND,0644);if(fd<0){perror("open");_exit(1);} dup2(fd,1);close(fd);}//if the command has an append redirection operator, redirect the output to the specified file
    if(ptr->comm[9] && !strcmp(ptr->comm[9],"error")) 
        {int fd=open(ptr->comm[10],O_WRONLY|O_CREAT|O_TRUNC,0644);if(fd<0){perror("open");_exit(1);} dup2(fd,2);close(fd);}//if the command has an error redirection operator, redirect the error to the specified file
    if(ptr->comm[11] && !strcmp(ptr->comm[11],"error_append")) 
        {int fd=open(ptr->comm[12],O_WRONLY|O_CREAT|O_APPEND,0644);if(fd<0){perror("open");_exit(1);} dup2(fd,2);close(fd);}//if the command has an error append redirection operator, redirect the error to the specified file        
    if(!strcmp(ptr->comm[1],"cd"))
    {
        char curr[PATH_MAX];getcwd(curr,sizeof(curr));
        if(ptr->args[1]==NULL) {char *home=getenv("HOME");chdir(home);setenv("OLDPWD",curr,1);setenv("PWD",home,1);status=0;}
        else if(ptr->args[2]!=NULL) {fprintf(stderr,"cd: Too many arguments\n");status=1;}
        else if(!strcmp(ptr->args[1],"-")) {char *old=getenv("OLDPWD");chdir(old);setenv("OLDPWD",curr,1);setenv("PWD",old,1);fprintf(stdout,"%s\n",old);status=0;}
        else 
        {
            if(chdir(ptr->args[1])==-1) {perror("cd");status=1;}
            else {setenv("OLDPWD",curr,1);setenv("PWD",ptr->args[1],1);status=0;}
        }
    }
            else if(!strcmp(ptr->comm[1],"exit"))
            {
                if(ptr->args[1]==NULL) {free_comms(head);fclose(hist);exit(status);}
                else if(ptr->args[2]!=NULL) {fprintf(stderr,"exit: Too many arguments\n");status=1;}
                else
                {
                    char *rem=NULL;long val=strtol(ptr->args[1],&rem,10);
                    if(rem!=NULL || errno==ERANGE) {fprintf(stderr,"exit: Too many arguments\n");status=1;}
                    free_comms(head);fclose(hist);status=val & 0xFF;
                    exit(status);
                }
            }
            else if(!strcmp(ptr->comm[1],"export"))
            {
                if(ptr->args[1]==NULL) {for(int i=0;environ[i]!=NULL;i++) fprintf(stdout,"%s\n",environ[i]);status=0;}
                else
                {
                    for(int k=1;ptr->args[k]!=NULL;k++)
                    {
                        char *env=malloc(sizeof(char));char *val=malloc(sizeof(char));
                        int i=0;for(;ptr->args[k][i]!='=' && ptr->args[k][i]!='\0';i++) {env[i]=ptr->args[k][i];env=realloc(env,i+2);}env[i]='\0';
                        if(ptr->args[k][i]=='\0') {fprintf(stderr,"Error: Expected VAR=VAL\n");free(env);free(val);status=1;}
                        int j=strlen(env);i++;for(;ptr->args[k][i]!='\0';i++) {val[i-j-1]=ptr->args[k][i];val=realloc(val,i-j+1);}val[i-j-1]='\0';
                        setenv(env,val,1);free(env);free(val);status=0;
                    }
                }
            }
            else if(!strcmp(ptr->comm[1],"unset"))
            {
                if(ptr->args[1]!=NULL) 
                {
                    for(int i=1;ptr->args[i]!=NULL;i++) 
                    {
                        if(unsetenv(ptr->args[i])!=0) {fprintf(stderr,"unset: '%s': not a valid identifier\n",ptr->args[i]);status=1;}
                        else status=0;
                    }
                }
            }
            else if(!strcmp(ptr->comm[1],"history"))
            {
                if(hist==NULL) {status=1;fprintf(stdout,"\n");}
                char *cmd=NULL;size_t len=0;int cmdnum=0;
                fseek(hist,0,SEEK_SET);
                while(getline(&cmd,&len,hist)!=-1) fprintf(stdout,"%d. %s",++cmdnum,cmd);
                free(cmd);status=0;
            }
            else if (!strcmp(ptr->comm[1], "help"))
            {
                fprintf(stdout,"Built-in Commands:\n");
                fprintf(stdout,"  cd [dir]            - Change the current working directory (defaults to HOME, '-' for OLDPWD).\n");
                fprintf(stdout, "  exit [status]       - Terminate the shell with an optional exit status (0-255).\n");
                fprintf(stdout,"  export [VAR=VAL...] - Display all exported environment variables or set new ones.\n");
                fprintf(stdout,"  unset [VAR...]      - Remove one or more environment variables from the shell.\n");
                fprintf(stdout,"  history             - Display the numbered list of previously entered commands.\n");
                fprintf(stdout,"  help                - Display this help menu.\n\n");
                fprintf(stdout,"External Commands:\n");
                fprintf(stdout,"  ls [options] [dir]  - List files and directories in the specified path.\n");
                fprintf(stdout,"  pwd                 - Print the absolute path of the current working directory.\n");
                fprintf(stdout,"  mkdir [dir...]      - Create one or more new directories.\n");
                fprintf(stdout,"  rmdir [dir...]      - Remove empty directories.\n");
                fprintf(stdout,"  touch [file...]     - Create empty files or update file timestamps.\n");
                fprintf(stdout,"  cp [src] [dest]     - Copy files or directories from source to destination.\n");
                fprintf(stdout,"  mv [src] [dest]     - Move or rename files and directories.\n");
                fprintf(stdout,"  rm [options] [file] - Remove files or directories.\n");
                fprintf(stdout,"  cat [file...]       - Concatenate and display file contents on standard output.\n");
                fprintf(stdout,"  head [file]         - Output the first 10 lines (or specified count) of a file.\n");
                fprintf(stdout,"  tail [file]         - Output the last 10 lines (or specified count) of a file.\n");
                fprintf(stdout,"  less [file]         - View file contents interactively one screen at a time.\n");
                fprintf(stdout,"  grep [pattern] [f]  - Search for lines matching a text or regex pattern.\n");
                fprintf(stdout,"  find [path] [expr]  - Search for files and directories in a directory hierarchy.\n");
                fprintf(stdout,"  wc [file...]        - Count lines, words, and bytes in files.\n");
                fprintf(stdout,"  sort [file...]      - Sort lines of text files alphabetically or numerically.\n");
                fprintf(stdout,"  chmod [mode] [file] - Change file or directory access permissions.\n");
                fprintf(stdout,"  chown [owner] [f]   - Change file or directory user and group ownership.\n");
                fprintf(stdout,"  ps [options]        - Display a snapshot of currently running processes.\n");
                fprintf(stdout,"  kill [pid]          - Send a signal (default SIGTERM) to terminate a process by PID.\n");
                fprintf(stdout,"  df [options]        - Report filesystem disk space usage.\n");
                fprintf(stdout,"  man [command]       - Display the system manual page for a given command.\n");
                status = 0;
            }
            dup2(inpfd,STDIN_FILENO);dup2(opfd,STDOUT_FILENO);dup2(errfd,STDERR_FILENO);
            close(inpfd);close(opfd);close(errfd);
            if(!ptr->exit[0] || (ptr->comm[2] && !strcmp(ptr->comm[2],"pipe"))) return ptr;
            if(ptr->exit[0] && !strcmp(ptr->exit,"&&")) if(status==0) return ptr; else return ptr->next;
            else if(!strcmp(ptr->exit,"||")) if(status!=0) return ptr; else return ptr->next;
            else return ptr;
        }
int main()
{
    FILE *file=fopen(".history.txt","a+");
    while(1)
    {
        printf("\033[1;36mShellForge> \033[0m");fflush(stdout);
        char *command=NULL;ssize_t len=0;int freed=0;
        if(input(&command,&len)) tokenize(command,len);
        else continue;
        if(status) continue;
        if(argv[0] && argv[0][0]!='\0') {fprintf(file,"%s\n",command);fflush(file);}
        else continue;
        free(command);
        list *head=parse();if(status) {free_comms(head);continue;}
        for(list *ptr=head;ptr!=NULL;ptr=ptr->next) 
        {
            if(ptr->comm[2] && !strcmp(ptr->comm[2],"pipe"))
            {
                int pipefd[2];
                if(pipe(pipefd)==-1) {perror("pipe");status=1;break;}
                pid_t pid1=fork();
                if(pid1==0) 
                {
                    dup2(pipefd[1],STDOUT_FILENO);
                    close(pipefd[0]);close(pipefd[1]);
                    if(!strcmp(ptr->comm[0],"External")) execute_ext(ptr,pid1);
                    else if(!strcmp(ptr->comm[0],"Built-in")) {execute_builtin(head,ptr,file);exit(status);}
                }
                if(status && !ptr->exit[0]) {free_comms(head);status=0;break;}
                ptr=ptr->next;
                pid_t pid2=fork();
                if(pid2==0) 
                {
                    dup2(pipefd[0],STDIN_FILENO);
                    close(pipefd[0]);close(pipefd[1]);
                    if(!strcmp(ptr->comm[0],"External")) execute_ext(ptr,pid2);
                    else if(!strcmp(ptr->comm[0],"Built-in")) {execute_builtin(head,ptr,file);exit(status);}
                }
                if(status && !ptr->exit[0]) {free_comms(head);status=0;break;}
                close(pipefd[0]);close(pipefd[1]);
                int wstatus;waitpid(pid1,NULL,0);waitpid(pid2,&wstatus,0);
                if(WIFEXITED(wstatus)) status=WEXITSTATUS(wstatus);
                if(ptr->exit[0] && !strcmp(ptr->exit,"&&")) {if(status!=0) {ptr=ptr->next;}}
                else if(!strcmp(ptr->exit,"||")) {if(status==0) ptr=ptr->next;}
                continue;
            }
            if(!strcmp(ptr->comm[0],"External")) {pid_t pid=fork();ptr=execute_ext(ptr,pid);}
            else if(!strcmp(ptr->comm[0],"Built-in")) ptr=execute_builtin(head,ptr,file);
            if(status && !ptr->exit[0]) {free_comms(head);status=0;break;}
        }
        if(!freed) {free_comms(head);status=0;}
    }
}