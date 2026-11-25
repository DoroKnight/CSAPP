#include <stdlib.h>
#include <stdio.h>

int main(int argc, char *argv[], char *envp[]) {
    printf("Command-line arguments:\n");
    for (int i = 0; i < argc; i++) {
        printf("\targv[%d]: %s\n", i, argv[i]);
    }
    char **env_ptr = envp;
    int env_index = 0;
    printf("Environment variables:\n");
    while (*env_ptr != NULL) {
        printf("\tenvp[%d]: %s\n", env_index, *env_ptr);
        env_index++;
        env_ptr++;
    } 
    return 0;
}