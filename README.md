# Text Encryptor / Decryptor (C)

A small command-line tool written in C that can **encrypt** and **decrypt** text files using a simple XOR-based cipher.  
The program takes an input file, applies the cipher using the key you provide, and writes the result to an output file.

Because XOR encryption is symmetrical, **encrypting twice restores the original file**, and the same key must be used to decrypt.

---

## Features

- Encrypt any text file using a key  
- Decrypt an encrypted file using the same key  
- Small and easy to modify  
- Cross-platform (works on macOS, Linux, Windows)

---

## Build Instructions

### Compile

```sh
gcc main.c -o crypt
```

This produces an executable named:

- `crypt` on macOS/Linux  
- `crypt.exe` on Windows

---

## Usage

The program requires:

```
crypt <mode> <key> <input_file> <output_file>
```

### Modes

- `e` — encrypt  
- `d` — decrypt  

Encryption and decryption behave the same internally (XOR), but the mode argument is included for clarity.

---

## Examples

### Encrypt a file

```sh
./crypt -e mysecretkey message.txt encrypted.bin
```

This creates `encrypted.bin`, which will appear scrambled/unreadable.

---

### Decrypt it

```sh
./crypt -d mysecretkey encrypted.bin decrypted.txt
```

Produces `decrypted.txt`, identical to the original `message.txt`, **only if the same key is used**.

---

## Quick Test

Make a simple test file:

```sh
echo "Hello World!" > test.txt
```

Encrypt it:

```sh
./crypt -e 1234 test.txt test.enc
```

Decrypt it:

```sh
./crypt -d 1234 test.enc test.out
```

View the result:

```sh
cat test.out
```

You should see:

```
Hello World!
```

---

## Notes

- XOR encryption is **not secure** for real cryptographic purposes.  
  It is only suitable for learning, obfuscation, or simple file scrambling.
- A longer key gives better obfuscation but is still not cryptographically strong.
