C11 compiler (`cc`), Make, Python 3.9 or newer.
No external libraries are needed. Unit tests use standard C `assert.h`;
CLI tests use Python `unittest`. `make test` also uses AddressSanitizer and
UndefinedBehaviorSanitizer supplied with Clang/GCC; Linux enables leak detection.

```sh
make
./huffman -a -f input.txt -o archive.bin
./huffman -d -f archive.bin -o restored.txt
make test
sudo make install
sudo make uninstall
make clean
```

`PREFIX` defaults to `/usr/local`; `DESTDIR` supports staged installation.

Archive format: `HUF1`, a big-endian 16-bit symbol count, then sorted
`[byte, big-endian 64-bit frequency]` entries and Huffman bits, most significant
bit first. Final padding bits are zero. A single symbol uses code `0`;
an empty file has no symbols or payload. Equal-weight nodes are selected by
increasing index. Header size is `6 + 9 * symbol_count` bytes.

The first input pass counts frequencies; the second writes codes. A temporary
output protects existing files from invalid archives and permits in-place use.
All file streams are closed on success and failure.
