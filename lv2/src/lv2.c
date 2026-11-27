#include <stdio.h>
#include <string.h>
#define SIZE 34

int check_answer(char input[]){
    unsigned char answer[SIZE] = {0x41, 0x4f, 0x3b, 0x6f, 0x44, 0x5e, 0x5d, 0x5f, 0x3f, 0x25, 0x5b, 0x33, 0x3d, 0x4d, 0x27, 0x2a, 0xf0, 0x10, 0x17, 0x2a, 0x2a, 0xe6, 0x32, 0xe1, 0x35, 0x29, 0xf7, 0x29, 0x1e, 0xd1, 0xf, 0x1d, 0xf2, 0xf9};
    for(int i = 0; i < SIZE; i++){
        if((unsigned char)((input[i] ^ i) - 3 * i) != answer[i]){
            return 0;
        }
    }
    return 1;
}

int main(void){
    char input[64];
    printf("정답을 입력해보세요: ");
    scanf("%63s", input);
    size_t len = strlen(input);
    if(len != SIZE){
        printf("길이가 틀려요!\n");
        return 0;
    }

    int result = check_answer(input);
    if(result){
        printf("Correct!!\n");
    }
    else{
        printf("Wrong!!\n");
    }

    return 0;
}