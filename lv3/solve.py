from z3 import *

SIZE = 18

f = [BitVec(f'f{i}', 32) for i in range(SIZE)]

s = Solver()

for c in f:
    s.add(c >= 0x20, c <= 0x7e)


s.add(f[0] == ord('A'))
s.add(f[1] == ord('S'))
s.add(f[2] == ord('C'))
s.add(f[3] == ord('{'))
s.add(f[0x11] == ord('}'))

s.add(f[6] + f[4] == 0x7e)
s.add(f[9] ^ f[5] == 0x67)
s.add(f[6] - f[10] == -0x2a)
s.add(f[7] ^ f[0xe] * 2 == 0xf1)
s.add(f[0xc] * f[8] == 0x1b6c)
s.add(f[7] ^ f[9] + f[0x10] == 0xda)
s.add(f[10] - f[0xb] == 0x2b)
s.add(f[0xb] + f[4] - f[5] == 0x29)
s.add(f[8] ^ f[0xc] * f[0xf] == 0xfd0)
s.add(f[0xd] - f[4] - f[5] == -0x4a)
s.add(f[0xe] ^ f[0xc] + f[0xd] == 0xf6)
s.add(f[10] ^ f[0xf] - f[4] == 0xffffffb5)
s.add(f[4] + f[0x10] * f[10] == 0x1eb7)

if s.check() == sat:
    m = s.model()
    answer = ''.join(chr(m[c].as_long()) for c in f)
    print(answer)
else:
    print('unsat')
