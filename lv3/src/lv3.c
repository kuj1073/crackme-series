#include <stdio.h>
#include <string.h>
#define SIZE 18

int check_answer(char input[]){
    if(input[0] != 'A') return 0;
    if(input[1] != 'S') return 0;
    if(input[2] != 'C') return 0;
    if(input[3] != '{') return 0;
    if((input[4] + input[6]) != 126) return 0;
    if((input[5] ^ input[9]) != 103) return 0;
    if((input[6] - input[10]) != -42) return 0;
    if((input[7] ^ input[14] * 2) != 241) return 0;
    if((input[8] * input[12]) != 7020) return 0;
    if((input[9] + input[16] ^ input[7]) != 218) return 0;
    if((input[10] - input[11]) != 43) return 0;
    if((input[11] + input[4] - input[5]) != 41) return 0;
    if((input[12] * input[15] ^ input[8]) != 4048) return 0;
    if((input[13] - input[4] - input[5]) != -74) return 0;
    if((input[14] ^ input[13] + input[12]) != 246) return 0;
    if((input[15] - input[4] ^ input[10]) != -75) return 0;
    if((input[16] * input[10] + input[4]) != 7863) return 0;
    if(input[17] != '}') return 0;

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