import zlib,sys,certifi,re
o=open('build/data.h','w');s=open('build/data.S','w');s.write('.section .rodata\n')
ca=open(certifi.where(),encoding='utf8').read();ca=''.join(m+'\n' for m in re.findall(r'-----BEGIN CERTIFICATE-----.*?-----END CERTIFICATE-----',ca,re.S)).encode()
for n,d in(('errors',open('data/errors.txt','rb').read()),('facts',open('data/facts.txt','rb').read()),('icons',open('data/icons.bin','rb').read()),('ca',ca)):
    z=zlib.compress(d,9);open(f'build/{n}.z','wb').write(z)
    s.write(f'.global d_{n}\n.balign 4\nd_{n}:\n.incbin "build/{n}.z"\n')
    o.write(f'extern "C" const unsigned char d_{n}[];\nconst size_t z_{n}={len(z)},r_{n}={len(d)};\n');print(n,len(d),len(z))
s.write('.section .note.GNU-stack,"",%progbits\n')
