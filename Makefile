# Buffer & Stack Overflow Lab — build rules
#
# WARNING: these binaries are built with stack protection and NX disabled ON
# PURPOSE, so the overflow is observable. Only build and run them in a throwaway
# VM. See the README for the required kernel setting (ASLR disabled).

CC      = gcc
# -z execstack and -fno-stack-protector intentionally disable protections.
CFLAGS  = -g -z execstack -fno-stack-protector

all: buffer stack2 stack3 genbadfile

buffer: src/buffer.c
	$(CC) $(CFLAGS) -o buffer src/buffer.c

stack2: src/stack2.c
	$(CC) $(CFLAGS) -o stack2 src/stack2.c

stack3: src/stack3.c
	$(CC) $(CFLAGS) -o stack3 src/stack3.c

# genbadfile is an ordinary helper; no protection flags needed.
genbadfile: src/genbadfile.c
	$(CC) -o genbadfile src/genbadfile.c

# Generate the crafted input file.
badfile: genbadfile
	./genbadfile

clean:
	rm -f buffer stack2 stack3 genbadfile badfile

.PHONY: all clean
