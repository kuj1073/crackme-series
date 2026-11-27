# Lv2 write-up

> 정답이 포함되어 있습니다. 먼저 `bin/lv2`만으로 풀어본 뒤에 읽는 것을 권장합니다.

## 문제 정보

| 항목 | 내용 |
|---|---|
| 파일 | `bin/lv2` (ELF 64-bit, x86-64, PIE, 동적 링크, strip 안 함) |
| 빌드 | `gcc -O0 -o bin/lv2 src/lv2.c` |
| 목표 | `Correct!!`가 출력되는 입력 찾기 |
| 핵심 기법 | 키를 XOR·뺄셈으로 변환한 바이트 배열로만 저장, 한 글자씩 비교 |
| 배우는 것 | 검사식 읽고 역연산하기, 1바이트 오버플로 처리, 바이너리 패치로 분기 우회 |

```
$ ./bin/lv2
정답을 입력해보세요: wrong
길이가 틀려요!
$ ./bin/lv2
정답을 입력해보세요: 1111111111111111111111111111111111
Wrong!!
```

![실행 화면](images/01-run-test.png)

## 설계 의도

Lv1은 키가 평문 문자열이라 문자열 검색만으로 풀렸다. Lv2는 **검사 로직을 읽고 거꾸로 계산해야** 풀리게 만들었다.

- 키를 문자열로 두지 않고, 각 글자를 `(c ^ i) - 3*i`로 변환한 결과(34바이트)만 배열로 넣었다. `strings`나 Defined Strings로는 키가 보이지 않는다.
- XOR만 쓰면 아는 글자(`ASC{`) 하나로 XOR 키가 바로 나오기 때문에, 위치 `i`에 따라 달라지는 XOR과 뺄셈을 섞었다.
- 각 글자는 자기 위치의 값으로만 결정된다. 글자끼리 얽히지 않아 한 글자씩 역연산할 수 있다. 여러 조건이 얽혀 손으로 풀기 어려운 문제는 Lv3에서 다룬다.
- 입력 길이를 먼저 검사한다(34글자). 길이가 다르면 `길이가 틀려요!`를 출력한다. 푸는 사람에게 길이 힌트도 된다.
- 변환 결과는 1바이트(`unsigned char`)로 잘라 비교한다. 그래서 역연산할 때도 1바이트 범위를 넘는 값을 처리해야 한다.
- Lv1과 같이 `-O0`, strip 안 함, 동적 링크로 빌드했다.

변환 배열은 정답 문자열에 같은 식을 적용해서 만들었다.

```c
// 검사 부분 (src/lv2.c)
for (int i = 0; i < SIZE; i++) {
    if ((unsigned char)((input[i] ^ i) - 3 * i) != answer[i]) {
        return 0;
    }
}
return 1;
```

## 풀이 1: 정적 분석 (Ghidra)

### 1) 출력 문자열에서 시작하기

Window → Defined Strings에서 `Wrong!!`을 검색한다. Lv1과 달리 `ASC{`로 시작하는 문자열은 어디에도 없다.

![Defined Strings](images/02-defined-strings.png)

`Wrong!!`을 더블클릭해 Listing으로 간 뒤, 우클릭 → References → Show References To Address로 이 문자열을 쓰는 곳을 찾는다.

![Show References](images/03-show-references.png)
![References 창](images/04-references-window.png)

### 2) main 디컴파일 확인

```c
printf(&DAT_00102008);
__isoc99_scanf(&DAT_00102027, local_58);
sVar2 = strlen(local_58);
if (sVar2 == 0x22) {
    iVar1 = check_answer(local_58);
    if (iVar1 == 0) {
        puts("Wrong!!");
    }
    else {
        puts("Correct!!");
    }
}
else {
    puts(&DAT_0010202c);
}
```

![main 디컴파일](images/05-decompile-main.png)

- 입력 길이가 `0x22`(34)가 아니면 바로 `DAT_0010202c`(`길이가 틀려요!`)를 출력한다.
- 34글자면 `check_answer`가 검사하고, 반환값이 0이면 `Wrong!!`, 아니면 `Correct!!`다.
- 한글 문자열(`정답을 입력해보세요:`, `길이가 틀려요!`)은 Ghidra가 문자열로 자동 인식하지 못해 `DAT_`로 표시된다. 그래서 Defined Strings에서도 보이지 않는다.

### 3) check_answer 디컴파일 확인

처음 열면 배열이 `char local_38[40]`으로 잡혀서 값이 글자와 음수가 섞여 보인다.

```c
local_38[0] = 'A';
local_38[1] = 'O';
local_38[2] = ';';
...
local_38[0x10] = -0x10;
local_38[0x11] = '\x10';
...
local_38[0x15] = -0x1a;
```

![check_answer 디컴파일 (리타입 전)](images/06-check-answer-before.png)

```c
local_3c = 0;
do {
    if (0x21 < local_3c) {
        uVar1 = 1;
        ...
        return uVar1;
    }
    if ((byte)((*(byte *)(param_1 + local_3c) ^ (byte)local_3c) + (byte)local_3c * -3) !=
        local_38[local_3c]) {
        uVar1 = 0;
        goto LAB_00101277;
    }
    local_3c = local_3c + 1;
} while (true);
```

![check_answer 반복문 (리타입 전)](images/07-check-answer-loop-before.png)

`char`는 부호 있는 1바이트라서 127을 넘는 값(`0xf0`)이 음수(`-0x10`)로 보이는 것이다. 소스에서는 `unsigned char` 배열이었지만, 컴파일되면 부호 정보가 사라져 Ghidra가 `char`로 추정했다.

### 4) 타입과 이름 정리

`local_38` 우클릭 → Retype Variable → `byte[40]`으로 바꾸면 모든 값이 `0x00`~`0xff` 범위의 부호 없는 값으로 보인다. 이어서 이름도 바꾼다(`local_38` → `answer`, `local_3c` → `i`).

![Retype](images/08-retype-byte.png)

```c
if ((byte)((*(byte *)(param_1 + i) ^ (byte)i) + (byte)i * -3) != answer[i]) {
    uVar1 = 0;
    goto LAB_00101277;
}
```

![check_answer 디컴파일 (정리 후)](images/09-check-answer-after.png)

정리하면 검사식은 다음과 같다.

```
(byte)((input[i] ^ i) - 3*i) == answer[i]     (i = 0 ~ 33)
```

- `+ (byte)i * -3`은 `- 3*i`를 컴파일러가 바꿔 쓴 것이다.
- 식 전체를 감싼 `(byte)`가 "결과를 1바이트로 자른다"는 표시다. 역연산할 때 이 부분을 놓치면 안 된다.

### 참고: 배열이 저장된 방식

`answer`는 지역 배열이라 `.rodata` 같은 데이터 영역에 따로 있지 않고, 함수가 시작할 때 스택에 직접 써진다. Listing을 보면 8바이트씩 묶어서 쓴다.

```
MOV  RAX, 0x5f5d5e446f3b4f41      ; answer[0..7]
MOV  RDX, 0x2a274d3d335b253f      ; answer[8..15]
...
MOV  word ptr [RBP + -0x10], 0xf9f2   ; answer[32..33]
```

x86-64는 리틀 엔디언이라 `0x5f5d5e446f3b4f41`은 메모리에 `41 4f 3b 6f 44 5e 5d 5f` 순서로 놓인다. Listing에서 직접 배열을 복원하려면 바이트 순서를 뒤집어 읽어야 한다. Ghidra 디컴파일러는 이를 한 칸씩 풀어서 보여준다.

### 5) 역연산

검사식을 거꾸로 풀면 다음과 같다.

```
answer[i] = ((c ^ i) - 3*i) & 0xff
→ c = ((answer[i] + 3*i) & 0xff) ^ i
```

```python
# solve.py
answer = [0x41, 0x4f, 0x3b, 0x6f, 0x44, 0x5e, 0x5d, 0x5f, 0x3f, 0x25, 0x5b, 0x33,
          0x3d, 0x4d, 0x27, 0x2a, 0xf0, 0x10, 0x17, 0x2a, 0x2a, 0xe6, 0x32, 0xe1,
          0x35, 0x29, 0xf7, 0x29, 0x1e, 0xd1, 0xf, 0x1d, 0xf2, 0xf9]

for i in range(34):
    print(chr(((answer[i] + 3 * i) & 0xff) ^ i), end='')
```

> **참고: `& 0xff`가 필요한 이유**
> C에서는 결과를 1바이트로 잘랐기 때문에, 만들 때 음수가 된 값은 256을 더한 값으로 저장되었다. 예를 들어 16번째 글자 `'0'`(0x30)은 `(0x30 ^ 16) - 48 = 32 - 48 = -16`이고, 1바이트로 잘려 `0xf0`(240)이 되었다.
> 파이썬 정수는 크기 제한이 없어서 이렇게 자동으로 잘리지 않는다. `& 0xff` 없이 계산하면 `240 + 48 = 288`이 그대로 남아 `288 ^ 16 = 304` → `chr(304)` = `İ` 같은 엉뚱한 글자가 나온다. 만들 때 1바이트를 넘었던 자리(16, 21, 23, 26, 29, 32, 33번째)만 정확히 깨진다.

![solve.py 실행](images/10-solve-py.png)

```
$ ./bin/lv2
정답을 입력해보세요: ASC{This_Is_my_X0R_pr0b1em_an5wer}
Correct!!
```

![정답 확인](images/11-correct.png)

### 소스와 디컴파일 결과의 차이

| 소스 | 디컴파일 | 이유 |
|---|---|---|
| `unsigned char answer[SIZE] = {...}` | `char local_38[40]` + 한 칸씩 대입 | 배열 크기·부호 정보가 사라짐. 실제로는 8바이트씩 묶어 스택에 씀 |
| `for` 반복문 | `do { ... } while (true)` + `goto` | 조건 검사와 `return`이 반복문 중간에 섞여 Ghidra가 다른 형태로 복원 |
| `- 3 * i` | `+ (byte)i * -3` | 같은 계산을 곱셈으로 표현 |
| `(unsigned char)(...)` | `(byte)(...)` | Ghidra에서 부호 없는 1바이트 타입 이름은 `byte` |
| `char input[]` | `long param_1` | 포인터 타입 정보가 사라져 8바이트 정수로 추정 |
| `SIZE` (34) | `0x22`, `0x21 < i` | `#define` 상수는 컴파일 때 숫자로 바뀜. `i < 34`가 `33 < i`일 때 종료로 바뀜 |
| `printf("정답을...")` | `printf(&DAT_00102008)` | 한글(UTF-8) 문자열을 자동으로 문자열로 인식하지 못함 |

## 풀이 2: 동적 분석 (Ghidra 디버거)

환경: WSL Ubuntu, Ghidra 12.1.4 디버거 + GDB(pwndbg)

정적 분석에서 읽은 검사식이 실제 실행에서도 그대로인지 확인한다.

### 1) 비교 명령에 브레이크포인트

`check_answer`에서 한 글자를 비교하는 명령은 다음 부분이다.

```
00101251  SUB   EDX, EAX                 ; (input[i] ^ i) - 3*i
...
00101258  MOVZX EAX, byte ptr [RBP + RAX*1 + -0x30]   ; answer[i]
0010125d  CMP   DL, AL                   ; 아래 1바이트끼리 비교
0010125f  JZ    LAB_00101268             ; 같으면 다음 글자로
00101261  MOV   EAX, 0x0                 ; 다르면 0을 반환
```

`CMP DL, AL`에서 비교하는 것은 DL과 AL, 즉 레지스터의 **아래 1바이트**뿐이다. 소스의 `(unsigned char)` 형변환이 이렇게 구현된다.

디버거 툴바의 gdb 런처로 `lv2`를 실행(`starti`)한 뒤 `0010125d`에 브레이크포인트를 건다. 실행 중에는 PIE 베이스가 `0x555555554000`이라 실제 주소는 `0x55555555525d`다.

### 2) 입력은 파일로 넣기

F5(Resume)로 실행하면 `scanf`에서 입력을 받아야 하는데, 디버거 터미널에서는 키보드 입력을 읽으려다 `SIGTTIN`(터미널 입력 대기)으로 멈춘다.

![SIGTTIN](images/12-sigttin.png)

그래서 입력을 파일에 저장해두고 리다이렉션으로 넣었다. 앞 4글자만 맞고 나머지는 `A`인 34글자를 넣는다.

```
$ printf 'ASC{AAAAAAAAAAAAAAAAAAAAAAAAAAAAAA\n' > ~/re/lv2_wrong.txt
pwndbg> run < ~/re/lv2_wrong.txt
```

### 3) 레지스터 확인

멈출 때마다 DL(변환한 입력), AL(`answer[i]`)을 비교한다. RCX에는 `3*i`를 계산하기 위해 복사한 `i`가 들어 있어 몇 번째 글자인지 알 수 있다.

| 멈춘 순서 | RCX (i) | 입력 글자 | DL | AL | 결과 |
|---|---|---|---|---|---|
| 1 | 0 | `A` | `41` | `41` | 같음 → 다음 글자 |
| 2 | 1 | `S` | `4f` | `4f` | 같음 |
| 3 | 2 | `C` | `3b` | `3b` | 같음 |
| 4 | 3 | `{` | `6f` | `6f` | 같음 |
| 5 | 4 | `A` | `39` | `44` | **다름** → 0 반환 → `Wrong!!` |

![i = 0에서 일치](images/13-debugger-match.png)

첫 번째 화면의 Terminal에는 pwndbg가 보여준 스택도 있다. `0x5f5d5e446f3b4f41 ('AO;oD^]_')`가 정적 분석에서 본 `answer` 배열이 실제로 스택에 놓인 모습이다.

![i = 4에서 불일치](images/14-debugger-mismatch.png)

5번째 글자(`A`)는 `(0x41 ^ 4) - 12 = 0x45 - 0xc = 0x39`가 되어 `answer[4]` = `0x44`와 다르다. 정적 분석에서 읽은 식과 같은 값이 계산되는 것을 확인했다.

### 이 설계의 약점

검사가 한 글자씩 진행되고, 틀리면 그 자리에서 바로 끝난다. 그래서 디버거로 **몇 번째 비교에서 멈췄는지**(또는 RCX 값)만 보면 앞에서부터 몇 글자가 맞았는지 알 수 있다. 검사식을 이해하지 못해도 한 글자씩 바꿔 넣어보며 맞혀 나가는 방식으로 풀 수 있다. 입문 단계인 Lv2에서는 그대로 두었다.

## 바이너리 패치 실험

Lv1에서 GDB로 반환값을 바꿔 검증을 통과했던 것을, 이번에는 실행 파일 자체를 고쳐서(바이너리 패치) 해본다. 패치는 CodeBrowser에서 우클릭 → Patch Instruction으로 하고, File → Export Program → Original File로 별도 파일에 저장했다. 패치한 파일은 저장소에 포함하지 않았다.

### 실험 1: 정답 검사 분기 뒤집기

`check_answer`의 반환값으로 갈라지는 분기다.

```
00101313  CMP  dword ptr [RBP + -0x5c], 0x0   ; check_answer 결과가 0인지
00101317  JZ   LAB_0010132a                   ; 0이면 Wrong!! 쪽으로
```

![패치 전](images/15-patch1-before.png)

`JZ`를 `JNZ`로 바꾼다(`74 11` → `75 11`). 디컴파일 결과가 `if (iVar1 == 0) { puts("Correct!!"); }`로 바뀐다.

![패치 후](images/16-patch1-after.png)

```
$ ./lv2_patch1 < lv2_wrong.txt
정답을 입력해보세요: Correct!!
$ ./lv2_patch1
정답을 입력해보세요: wrong
길이가 틀려요!
```

![실험 1 결과](images/17-patch1-run.png)

- 34글자 오답으로 `Correct!!`가 나왔다.
- 길이 검사는 그대로라 짧은 입력은 여전히 막힌다. 분기 하나로는 부족하다.

반대로 진짜 정답을 넣으면 `Wrong!!`이 나온다. 이 패치는 검사를 없앤 것이 아니라 결과를 **뒤집은** 것이기 때문이다.

![실험 1에 정답 입력](images/21-patch1-real-key.png)

### 실험 2: 길이 검사 분기도 무력화

```
001012e7  CMP  qword ptr [RBP + -0x58], 0x22   ; 길이가 34인지
001012ec  JZ   LAB_00101304                     ; 34면 check_answer로
```

![패치 전](images/18-patch2-before.png)

`JZ`를 무조건 점프인 `JMP`로 바꾼다(`74 16` → `EB 16`). 원래 명령과 같은 2바이트 짧은 점프를 골라야 뒤 명령을 덮어쓰지 않는다.

![패치 후](images/19-patch2-after.png)

디컴파일에서 길이 `if`가 사라지고 `strlen(local_58);`만 남는다. 길이를 계산은 하지만 결과를 아무 데도 쓰지 않는다는 뜻이다.

```
$ ./lv2_patch2
정답을 입력해보세요: wrong
Correct!!
```

![실험 2 결과](images/20-patch2-run.png)

### 실험 결과

| 패치 | 바꾼 바이트 | 결과 |
|---|---|---|
| 없음 | - | 정답만 `Correct!!` |
| 실험 1 | `0x1317`: `74` → `75` | 34글자 오답 → `Correct!!`, 정답 → `Wrong!!`, 다른 길이 → 길이 오류 |
| 실험 1 + 2 | `0x12ec`: `74` → `EB` 추가 | 아무 입력 → `Correct!!` |

**2바이트 두 군데만 바꾸면 어떤 입력이든 `Correct!!`가 나온다. 하지만 키는 여전히 알 수 없다.**

이 문제처럼 입력한 값 자체가 정답(키)인 경우, 패치는 "통과한 척"을 만들 뿐 문제를 푼 것이 아니다. 반대로 검사를 통과하면 **따로 저장해둔 플래그를 출력**하는 구조였다면, 분기 하나만 패치해도 플래그가 그대로 나와 문제가 무너진다. 패치로 우회할 수 없게 하려면, 성공 시 출력할 내용을 입력값으로 복호화하는 식으로 정답 자체가 있어야만 결과를 얻을 수 있게 만들어야 한다.

## 정리: 왜 Lv2인가

- 키가 평문으로 없어서 문자열 검색만으로는 풀 수 없다. 검사 함수를 찾아 식을 읽어야 한다.
- 식은 XOR과 뺄셈 두 가지이고, 글자마다 독립적이라 손이나 짧은 스크립트로 역연산할 수 있다.
- 대신 1바이트 범위(부호, 오버플로)를 이해해야 한다. 디컴파일에서 음수로 보이는 값, `(byte)` 형변환, 역연산의 `& 0xff`가 모두 같은 이야기다.
- 분기 우회(패치)와 키 복원(역연산)은 다른 일이라는 것을 직접 확인할 수 있다.

Lv3에서는 여러 조건이 서로 얽혀 손으로 역연산하기 어려운 검사식을 만들고, 수식 풀이 도구(Z3)로 푸는 방법을 다룬다.
